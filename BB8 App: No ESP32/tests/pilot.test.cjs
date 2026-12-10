const test = require('node:test');
const assert = require('node:assert/strict');
const {Pilot, parseInstruction, requestArduino, stickTouches} = require('../pilot');

// Model Protocol::handle/checkFailsafe, not a physical motor: t/s below are
// targets. l/r in replies are sample PWM telemetry, not assertions about RPM.
// The UNO may already have applied a command even if its HTTP reply is lost.
function rig() {
  const b = {fs: 1, axes: [0, 0], speed: 0, lastDrive: -Infinity};
  const r = {time: 0, online: true, b, packets: [], replies: [], links: [], fingers: new Map()};
  function request(raw) {
    const params = new URLSearchParams(raw);
    const data = Object.fromEntries([...params].map(([key, value]) => [key, Number(value)]));
    r.packets.push({at: r.time, data});
    if (!r.online) return new Promise((resolve, reject) => r.replies.push({resolve, reject}));
    if ('v' in data) b.speed = Math.max(0, Math.min(100, data.v));
    if (data.stop) { b.axes = [0, 0]; b.fs = 1; }
    else if ('t' in data || 's' in data) {
      b.axes = [data.t || 0, data.s || 0]; b.fs = 0; b.lastDrive = r.time;
    }
    const json = {ok: 1, q: data.q, l: 0, r: 0, fs: b.fs, up: Math.floor(r.time / 1000)};
    return new Promise((resolve, reject) => r.replies.push({resolve, reject, json}));
  }
  const p = r.p = new Pilot({request, now: () => r.time, onReset: () => r.fingers.clear(),
    onLink: (linked, ack) => r.links.push([linked, ack?.q])});
  r.elapse = ms => {
    r.time += ms;
    if (r.time - b.lastDrive > 400) { b.fs = 1; b.axes = [0, 0]; }
  };
  r.tick = (ms = 0) => { r.elapse(ms); void p.tick(); };
  r.last = () => r.packets.at(-1)?.data;
  r.ack = async (override = {}) => {
    assert.equal(r.replies.length, 1, 'exactly one in-flight request');
    const {resolve, json} = r.replies.shift();
    assert.ok(json, 'cannot acknowledge a packet the UNO never received');
    resolve({...json, ...override});
    await Promise.resolve();
  };
  r.fail = async () => {
    assert.equal(r.replies.length, 1);
    r.replies.shift().reject(new Error('Wi-Fi lost'));
    await Promise.resolve();
  };
  r.connect = async () => {
    p.setActive(true); assert.deepEqual(r.last(), {q: 1, stop: 1});
    await r.ack(); assert.equal(p.fresh(), true);
  };
  r.touch = (phase, points, single = false) => stickTouches(r.fingers,
    points.map(([identifier, locationX, locationY]) => ({identifier, locationX, locationY})),
    phase, {single, w: 400, r: 100, cy: 100, cx: i => single ? 200 : i ? 300 : 100}, p);
  return r;
}

test('ordinary typed and dictated commands produce bounded arcade vectors', () => {
  for (const [phrase, direction, t, s, ms] of [
    [' roll forward ', 'forward', 70, 0, 1000],
    ['Hey, BB‑8, could   you please go straight for two seconds?', 'forward', 70, 0, 2000],
    ['BB eight: Back up, please!', 'backward', -70, 0, 1000],
    ['Drive backwards for half a second.', 'backward', -70, 0, 500],
    ['reverse .25s', 'backward', -70, 0, 250],
    ['Turn to the left for one second', 'left', 0, -70, 1000],
    ['steer right for 1.5 secs.', 'right', 0, 70, 1500],
  ]) assert.deepEqual(parseInstruction(phrase), {kind: 'move', direction, t, s, ms}, phrase);
  for (const phrase of ['STOP!', 'BB-8, please brake.', 'halt', 'emergency stop', 'Stop moving now!']) {
    assert.deepEqual(parseInstruction(phrase), {kind: 'stop'}, phrase);
  }
});

