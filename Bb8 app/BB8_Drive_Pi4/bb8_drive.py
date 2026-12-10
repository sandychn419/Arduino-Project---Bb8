#!/usr/bin/env python3
"""BB-8 Drive - Raspberry Pi 4 version.

Python port of the Arduino UNO R4 WiFi firmware (BB8_Drive): same web page, same /cmd and /status
endpoints, same mixing, trims, ramps and failsafe, so the phone app and the BB-8 head work unchanged.

Run:    sudo python3 bb8_drive.py            (the setup script installs this as a boot service)
Test:   python3 bb8_drive.py --mock --port 8080     (no motors needed, works on any computer)
"""
import argparse
import json
import os
import signal
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import pi_config as pc

CFG = pc.load_config()
T0 = time.monotonic()


def now_ms():
    return int((time.monotonic() - T0) * 1000)


def cdiv(a, b):
    """C-style integer division (rounds toward zero), like the Arduino code."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b >= 0) else -q


def clampi(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def to_int(s):
    """Arduino String.toInt(): optional sign + leading digits, otherwise 0."""
    s = s.strip()
    i = 0
    if i < len(s) and s[i] in "+-":
        i += 1
    j = i
    while j < len(s) and s[j].isdigit():
        j += 1
    if j == i:
        return 0
    return int(s[:j])


# ============================================================================ motors
class Motors:
    """L298N driver. Right motor = channel A (ENA/IN1/IN2), left motor = channel B (ENB/IN3/IN4)."""

    def __init__(self, cfg, pins):
        self.c = cfg
        self.pins = pins            # dict of gpiozero devices: ena in1 in2 enb in3 in4
        self.target_l = self.target_r = 0
        self.cur_l = self.cur_r = 0
        self.last_ramp = 0
        self.emergency_stop()

    # percent (-100..100) -> signed PWM with deadzone, speed limit and minimum PWM
    def pct_to_pwm(self, pct, speed_pct):
        c = self.c
        pct = clampi(pct, -100, 100)
        if abs(pct) < c["DEADZONE_PCT"]:
            return 0
        mag = abs(pct) * clampi(speed_pct, 0, 100) // 100
        if mag == 0:
            return 0
        pwm = c["MIN_PWM"] + (mag * (c["MAX_PWM"] - c["MIN_PWM"])) // 100
        return pwm if pct > 0 else -pwm

    def _drive(self, en, a, b, pwm, invert):
        if invert:
            pwm = -pwm
        p = self.pins
        if pwm > 0:
            p[a].on(); p[b].off()
        elif pwm < 0:
            p[a].off(); p[b].on()
        else:
            p[a].off(); p[b].off()          # coast
        p[en].value = min(abs(pwm), 255) / 255.0

    def _skip_dead_band(self, v, target):
        # below MIN_PWM a TT motor only buzzes: jump to 0 when slowing/reversing, to MIN_PWM when starting
        if v == 0 or abs(v) >= self.c["MIN_PWM"]:
            return v
        same = (v > 0 and target > 0) or (v < 0 and target < 0)
        if not same:
            return 0
        return self.c["MIN_PWM"] if v > 0 else -self.c["MIN_PWM"]

    def _step_toward(self, cur, target):
        step = self.c["RAMP_STEP"]
        if cur < target:
            return min(cur + step, target)
        if cur > target:
            return max(cur - step, target)
        return cur

    def set_wheels(self, left_pct, right_pct, speed_pct):
        self.target_l = self.pct_to_pwm(left_pct, speed_pct)
        self.target_r = self.pct_to_pwm(right_pct, speed_pct)

    def set_arcade(self, throttle, turn, speed_pct):
        c = self.c
        throttle = clampi(throttle, -100, 100)
        turn = cdiv(clampi(turn, -100, 100) * c["TURN_GAIN_PCT"], 100)
        if abs(throttle) < c["DEADZONE_PCT"]:
            throttle = 0
        if abs(turn) < c["DEADZONE_PCT"]:
            turn = 0
        l, r = throttle + turn, throttle - turn          # turn > 0 = turn right
        m = max(abs(l), abs(r))
        if m > 100:                                       # keep the ratio, no clipping
            l = cdiv(l * 100, m)
            r = cdiv(r * 100, m)
        self.set_wheels(l, r, speed_pct)

    def stop(self):
        self.target_l = self.target_r = 0

    def emergency_stop(self):
        self.target_l = self.target_r = self.cur_l = self.cur_r = 0
        self._drive("ena", "in1", "in2", 0, self.c["INVERT_RIGHT"])
        self._drive("enb", "in3", "in4", 0, self.c["INVERT_LEFT"])

    def update(self, now=None):
        now = now_ms() if now is None else now
        if now - self.last_ramp < self.c["RAMP_INTERVAL_MS"]:
            return
        self.last_ramp = now
        nl = self._skip_dead_band(self._step_toward(self.cur_l, self.target_l), self.target_l)
        nr = self._skip_dead_band(self._step_toward(self.cur_r, self.target_r), self.target_r)
        if nl != self.cur_l:
            self.cur_l = nl
            self._drive("enb", "in3", "in4", nl, self.c["INVERT_LEFT"])
        if nr != self.cur_r:
            self.cur_r = nr
            self._drive("ena", "in1", "in2", nr, self.c["INVERT_RIGHT"])


# ============================================================================ protocol
class Protocol:
    def __init__(self, cfg, motors):
        self.c = cfg
        self.m = motors
        self.last_drive_ms = 0
        self.fs_tripped = True          # start stopped
        self.speed_pct = cfg["DEFAULT_SPEED_PCT"]
        self.last_seq = -1
        self.last_client_ms = 0         # last /cmd, for /status

    @staticmethod
    def get_param(query, key):
        """Tiny "key=value&key=value" reader, same rules as the Arduino code (no URL decoding)."""
        for part in query.split("&"):
            if "=" in part:
                k, v = part.split("=", 1)
                if k == key:
                    return v
        return None

    def get_int(self, query, key):
        v = self.get_param(query, key)
        return None if v is None else to_int(v)

    def handle(self, query):
        t = s = 0
        q = self.get_int(query, "q")
        if q is not None:
            self.last_seq = q
        v = self.get_int(query, "v")
        if v is not None:
            self.speed_pct = clampi(v, 0, 100)
        stop = self.get_int(query, "stop")
        if stop:
            self.m.emergency_stop()
            self.fs_tripped = True
        else:
            ti, si = self.get_int(query, "t"), self.get_int(query, "s")
            if ti is not None or si is not None:
                self.m.set_arcade(ti or 0, si or 0, self.speed_pct)
                self.last_drive_ms = now_ms()
                self.fs_tripped = False
        self.last_client_ms = max(now_ms(), 1)
        return '{"ok":1,"q":%d,"l":%d,"r":%d,"fs":%d,"up":%d}' % (
            self.last_seq, self.m.cur_l, self.m.cur_r, 1 if self.fs_tripped else 0, now_ms() // 1000)

    def check_failsafe(self):
        if not self.fs_tripped and now_ms() - self.last_drive_ms > self.c["FAILSAFE_MS"]:
            self.m.stop()               # ramped stop (gentle on the gearboxes, still < 0.25 s)
            self.fs_tripped = True
            print("[failsafe] no command -> stop", flush=True)

    def app_connected(self):
        return self.last_client_ms != 0 and now_ms() - self.last_client_ms < self.c["APP_LINK_MS"]


# ============================================================================ web server
def make_handler(proto, lock, html, manifest, icon):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        timeout = 5

        def log_message(self, *a):
            pass

        def _send(self, code, ctype, body, cache=False):
            self.send_response(code)
            if ctype:
                self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            if code == 200:
                self.send_header("Cache-Control", "max-age=86400" if cache else "no-store")
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(body)
            self.close_connection = True

        def _route(self):
            path, _, query = self.path.partition("?")
            if path == "/cmd":
                with lock:
                    reply = proto.handle(query)
                self._send(200, "application/json", reply.encode())
            elif path == "/status":          # polled by the BB-8 head ~4x/s; does NOT count as the app
                with lock:
                    app = proto.app_connected()
                self._send(200, "application/json", b'{"app":1}' if app else b'{"app":0}')
            elif path in ("/", "/index.html"):
                self._send(200, "text/html; charset=utf-8", html)
            elif path == "/manifest.json":
                self._send(200, "application/manifest+json", manifest, cache=True)
            elif path == "/icon.svg":
                self._send(200, "image/svg+xml", icon, cache=True)
            else:
                self._send(404, None, b"")

        do_GET = _route
        do_POST = _route

    return Handler


class Server(ThreadingHTTPServer):
    daemon_threads = True
    request_queue_size = 16
    allow_reuse_address = True


def make_pins(mock=False):
    if mock:
        from gpiozero import Device
        from gpiozero.pins.mock import MockFactory, MockPWMPin
        Device.pin_factory = MockFactory(pin_class=MockPWMPin)
    from gpiozero import DigitalOutputDevice, PWMOutputDevice
    return {
        "ena": PWMOutputDevice(pc.PIN_ENA, frequency=pc.PWM_HZ, initial_value=0),
        "in1": DigitalOutputDevice(pc.PIN_IN1, initial_value=False),
        "in2": DigitalOutputDevice(pc.PIN_IN2, initial_value=False),
        "enb": PWMOutputDevice(pc.PIN_ENB, frequency=pc.PWM_HZ, initial_value=0),
        "in3": DigitalOutputDevice(pc.PIN_IN3, initial_value=False),
        "in4": DigitalOutputDevice(pc.PIN_IN4, initial_value=False),
    }


class App:
    """Everything wired together; the tests use this directly."""

    def __init__(self, mock=False, port=None, bind=None, cfg=None, pins=None):
        self.cfg = cfg or CFG
        self.pins = pins or make_pins(mock)
        self.motors = Motors(self.cfg, self.pins)
        self.proto = Protocol(self.cfg, self.motors)
        self.lock = threading.Lock()
        html, manifest, icon = pc.load_web_ui()
        self.httpd = Server((bind or pc.BIND_ADDRESS, pc.HTTP_PORT if port is None else port),
                            make_handler(self.proto, self.lock, html, manifest, icon))
        self.port = self.httpd.server_address[1]
        self._run = True
        self._ctl = threading.Thread(target=self._control_loop, daemon=True)

    def _control_loop(self):
        while self._run:
            with self.lock:
                self.motors.update()
                self.proto.check_failsafe()
            time.sleep(0.002)

    def start(self):
        self._ctl.start()
        threading.Thread(target=self.httpd.serve_forever, kwargs={"poll_interval": 0.1}, daemon=True).start()

    def stop(self):
        self._run = False
        self._ctl.join(timeout=1)
        self.httpd.shutdown()
        self.httpd.server_close()
        with self.lock:
            self.motors.emergency_stop()
        for d in self.pins.values():
            d.close()


def main():
    ap = argparse.ArgumentParser(description="BB-8 Drive (Raspberry Pi 4)")
    ap.add_argument("--mock", action="store_true", help="fake GPIO pins (testing without hardware)")
    ap.add_argument("--port", type=int, default=None, help="web port (default 80)")
    args = ap.parse_args()
    os.environ.setdefault("LG_WD", "/tmp")          # lgpio writes small helper files here
    app = App(mock=args.mock, port=args.port)
    stop_evt = threading.Event()
    for sig in (signal.SIGINT, signal.SIGTERM):
        signal.signal(sig, lambda *_: stop_evt.set())
    app.start()
    print("[bb8] drive server on port %d%s" % (app.port, " (MOCK GPIO)" if args.mock else ""), flush=True)
    stop_evt.wait()
    app.stop()
    print("[bb8] stopped, motors off", flush=True)


if __name__ == "__main__":
    sys.exit(main())
