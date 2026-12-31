#include "web.h"
#include "config.h"
#include "net.h"
#include "page.h"
#include "screen.h"
#include "sensors.h"
#include "trial.h"
#include "matrix.h"
#include "weather.h"
#include "art.h"
#include "themes.h"
#include "history.h"
#include <memory>
#include <WiFi.h>
#include <Update.h>
#include <esp_system.h>
#include <time.h>

// Phones open spare connections and may leave them silent. The plain server waits 5 seconds on each of those before
// it answers anyone else, so this one keeps them aside and only takes up a connection that has something to say.
class QuickServer : public WebServer {
  struct Guest { NetworkClient c; bool used = false; uint32_t at = 0; } guest[5];
public:
  QuickServer(int port) : WebServer(port) {}
  NetworkClient& acceptClient() override {
    uint32_t now = millis();
    for (;;) {
      Guest *g = nullptr, *quiet = nullptr;               // a free place, or else the one that has been silent longest
      for (auto& x : guest) {
        if (!x.used) { g = &x; break; }
        if (x.c.available() <= 0 && (!quiet || (int32_t)(x.at - quiet->at) < 0)) quiet = &x;
      }
      if (!g) g = quiet;
      if (!g || (g->used && now - g->at < 250)) break;    // everyone here may still have something to say: newcomers wait outside
      NetworkClient c = _server.accept();
      if (!c) break;
      if (g->used) g->c.stop();
      g->c = c; g->used = true; g->at = now;
    }
    Guest* best = nullptr;
    for (auto& x : guest) {
      if (!x.used) continue;
      if (x.c.available() > 0) { if (!best || (int32_t)(x.at - best->at) < 0) best = &x; }
      else if (!x.c.connected() || now - x.at > 15000) { x.c.stop(); x.c = NetworkClient(); x.used = false; }
    }
    if (best) { _currentClient = best->c; best->c = NetworkClient(); best->used = false; }
    else _currentClient = NetworkClient();
    return _currentClient;
  }
};
static QuickServer quick(80);
WebServer& web = quick;
static uint32_t restartAt = 0;

// Every lightbox firmware file contains this text. Uploads without it are refused.
static const char MARK[] = "LIGHTBOX-FIRMWARE-ESP32";
static const size_t MARK_LEN = sizeof(MARK) - 1;

static String json(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += char(c); }
    else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
    else o += char(c);
  }
  return o + "\"";
}
static void send(int code, const char* type, const String& body) {
  web.sendHeader("Cache-Control", "no-store");
  web.send(code, type, body);
}

const char* resetName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power on";
    case ESP_RST_SW:       return "restart";
    case ESP_RST_PANIC:    return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "froze, watchdog restarted it";
    case ESP_RST_BROWNOUT: return "low voltage";
    default:               return "reset";
  }
}

static String lightJson() {
  char s[700], next[40] = "";
  PlanItem n;
  if (planNext(n)) snprintf(next, sizeof next, ",\"next\":%d,\"nextScene\":%d", n.start, n.scene);
  auto b = [](bool v) { return v ? "true" : "false"; };
  snprintf(s, sizeof s, "{\"on\":%s,\"bright\":%d,\"level\":%d,\"auto\":%s,\"plan\":%s,\"alerts\":%s,\"festive\":%s,\"art\":%d,\"scene\":%d,\"hour\":\"#%06lx\",\"minute\":\"#%06lx\",\"drift\":%s,"
    "\"turn\":%d,\"mirror\":%s,\"limit\":%d,\"ma\":%d,\"wx\":%d,\"mix\":%lu,\"mixs\":%d,\"heat\":%d,\"held\":%s,\"test\":%s%s}", b(lightShowing()), light.bright, matrixLevel(), b(light.autoDim), b(light.plan), b(light.alerts), b(light.festive), light.art, light.scene,
    (unsigned long)light.hour, (unsigned long)light.minute, b(light.drift), light.turn, b(light.mirror), light.limitMa, matrixMa(), light.wx, (unsigned long)(light.mix & MIX_ALL), light.mixSec, matrixHeat(), b(planHeld()), b(matrixTesting()), next);
  return s;
}

