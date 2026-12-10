// ============================================================================
//  BB-8 AI head  -  NO SCREEN version (Head v6.2 / v7.2)
//  Seeed XIAO ESP32-S3 (8 MB PSRAM) + INMP441 mic + MAX98357A amp + speaker. Voice-only: no OLED.
//  Arduino IDE: Board "XIAO_ESP32S3", Tools > PSRAM: "OPI PSRAM", Partition: "Default with spiffs (3MB APP...)"
//  Libraries (Library Manager): ArduinoJson   (U8g2 / the screen library is NOT needed any more)
//
//  How it works
//   - The phone app (served by the UNO) talks to this head over WiFi:  http://bb8-head.local  (or its IP)
//       GET /state?since=N   -> status + new chat messages (JSON)
//       GET /say?q=hello     -> typed question
//       GET /listen?on=1|0   -> hold-to-talk: record from the head mic while on=1
//       GET /vol?v=0..100    -> speaker volume
//   - Question (voice or text) -> Google Gemini -> answer text -> Gemini TTS -> speaker.
//   - No screen: status goes to the Serial Monitor (115200 baud) + short beeps on the speaker:
//       1 low beep = starting, rising 2-tone = WiFi connected / ready, short blip = listening, low double buzz = error.
//     The head's IP is printed to the Serial Monitor (every 10 s for the first minute) and shown in the app chat.
//   - Wireless uploads: ArduinoOTA (hostname bb8-head, password in head_config.h).
// ============================================================================
#include <WiFi.h>
#include <WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <ArduinoJson.h>
#include <ESP_I2S.h>
#include "mbedtls/base64.h"
#include "head_config.h"

// ---------------- pins (XIAO ESP32-S3) ----------------
#define PIN_MIC_SCK  D0   // INMP441 SCK
#define PIN_MIC_WS   D1   // INMP441 WS
#define PIN_MIC_SD   D2   // INMP441 SD
// D4, D5: unused (were the OLED)
#define PIN_AMP_BCLK D8   // MAX98357A BCLK
#define PIN_AMP_LRC  D9   // MAX98357A LRC
#define PIN_AMP_DIN  D10  // MAX98357A DIN

#define MIC_RATE 16000


WiFiMulti wifiMulti;
WebServer server(80);
I2SClass micI2S, ampI2S;

enum State { ST_BOOT, ST_NOWIFI, ST_IDLE, ST_LISTEN, ST_THINK, ST_SPEAK, ST_ERROR };
volatile State state = ST_BOOT;
const char* stateName(State s) {
  switch (s) { case ST_BOOT: return "boot"; case ST_NOWIFI: return "nowifi"; case ST_IDLE: return "idle";
    case ST_LISTEN: return "listening"; case ST_THINK: return "thinking"; case ST_SPEAK: return "speaking"; default: return "error"; }
}
volatile int volumePct = SPEAKER_VOLUME;
volatile bool listenFlag = false;         // true while the app's talk button is held
unsigned long errorUntil = 0;

// ---------------- chat log (for the app) ----------------
struct Msg { uint32_t id; char who; String text; };
const int LOG_N = 24;
Msg logBuf[LOG_N];
uint32_t nextId = 1;
SemaphoreHandle_t logLock;
void addMsg(char who, const String& t) {          // who: 'u' you, 'b' BB-8, 's' system
  xSemaphoreTake(logLock, portMAX_DELAY);
  Msg& m = logBuf[nextId % LOG_N]; m.id = nextId++; m.who = who; m.text = t;
  xSemaphoreGive(logLock);
  Serial.printf("[%c] %s\n", who, t.c_str());
}

// ---------------- jobs for the AI task ----------------
enum JobType { JOB_NONE, JOB_TEXT, JOB_VOICE };
volatile JobType job = JOB_NONE;
String jobText;
String history;                                   // last few turns, as JSON "contents" entries

// ============================================================================
//  helpers
// ============================================================================
String jsonEscape(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c == '\r') {}
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