test('parser never executes a substring, an unbounded move, or a chain', () => {
  for (const phrase of ['forward 0.249s', 'left 2.001 seconds', 'backwards for -1s', 'roll forward forever',
    'drive forward then stop', 'right, then left', 'turn left if the door opens', 'go straight 0s',
    'roll forward 1.0.5s', 'reverse 2s and go straight', 'stop and turn left']) {
    assert.deepEqual(parseInstruction(phrase), {kind: 'unsupported'}, phrase);
  }
  for (const phrase of ['How are you?', 'What does “turn left” mean?', 'Don’t go forward.',
    'I said: stop.', 'The answer is: roll forward', null, '']) {
    assert.deepEqual(parseInstruction(phrase), {kind: 'chat'}, phrase);
  }
});

test('no link means no motion; linked idle packets only probe and echo q', async () => {
  const r = rig(), {p} = r;
  assert.equal(p.stick(100, 0), false);
  assert.equal(p.move(parseInstruction('back up')), false);
  assert.equal(r.packets.length, 0);
  p.setActive(true);
  assert.equal(p.stick(100, 0), false);
  await r.ack();
  r.tick(179); assert.equal(r.packets.length, 1);
  r.tick(1); assert.deepEqual(r.last(), {q: 2});
  await r.ack(); assert.deepEqual(r.b.axes, [0, 0]); assert.equal(r.b.lastDrive, -Infinity);
});

test('STOP wins behind an in-flight command, ignores its stale success, drops queued movement', async () => {
  const r = rig(), {p} = r; await r.connect();
  p.speed = 80;
  assert.equal(p.stick(125, -17.7), true);
  assert.deepEqual(r.last(), {q: 2, t: 100, s: -18, v: 80});
  p.stick(-50, 23); r.tick(40); p.stop(); p.stop();
  assert.equal(r.packets.length, 2);
  assert.deepEqual(r.b.axes, [100, -18], 'STOP cannot unsend a packet');
  await r.ack();
  assert.deepEqual(r.last(), {q: 3, stop: 1});
  assert.deepEqual(r.b.axes, [0, 0]);
  assert.deepEqual(r.links.filter(([up]) => up), [[true, 1]]);
  await r.ack(); r.tick(180); assert.deepEqual(r.last(), {q: 4});
});

test('freshness uses send time, not the timestamp of a delayed success', async () => {
  const r = rig(); await r.connect();
  r.tick(180); r.elapse(130); await r.ack();
  r.elapse(189); assert.equal(r.p.fresh(), true);
  r.tick(1); assert.equal(r.p.fresh(), false);
  assert.deepEqual(r.links.at(-1), [false, undefined]);
  assert.equal(r.p.stick(99, 0), false);
});

test('a late successful motion ACK cannot refresh motion, even before the next timer tick', async () => {
  const r = rig(); await r.connect(); r.p.stick(70, 0);
  r.elapse(280); await r.ack();
  assert.equal(r.p.fresh(), false); assert.deepEqual(r.last(), {q: 3, stop: 1});
  await r.ack(); r.tick(210); assert.deepEqual(r.last(), {q: 4});
});

test('a JS stall trips the UNO watchdog; the first callback discards old motion', async () => {
  const r = rig(); await r.connect(); r.p.stick(80, 10);
  r.elapse(401);
  assert.equal(r.b.fs, 1); assert.deepEqual(r.b.axes, [0, 0]);
  await r.ack(); // Snapshot was generated before the watchdog tripped.
  assert.equal(r.p.fresh(), false); assert.deepEqual(r.last(), {q: 3, stop: 1});
  await r.ack(); r.tick(210); assert.deepEqual(r.last(), {q: 4});
});

test('even a low-RTT response cannot bridge a stale previous link and resume a held joystick', async () => {
  const r = rig(); await r.connect();
  r.elapse(260); r.p.stick(50, 0); r.elapse(80); await r.ack();
  assert.deepEqual(r.last(), {q: 3, stop: 1}); assert.equal(r.p.fresh(), false);
  await r.ack(); r.tick(180); assert.deepEqual(r.last(), {q: 4});
});