static void apiStatus() {
  char clock[12] = "", date[40] = "";
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  if (lt.tm_year > 125) {
    int h = lt.tm_hour % 12; if (!h) h = 12;
    snprintf(clock, sizeof clock, "%d:%02d %s", h, lt.tm_min, lt.tm_hour < 12 ? "AM" : "PM");
    strftime(date, sizeof date, "%A, %B %d, %Y", &lt);
  }
  const Readings& r = sensors();
  auto num = [](bool ok, float v, int places) { return ok ? String(v, places) : String("null"); };
  String o = "{\"tempF\":" + num(r.tempOk, r.tempF, 1) + ",\"lux\":" + num(r.luxOk, r.lux, r.lux < 10 ? 1 : 0)
    + ",\"soundDb\":" + num(r.soundOk, r.soundDb, 0) + ",\"version\":" + json(FW_VERSION) + ",\"time\":" + json(clock) + ",\"date\":" + json(date)
    + ",\"ssid\":" + json(netSsid()) + ",\"rssi\":" + String(WiFi.RSSI()) + ",\"ip\":" + json(WiFi.localIP().toString())
    + ",\"uptime\":" + String((uint32_t)(esp_timer_get_time() / 1000000)) + ",\"reset\":" + json(resetName())
    + ",\"heap\":" + String(ESP.getFreeHeap()) + ",\"heapMin\":" + String(ESP.getMinFreeHeap())
    + ",\"trial\":" + (trialRunning() ? "true" : "false") + ",\"undone\":" + (trialLastUpdateUndone() ? "true" : "false") + ",\"light\":" + lightJson() + "}";
  send(200, "application/json", o);
}

static void apiNetworks() {
  if (!netFromSetup()) return send(403, "text/plain", "Only on the setup network.");
  int n = WiFi.scanComplete();
  if (netJoinState() != JOIN_TRYING && (n == WIFI_SCAN_FAILED || (n >= 0 && web.hasArg("again")))) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    n = WIFI_SCAN_RUNNING;
  }
  String o = String("{\"hasPassword\":") + (adminIsSet() ? "true" : "false") + ",\"scanning\":" + (n < 0 ? "true" : "false") + ",\"networks\":[";
  bool first = true;
  for (int i = 0; i < n; i++) {                           // strongest first; skip hidden names and repeats
    String s = WiFi.SSID(i);
    bool skip = !s.length();
    for (int j = 0; j < i && !skip; j++) skip = WiFi.SSID(j) == s;
    if (skip) continue;
    o += String(first ? "" : ",") + "{\"ssid\":" + json(s) + ",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
    first = false;
  }
  send(200, "application/json", o + "]}");
}

static void apiWifi() {
  if (!netFromSetup() || web.header("X-Lightbox") != "1") return send(403, "text/plain", "Only on the setup network.");
  String s = web.arg("ssid"), p = web.arg("pass"), a = web.arg("admin");
  if (!s.length() || s.length() > 32) return send(400, "text/plain", "Choose a network first.");
  if (p.length() && (p.length() < 8 || p.length() > 63)) return send(400, "text/plain", "Wi-Fi passwords have 8 to 63 characters.");
  if (a.length() || !adminIsSet()) {
    bool ok = a.length() >= 8 && a.length() <= 63;
    for (size_t i = 0; i < a.length(); i++) if (a[i] < '!' || a[i] > '~') ok = false;
    if (!ok) return send(400, "text/plain", "The update password needs 8 or more characters, with no spaces or accents.");
    adminSet(a);
  }
  send(200, "text/plain", "ok");
  netTryJoin(s, p);
}

static void apiJoin() {
  JoinState j = netJoinState();
  const char* s = j == JOIN_OK ? "ok" : j == JOIN_FAILED ? "failed" : j == JOIN_TRYING ? "trying" : "idle";
  send(200, "application/json", String("{\"state\":\"") + s + "\",\"error\":" + json(netJoinError()) + ",\"ip\":" + json(WiFi.localIP().toString()) + "}");
}

// The password travels in a custom header. Browsers won't let another website send that to us.
static bool allowed() { return adminCheck(web.header("X-Lightbox-Password")); }

// ---------------- updates ----------------
// The page sends the file in small pieces. Each piece is checked for length, then written, and the reply
// says which byte comes next. A lost piece is just sent again, so a weak signal can't spoil an update.
static const size_t PIECE = 16384;
static uint8_t* upBuf = nullptr;
static size_t upHave = 0, upNext = 0, upTotal = 0;
static String upId, upError;
static int upCode = 200;
static bool upOpen = false, upMarked = false, upInstalled = false;
static uint8_t upTail[MARK_LEN];
static size_t upTailLen = 0;
static uint32_t upAt = 0;

