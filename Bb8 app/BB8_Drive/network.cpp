#include "network.h"
#include "config.h"
#include "protocol.h"
#include "web_ui.h"
#include <WiFiS3.h>

namespace {
  WiFiServer server(80);
  unsigned long lastClientMs = 0;

  bool startAP() {
    WiFi.config(IPAddress(192, 168, 4, 1));
    int st = WiFi.beginAP(AP_SSID, AP_PASSWORD, AP_CHANNEL);
    if (st != WL_AP_LISTENING) { Serial.println(F("[wifi] could not start the access point")); return false; }
    Serial.print(F("[wifi] access point '")); Serial.print(AP_SSID); Serial.println(F("' ready"));
    return true;
  }

#if WIFI_MODE == WIFI_MODE_HOME
  bool joinHome() {
    Serial.print(F("[wifi] joining ")); Serial.println(HOME_SSID);
    WiFi.begin(HOME_SSID, HOME_PASSWORD);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < HOME_JOIN_TIMEOUT_MS) delay(250);
    if (WiFi.status() != WL_CONNECTED) { Serial.println(F("[wifi] join failed")); return false; }
    // wait for DHCP
    t0 = millis();
    while (WiFi.localIP() == IPAddress(0, 0, 0, 0) && millis() - t0 < 5000) delay(100);
    return true;
  }
#endif

  void sendBody(WiFiClient& c, const char* type, const char* body, size_t len, bool cache) {
    c.print(F("HTTP/1.1 200 OK\r\nContent-Type: ")); c.print(type);
    c.print(F("\r\nContent-Length: ")); c.print((unsigned long)len);
    c.print(cache ? F("\r\nCache-Control: max-age=86400") : F("\r\nCache-Control: no-store"));
    c.print(F("\r\nConnection: close\r\n\r\n"));
    const size_t CH = 1024;                     // WiFiS3 sends best in chunks
    for (size_t i = 0; i < len; i += CH) c.write((const uint8_t*)body + i, min(CH, len - i));
  }

  void send404(WiFiClient& c) {
    c.print(F("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"));
  }

  // reads one line (up to '\n') with a short timeout; returns false on timeout
  bool readLine(WiFiClient& c, String& line, unsigned long timeoutMs) {
    line = "";
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs) {
      while (c.available()) {
        char ch = (char)c.read();
        if (ch == '\n') return true;
        if (ch != '\r' && line.length() < 200) line += ch;
      }
      if (!c.connected()) return line.length() > 0;
    }
    return false;
  }
}

namespace Net {
  bool begin() {
    if (WiFi.status() == WL_NO_MODULE) { Serial.println(F("[wifi] no WiFi module found")); return false; }
    bool ok = false;
#if WIFI_MODE == WIFI_MODE_HOME
    ok = joinHome();
#endif
    if (!ok) ok = startAP();
    if (!ok) return false;
    server.begin();
    Serial.print(F("[wifi] open http://")); Serial.println(address());
    return true;
  }

  String address() {
    IPAddress ip = WiFi.localIP();
    return String(ip[0]) + "." + ip[1] + "." + ip[2] + "." + ip[3];
  }

  bool clientSeen() { return lastClientMs != 0 && millis() - lastClientMs < 2000; }
  bool appConnected() { return lastClientMs != 0 && millis() - lastClientMs < APP_LINK_MS; }

  void poll() {
    WiFiClient c = server.available();
    if (!c) return;
    String req;
    if (!readLine(c, req, 300)) { c.stop(); return; }
    String hdr;                                   // skip the headers
    while (readLine(c, hdr, 100) && hdr.length() > 0) {}

    // "GET /path?query HTTP/1.1"
    int sp1 = req.indexOf(' '), sp2 = req.indexOf(' ', sp1 + 1);
    String target = (sp1 > 0 && sp2 > sp1) ? req.substring(sp1 + 1, sp2) : String("/");
    int qm = target.indexOf('?');
    String path = qm >= 0 ? target.substring(0, qm) : target;
    String query = qm >= 0 ? target.substring(qm + 1) : String("");

    if (path == "/cmd") {
      String reply;
      Protocol::handle(query, reply);
      lastClientMs = millis();
      sendBody(c, "application/json", reply.c_str(), reply.length(), false);
    } else if (path == "/status") {               // polled by the BB-8 head (XIAO) ~4x/s; does NOT count as the app
      const char* r = appConnected() ? "{\"app\":1}" : "{\"app\":0}";
      sendBody(c, "application/json", r, strlen(r), false);
    } else if (path == "/" || path == "/index.html") {
      sendBody(c, "text/html; charset=utf-8", PAGE_HTML, sizeof(PAGE_HTML) - 1, false);
    } else if (path == "/manifest.json") {
      sendBody(c, "application/manifest+json", PAGE_MANIFEST, sizeof(PAGE_MANIFEST) - 1, true);
    } else if (path == "/icon.svg") {
      sendBody(c, "image/svg+xml", PAGE_ICON, sizeof(PAGE_ICON) - 1, true);
    } else {
      send404(c);
    }
    c.flush();
    c.stop();
  }
}
