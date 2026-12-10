// ============================================================================
//  Command protocol (HTTP, key=value). All replies are small JSON objects.
// ============================================================================
//  GET /            -> the web app (HTML)
//  GET /manifest.json, /icon.svg -> "Add to Home Screen" support
//  GET /cmd?<key=value>&<key=value>...   -> JSON status
//  GET /status      -> {"app":1} if the phone app is connected, else {"app":0} (used by the head light;
//                      does not drive anything and does not refresh the failsafe)
//
//  Drive keys (sent together ~15 times a second while the page is open):
//     t   throttle   -100..100   (+ = forward)
//     s   steer      -100..100   (+ = right)
//     v   speed limit   0..100   (percent of full speed)
//     q   sequence number (optional, echoed back)
//  Other keys:
//     stop=1          stop now (no ramp)
//
//  Reply: {"ok":1,"q":<seq>,"l":<leftPWM>,"r":<rightPWM>,"fs":<0|1>,"up":<seconds>}
//     fs=1 means the failsafe has stopped the motors since the last command.
//
//  The failsafe: any command with t or s refreshes the timer; if nothing arrives
//  for FAILSAFE_MS (config.h) the motors stop.
#pragma once
#include <Arduino.h>

namespace Protocol {
  // query = the part after '?', e.g. "t=50&s=-20&v=60&q=7". Fills reply JSON.
  void handle(const String& query, String& reply);
  void checkFailsafe();          // call every loop()
  bool failsafeTripped();
}