// POST JSON to Gemini; whole reply goes into a PSRAM buffer (caller frees). Returns length or -1.
long geminiPost(const char* model, const char* body, size_t bodyLen, char** out) {
  *out = nullptr;
  WiFiClientSecure tls; tls.setInsecure();       // simple; fine for a school project
  HTTPClient http;
  http.useHTTP10(true);                           // no chunked replies -> easy to read
  http.setTimeout(30000);
  String url = String("https://generativelanguage.googleapis.com/v1beta/models/") + model + ":generateContent";
  if (!http.begin(tls, url)) return -1;
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-goog-api-key", GEMINI_API_KEY);
  int code = http.POST((uint8_t*)body, bodyLen);
  if (code <= 0) { Serial.printf("[ai] http error %d\n", code); http.end(); return -1; }
  size_t cap = 256 * 1024, len = 0;
  char* buf = (char*)ps_malloc(cap);
  WiFiClient* s = http.getStreamPtr();
  unsigned long t0 = millis();
  while (buf && (http.connected() || s->available()) && millis() - t0 < 60000) {
    int a = s->available();
    if (a <= 0) { delay(2); continue; }
    if (len + a + 1 > cap) { cap *= 2; char* nb = (char*)ps_realloc(buf, cap); if (!nb) { free(buf); buf = nullptr; break; } buf = nb; }
    len += s->readBytes(buf + len, a);
    t0 = millis();
  }
  http.end();
  if (!buf) return -1;
  buf[len] = 0;
  if (code != 200) { Serial.printf("[ai] HTTP %d: %.300s\n", code, buf); free(buf); return -code; }
  *out = buf;
  return len;
}

// ============================================================================
//  audio
// ============================================================================
int16_t* recBuf = nullptr;
size_t recSamples = 0;

