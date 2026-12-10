#!/usr/bin/env python3
"""Self-test for the Pi 4 drive program. Uses FAKE GPIO pins, so it runs on any computer (no motors needed).
    python3 test_bb8_drive.py
Prints PASS/FAIL for every check. Never prints the WiFi password."""
import copy
import http.client
import json
import re
import sys
import time

import bb8_drive as bb
import pi_config as pc

results = []


def check(name, cond, detail=""):
    results.append(bool(cond))
    print(("PASS  " if cond else "FAIL  ") + name + ("" if cond or not detail else "   -> " + str(detail)))


def get(port, path):
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=3)
    c.request("GET", path)
    r = c.getresponse()
    body = r.read()
    hdr = dict(r.getheaders())
    c.close()
    return r.status, hdr, body


def cmd(port, query):
    st, _, body = get(port, "/cmd?" + query)
    return json.loads(body)


def pin_state(app):
    p = app.pins
    return {"ena": round(p["ena"].value * 255), "in1": int(p["in1"].value), "in2": int(p["in2"].value),
            "enb": round(p["enb"].value * 255), "in3": int(p["in3"].value), "in4": int(p["in4"].value)}


def wait_until(fn, timeout=2.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if fn():
            return True
        time.sleep(0.01)
    return False


def drive_until(port, query, fn, timeout=3.0):
    """Keep sending /cmd (like the phone app) so the 400 ms failsafe does not cut a slow ramp short."""
    t0 = time.time()
    cmd(port, query)
    while time.time() - t0 < timeout:
        if fn():
            return True
        time.sleep(0.04)
        cmd(port, query)
    return False


# ---------------------------------------------------------------- config + UI parity
cfg = pc.load_config()
check("config.h: SSID read", cfg["AP_SSID"] == "BB8-Drive")
check("config.h: password present and 8-63 characters (value not shown)", 8 <= len(cfg["AP_PASSWORD"]) <= 63)
check("config.h: channel/feel numbers read", (cfg["AP_CHANNEL"], cfg["MIN_PWM"], cfg["MAX_PWM"], cfg["RAMP_STEP"], cfg["RAMP_INTERVAL_MS"], cfg["FAILSAFE_MS"],
                                              cfg["TURN_GAIN_PCT"], cfg["DEFAULT_SPEED_PCT"]) == (6, 50, 85, 1, 20, 400, 80, 60))
raw = open(pc.HERE + "/web_ui.h", "rb").read()
parts = raw.split(b'R"BB8(')
ref_html = parts[1].split(b')BB8";')[0]
ref_manifest = parts[2].split(b')BB8";')[0]
ref_icon = parts[3].split(b')BB8";')[0]

app = bb.App(mock=True, port=0, bind="127.0.0.1")
port = app.port
app.start()

st, h, body = get(port, "/")
check("GET /  -> 200, byte-identical to the Arduino web page", st == 200 and body == ref_html and "text/html" in h["Content-Type"]
      and h["Cache-Control"] == "no-store", (st, len(body), len(ref_html)))
st, h, body = get(port, "/index.html")
check("GET /index.html -> same page", st == 200 and body == ref_html)
st, h, body = get(port, "/manifest.json")
check("GET /manifest.json identical, manifest content-type, cached", st == 200 and body == ref_manifest
      and h["Content-Type"] == "application/manifest+json" and h["Cache-Control"] == "max-age=86400")
st, h, body = get(port, "/icon.svg")
check("GET /icon.svg identical, svg content-type, cached", st == 200 and body == ref_icon and h["Content-Type"] == "image/svg+xml")
st, h, body = get(port, "/nope")
check("unknown path -> 404", st == 404)

# ---------------------------------------------------------------- /status before any command
st, h, body = get(port, "/status")
check("/status before any command -> {app:0}", json.loads(body) == {"app": 0})
r = cmd(port, "q=1")
check("/status after a /cmd -> {app:1}", json.loads(get(port, "/status")[2]) == {"app": 1})

# ---------------------------------------------------------------- pure functions
m = app.motors
ref = {  # (pct, speed) -> pwm, worked out by hand from the Arduino formulas
    (100, 100): 85, (-100, 100): -85, (50, 60): 50 + 30 * 35 // 100, (5, 100): 0, (6, 100): 50 + 6 * 35 // 100, (-6, 100): -(50 + 6 * 35 // 100),
    (100, 0): 0, (100, 60): 50 + 60 * 35 // 100, (20, 30): 50 + 6 * 35 // 100, (0, 100): 0, (150, 100): 85, (-150, 100): -85}
bad = {k: (m.pct_to_pwm(*k), v) for k, v in ref.items() if m.pct_to_pwm(*k) != v}
check("pct -> PWM table (deadzone, speed limit, min PWM, clamp)", not bad, bad)
check("C-style division (toward zero)", bb.cdiv(-7, 2) == -3 and bb.cdiv(7, 2) == 3 and bb.cdiv(-180 * 100, 180) == -100)
check("Arduino toInt() rules", (bb.to_int("42"), bb.to_int("-7"), bb.to_int("abc"), bb.to_int("12x"), bb.to_int("")) == (42, -7, 0, 12, 0))

# ---------------------------------------------------------------- driving (control thread running)
cmd(port, "q=5&v=100&t=100&s=0")
raw_reply = get(port, "/cmd?q=7&t=100&s=0")[2].decode()
check("reply is exactly {ok,q,l,r,fs,up} in that order", re.fullmatch(r'\{"ok":1,"q":7,"l":-?\d+,"r":-?\d+,"fs":0,"up":\d+\}', raw_reply) is not None, raw_reply)
check("full forward ramps up to 85/85", drive_until(port, "v=100&t=100&s=0", lambda: pin_state(app)["ena"] == 85 and pin_state(app)["enb"] == 85))
s = pin_state(app)
check("forward: IN1/IN3 high, IN2/IN4 low", (s["in1"], s["in2"], s["in3"], s["in4"]) == (1, 0, 1, 0), s)
r = cmd(port, "t=100&s=0")
check("reply reports live PWM and fs=0", (r["l"], r["r"], r["fs"]) == (85, 85, 0), r)

check("reverse: IN1/IN3 low, IN2/IN4 high", drive_until(port, "t=-100&s=0", lambda: (pin_state(app)["in1"], pin_state(app)["in2"], pin_state(app)["in3"], pin_state(app)["in4"]) == (0, 1, 0, 1)
                                                      and pin_state(app)["ena"] == 85), pin_state(app))

ok = drive_until(port, "t=0&s=100",  # spin right: turn=80 -> left +, right -
                 lambda: (pin_state(app)["in3"], pin_state(app)["in4"], pin_state(app)["in1"], pin_state(app)["in2"]) == (1, 0, 0, 1))
check("turn right in place: left forward, right reverse", ok, pin_state(app))
check("turn left in place: left reverse, right forward",
      drive_until(port, "t=0&s=-100",
                  lambda: (pin_state(app)["in3"], pin_state(app)["in4"], pin_state(app)["in1"], pin_state(app)["in2"]) == (0, 1, 1, 0)), pin_state(app))

# v is remembered
check("speed limit v=50 -> PWM 50+50*35/100=67", drive_until(port, "v=50&t=100&s=0", lambda: pin_state(app)["ena"] == 67 and pin_state(app)["enb"] == 67), pin_state(app))
check("speed limit persists when v is not sent", drive_until(port, "t=100&s=0", lambda: pin_state(app)["ena"] == 67), pin_state(app))

# mixing with normalisation: t=100, s=100 -> turn 80 -> l=180 r=20 -> 100 / 11 (ratio kept)
exp_l, exp_r = m.pct_to_pwm(100, 100), m.pct_to_pwm(11, 100)
ok = drive_until(port, "v=100&t=100&s=100", lambda: pin_state(app)["enb"] == exp_l and pin_state(app)["ena"] == exp_r)
check("mixing t=100,s=100 keeps ratio: left %d, right %d" % (exp_l, exp_r), ok, pin_state(app))

# small sticks are ignored (deadzone)
cmd(port, "t=5&s=5")
check("deadzone: t=5,s=5 stops", wait_until(lambda: pin_state(app) == {"ena": 0, "in1": 0, "in2": 0, "enb": 0, "in3": 0, "in4": 0}), pin_state(app))

# ---------------------------------------------------------------- stop + failsafe
drive_until(port, "v=100&t=100&s=0", lambda: pin_state(app)["ena"] == 85)
r = cmd(port, "stop=1")
check("stop=1: instant stop, reply l=0 r=0 fs=1", (r["l"], r["r"], r["fs"]) == (0, 0, 1) and pin_state(app)["ena"] == 0 and pin_state(app)["in1"] == 0, (r, pin_state(app)))

t_start = time.time()
check("moving before failsafe test", drive_until(port, "v=100&t=100&s=0", lambda: pin_state(app)["ena"] == 85))
for _ in range(8):                     # keep alive for ~0.32 s: must NOT trip
    time.sleep(0.04)
    cmd(port, "t=100&s=0")
check("keep-alive commands every 40 ms: failsafe does NOT trip", app.proto.fs_tripped is False and pin_state(app)["ena"] == 85)
time.sleep(0.2)                        # 200 ms of silence: still under 400 ms
check("200 ms silence: still driving", pin_state(app)["ena"] == 85)
t_silent = time.time()
trip = wait_until(lambda: app.proto.fs_tripped, 1.0)
t_trip = time.time() - t_silent
check("failsafe trips after ~400 ms of silence (+200 ms already waited -> within 0.5 s)", trip and 0.1 < t_trip < 0.5, round(t_trip, 3))
check("failsafe: motors ramp to full stop, all pins low", wait_until(lambda: pin_state(app) == {"ena": 0, "in1": 0, "in2": 0, "enb": 0, "in3": 0, "in4": 0}, 1.0), pin_state(app))
r = cmd(port, "q=9")
check("after failsafe: fs=1 reported, motors still stopped (q-only command does not drive)", r["fs"] == 1 and r["l"] == 0 and r["r"] == 0, r)

# /status must not keep the failsafe alive
drive_until(port, "v=100&t=100&s=0", lambda: pin_state(app)["ena"] == 85)
t0 = time.time()
while time.time() - t0 < 0.7:
    get(port, "/status")
    time.sleep(0.05)
check("polling /status (the head) does NOT refresh the failsafe -> stopped", app.proto.fs_tripped and wait_until(lambda: pin_state(app)["ena"] == 0, 0.5))

# app link window
cmd(port, "t=0&s=0")
check("/status app:1 right after /cmd", json.loads(get(port, "/status")[2]) == {"app": 1})
time.sleep(1.1)
check("/status app:0 after 1.0 s without /cmd", json.loads(get(port, "/status")[2]) == {"app": 0})

# ---------------------------------------------------------------- load
t0 = time.time()
ok = True
for i in range(150):
    try:
        cmd(port, "q=%d&t=0&s=0" % i)
    except Exception as e:
        ok = False
        break
check("150 requests in a row (%.2f s)" % (time.time() - t0), ok)
app.stop()

# ---------------------------------------------------------------- deterministic ramp + invert flags (own motors, fake clock)
from gpiozero.pins.mock import MockFactory, MockPWMPin
from gpiozero import Device
Device.pin_factory = MockFactory(pin_class=MockPWMPin)
pins = bb.make_pins(mock=False)
mo = bb.Motors(cfg, pins)
mo.set_arcade(100, 0, 100)
seq = []
for i in range(1, 20):
    mo.update(now=i * 10)
    seq.append(mo.cur_l)
# ticks are 10 ms; ramp interval is 20 ms, so PWM changes on even ticks. Jump to MIN_PWM 50, then +1 every 20 ms.
exp = [0, 50, 50, 51, 51, 52, 52, 53, 53, 54, 54, 55, 55, 56, 56, 57, 57, 58, 58]
check("ramp: jumps to MIN_PWM 50 at 20 ms, then +1 every 20 ms (still climbing toward 85)", seq == exp, seq)
mo.stop()
seq = []
for i in range(20, 40):
    mo.update(now=i * 10)
    seq.append(mo.cur_l)
# after 19 ticks we are only at PWM 58; stop then steps of 1 every 20 ms, and jumps to 0 once below MIN_PWM 50
check("ramped stop: steps of 1, then straight to 0 (never sits in the buzzing zone below 50)",
      seq[:3] == [57, 57, 56] and 0 in seq and seq[-1] == 0 and not any(0 < v < 50 for v in seq), seq)
mo.emergency_stop()
cfg2 = copy.deepcopy(cfg)
cfg2["INVERT_LEFT"] = True
for d in pins.values():
    d.close()
pins = bb.make_pins(mock=False)
mo = bb.Motors(cfg2, pins)
mo.set_arcade(100, 0, 100)
for i in range(1, 30):
    mo.update(now=i * 10)
check("INVERT_LEFT=true flips only the left wheel", (int(pins["in3"].value), int(pins["in4"].value), int(pins["in1"].value), int(pins["in2"].value)) == (0, 1, 1, 0))
mo.emergency_stop()

print()
print("%d of %d checks passed" % (sum(results), len(results)))
sys.exit(0 if all(results) else 1)