static void upStop() {
  if (upOpen) Update.abort();
  upOpen = false;
  matrixUpdate(upInstalled ? 100 : -1);
  free(upBuf); upBuf = nullptr;
}
static void upFail(int code, const String& why) { upCode = code; upError = why; }

static void findMark(const uint8_t* b, size_t n) {        // also finds text split between two pieces
  if (upMarked) return;
  uint8_t w[2 * MARK_LEN];                                // the seam: end of the last piece, start of this one
  size_t head = min(n, MARK_LEN);
  memcpy(w, upTail, upTailLen);
  memcpy(w + upTailLen, b, head);
  for (size_t i = 0; i + MARK_LEN <= upTailLen + head; i++) if (!memcmp(w + i, MARK, MARK_LEN)) { upMarked = true; return; }
  for (size_t i = 0; i + MARK_LEN <= n; i++) if (b[i] == MARK[0] && !memcmp(b + i, MARK, MARK_LEN)) { upMarked = true; return; }
  upTailLen = min(n, MARK_LEN - 1);
  memcpy(upTail, b + n - upTailLen, upTailLen);
}

static void pieceData() {                                 // called while one piece is arriving
  HTTPRaw& r = web.raw();
  feedLoopWDT();
  if (r.status == RAW_START) {
    upHave = 0; upCode = 200; upError = "";
    size_t at = web.header("X-At").toInt(), total = web.header("X-Total").toInt();
    String id = web.header("X-Upload");
    if (!allowed()) return upFail(403, "Wrong update password. After 5 wrong tries, wait a minute.");
    if (upInstalled) return;                              // our last reply got lost: just say "done" again
    if (trialRunning()) return upFail(409, "The last update is still on trial. Try again in a minute.");
    if (web.clientContentLength() > PIECE) return upFail(400, "That piece is too big. Reload this page.");
    if (at == 0) {
      upStop();
      upMarked = false; upTailLen = 0; upNext = 0; upTotal = total; upId = id;
      upBuf = (uint8_t*)malloc(PIECE);
      if (!upBuf) return upFail(500, "Not enough memory. Restart the lightbox and try again.");
      if (!total || !Update.begin(total)) return upFail(400, String("Can't start: ") + Update.errorString());
      upOpen = true;
      historyAdd("Update started, %d dBm, %u KB free", (int)WiFi.RSSI(), (unsigned)(ESP.getFreeHeap() / 1024));
      Serial.printf("Update: receiving %u bytes\n", (unsigned)total);
      upAt = millis();
      screenUpdate(0);
      matrixUpdate(0);
    } else if (!upOpen || id != upId) { upNext = 0; upCode = 205; }      // we restarted: begin again
    else if (at != upNext) upCode = 205;                                 // already have it: skip ahead
  } else if (r.status == RAW_WRITE) {
    if (upCode == 200 && upBuf && upHave + r.currentSize <= PIECE) { memcpy(upBuf + upHave, r.buf, r.currentSize); upHave += r.currentSize; }
  }                                                       // a piece cut off part way is simply forgotten
}

static void pieceDone() {                                 // called once a whole piece has arrived
  upAt = millis();
  if (upCode == 200 && !upInstalled) {
    if (!upOpen || !upHave || upNext + upHave > upTotal) upFail(400, "The upload got mixed up. Try again.");
    else {
      findMark(upBuf, upHave);
      MatrixPause hold;                                   // no picture may be on its way out while flash is written
      for (size_t o = 0; o < upHave && upCode == 200; o += 4096) {
        size_t n = min(upHave - o, (size_t)4096);
        feedLoopWDT();
        if (Update.write(upBuf + o, n) != n) upFail(400, String("Not a good firmware file: ") + Update.errorString());
      }
      upNext += upHave;
    }
    if (upCode == 200 && upNext == upTotal) {
      MatrixPause hold;
      if (!upMarked)          upFail(400, "That file is not lightbox firmware.");
      else if (!Update.end()) upFail(400, String("The file did not check out: ") + Update.errorString());
      else {
        upInstalled = true; upOpen = false; upStop();
        historyAdd("Update received, restarting");
        screenMessage("Update installed", "Restarting");
        restartAt = millis() + 4000;
      }
    } else if (upCode == 200) {
      static int shown = 0;
      int pc = (int)(100.0 * upNext / upTotal);
      if (pc < shown || pc >= shown + 3) { shown = pc; screenUpdate(pc); matrixUpdate(pc); }
    }
  }
  if (upError.length()) {
    Serial.printf("Update: refused: %s\n", upError.c_str());
    if (upCode != 403) upStop();
    return send(upCode, "text/plain", upError);
  }
  send(200, "application/json", String("{\"next\":") + String((uint32_t)upNext) + ",\"done\":" + (upInstalled ? "true" : "false") + "}");
}

