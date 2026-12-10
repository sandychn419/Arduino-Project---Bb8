"""BB-8 Drive for Raspberry Pi 4 - settings.

WiFi name/password and the driving "feel" numbers are read from config.h (the same file the Arduino used),
so the phone app and the head keep working with the same network name and password.
Only the Raspberry Pi pin numbers live here. They are BCM (GPIO) numbers, NOT the pin positions on the header.
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))

# ---------------- Raspberry Pi pins (BCM / GPIO number) -> L298N ----------------
#   GPIO12 (header pin 32) -> ENA   speed, right motor      (ENA jumper REMOVED)
#   GPIO5  (header pin 29) -> IN1   right motor direction
#   GPIO6  (header pin 31) -> IN2   right motor direction
#   GPIO13 (header pin 33) -> ENB   speed, left motor       (ENB jumper REMOVED)
#   GPIO19 (header pin 35) -> IN3   left motor direction
#   GPIO26 (header pin 37) -> IN4   left motor direction
#   header pin 39 (GND)    -> L298N GND (common ground, shared with the 9 V battery minus)
PIN_ENA = 12
PIN_IN1 = 5
PIN_IN2 = 6
PIN_ENB = 13
PIN_IN3 = 19
PIN_IN4 = 26

PWM_HZ = 1000          # PWM frequency on ENA/ENB (the Arduino used ~980 Hz)
HTTP_PORT = 80
BIND_ADDRESS = "0.0.0.0"

_DEFAULTS = {
    "AP_SSID": "BB8-Drive", "AP_PASSWORD": "", "AP_CHANNEL": 6,
    "INVERT_RIGHT": False, "INVERT_LEFT": False,
    "DEADZONE_PCT": 6, "MIN_PWM": 90, "MAX_PWM": 255, "RAMP_STEP": 12, "RAMP_INTERVAL_MS": 10,
    "TURN_GAIN_PCT": 80, "DEFAULT_SPEED_PCT": 60, "FAILSAFE_MS": 400, "APP_LINK_MS": 1000,
}


def _parse_value(raw):
    raw = raw.strip()
    m = re.match(r'^"((?:[^"\\]|\\.)*)"', raw)
    if m:
        return m.group(1).replace('\\"', '"').replace("\\\\", "\\")
    raw = re.split(r"//|/\*", raw)[0].strip()
    if raw in ("true", "false"):
        return raw == "true"
    try:
        return int(raw, 0)
    except ValueError:
        return raw


def load_config(path=None):
    """Read the #define lines of config.h. Missing names fall back to the Arduino defaults."""
    path = path or os.path.join(HERE, "config.h")
    cfg = dict(_DEFAULTS)
    with open(path, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"\s*#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+(.*)$", line)
            if m and m.group(1) in _DEFAULTS:
                cfg[m.group(1)] = _parse_value(m.group(2))
    return cfg


def load_web_ui(path=None):
    """Return (html, manifest, icon) as bytes from the raw strings in web_ui.h (byte-identical to the Arduino page)."""
    path = path or os.path.join(HERE, "web_ui.h")
    with open(path, "rb") as f:
        data = f.read()
    out = {}
    for name in (b"PAGE_HTML", b"PAGE_MANIFEST", b"PAGE_ICON"):
        m = re.search(rb"\b" + name + rb'\[\]\s*=\s*R"BB8\((.*?)\)BB8";', data, re.S)
        if not m:
            raise RuntimeError("web_ui.h: could not find " + name.decode())
        out[name] = m.group(1)
    return out[b"PAGE_HTML"], out[b"PAGE_MANIFEST"], out[b"PAGE_ICON"]
