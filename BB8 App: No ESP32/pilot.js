// Only the user's whole utterance enters this parser. Model output never does.
const vectors = {
  forward: [70, 0], backward: [-70, 0], left: [0, -70], right: [0, 70],
};
const examples = 'Try “roll forward”, “turn left for two seconds”, “back up”, or “stop”. One move at a time, 0.25–2 seconds.';

function parseInstruction(input) {
  const text = (typeof input === 'string' ? input : '').trim().toLowerCase()
    .replace(/[,.!?]+\s*$/, '').replace(/,/g, ' ').replace(/\s+/g, ' ')
    .replace(/^(?:hey )?bb[\s\u2010\u2011-]?(?:8|eight)\b[\s:,.!]*/, '')
    .replace(/^(?:(?:can|could|would) you )?(?:please )?/, '')
    .replace(/ please$/, '').trim();
  if (/^(?:stop(?: moving| driving)?|halt|brake|emergency stop)(?: now)?$/.test(text)) return {kind: 'stop'};
  const match = /^(?:(?:go|drive|roll|move|turn|spin|steer)\s+)?(forwards?|straight|back(?:wards?| up)?|reverse|(?:to the )?(?:left|right))(?:\s+(?:for\s+)?(a|one|two|half a|(?:\d*\.)?\d+)\s*(?:s|sec(?:ond)?s?))?$/.exec(text);
  if (match) {
    const word = match[1].replace(/^to the /, '');
    const direction = /^back|reverse/.test(word) ? 'backward' : /^(forward|straight)/.test(word) ? 'forward' : word;
    const seconds = match[2] == null ? 1 : ({a: 1, one: 1, two: 2, 'half a': 0.5}[match[2]] ?? Number(match[2]));
    if (seconds >= 0.25 && seconds <= 2) {
      const [t, s] = vectors[direction];
      return {kind: 'move', t, s, ms: seconds * 1000, direction};
    }
    return {kind: 'unsupported'};
  }
  if (/^(drive|roll|go|move|turn|spin|steer|back(?:wards?)?|forwards?|straight|left|right|reverse|stop|halt|brake|emergency stop)\b/.test(text)) return {kind: 'unsupported'};
  return {kind: 'chat'};
}

const FRESH_MS = 320, REQUEST_MS = 280;
const axis = n => Math.max(-100, Math.min(100, Math.round(n))) || 0;

// RN supplies changes for specific fingers, not a fresh vector for every
// stick on every event. Keep ownership until that finger ends or is reset.
function stickTouches(fingers, changed, phase, {single, w, cx, cy, r}, pilot) {
  const centre = () => [[0, 0], [0, 0]];
  const release = () => { fingers.clear(); pilot.stop(); return centre(); };
  if (phase === 'cancel') return release();
  if (!r || !pilot.fresh()) return fingers.size ? release() : null;
  let updated = false;
  for (const {identifier: id, locationX: x, locationY: y} of changed) {
    if (phase === 'start') {
      const side = single || x < w / 2 ? 0 : 1;
      if (!Number.isFinite(x) || !Number.isFinite(y) || Math.hypot(x - cx(side), y - cy) > r ||
          [...fingers.values()].some(p => p.side === side)) continue;
      fingers.set(id, {side});
    }
    const p = fingers.get(id);
    if (!p) continue;
    updated = true;
    if (phase === 'end') { fingers.delete(id); continue; }
    if (!Number.isFinite(x) || !Number.isFinite(y)) return release();
    const dx = single || p.side === 1 ? (x - cx(p.side)) / (r * .65) : 0;
    const dy = p.side === 0 ? (y - cy) / (r * .65) : 0;
    const length = Math.max(1, Math.hypot(dx, dy));
    p.xy = [dx / length, dy / length];
  }
  if (!updated) return null;
  if (!fingers.size) return release();
  const xy = centre();
  for (const p of fingers.values()) xy[p.side] = p.xy;
  return pilot.stick(-100 * xy[0][1], 100 * xy[single ? 0 : 1][0]) ? xy : centre();
}

