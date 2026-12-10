// Motor control: arcade mixing, deadzone, speed limit, minimum PWM, ramp, invert flags.
#pragma once
#include <Arduino.h>

namespace Motors {
  void begin();
  // throttle, turn: -100..100 (percent). speedPct: 0..100 limit.
  void setArcade(int throttle, int turn, int speedPct);
  void stop();          // targets to 0 (ramped)
  void emergencyStop(); // immediate 0, no ramp
  void update();        // call every loop(): applies the ramp
  int  leftPwm();       // current signed PWM -255..255 (after ramp)
  int  rightPwm();
}