static void apiRestart() {
  if (!allowed()) return send(403, "text/plain", "Wrong update password. After 5 wrong tries, wait a minute.");
  if (trialRunning()) return send(409, "text/plain", "The last update is still on trial. Try again in a minute.");
  send(200, "text/plain", "ok");
  screenMessage("Restarting", "");
  restartAt = millis() + 1000;
}

// Anyone on the home network may change how it looks. Raising the power limit needs the update password.
static void apiLight() {
  if (web.header("X-Lightbox") != "1") return send(403, "text/plain", "Open the lightbox page to do that.");
  auto flag = [](const char* n, bool& v) { if (web.hasArg(n)) v = web.arg(n) == "1"; };
  auto colour = [](const char* n, uint32_t& v) { String s = web.arg(n); if (s.length() == 7 && s[0] == '#') v = strtoul(s.c_str() + 1, nullptr, 16) & 0xFFFFFF; };
  if (web.hasArg("limit")) {
    if (!allowed()) return send(403, "text/plain", "Wrong update password. After 5 wrong tries, wait a minute.");
    light.limitMa = constrain((int)web.arg("limit").toInt(), LIMIT_START_MA, LIMIT_TOP_MA);
  }
  if (web.hasArg("on")) lightTurn(web.arg("on") == "1");
  flag("plan", light.plan); flag("alerts", light.alerts); flag("festive", light.festive);
  if (web.hasArg("art"))    light.art = constrain((int)web.arg("art").toInt(), 0, 255);
  flag("auto", light.autoDim); flag("drift", light.drift); flag("mirror", light.mirror);
  if (web.hasArg("bright")) light.bright = constrain((int)web.arg("bright").toInt(), KNOB_STEP, 100);
  if (web.hasArg("scene"))  { light.scene = constrain((int)web.arg("scene").toInt(), 0, SCENES - 1); light.on = true; }
  if (web.hasArg("wx"))     light.wx = web.arg("wx").toInt() & W_ALL;
  if (web.hasArg("mix"))    light.mix = strtoul(web.arg("mix").c_str(), nullptr, 10) | ~MIX_ALL;       // ones added by later versions start out ticked
  if (web.hasArg("mixs"))   light.mixSec = constrain((int)web.arg("mixs").toInt(), 10, 3600);
  if (web.hasArg("skip"))   mixSkip();
  if (web.hasArg("resume")) planResume();
  if (web.hasArg("turn"))   light.turn = web.arg("turn").toInt() & 3;
  colour("hour", light.hour); colour("minute", light.minute);
  if (web.hasArg("test")) matrixWhiteTest(web.arg("test") == "1");
  else lightChanged();
  send(200, "application/json", lightJson());
}

static uint8_t* clip = nullptr;                           // a GIF on its way in
static size_t clipHave = 0, clipTotal = 0;
static uint32_t clipAt = 0;
static void clipDrop() { free(clip); clip = nullptr; clipHave = clipTotal = 0; }