void recordWhileHeld() {
  const size_t maxS = MIC_RATE * MAX_LISTEN_SEC;
  if (!recBuf) recBuf = (int16_t*)ps_malloc(maxS * 2);
  recSamples = 0;
  micI2S.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
  if (!micI2S.begin(I2S_MODE_STD, MIC_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    addMsg('s', "Mic start failed"); return;
  }
  int32_t raw[256];
  unsigned long t0 = millis();
  while ((listenFlag || millis() - t0 < 600) && recSamples < maxS) {      // record at least 0.6 s
    size_t n = micI2S.readBytes((char*)raw, sizeof(raw)) / 4;
    for (size_t i = 0; i < n && recSamples < maxS; i++) {
      int32_t v = raw[i] >> 12;                                         // 24-bit mic -> 16-bit with ~+12 dB gain
      recBuf[recSamples++] = (int16_t)constrain(v, -32768, 32767);
    }
  }
  micI2S.end();
  listenFlag = false;
}

void playPcm(const int16_t* pcm, size_t samples, uint32_t rate) {
  ampI2S.setPins(PIN_AMP_BCLK, PIN_AMP_LRC, PIN_AMP_DIN);
  if (!ampI2S.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) { addMsg('s', "Speaker start failed"); return; }
  int16_t chunk[512];
  for (size_t i = 0; i < samples; i += 512) {
    size_t n = min((size_t)512, samples - i);
    int32_t peak = 0;
    for (size_t k = 0; k < n; k++) { int32_t v = (int32_t)pcm[i + k] * volumePct / 100; chunk[k] = v; peak = max(peak, abs(v)); }
    ampI2S.write((uint8_t*)chunk, n * 2);
  }
  int16_t zero[256] = {0}; ampI2S.write((uint8_t*)zero, sizeof(zero));
  ampI2S.end();
}

// short tone cues (cheap: a few hundred ms of generated square-ish sine, same I2S amp)
void beep(int f1, int f2, int ms) {                // f2 = 0 -> single tone; else glide f1 -> f2
  if (!BEEPS_ON) return;
  const uint32_t R = 16000; size_t n = R * ms / 1000;
  int16_t* b = (int16_t*)malloc(n * 2); if (!b) return;
  float ph = 0;
  for (size_t i = 0; i < n; i++) {
    float f = f2 ? f1 + (f2 - f1) * (float)i / n : f1;
    ph += 2 * PI * f / R; float env = min(1.0f, min(i, n - i) / 160.0f);
    b[i] = (int16_t)(sinf(ph) * 9000 * env);
  }
  playPcm(b, n, R); free(b);
}

// ============================================================================
//  AI steps
// ============================================================================
// 1) question (text or recorded audio) -> answer text.  For audio, also returns what it heard.
bool askGemini(bool voice, const String& text, String& heard, String& answer) {
  String sys = String("{\"system_instruction\":{\"parts\":[{\"text\":\"") + jsonEscape(BB8_PERSONA) +
               (voice ? " The user speaks to you in an audio clip. Reply in exactly this format: first line HEARD: <the user's words>, second line REPLY: <your answer>." : "") +
               "\"}]},\"contents\":[" + history;
  String tail = "]}";
  char* body; size_t blen = 0;
  if (voice) {
    // WAV (16 kHz mono 16-bit) -> base64 in the request
    size_t pcmBytes = recSamples * 2, wavBytes = pcmBytes + 44;
    uint8_t* wav = (uint8_t*)ps_malloc(wavBytes);
    if (!wav) return false;
    uint32_t v32; uint16_t v16;
    memcpy(wav, "RIFF", 4); v32 = wavBytes - 8; memcpy(wav + 4, &v32, 4); memcpy(wav + 8, "WAVEfmt ", 8);
    v32 = 16; memcpy(wav + 16, &v32, 4); v16 = 1; memcpy(wav + 20, &v16, 2); v16 = 1; memcpy(wav + 22, &v16, 2);
    v32 = MIC_RATE; memcpy(wav + 24, &v32, 4); v32 = MIC_RATE * 2; memcpy(wav + 28, &v32, 4);
    v16 = 2; memcpy(wav + 32, &v16, 2); v16 = 16; memcpy(wav + 34, &v16, 2);
    memcpy(wav + 36, "data", 4); v32 = pcmBytes; memcpy(wav + 40, &v32, 4); memcpy(wav + 44, recBuf, pcmBytes);
    size_t b64cap = (wavBytes + 2) / 3 * 4 + 1;
    String head = sys + "{\"role\":\"user\",\"parts\":[{\"inline_data\":{\"mime_type\":\"audio/wav\",\"data\":\"";
    String end = "\"}}]}" + tail;
    body = (char*)ps_malloc(head.length() + b64cap + end.length() + 1);
    if (!body) { free(wav); return false; }
    memcpy(body, head.c_str(), head.length());
    size_t olen = 0;
    mbedtls_base64_encode((unsigned char*)body + head.length(), b64cap, &olen, wav, wavBytes);
    free(wav);
    memcpy(body + head.length() + olen, end.c_str(), end.length());
    blen = head.length() + olen + end.length(); body[blen] = 0;
  } else {
    String b = sys + "{\"role\":\"user\",\"parts\":[{\"text\":\"" + jsonEscape(text) + "\"}]}" + tail;
    body = (char*)ps_malloc(b.length() + 1); if (!body) return false;
    memcpy(body, b.c_str(), b.length() + 1); blen = b.length();
  }
  char* resp; long n = geminiPost(CHAT_MODEL, body, blen, &resp);
  free(body);
  if (n <= 0) { addMsg('s', n == -429 ? "Too many requests (free limit) - wait a minute" : n == -400 || n == -403 ? "API key problem - check head_config.h" : "AI request failed"); return false; }
  JsonDocument filter; filter["candidates"][0]["content"]["parts"][0]["text"] = true;
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, resp, DeserializationOption::Filter(filter));
  free(resp);
  if (e) { addMsg('s', "Could not read the AI reply"); return false; }
  String out = doc["candidates"][0]["content"]["parts"][0]["text"] | "";
  out.trim();
  if (voice) {
    int h = out.indexOf("HEARD:"), r = out.indexOf("REPLY:");
    if (r >= 0) { answer = out.substring(r + 6); heard = h >= 0 ? out.substring(h + 6, r) : String("(voice)"); }
    else { answer = out; heard = "(voice)"; }
  } else { heard = text; answer = out; }
  heard.trim(); answer.trim();
  if (answer.length() == 0) { addMsg('s', "Empty AI reply"); return false; }
  // keep a short memory (last 3 exchanges, text only)
  String turn = "{\"role\":\"user\",\"parts\":[{\"text\":\"" + jsonEscape(heard) + "\"}]},{\"role\":\"model\",\"parts\":[{\"text\":\"" + jsonEscape(answer) + "\"}]},";
  history += turn;
  int count = 0; for (int i = 0; i < (int)history.length(); i++) if (history.startsWith("{\"role\":\"user\"", i)) count++;
  while (count > 3) { int cut = history.indexOf("{\"role\":\"user\"", 1); history = history.substring(cut); count--; }
  return true;
}

