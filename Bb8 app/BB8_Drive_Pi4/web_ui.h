// GENERATED from the web/ folder by make_web_ui.py - edit web/index.html, then re-run.
#pragma once

static const char PAGE_HTML[] = R"BB8(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="BB-8">
<meta name="theme-color" content="#111317">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon.svg">
<link rel="icon" href="/icon.svg">
<title>BB-8 Drive</title>
<style>
:root{--bg:#111317;--panel:#1b1e24;--w:#f2f2ee;--o:#f08a1c;--o2:#ffb35a;--dim:#7b818c;--red:#e5383b;--grn:#3ccf6e}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;background:var(--bg);color:var(--w);font:600 15px/1.2 -apple-system,system-ui,Segoe UI,Roboto,sans-serif;overflow:hidden;touch-action:none;overscroll-behavior:none}
#app{position:fixed;inset:0;display:flex;flex-direction:column;padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
header{display:flex;align-items:center;gap:12px;padding:8px 14px;height:52px}
.logo{display:flex;align-items:center;gap:8px;font-size:18px;letter-spacing:.5px}
.logo b{color:var(--o)}
.ball{width:26px;height:26px;border-radius:50%;background:radial-gradient(circle at 50% 50%,var(--o) 0 22%,transparent 23%),radial-gradient(circle at 50% 50%,var(--w) 0 60%,#cfcfca 61%);border:2px solid var(--o)}
#conn{display:flex;align-items:center;gap:6px;color:var(--dim);font-size:13px;margin-left:6px}
#dot{width:11px;height:11px;border-radius:50%;background:var(--red);box-shadow:0 0 8px var(--red)}
#conn.ok #dot{background:var(--grn);box-shadow:0 0 8px var(--grn)}
.sp{flex:1}
.ctl{display:flex;align-items:center;gap:8px;background:var(--panel);border-radius:22px;padding:6px 12px;font-size:13px;color:var(--dim)}
.ctl output{color:var(--w);min-width:38px;text-align:right}
input[type=range]{-webkit-appearance:none;appearance:none;width:130px;height:6px;border-radius:3px;background:#333842;outline:none}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;border-radius:50%;background:var(--o);border:3px solid var(--w)}
input[type=range]::-moz-range-thumb{width:20px;height:20px;border-radius:50%;background:var(--o);border:3px solid var(--w)}
button.mode{white-space:nowrap;background:var(--panel);color:var(--w);border:2px solid #333842;border-radius:22px;padding:7px 12px;font:inherit;font-size:13px}
button.mode.on{border-color:var(--o);color:var(--o2)}
main{flex:1;display:flex;align-items:center;justify-content:space-between;padding:0 4vw 10px;gap:10px;min-height:0}
.zone{position:relative;flex:0 0 auto;width:min(40vh*1.05,38vw);height:min(40vh*1.05,38vw);min-width:150px;min-height:150px}
.pad{position:absolute;inset:0;border-radius:50%;background:radial-gradient(circle,#20242c 0 55%,#191c22 56%);border:3px solid #2c313a;touch-action:none}
.pad::after{content:attr(data-label);position:absolute;left:0;right:0;bottom:-26px;text-align:center;color:var(--dim);font-size:12px;letter-spacing:1px}
.guide{position:absolute;background:#2c313a;border-radius:4px}
.guide.v{left:calc(50% - 3px);top:12%;bottom:12%;width:6px}
.guide.h{top:calc(50% - 3px);left:12%;right:12%;height:6px}
.knob{position:absolute;left:50%;top:50%;width:38%;height:38%;margin:-19% 0 0 -19%;border-radius:50%;background:radial-gradient(circle at 35% 30%,#fff,var(--w) 40%,#c9c9c3);border:5px solid var(--o);box-shadow:0 4px 16px #0009;pointer-events:none;will-change:transform}
.pad.act{border-color:var(--o)}
.mid{display:flex;flex-direction:column;align-items:center;gap:10px}
#stop{width:min(24vh,17vw);height:min(24vh,17vw);min-width:96px;min-height:96px;border-radius:50%;border:5px solid #fff3;background:radial-gradient(circle at 40% 35%,#ff5a5d,var(--red) 60%,#a51f22);color:#fff;font:800 22px system-ui,sans-serif;letter-spacing:1px;box-shadow:0 6px 20px #0008}
#stop:active{transform:scale(.95)}
#tele{font:500 12px ui-monospace,Menlo,monospace;color:var(--dim);text-align:center;min-height:30px}
#rot{display:none;position:fixed;inset:0;background:var(--bg);z-index:9;align-items:center;justify-content:center;text-align:center;font-size:18px;padding:30px}
@media (orientation:portrait) and (max-width:700px){#rot{display:flex}}
body.single #zr{visibility:hidden}
#start{position:fixed;inset:0;z-index:20;background:#111317ee;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:14px;text-align:center;font-size:20px}
#start button{background:var(--o);color:#111;border:0;border-radius:30px;padding:16px 34px;font:800 22px system-ui,sans-serif}
#start small{color:var(--dim);font-size:13px;font-weight:500}
#toast{position:fixed;left:50%;top:64px;transform:translate(-50%,-20px);opacity:0;z-index:15;padding:12px 26px;border-radius:26px;font:800 20px system-ui,sans-serif;color:#111;transition:opacity .25s,transform .25s;pointer-events:none}
#toast.show{opacity:1;transform:translate(-50%,0)}
#toast.ok{background:var(--grn)} #toast.bad{background:var(--red);color:#fff}
button.mode.mute{color:var(--dim)}
#chat{position:fixed;top:56px;bottom:92px;left:50%;width:min(46vw,420px);transform:translateX(-50%);z-index:12;background:#1b1e24f2;border:2px solid #333842;border-radius:16px;display:none;flex-direction:column;padding:8px;gap:6px}
body.chat #chat{display:flex}
#chat .top{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--dim)}
#chat .top b{color:var(--w)}
#hdot{width:10px;height:10px;border-radius:50%;background:var(--red)}
#hdot.ok{background:var(--grn)}
#msgs{flex:1;overflow-y:auto;display:flex;flex-direction:column;gap:5px;font-weight:500;font-size:14px;touch-action:pan-y;-webkit-user-select:text;user-select:text}
.m{max-width:85%;padding:6px 10px;border-radius:12px;line-height:1.3}
.m.u{align-self:flex-end;background:#2c4f7c}.m.b{align-self:flex-start;background:#3a2c18;border:1px solid var(--o)}.m.s{align-self:center;color:var(--dim);font-size:12px}
#chat .row{display:flex;gap:6px}
#chat input{flex:1;min-width:0;background:#111317;color:var(--w);border:2px solid #333842;border-radius:12px;padding:8px;font:500 15px system-ui,sans-serif;-webkit-user-select:text;user-select:text}
#chat button{background:var(--o);color:#111;border:0;border-radius:12px;padding:8px 12px;font:800 14px system-ui,sans-serif}
#talk{flex:1;background:#2c313a!important;color:var(--w)!important;border:2px solid var(--o)!important;touch-action:none}
#talk.on{background:var(--red)!important}
body.chat .mid{align-self:flex-end}
body.chat #stop{width:76px;height:76px;min-width:76px;min-height:76px;font-size:16px}
body.chat #tele{display:none}
#haddr{width:130px;flex:none!important;font-size:12px!important;padding:4px 6px!important}
</style></head>
<body>
<div id="app">
<header>
  <div class="logo"><div class="ball"></div>BB-8 <b>DRIVE</b></div>
  <div id="conn"><div id="dot"></div><span id="ctxt">Connecting...</span></div>
  <div class="sp"></div>
  <button class="mode" id="chatb">Chat</button>
  <button class="mode" id="snd">Sound</button>
  <button class="mode" id="mode">2 sticks</button>
  <label class="ctl">SPEED <input id="spd" type="range" min="20" max="100" step="5" value="60"><output id="spdv">60%</output></label>
</header>
<main>
  <div class="zone" id="zl"><div class="pad" id="pl" data-label="THROTTLE"><div class="guide v"></div><div class="knob"></div></div></div>
  <div class="mid"><button id="stop">STOP</button><div id="tele">L 0 &nbsp; R 0</div></div>
  <div class="zone" id="zr"><div class="pad" id="pr" data-label="TURN"><div class="guide h"></div><div class="knob"></div></div></div>
</main>
</div>
<div id="toast"></div>
<div id="chat">
  <div class="top"><div id="hdot"></div><b id="hst">Head: offline</b><span class="sp"></span>head at <input id="haddr" value="bb8-head.local" autocapitalize="off" autocorrect="off" spellcheck="false"><button id="chatx">X</button></div>
  <div id="msgs"></div>
  <div class="row"><button id="talk">Hold to talk</button></div>
  <div class="row"><input id="q" placeholder="Type to BB-8..." maxlength="300" enterkeyhint="send"><button id="qs">Send</button></div>
</div>
<div id="start"><div>BB-8 Drive</div><button id="go">Tap to start</button><small>(turns on the Connected / Disconnected sounds)</small></div>
<div id="rot">Turn your phone sideways<br>to drive BB-8</div>
<script>
"use strict";
(function(){
  const $ = id => document.getElementById(id);
  const state = {t:0, s:0, stop:false, single:false, v:60, seq:0, busy:false, okAt:0};

  function Stick(pad, axes, onMove){
    const knob = pad.querySelector('.knob');
    let id = null, cx = 0, cy = 0, r = 1;
    this.x = 0; this.y = 0; this.axes = axes;
    const set = (x, y) => {
      if (this.axes === 'y') x = 0; else if (this.axes === 'x') y = 0;
      const m = Math.hypot(x, y); if (m > 1) { x /= m; y /= m; }
      this.x = x; this.y = y;
      knob.style.transform = 'translate(' + (x * r * 0.62) + 'px,' + (y * r * 0.62) + 'px)';
      onMove();
    };
    this.reset = () => { id = null; pad.classList.remove('act'); set(0, 0); };
    const pos = e => set((e.clientX - cx) / (r * 0.62), (e.clientY - cy) / (r * 0.62));
    pad.addEventListener('pointerdown', e => {
      if (id !== null) return;
      e.preventDefault(); id = e.pointerId;
      try { pad.setPointerCapture(id); } catch (_) {}
      const b = pad.getBoundingClientRect(); cx = b.left + b.width / 2; cy = b.top + b.height / 2; r = b.width / 2;
      pad.classList.add('act'); pos(e);
    });
    pad.addEventListener('pointermove', e => { if (e.pointerId === id) { e.preventDefault(); pos(e); } });
    const end = e => { if (e.pointerId === id) this.reset(); };
    pad.addEventListener('pointerup', end); pad.addEventListener('pointercancel', end);
    pad.addEventListener('lostpointercapture', end);
  }

  const L = new Stick($('pl'), 'y', mix), R = new Stick($('pr'), 'x', mix);
  function mix(){
    const t = Math.round(-L.y * 100);
    const s = Math.round((state.single ? L.x : R.x) * 100);
    state.t = t; state.s = s;
    if (t || s) state.stop = false;
  }

  function setMode(single){
    state.single = single; L.axes = single ? 'xy' : 'y';
    document.body.classList.toggle('single', single);
    $('mode').textContent = single ? '1 stick' : '2 sticks'; $('mode').classList.toggle('on', single);
    $('pl').dataset.label = single ? 'DRIVE' : 'THROTTLE';
    L.reset(); R.reset();
    try { localStorage.bb8single = single ? '1' : '0'; } catch (_) {}
  }
  $('mode').addEventListener('click', () => setMode(!state.single));

  const spd = $('spd');
  function setSpeed(v){ state.v = +v; spd.value = v; $('spdv').textContent = v + '%'; try { localStorage.bb8speed = v; } catch (_) {} }
  spd.addEventListener('input', () => setSpeed(spd.value));
  // drag the slider by hand: phones block the built-in drag because the page locks touch scrolling
  spd.style.touchAction = 'none';
  let spdId = null;
  function spdAt(e){ const r = spd.getBoundingClientRect(), lo = +spd.min, hi = +spd.max, st = +spd.step || 1;
    const f = Math.min(1, Math.max(0, (e.clientX - r.left) / r.width));
    const v = Math.round((lo + f * (hi - lo)) / st) * st; if (v !== state.v) setSpeed(v); }
  spd.addEventListener('pointerdown', e => { e.preventDefault(); spdId = e.pointerId; try { spd.setPointerCapture(spdId); } catch (_) {} spdAt(e); });
  spd.addEventListener('pointermove', e => { if (e.pointerId === spdId) { e.preventDefault(); spdAt(e); } });
  const spdEnd = e => { if (e.pointerId === spdId) spdId = null; };
  spd.addEventListener('pointerup', spdEnd); spd.addEventListener('pointercancel', spdEnd);

  function stopNow(){ state.stop = true; L.reset(); R.reset(); send(true); }
  $('stop').addEventListener('pointerdown', e => { e.preventDefault(); stopNow(); });

  function release(){ L.reset(); R.reset(); state.stop = true; send(true); }
  document.addEventListener('visibilitychange', () => { if (document.hidden) release(); });
  window.addEventListener('pagehide', release);
  window.addEventListener('blur', release);

  // ---- Connected / Disconnected sound + message (head LED follows the same link on the robot) ----
  let actx = null, linked = null, everLinked = false, soundOn = true, toastT = 0;
  try { soundOn = localStorage.bb8sound !== '0'; } catch (_) {}
  function unlockAudio(){
    try {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (AC && !actx) actx = new AC();
      if (actx && actx.state === 'suspended') actx.resume();
      if (actx) { const o = actx.createOscillator(), g = actx.createGain(); g.gain.value = 0; o.connect(g); g.connect(actx.destination); o.start(); o.stop(actx.currentTime + 0.01); }
      if ('speechSynthesis' in window) { const u = new SpeechSynthesisUtterance(' '); u.volume = 0; speechSynthesis.speak(u); }
    } catch (_) {}
  }
  function tones(freqs){                      // short beeps, one after another
    if (!actx) return;
    let t = actx.currentTime + 0.02;
    freqs.forEach(f => {
      const o = actx.createOscillator(), g = actx.createGain();
      o.type = 'sine'; o.frequency.value = f; o.connect(g); g.connect(actx.destination);
      g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(0.35, t + 0.02);
      g.gain.exponentialRampToValueAtTime(0.0001, t + 0.16);
      o.start(t); o.stop(t + 0.18); t += 0.15;
    });
  }
  function say(text){
    try { if (!('speechSynthesis' in window)) return; speechSynthesis.cancel();
      const u = new SpeechSynthesisUtterance(text); u.rate = 1.05; u.pitch = 1.2; setTimeout(() => speechSynthesis.speak(u), 450); } catch (_) {}
  }
  function toast(text, ok){
    const el = $('toast'); el.textContent = text; el.className = (ok ? 'ok' : 'bad') + ' show';
    clearTimeout(toastT); toastT = setTimeout(() => { el.className = ok ? 'ok' : 'bad'; }, 2500);
  }
  function announce(ok){
    toast(ok ? 'Connected' : 'Disconnected', ok);
    if (!soundOn) return;
    if (actx && actx.state === 'suspended') actx.resume();
    tones(ok ? [660, 880, 1320] : [990, 660, 440]);      // rising = connected, falling = disconnected
    say(ok ? 'Connected' : 'Disconnected');
  }
  function setSound(on){ soundOn = on; $('snd').textContent = on ? 'Sound' : 'Muted'; $('snd').classList.toggle('mute', !on); try { localStorage.bb8sound = on ? '1' : '0'; } catch (_) {} }
  $('snd').addEventListener('click', () => { unlockAudio(); setSound(!soundOn); });
  setSound(soundOn);
  $('go').addEventListener('click', () => { unlockAudio(); $('start').style.display = 'none'; if (linked) announce(true); });
  document.addEventListener('pointerdown', () => { if (actx && actx.state === 'suspended') actx.resume(); }, true);

  function setConn(ok){
    $('conn').classList.toggle('ok', ok);
    $('ctxt').textContent = ok ? 'Connected' : 'No link';
    if (ok === linked) return;
    linked = ok;
    if (ok) { everLinked = true; announce(true); }
    else if (everLinked) announce(false);       // don't say "Disconnected" before the first connection
  }

  function send(force){
    if (state.busy && !force) return;
    const q = state.stop ? 'stop=1' : ('t=' + state.t + '&s=' + state.s + '&v=' + state.v);
    const url = '/cmd?' + q + '&q=' + (++state.seq);
    const ctl = ('AbortController' in window) ? new AbortController() : null;
    const timer = setTimeout(() => { if (ctl) ctl.abort(); }, 600);
    state.busy = true;
    fetch(url, {cache: 'no-store', signal: ctl ? ctl.signal : undefined})
      .then(r => r.json())
      .then(j => { state.okAt = Date.now(); setConn(true); $('tele').innerHTML = 'L ' + j.l + ' &nbsp; R ' + j.r + (j.fs ? ' &nbsp;(stopped)' : ''); })
      .catch(() => {})
      .finally(() => { clearTimeout(timer); state.busy = false; });
  }
  // ~15 commands/s, only one request in flight, always the latest stick values
  setInterval(() => { if (!document.hidden) send(false); }, 66);
  setInterval(() => { if (Date.now() - state.okAt > 1200) setConn(false); }, 300);


  // ---- AI head chat (the head is a separate WiFi device; driving traffic to the UNO is unchanged) ----
  const chat = {since: 0, ok: false, busy: false, host: 'bb8-head.local'};
  try { chat.host = localStorage.bb8head || chat.host; } catch (_) {}
  $('haddr').value = chat.host;
  $('haddr').addEventListener('change', () => { chat.host = $('haddr').value.trim().replace(/^https?:\/\//, '').replace(/\/.*$/, '') || 'bb8-head.local'; chat.since = 0; try { localStorage.bb8head = chat.host; } catch (_) {} });
  const headUrl = p => 'http://' + chat.host + p;
  function headGet(p, ms){
    const ctl = ('AbortController' in window) ? new AbortController() : null;
    const tm = setTimeout(() => { if (ctl) ctl.abort(); }, ms || 1500);
    return fetch(headUrl(p), {cache: 'no-store', signal: ctl ? ctl.signal : undefined}).then(r => r.json()).finally(() => clearTimeout(tm));
  }
  const ST = {idle: 'ready', listening: 'listening...', thinking: 'thinking...', speaking: 'speaking', error: 'problem', nowifi: 'no WiFi', boot: 'starting'};
  function addMsg(w, t){
    const d = document.createElement('div'); d.className = 'm ' + w; d.textContent = t;
    const box = $('msgs'); box.appendChild(d); while (box.children.length > 60) box.removeChild(box.firstChild);
    box.scrollTop = box.scrollHeight;
  }
  function pollHead(){
    if (chat.busy) return; chat.busy = true;
    headGet('/state?since=' + chat.since)
      .then(j => { chat.ok = true; $('hdot').classList.add('ok'); $('hst').textContent = 'BB-8: ' + (ST[j.st] || j.st);
        (j.m || []).forEach(m => { if (m.i > chat.since) { chat.since = m.i; addMsg(m.w, m.t); } }); })
      .catch(() => { chat.ok = false; $('hdot').classList.remove('ok'); $('hst').textContent = 'Head: offline'; })
      .finally(() => { chat.busy = false; });
  }
  setInterval(() => { if (!document.hidden && document.body.classList.contains('chat')) pollHead(); }, 700);
  setInterval(() => { if (!document.hidden && !document.body.classList.contains('chat')) pollHead(); }, 4000);
  $('chatb').addEventListener('click', () => { document.body.classList.toggle('chat'); pollHead(); });
  $('chatx').addEventListener('click', () => document.body.classList.remove('chat'));
  function sendQ(){
    const q = $('q').value.trim(); if (!q) return;
    headGet('/say?q=' + encodeURIComponent(q), 3000).then(j => { if (j.ok) $('q').value = ''; else addMsg('s', 'BB-8 is busy - try again'); })
      .catch(() => addMsg('s', 'Head not reachable at ' + chat.host));
    $('q').blur();
  }
  $('qs').addEventListener('click', sendQ);
  $('q').addEventListener('keydown', e => { if (e.key === 'Enter') sendQ(); });
  const talk = $('talk'); let talking = false;
  function talkOn(e){ e.preventDefault(); if (talking) return; talking = true; talk.classList.add('on'); talk.textContent = 'Listening... let go to send';
    headGet('/listen?on=1').catch(() => addMsg('s', 'Head not reachable at ' + chat.host)); }
  function talkOff(){ if (!talking) return; talking = false; talk.classList.remove('on'); talk.textContent = 'Hold to talk'; headGet('/listen?on=0').catch(() => {}); }
  talk.addEventListener('pointerdown', talkOn);
  talk.addEventListener('pointerup', talkOff); talk.addEventListener('pointercancel', talkOff); talk.addEventListener('pointerleave', talkOff);
  let sp = 60, single = false;
  try { sp = +(localStorage.bb8speed || 60); single = localStorage.bb8single === '1'; } catch (_) {}
  setSpeed(sp); setMode(single);
  document.addEventListener('touchmove', e => { if (!e.target.closest || !e.target.closest('#msgs, #spd')) e.preventDefault(); }, {passive: false});
  document.addEventListener('gesturestart', e => e.preventDefault());
  window.__bb8 = {state: state, L: L, R: R};
})();
</script>
</body></html>
)BB8";

static const char PAGE_MANIFEST[] = R"BB8({"name":"BB-8 Drive","short_name":"BB-8","start_url":"/","scope":"/","display":"fullscreen","orientation":"landscape","background_color":"#111317","theme_color":"#111317","icons":[{"src":"/icon.svg","sizes":"any","type":"image/svg+xml","purpose":"any"}]}
)BB8";

static const char PAGE_ICON[] = R"BB8(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512"><rect width="512" height="512" rx="96" fill="#111317"/><circle cx="256" cy="300" r="170" fill="#f2f2ee" stroke="#f08a1c" stroke-width="18"/><circle cx="256" cy="300" r="80" fill="none" stroke="#f08a1c" stroke-width="22"/><circle cx="256" cy="300" r="34" fill="#f08a1c"/><path d="M166 140a90 90 0 0 1 180 0z" fill="#f2f2ee" stroke="#f08a1c" stroke-width="14"/><circle cx="276" cy="110" r="14" fill="#111317"/></svg>
)BB8";