static int hexInto(const String& hex, uint8_t* to) {      // returns the number of bytes, or -1
  auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
  int n = hex.length() / 2;
  if (hex.length() % 2) return -1;
  for (int i = 0; i < n; i++) {
    int a = digit(hex[2 * i]), b = digit(hex[2 * i + 1]);
    if (a < 0 || b < 0) return -1;
    to[i] = a << 4 | b;
  }
  return n;
}
static String artName() {                                 // at most 31 bytes, never cut inside a letter
  String name = web.arg("name");
  name.trim();
  if (name.length() > 31) { int n = 31; while (n > 0 && (name[n] & 0xC0) == 0x80) n--; name.remove(n); }
  return name.length() ? name : String("Untitled");
}
// A GIF comes in pieces of up to 2 KB: ?clip=1&at=0&total=11008, and with the last one &frames=40&ms=100&name=
static void clipPiece() {
  size_t at = web.arg("at").toInt(), total = web.arg("total").toInt(), n = web.arg("plain").length() / 2;
  int frames = web.arg("frames").toInt();
  if (at == 0) {
    clipDrop();
    if (total < artBytes(true, 1) || total > artBytes(true, CLIP_FRAMES)) return send(400, "text/plain", "That GIF is the wrong size.");
    if (ESP.getFreeHeap() < 50000 || !(clip = (uint8_t*)malloc(total))) return send(500, "text/plain", "Not enough free memory. Try again in a moment.");
    clipTotal = total;
  }
  clipAt = millis();
  if (!clip || total != clipTotal || at != clipHave || !n || at + n > total || hexInto(web.arg("plain"), clip + at) != (int)n) { clipDrop(); return send(400, "text/plain", "That GIF got mixed up on the way. Try again."); }
  clipHave += n;
  if (clipHave < total) return send(200, "application/json", "{}");
  int s = -1;
  bool fits = frames >= 1 && frames <= CLIP_FRAMES && total == artBytes(true, frames);
  if (fits) s = artSave(-1, artName().c_str(), web.arg("ms").toInt(), frames, clip, true);
  clipDrop();
  if (!fits) return send(400, "text/plain", "That GIF got mixed up on the way. Try again.");
  if (s < 0) return send(507, "text/plain", "There's no room for more GIFs. Delete one first.");
  send(200, "application/json", "{\"slot\":" + String(s) + "}");
}

// Drawings: GET lists them, GET ?slot=3 gives one as raw colours, POST ?slot=-1&name=&ms= with the colours as hex saves one,
// POST ?remove=3 deletes one.
static void apiArt() {
  if (web.method() == HTTP_POST) {
    if (web.header("X-Lightbox") != "1") return send(403, "text/plain", "Open the lightbox page to do that.");
    if (web.hasArg("remove")) { artRemove(web.arg("remove").toInt()); return send(200, "text/plain", "ok"); }
    if (!artReady()) return send(500, "text/plain", "This lightbox has no storage area for drawings.");
    if (web.hasArg("clip")) return clipPiece();
    const String& hex = web.arg("plain");
    int frames = hex.length() / 1536;
    if (!frames || frames > ART_FRAMES || hex.length() != frames * 1536) return send(400, "text/plain", "That drawing arrived incomplete. Try again.");
    std::unique_ptr<uint8_t[]> rgb(new (std::nothrow) uint8_t[frames * 768]);
    if (!rgb) return send(500, "text/plain", "Not enough free memory. Try again in a moment.");
    if (hexInto(hex, rgb.get()) < 0) return send(400, "text/plain", "That drawing arrived damaged. Try again.");
    int s = artSave(web.arg("slot").toInt(), artName().c_str(), web.arg("ms").toInt(), frames, rgb.get());
    if (s < 0) return send(507, "text/plain", "There's no room for more. Delete a drawing first.");
    return send(200, "application/json", "{\"slot\":" + String(s) + "}");
  }
  ArtHead h;
  if (web.hasArg("slot")) {
    int s = web.arg("slot").toInt();
    std::unique_ptr<uint8_t[]> rgb(new (std::nothrow) uint8_t[ART_FRAMES * 768]);
    if (!rgb || !artHead(s, h) || !artRead(s, rgb.get(), h.frames)) return send(404, "text/plain", "That drawing isn't here any more.");
    web.sendHeader("Cache-Control", "no-store");
    return web.send_P(200, "application/octet-stream", (const char*)rgb.get(), (artIsClip(s) ? 1 : h.frames) * 768);
  }
  String o = "{\"room\":" + String(artReady() ? ART_DRAWINGS : 0) + ",\"clips\":" + String(artReady() ? ART_CLIPS : 0) + ",\"list\":[";
  bool first = true;
  for (int i = 0; i < ART_SLOTS; i++) if (artHead(i, h)) { o += String(first ? "" : ",") + "{\"slot\":" + i + ",\"name\":" + json(h.name) + ",\"frames\":" + h.frames + ",\"ms\":" + h.ms + (artIsClip(i) ? ",\"clip\":true}" : "}"); first = false; }
  send(200, "application/json", o + "]}");
}
static void apiPlan() {
  if (web.method() == HTTP_POST) {
    if (web.header("X-Lightbox") != "1") return send(403, "text/plain", "Open the lightbox page to do that.");
    if (web.hasArg("standard")) plan.standard();
    else if (!plan.read(web.arg("items").c_str())) return send(400, "text/plain", "Every line needs its own start time, and there can be 1 to 10 lines.");
    light.plan = true;
    planChanged(); lightChanged();
  }
  String o = "[";
  for (int i = 0; i < plan.count; i++) o += String(i ? "," : "") + "[" + plan.item[i].start + "," + plan.item[i].scene + "," + plan.item[i].bright + "]";
  send(200, "application/json", o + "]");
}
static void apiWeather() {
  if (web.method() == HTTP_POST) {
    if (web.header("X-Lightbox") != "1") return send(403, "text/plain", "Open the lightbox page to do that.");
    if (web.hasArg("contact") && !weatherSetContact(web.arg("contact"))) return send(400, "text/plain", "That contact won't work. Use a plain email address, or leave it empty.");
    if (web.hasArg("lat") && !weatherMove(web.arg("lat").toFloat(), web.arg("lon").toFloat())) return send(400, "text/plain", "That doesn't look like a place in the United States. Longitude is usually a minus number.");
  }
  auto w = std::make_unique<Weather>(weatherNow());
  float la, lo; weatherPlace(la, lo);
  String o = "{\"ok\":" + String(w->nowOk ? "true" : "false") + ",\"temp\":" + String((int)lroundf(w->tempF)) + ",\"text\":" + json(w->text) + ",\"humidity\":" + String(w->humidity)
    + ",\"wind\":" + String(w->windMph) + ",\"place\":" + json(w->place) + ",\"station\":" + json(w->station) + ",\"problem\":" + json(w->problem)
    + ",\"lat\":" + String(la, 4) + ",\"lon\":" + String(lo, 4) + ",\"contact\":" + json(weatherContact()) + ",\"days\":[";
  for (int i = 0; i < w->periods; i++) { const Period& p = w->period[i]; o += String(i ? "," : "") + "[" + json(p.name) + "," + String(p.temp) + "," + json(p.text) + "," + String(p.rain) + "]"; }
  o += "],\"alerts\":[";
  bool first = true;
  for (int i = 0; i < w->alerts; i++) if (!w->alert[i].ends || w->alert[i].ends > time(nullptr)) { o += String(first ? "" : ",") + json(w->alert[i].event); first = false; }
  send(200, "application/json", o + "]}");
}

