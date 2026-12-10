#include "motors.h"
#include "config.h"

namespace {
  int targetL = 0, targetR = 0;   // signed PWM targets
  int curL = 0, curR = 0;         // signed PWM after ramp
  unsigned long lastRamp = 0;

  int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

  // percent (-100..100) -> signed PWM with deadzone, speed limit and minimum PWM
  int pctToPwm(int pct, int speedPct) {
    pct = clampi(pct, -100, 100);
    if (abs(pct) < DEADZONE_PCT) return 0;
    long mag = (long)abs(pct) * clampi(speedPct, 0, 100) / 100;            // 0..100
    if (mag == 0) return 0;
    long pwm = MIN_PWM + (mag * (MAX_PWM - MIN_PWM)) / 100;               // MIN_PWM..MAX_PWM
    return pct > 0 ? (int)pwm : -(int)pwm;
  }

  void drive(int pinEn, int pinA, int pinB, int pwm, bool invert) {
    if (invert) pwm = -pwm;
    if (pwm > 0)      { digitalWrite(pinA, HIGH); digitalWrite(pinB, LOW); }
    else if (pwm < 0) { digitalWrite(pinA, LOW);  digitalWrite(pinB, HIGH); }
    else              { digitalWrite(pinA, LOW);  digitalWrite(pinB, LOW); }   // coast
    analogWrite(pinEn, abs(pwm));
  }

  // below MIN_PWM a TT motor only buzzes: jump to 0 when slowing/reversing, to MIN_PWM when starting
  int skipDeadBand(int v, int target) {
    if (v == 0 || abs(v) >= MIN_PWM) return v;
    bool sameSign = (v > 0 && target > 0) || (v < 0 && target < 0);
    if (!sameSign) return 0;
    return v > 0 ? MIN_PWM : -MIN_PWM;
  }

  int stepToward(int cur, int target) {
    if (cur < target) return min(cur + RAMP_STEP, target);
    if (cur > target) return max(cur - RAMP_STEP, target);
    return cur;
  }
}

namespace Motors {
  void setWheels(int leftPct, int rightPct, int speedPct);
  void begin() {
    pinMode(PIN_ENA, OUTPUT); pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
    pinMode(PIN_ENB, OUTPUT); pinMode(PIN_IN3, OUTPUT); pinMode(PIN_IN4, OUTPUT);
    emergencyStop();
  }

  void setWheels(int leftPct, int rightPct, int speedPct) {
    targetL = pctToPwm(leftPct, speedPct);
    targetR = pctToPwm(rightPct, speedPct);
  }

  void setArcade(int throttle, int turn, int speedPct) {
    throttle = clampi(throttle, -100, 100);
    turn = clampi(turn, -100, 100) * TURN_GAIN_PCT / 100;
    if (abs(throttle) < DEADZONE_PCT) throttle = 0;
    if (abs(turn) < DEADZONE_PCT) turn = 0;
    int l = throttle + turn, r = throttle - turn;          // turn > 0 = turn right
    int m = max(abs(l), abs(r));
    if (m > 100) { l = l * 100 / m; r = r * 100 / m; }      // keep the ratio, no clipping
    setWheels(l, r, speedPct);
  }

  void stop() { targetL = targetR = 0; }

  void emergencyStop() {
    targetL = targetR = curL = curR = 0;
    drive(PIN_ENA, PIN_IN1, PIN_IN2, 0, INVERT_RIGHT);
    drive(PIN_ENB, PIN_IN3, PIN_IN4, 0, INVERT_LEFT);
  }

  void update() {
    unsigned long now = millis();
    if (now - lastRamp < RAMP_INTERVAL_MS) return;
    lastRamp = now;
    int nL = stepToward(curL, targetL), nR = stepToward(curR, targetR);
    // skip the dead band below MIN_PWM so the motor doesn't buzz without moving
    nL = skipDeadBand(nL, targetL);
    nR = skipDeadBand(nR, targetR);
    if (nL != curL) { curL = nL; drive(PIN_ENB, PIN_IN3, PIN_IN4, curL, INVERT_LEFT); }
    if (nR != curR) { curR = nR; drive(PIN_ENA, PIN_IN1, PIN_IN2, curR, INVERT_RIGHT); }
  }

  int leftPwm()  { return curL; }
  int rightPwm() { return curR; }
}
