// Status icons on the UNO R4 WiFi 12x8 LED matrix (set USE_LED_MATRIX 0 in config.h to turn off).
#pragma once
namespace Status {
  enum Mode { READY, CONNECTED, DRIVING, ERROR };
  void begin();
  void show(Mode m);
  void scrollText(const char* text);   // scrolls once (needs the ArduinoGraphics library, else does nothing)   // cheap to call every loop: only redraws on change
}