void webBegin() {
  Serial.printf("Web page ready (%s)\n", MARK);          // using MARK here keeps it in the file
  static const char* headers[] = {"X-Lightbox", "X-Lightbox-Password", "X-Upload", "X-At", "X-Total"};
  web.collectHeaders(headers, 5);
  web.on("/", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-store");
    web.send_P(200, "text/html", netFromSetup() ? PAGE_SETUP : PAGE_HOME);
  });
  web.on("/pong", HTTP_GET, [] { web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html", PAGE_PONG); });
  web.on("/api/status", HTTP_GET, apiStatus);
  web.on("/api/networks", HTTP_GET, apiNetworks);
  web.on("/api/wifi", HTTP_POST, apiWifi);
  web.on("/api/join", HTTP_GET, apiJoin);
  web.on("/api/light", HTTP_POST, apiLight);
  web.on("/draw", HTTP_GET, [] { web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html", PAGE_DRAW); });
  web.on("/api/art", apiArt);
  web.on("/api/history", HTTP_GET, [] { send(200, "application/json", historyJson()); });
  web.on("/api/plan", apiPlan);
  web.on("/api/weather", apiWeather);
  web.on("/api/restart", HTTP_POST, apiRestart);
  web.on("/api/update", HTTP_POST, pieceDone, pieceData);
  web.onNotFound([] {
    if (!netFromSetup()) return send(404, "text/plain", "Not found");
    web.sendHeader("Location", "http://192.168.4.1/");    // makes phones pop up the setup page
    send(302, "text/plain", "");
  });
  web.begin();
}

void webTick() {
  if (clip && millis() - clipAt > 30000) clipDrop();     // it stopped arriving
  web.handleClient();
  if (upOpen && millis() - upAt > 120000) { historyAdd("Update stopped arriving at %d%%", (int)(100.0 * upNext / max((size_t)1, upTotal))); upStop(); }
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
}
