// ============================================================================
//  BB-8 Drive - phone joystick controller for the BB-8 drive chassis
//  Board: Arduino UNO R4 WiFi    Motor driver: L298N    Motors: 2x TT gear motor
//
//  Files:  config.h      settings (WiFi name/password, pins, motor direction, feel)
//          motors.*      arcade mixing, deadzone, minimum PWM, ramp
//          protocol.*    the /cmd?key=value commands + failsafe
//          network.*     WiFi access point + small web server
//          status.*      LED matrix status icons
//          web_ui.h      the phone web app (generated from ../web/ by make_web_ui.py)
// ============================================================================
#include "config.h"
#include "motors.h"
#include "protocol.h"
#include "network.h"
#include "status.h"

void setup() {
  Serial.begin(SERIAL_BAUD);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 1500) {}     // don't wait forever without a USB cable
  Motors::begin();                                // motors off first
  Status::begin();
  Serial.println(F("\nBB-8 Drive starting"));
  if (!Net::begin()) {
    Status::show(Status::ERROR);
    while (true) { Motors::emergencyStop(); delay(100); }
  }
#if WIFI_MODE == WIFI_MODE_HOME
  // On a hotspot / home WiFi the address changes: scroll it on the LED matrix (open it on the phone).
  String ip = Net::address();
  if (!ip.startsWith("192.168.4.")) { Status::scrollText(ip.c_str()); Status::scrollText(ip.c_str()); }
#endif
  Status::show(Status::READY);
}

void loop() {
  Net::poll();                 // answers one web request (page or /cmd)
  Protocol::checkFailsafe();   // stops the motors if commands stop arriving
  Motors::update();            // ramp toward the target speeds

  if (Protocol::failsafeTripped()) Status::show(Net::clientSeen() ? Status::CONNECTED : Status::READY);
  else Status::show(Status::DRIVING);
}
