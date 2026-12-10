#include "protocol.h"
#include "config.h"
#include "motors.h"

namespace {
  unsigned long lastDriveMs = 0;
  bool fsTripped = true;            // start stopped
  int speedPct = DEFAULT_SPEED_PCT;
  long lastSeq = -1;

  // tiny "key=value&key=value" reader; returns true and sets out if key is present
  bool getParam(const String& q, const char* key, String& out) {
    int klen = strlen(key);
    int i = 0;
    while (i < (int)q.length()) {
      int amp = q.indexOf('&', i); if (amp < 0) amp = q.length();
      int eq = q.indexOf('=', i);
      if (eq > i && eq < amp && (eq - i) == klen && q.substring(i, eq) == key) {
        out = q.substring(eq + 1, amp); return true;
      }
      i = amp + 1;
    }
    return false;
  }
  bool getInt(const String& q, const char* key, int& out) {
    String v; if (!getParam(q, key, v)) return false;
    out = v.toInt(); return true;
  }
}

namespace Protocol {
  void handle(const String& query, String& reply) {
    int t = 0, s = 0, v = 0, tmp = 0;
    if (getInt(query, "q", tmp)) lastSeq = tmp;
    if (getInt(query, "v", v)) speedPct = constrain(v, 0, 100);

    if (getInt(query, "stop", tmp) && tmp) {
      Motors::emergencyStop(); fsTripped = true;
    } else {
      bool hasT = getInt(query, "t", t), hasS = getInt(query, "s", s);
      if (hasT || hasS) { Motors::setArcade(t, s, speedPct); lastDriveMs = millis(); fsTripped = false; }
    }

    reply = "{\"ok\":1,\"q\":"; reply += lastSeq;
    reply += ",\"l\":"; reply += Motors::leftPwm();
    reply += ",\"r\":"; reply += Motors::rightPwm();
    reply += ",\"fs\":"; reply += fsTripped ? 1 : 0;
    reply += ",\"up\":"; reply += millis() / 1000;
    reply += "}";
  }

  void checkFailsafe() {
    if (!fsTripped && millis() - lastDriveMs > FAILSAFE_MS) {
      Motors::stop();             // ramped stop (gentle on the gearboxes, still < 0.25 s)
      fsTripped = true;
      Serial.println(F("[failsafe] no command -> stop"));
    }
  }
  bool failsafeTripped() { return fsTripped; }
}