test('a pending idle probe does not keep the link indicator green during a network stall', async () => {
  const r = rig(); await r.connect(); r.tick(180); r.tick(140);
  assert.equal(r.p.link, false); assert.equal(r.packets.length, 2);
  await r.ack(); assert.equal(r.p.link, false);
  r.tick(660); assert.deepEqual(r.last(), {q: 3}); await r.ack(); assert.equal(r.p.fresh(), true);
});

test('timed motion sends heartbeats only before its deadline, then one STOP', async () => {
  for (const ms of [250, 1000, 2000]) {
    const r = rig(); await r.connect();
    assert.equal(r.p.move(parseInstruction(`turn left for ${ms / 1000}s`)), true);
    await r.ack();
    while (r.time < ms) { r.tick(70); await r.ack(); }
    const movement = r.packets.filter(({data}) => 't' in data);
    assert.ok(movement.length >= 4);
    assert.ok(movement.every(({at, data}) => at < ms && data.t === 0 && data.s === -70 && data.v === 55));
    assert.equal(r.last().stop, 1); assert.ok(r.time - ms < 70);
    r.tick(210); assert.deepEqual(r.last(), {q: r.packets.length});
    for (const invalid of [-1, 0, 249, 2001, NaN, Infinity, '500']) {
      assert.equal(r.p.move({kind: 'move', t: 70, s: 0, ms: invalid}), false);
    }
  }
});

test('the deadline expires behind an in-flight request without another heartbeat', async () => {
  const r = rig(); await r.connect();
  r.p.move(parseInstruction('go forward .25s')); await r.ack();
  r.tick(160); r.tick(90);
  assert.equal(r.packets.length, 3); assert.equal(r.p.t, 0);
  await r.ack(); assert.deepEqual(r.last(), {q: 4, stop: 1});
  assert.deepEqual(r.links.filter(([up]) => up), [[true, 1], [true, 2]]);
});

test('wrong sequence, malformed replies, and wrong failsafe state cannot confirm motion', async () => {
  for (const bad of [{q: 1}, {q: '2'}, {ok: 0}, {fs: 1}, {r: undefined}, {l: '0'}]) {
    const r = rig(); await r.connect(); r.p.stick(-65, 20); await r.ack(bad);
    assert.equal(r.p.fresh(), false);
    assert.deepEqual(r.last(), {q: 3, stop: 1});
  }
});

test('lost motion reply triggers STOP; failed STOP retries at offline cadence; no replay after reconnect', async () => {
  const r = rig(); await r.connect();
  r.p.move(parseInstruction('reverse for two seconds')); r.elapse(80); await r.fail();
  assert.deepEqual(r.last(), {q: 3, stop: 1}); assert.equal(r.p.fresh(), false);
  await r.fail();
  assert.equal(r.p.move(parseInstruction('turn right')), false);
  r.tick(799); assert.equal(r.packets.length, 3);
  r.tick(1); assert.deepEqual(r.last(), {q: 4, stop: 1});
  await r.ack(); r.tick(210); assert.deepEqual(r.last(), {q: 5});
  await r.ack(); assert.equal(r.p.stick(10, -5), true);
  assert.deepEqual(r.last(), {q: 6, t: 10, s: -5, v: 55});
});

test('with the radio disconnected, an undelivered STOP relies on the UNO watchdog; rejoin starts neutral', async () => {
  const r = rig(); await r.connect();
  r.touch('start', [[1, 100, 35]]); await r.ack();
  r.online = false; r.tick(70); r.elapse(250); await r.fail(); // Motion heartbeat never arrived.
  assert.equal(r.last().stop, 1); await r.fail(); // Nor did the priority STOP.
  assert.equal(r.p.fresh(), false); assert.equal(r.fingers.size, 0);
  r.elapse(80); assert.deepEqual(r.b.axes, [100, 0]); assert.equal(r.b.fs, 0);
  r.elapse(1); assert.deepEqual(r.b.axes, [0, 0]); assert.equal(r.b.fs, 1);
  r.online = true; r.tick(719); assert.deepEqual(r.last(), {q: 5, stop: 1}); await r.ack();
  assert.equal(r.touch('move', [[1, 100, 35]]), null);
  r.tick(210); assert.deepEqual(r.last(), {q: 6});
});