// q is an echo, not an ordering guard on the UNO. Keep a single writer and
// put STOP immediately behind any outstanding request, ahead of new motion.
class Pilot {
  constructor({request, onLink, onReset, now = () => performance.now()}) {
    Object.assign(this, {request, onLink, onReset, now});
    this.speed = 55;
    this.seq = 0;
    this.active = false;
    this.link = false;
    this.busy = false;
    this.stopPending = false;
    this.retryStop = false;
    this.epoch = 0;
    this.lastAck = -Infinity;
    this.lastProbe = -Infinity;
    this.t = this.s = this.until = 0;
  }
  fresh() { return this.active && this.link && this.now() - this.lastAck < FRESH_MS; }
  clear() { this.t = this.s = this.until = 0; this.onReset(); }
  loseLink() {
    if (this.t || this.s) this.stopPending = true;
    this.epoch++;
    this.link = false;
    this.lastAck = -Infinity;
    this.clear(); this.onLink(false);
  }
  checkTime(time) {
    if (this.link && time - this.lastAck >= FRESH_MS) this.loseLink();
    if (this.until && time >= this.until) {
      this.epoch++; this.clear(); this.stopPending = true;
    }
  }
  setActive(value) {
    if (this.active === value) return;
    this.active = value;
    this.link = false;
    this.lastAck = -Infinity;
    this.lastProbe = -Infinity;
    this.onLink(false);
    this.stop();
  }
  stop() {
    this.epoch++;
    this.clear();
    this.stopPending = true;
    void this.tick();
  }
  stick(t, s) {
    if (!Number.isFinite(t) || !Number.isFinite(s)) { this.stop(); return false; }
    this.checkTime(this.now());
    if (!this.fresh()) { void this.tick(); return false; }
    this.t = axis(t);
    this.s = axis(s);
    this.until = 0;
    // A centred finger can still move; don't reset touch ownership here.
    if (!this.t && !this.s) { this.epoch++; this.stopPending = true; }
    void this.tick();
    return true;
  }
  move(command) {
    if (command?.kind !== 'move' || !Number.isFinite(command.t) || !Number.isFinite(command.s) ||
        !Number.isFinite(command.ms) || command.ms < 250 || command.ms > 2000) return false;
    this.checkTime(this.now());
    if (!this.fresh()) { void this.tick(); return false; }
    this.clear();
    this.t = axis(command.t);
    this.s = axis(command.s);
    this.until = this.now() + command.ms;
    void this.tick();
    return true;
  }
  async tick() {
    const time = this.now();
    this.checkTime(time); // Expire intentions even while an HTTP request is pending.
    if (this.busy || (!this.active && !this.stopPending)) return;
    if (!this.stopPending && !this.t && !this.s && time - this.lastProbe < (this.link ? 180 : 800)) return;
    const stopping = this.stopPending || this.retryStop, moving = !stopping && (this.t || this.s);
    const seq = ++this.seq, epoch = this.epoch;
    const args = stopping ? '&stop=1' : moving ? `&t=${this.t}&s=${this.s}&v=${this.speed}` : '';
    this.stopPending = false;
    this.busy = true;
    this.lastProbe = time;
    try {
      const json = await this.request(`q=${seq}${args}`);
      const received = this.now();
      this.checkTime(received); // May be the first callback after the JS thread stalled.
      if (epoch !== this.epoch) return;
      if (received - time >= REQUEST_MS || json?.ok !== 1 || json.q !== seq ||
          !Number.isInteger(json.l) || !Number.isInteger(json.r) ||
          (json.fs !== 0 && json.fs !== 1) || (stopping && json.fs !== 1) || (moving && json.fs !== 0)) {
        throw Error('Missing, late or invalid drive acknowledgement');
      }
      if (stopping) this.retryStop = false;
      if (this.active) {
        // The UNO could have processed the packet as early as send time.
        // Receiving delayed bytes does not buy another full freshness window.
        this.lastAck = time; this.link = true; this.onLink(true, json);
      }
    } catch {
      if (epoch === this.epoch) {
        if (moving) this.stopPending = true;
        if (stopping) this.retryStop = true; // Retry later, without a tight offline loop.
        this.loseLink();
      }
    } finally {
      this.busy = false;
      if (this.stopPending) void this.tick();
    }
  }
}

async function requestArduino(query) {
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), REQUEST_MS);
  try {
    const res = await fetch(`http://192.168.4.1/cmd?${query}`, {signal: ctl.signal});
    if (!res.ok) throw Error('No drive link');
    return await res.json();
  } finally { clearTimeout(timer); }
}

module.exports = {Pilot, parseInstruction, requestArduino, examples, stickTouches};