// 2) answer text -> speech
bool speak(const String& text) {
  String b = String("{\"contents\":[{\"parts\":[{\"text\":\"Say cheerfully, like a small friendly robot: ") + jsonEscape(text) +
             "\"}]}],\"generationConfig\":{\"responseModalities\":[\"AUDIO\"]";
  if (strlen(TTS_VOICE)) b += String(",\"speechConfig\":{\"voiceConfig\":{\"prebuiltVoiceConfig\":{\"voiceName\":\"") + TTS_VOICE + "\"}}}";
  b += "}}";
  char* resp; long n = geminiPost(TTS_MODEL, b.c_str(), b.length(), &resp);
  if (n <= 0) { addMsg('s', "Voice failed (answer is shown above)"); return false; }
  // find the base64 audio ("data": "....") and its mime type
  char* d = strstr(resp, "\"data\"");
  uint32_t rate = 24000;
  char* rp = strstr(resp, "rate="); if (rp) rate = atoi(rp + 5);
  if (!d) { free(resp); addMsg('s', "No audio in the voice reply"); return false; }
  char* q1 = strchr(d + 6, '"'); char* q2 = q1 ? strchr(q1 + 1, '"') : nullptr;
  if (!q1 || !q2) { free(resp); return false; }
  size_t b64len = q2 - (q1 + 1), olen = 0;
  uint8_t* pcm = (uint8_t*)ps_malloc(b64len * 3 / 4 + 4);
  if (!pcm || mbedtls_base64_decode(pcm, b64len * 3 / 4 + 4, &olen, (uint8_t*)q1 + 1, b64len) != 0) { free(resp); free(pcm); return false; }
  free(resp);
  uint8_t* p = pcm; size_t bytes = olen;
  if (bytes > 44 && !memcmp(p, "RIFF", 4)) {                 // WAV: read the rate, jump to the "data" chunk
    rate = p[24] | (p[25] << 8) | (p[26] << 16) | (p[27] << 24);
    size_t off = 12;
    while (off + 8 < bytes && memcmp(p + off, "data", 4)) off += 8 + (p[off + 4] | (p[off + 5] << 8) | (p[off + 6] << 16) | (p[off + 7] << 24));
    p += off + 8; bytes -= off + 8;
  }
  state = ST_SPEAK;
  playPcm((int16_t*)p, bytes / 2, rate);
  free(pcm);
  return true;
}

void aiTask(void*) {
  for (;;) {
    if (job == JOB_NONE) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    JobType j = job; String text = jobText;
    bool ok = false; String heard, answer;
    if (j == JOB_VOICE) {
      state = ST_LISTEN; beep(1500, 0, 60); recordWhileHeld();
      if (recSamples < MIC_RATE / 2) { addMsg('s', "Too short - hold the button while you talk"); job = JOB_NONE; state = ST_IDLE; continue; }
    } else addMsg('u', text);
    state = ST_THINK;
    if (WiFi.status() != WL_CONNECTED) addMsg('s', "No WiFi");
    else if (askGemini(j == JOB_VOICE, text, heard, answer)) {
      if (j == JOB_VOICE) addMsg('u', heard);
      addMsg('b', answer);
      speak(answer);
      ok = true;
    }
    if (!ok) { state = ST_ERROR; errorUntil = millis() + 2500; beep(220, 0, 150); delay(80); beep(220, 0, 150); }
    else state = ST_IDLE;
    job = JOB_NONE;
  }
}

// ============================================================================
//  status (no screen): print state changes to Serial + beep cues
// ============================================================================
State lastShown = ST_BOOT;
void showStatus() {
  State s = state;
  if (s == ST_ERROR && millis() > errorUntil) { state = ST_IDLE; s = ST_IDLE; }
  if (s == lastShown) return;
  lastShown = s;
  Serial.printf("[status] %s\n", stateName(s));
}

