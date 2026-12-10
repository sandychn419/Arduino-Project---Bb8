// Native speech events have no session IDs. Don't start a second capture
// while the first one is closing, or interpret a partial as a driving order.
class Dictation {
  constructor() { this.turn = null; }
  open() {
    if (this.turn) return null;
    return this.turn = {phase: 'permission', final: ''};
  }
  arm(ticket) {
    if (!ticket || this.turn !== ticket || ticket.phase !== 'permission') return false;
    ticket.phase = 'starting';
    return true;
  }
  started() {
    if (this.turn?.phase === 'starting') this.turn.phase = 'listening';
  }
  result(event) {
    if (this.turn?.phase !== 'listening') return '';
    const text = event.results?.[0]?.transcript?.trim().slice(0, 360) || '';
    if (text && event.isFinal) this.turn.final = text;
    return text;
  }
  cancel() {
    const t = this.turn;
    if (!t || t.phase === 'closing') return false;
    if (t.phase === 'permission') { this.turn = null; return false; }
    t.phase = 'closing'; t.final = '';
    return true;
  }
  error(code) {
    // Both mobile recognizers send "aborted" and then "end". Keep the
    // cancelled session reserved between those events, even after STOP.
    if (code === 'aborted' && this.turn?.phase === 'closing') return false;
    if (code && this.turn?.phase === 'permission') return false;
    // Some native startup errors emit "error" without "end". A subsequent
    // "end" cannot consume a new permission request or submit a transcript.
    const report = !!this.turn && this.turn.phase !== 'closing';
    this.turn = null;
    return report;
  }
  end() {
    const t = this.turn;
    if (!t || t.phase === 'permission') return null;
    this.turn = null;
    return t.phase === 'closing' ? null : {final: t.final};
  }
}
module.exports = {Dictation};
