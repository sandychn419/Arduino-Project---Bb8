#include "status.h"
#include "config.h"
#if USE_LED_MATRIX
#if __has_include("ArduinoGraphics.h")
#include "ArduinoGraphics.h"            // optional library: lets the matrix scroll the robot's address
#define HAVE_GFX 1
#endif
#include "Arduino_LED_Matrix.h"
#endif

namespace {
#if USE_LED_MATRIX
  ArduinoLEDMatrix matrix;
  // 8 rows x 12 columns, 1 = LED on
  const uint8_t ICON_READY[8][12] = {        // WiFi waves: waiting for the phone
    {0,0,0,1,1,1,1,1,1,0,0,0},{0,0,1,0,0,0,0,0,0,1,0,0},{0,1,0,0,1,1,1,1,0,0,1,0},{0,0,0,1,0,0,0,0,1,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0},{0,0,0,0,0,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}};
  const uint8_t ICON_CONNECTED[8][12] = {    // check mark: phone connected, standing still
    {0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,0},{0,0,0,0,0,0,0,0,0,1,0,0},{0,0,0,0,0,0,0,0,1,0,0,0},
    {0,1,0,0,0,0,0,1,0,0,0,0},{0,0,1,0,0,0,1,0,0,0,0,0},{0,0,0,1,0,1,0,0,0,0,0,0},{0,0,0,0,1,0,0,0,0,0,0,0}};
  const uint8_t ICON_DRIVING[8][12] = {      // BB-8 ball: driving
    {0,0,0,0,1,1,1,1,0,0,0,0},{0,0,1,1,0,0,0,0,1,1,0,0},{0,1,0,0,0,1,1,0,0,0,1,0},{0,1,0,0,1,0,0,1,0,0,1,0},
    {0,1,0,0,1,0,0,1,0,0,1,0},{0,1,0,0,0,1,1,0,0,0,1,0},{0,0,1,1,0,0,0,0,1,1,0,0},{0,0,0,0,1,1,1,1,0,0,0,0}};
  const uint8_t ICON_ERROR[8][12] = {        // X: WiFi error
    {0,0,1,0,0,0,0,0,0,1,0,0},{0,0,0,1,0,0,0,0,1,0,0,0},{0,0,0,0,1,0,0,1,0,0,0,0},{0,0,0,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0},{0,0,0,0,1,0,0,1,0,0,0,0},{0,0,0,1,0,0,0,0,1,0,0,0},{0,0,1,0,0,0,0,0,0,1,0,0}};
  uint8_t frame[8][12];
#endif
  int current = -1;
}

namespace Status {
  void begin() {
#if USE_LED_MATRIX
    matrix.begin();
#endif
  }
  void show(Mode m) {
    if ((int)m == current) return;
    current = m;
#if USE_LED_MATRIX
    const uint8_t (*src)[12] = m == READY ? ICON_READY : m == CONNECTED ? ICON_CONNECTED : m == DRIVING ? ICON_DRIVING : ICON_ERROR;
    memcpy(frame, src, sizeof(frame));
    matrix.renderBitmap(frame, 8, 12);
#endif
  }

  void scrollText(const char* text) {
#if USE_LED_MATRIX && defined(HAVE_GFX)
    matrix.beginDraw();
    matrix.stroke(0xFFFFFFFF);
    matrix.textScrollSpeed(70);
    matrix.textFont(Font_5x7);
    matrix.beginText(0, 1, 0xFFFFFF);
    matrix.println(text);
    matrix.endText(SCROLL_LEFT);
    matrix.endDraw();
    current = -1;                        // redraw the status icon next time
#else
    (void)text;
#endif
  }
}