// ============================================================================
//  web server for the phone app
// ============================================================================
void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Cache-Control", "no-store"); }
void handleState() {
  uint32_t since = server.hasArg("since") ? server.arg("since").toInt() : 0;
  JsonDocument doc;
  doc["st"] = stateName(state); doc["vol"] = volumePct; doc["busy"] = job != JOB_NONE;
  JsonArray m = doc["m"].to<JsonArray>();
  xSemaphoreTake(logLock, portMAX_DELAY);
  uint32_t first = nextId > LOG_N ? nextId - LOG_N : 1;
  for (uint32_t id = max(first, since + 1); id < nextId; id++) {
    Msg& x = logBuf[id % LOG_N]; JsonObject o = m.add<JsonObject>();
    o["i"] = x.id; o["w"] = String(x.who); o["t"] = x.text;
  }
  xSemaphoreGive(logLock);
  String out; serializeJson(doc, out);
  cors(); server.send(200, "application/json", out);
}
void handleSay() {
  cors();
  String q = server.arg("q"); q.trim();
  if (!q.length() || job != JOB_NONE) { server.send(200, "application/json", "{\"ok\":0}"); return; }
  jobText = q.substring(0, 300); job = JOB_TEXT;
  server.send(200, "application/json", "{\"ok\":1}");
}
void handleListen() {
  cors();
  bool on = server.arg("on") == "1";
  if (on) { if (job == JOB_NONE) { listenFlag = true; job = JOB_VOICE; } }
  else listenFlag = false;
  server.send(200, "application/json", "{\"ok\":1}");
}
void handleVol() {
  cors(); volumePct = constrain(server.arg("v").toInt(), 0, 100);
  server.send(200, "application/json", "{\"ok\":1}");
}

void printIp() {
  Serial.println("------------------------------------------------");
  Serial.println("[wifi] BB-8 head IP: " + WiFi.localIP().toString());
  Serial.println("[wifi] or use: http://" OTA_HOSTNAME ".local");
  Serial.println("------------------------------------------------");
}

// ============================================================================
void setup() {
  Serial.begin(115200);
  logLock = xSemaphoreCreateMutex();
  delay(300);
  Serial.println();
  Serial.println("=== BB-8 head (no screen) starting ===");
  beep(440, 0, 120);
  if (!psramFound()) Serial.println("!! PSRAM not found: Tools > PSRAM > OPI PSRAM");
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(OTA_HOSTNAME);
  wifiMulti.addAP(WIFI1_SSID, WIFI1_PASSWORD);
  if (strlen(WIFI2_SSID)) wifiMulti.addAP(WIFI2_SSID, WIFI2_PASSWORD);
  state = ST_NOWIFI;
  Serial.printf("[wifi] looking for \"%s\"%s%s%s (must be 2.4 GHz)\n", WIFI1_SSID,
                strlen(WIFI2_SSID) ? " or \"" : "", WIFI2_SSID, strlen(WIFI2_SSID) ? "\"" : "");
  while (wifiMulti.run(10000) != WL_CONNECTED) { Serial.println("[wifi] not connected yet - retrying (check name/password, 2.4 GHz)"); }
  String ip = WiFi.localIP().toString();
  Serial.println("[wifi] head IP " + ip);
  MDNS.begin(OTA_HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() { listenFlag = false; Serial.println("[ota] updating..."); });
  ArduinoOTA.begin();
  server.on("/state", handleState);
  server.on("/say", handleSay);
  server.on("/listen", handleListen);
  server.on("/vol", handleVol);
  server.on("/", []() { cors(); server.send(200, "text/plain", "BB-8 head OK. Use the BB-8 app to chat."); });
  server.onNotFound([]() { cors(); server.send(404, "text/plain", "not found"); });
  server.begin();
  addMsg('s', "BB-8 head online at " + ip);
  printIp();
  beep(660, 990, 220);                               // "ready" chirp
  state = ST_IDLE;
  xTaskCreatePinnedToCore(aiTask, "ai", 16384, nullptr, 1, nullptr, 1);
}

unsigned long lastIpPrint = 0;
void loop() {
  ArduinoOTA.handle();
  server.handleClient();
  if (WiFi.status() != WL_CONNECTED && state == ST_IDLE) { state = ST_NOWIFI; wifiMulti.run(5000); }
  else if (WiFi.status() == WL_CONNECTED && state == ST_NOWIFI) state = ST_IDLE;
  showStatus();
  if (millis() < 60000 && millis() - lastIpPrint > 10000) { lastIpPrint = millis(); printIp(); }  // easy to catch in the Serial Monitor
  delay(2);
}