test('background and Android blur stop motion; only a new foreground STOP ACK re-arms', async () => {
  const r = rig(), {p} = r; await r.connect(); p.stick(60, 0);
  p.setActive(false); p.setActive(false);
  assert.equal(p.fresh(), false); assert.equal(p.stick(30, 0), false);
  await r.ack(); assert.deepEqual(r.last(), {q: 3, stop: 1});
  p.setActive(true); // Focus returned while background STOP is still pending.
  await r.ack(); assert.deepEqual(r.last(), {q: 4, stop: 1}); assert.equal(p.fresh(), false);
  await r.ack(); assert.equal(p.fresh(), true); assert.deepEqual(r.b.axes, [0, 0]);
  p.setActive(false); await r.ack(); assert.equal(p.fresh(), false);
  r.tick(10000); assert.equal(r.packets.length, 5);
});

test('two sticks retain separate fingers and axes; releasing the last finger emergency-stops', async () => {
  const r = rig(); await r.connect();
  r.touch('start', [[1, 100, 35], [2, 365, 100]]); await r.ack();
  assert.deepEqual(r.b.axes, [100, 100]);
  assert.equal(r.touch('start', [[3, 80, 90], [4, 200, 0]]), null);
  r.touch('move', [[2, 267.5, 65]]); await r.ack();
  assert.deepEqual(r.b.axes, [100, -50]);
  r.touch('end', [[1]]); await r.ack(); assert.deepEqual(r.b.axes, [0, -50]);
  r.touch('end', [[2]]); assert.equal(r.last().stop, 1);
  assert.equal(r.fingers.size, 0);
});

test('a centred finger can still drive diagonally in single-stick mode; cancelling clears it', async () => {
  const r = rig(); await r.connect();
  r.touch('start', [[0, 200, 100]], true); await r.ack(); assert.equal(r.fingers.size, 1);
  r.touch('move', [[0, 290, 10]], true); assert.deepEqual(r.b.axes, [71, 71]); await r.ack();
  r.touch('cancel', [], true); assert.equal(r.last().stop, 1); assert.equal(r.fingers.size, 0);
});

test('stale-link finger release queues STOP even with a pending ACK; old finger moves cannot restart it', async () => {
  const r = rig(); await r.connect();
  r.touch('start', [[8, 100, 35]]); r.elapse(321); r.touch('end', [[8]]);
  assert.equal(r.p.t, 0); assert.equal(r.fingers.size, 0); assert.equal(r.packets.length, 2);
  await r.ack(); assert.deepEqual(r.last(), {q: 3, stop: 1}); await r.ack();
  assert.equal(r.touch('move', [[8, 100, 35]]), null);
  r.tick(210); assert.deepEqual(r.last(), {q: 4});
});

test('bad numeric input cannot leave a previous joystick command running', async () => {
  const r = rig(); await r.connect(); r.p.stick(45, 80); await r.ack();
  assert.equal(r.p.stick(NaN, 15), false); assert.equal(r.last().stop, 1);
});

test('HTTP transport uses the direct UNO endpoint and rejects non-success responses', async t => {
  const fn = t.mock.method(globalThis, 'fetch', async (url, {signal}) => {
    assert.equal(url, 'http://192.168.4.1/cmd?q=17&stop=1'); assert.equal(signal.aborted, false);
    return {ok: true, json: async () => ({ok: 1, q: 17, l: 0, r: 0, fs: 1, up: 22})};
  });
  assert.equal((await requestArduino('q=17&stop=1')).fs, 1);
  fn.mock.mockImplementation(async () => ({ok: false}));
  await assert.rejects(requestArduino('q=18'), /No drive link/);
});

test('HTTP timeout covers a stalled response body as well as fetching headers', async t => {
  t.mock.method(globalThis, 'fetch', async (_url, {signal}) => ({ok: true, json: () => new Promise((_, reject) => {
    signal.addEventListener('abort', () => reject(new Error('aborted')), {once: true});
  })}));
  await assert.rejects(requestArduino('q=1'), /aborted/);
});
