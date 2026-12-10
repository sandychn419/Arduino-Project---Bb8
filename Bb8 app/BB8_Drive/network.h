// WiFi access point / home network + tiny HTTP server for the web app, /cmd and /status (head link).
#pragma once
#include <Arduino.h>

namespace Net {
  bool begin();        // start WiFi + server; false if the WiFi module is missing
  void poll();         // call every loop(): answers at most one HTTP request
  bool clientSeen();   // true if a phone sent a command in the last 2 s
  bool appConnected(); // true if the phone app sent a command in the last APP_LINK_MS (read by the head via /status)
  String address();    // e.g. "192.168.4.1"
}
