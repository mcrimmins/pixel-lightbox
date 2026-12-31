#include "weather.h"
#include "config.h"
#include "net.h"
#include "matrix.h"
#include "game.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <memory>

static Weather wx = {};                                   // dewF is only read while nowOk
static SemaphoreHandle_t gate = xSemaphoreCreateMutex();
static float lat = HOME_LAT, lon = HOME_LON;
static char contact[64] = "";
static volatile bool moved = false;
struct Hold { Hold() { xSemaphoreTake(gate, portMAX_DELAY); } ~Hold() { xSemaphoreGive(gate); } };

Weather weatherNow() { Hold h; return wx; }
void weatherPlace(float& a, float& b) { a = lat; b = lon; }
bool weatherMove(float a, float b) {
  if (!(a > 13 && a < 72) || !((b > -180 && b < -60) || (b > 144 && b < 180))) return false;     // the NWS covers the US only
  if (fabsf(a - lat) < 0.00005f && fabsf(b - lon) < 0.00005f) return true;
  {
    MatrixPause p;
    Preferences f;
    if (f.begin("weather", false)) { f.putFloat("lat", a); f.putFloat("lon", b); f.end(); }
  }
  lat = a; lon = b; moved = true;
  return true;
}
String weatherContact() { Hold h; return contact; }
bool weatherSetContact(const String& s) {
  if (s.length() >= sizeof contact) return false;
  for (size_t i = 0; i < s.length(); i++) if (s[i] <= ' ' || s[i] > '~' || strchr("()\"\\,", s[i])) return false;
  MatrixPause p;
  Preferences f;
  if (f.begin("weather", false)) { if (s.length()) f.putString("contact", s); else f.remove("contact"); f.end(); }
  Hold h;
  strlcpy(contact, s.c_str(), sizeof contact);
  return true;
}
static void problem(const char* s) { Hold h; strlcpy(wx.problem, s, sizeof wx.problem); if (*s) Serial.printf("Weather: %s\n", s); }

// Reads a web reply as it arrives, so even a very long one needs little memory.
struct Reply {
  NetworkClient& c; bool chunked; long left; uint32_t last;
  uint8_t buf[1024]; int have = 0, at = 0, again = -1;
  Reply(HTTPClient& h, NetworkClient& n) : c(n), chunked(h.header("Transfer-Encoding").equalsIgnoreCase("chunked")), left(chunked ? 0 : h.getSize()), last(millis()) {}
  int raw() {
    if (at < have) return buf[at++];
    int n;
    while ((n = c.available()) <= 0) { if (!c.connected() || millis() - last > 10000) return -1; vTaskDelay(pdMS_TO_TICKS(5)); }
    last = millis();
    have = c.read(buf, min(n, (int)sizeof buf)); at = 0;
    return have > 0 ? buf[at++] : (have = 0, -1);
  }
  void back(int b) { again = b; }                         // the next read() gives this one
  bool skipTo(const char* s) {                            // reads until just past s
    for (size_t n = 0; s[n]; ) { int b = read(); if (b < 0) return false; n = b == s[n] ? n + 1 : b == s[0]; }
    return true;
  }
  int read() {
    if (again >= 0) { int b = again; again = -1; return b; }
    if (chunked && left == 0) {
      char s[12]; size_t n = 0; int b;
      do { b = raw(); if (b < 0) return -1; } while (b == '\r' || b == '\n');
      for (; b != '\n'; b = raw()) { if (b < 0) return -1; if (n < sizeof s - 1) s[n++] = b; }
      s[n] = 0;
      left = strtol(s, nullptr, 16);
      if (left <= 0) { left = -2; return -1; }
    }
    if (left == 0 || left == -2) return -1;
    int b = raw();
    if (b >= 0 && left > 0) left--;
    return b;
  }
  size_t readBytes(char* to, size_t n) { size_t i = 0; for (int b; i < n && (b = read()) >= 0; i++) to[i] = b; return i; }
};

// Opens a page and hands the reply to `use`, which returns an error text or nullptr.
template <class F> static bool open(const String& url, F use) {
  char s[80];
  if (!url.startsWith(NWS_BASE "/")) { problem("Got an address that isn't the weather service"); return false; }
  if (ESP.getMaxAllocHeap() < 34000 || ESP.getFreeHeap() < 72000) { problem("Not enough free memory for a secure connection"); return false; }
  std::unique_ptr<NetworkClient> c;
  if (url.startsWith("https:")) { auto* t = new NetworkClientSecure; t->useBuiltinCACertBundle(); t->setHandshakeTimeout(15); c.reset(t); }
  else c.reset(new NetworkClient);
  HTTPClient http;
  static const char* keep[] = {"Transfer-Encoding"};
  String who = weatherContact();
  http.setReuse(false);
  http.setConnectTimeout(10000);
  http.setTimeout(15000);
  http.setUserAgent(String("(lightbox " FW_VERSION) + (who.length() ? ", " + who : String("")) + ")");
  if (!http.begin(*c, url)) { problem("Could not start a request"); return false; }
  http.collectHeaders(keep, 1);
  http.addHeader("Accept", "application/geo+json");
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    Reply r(http, *c);
    const char* e = use(r);
    ok = !e;
    if (e) { snprintf(s, sizeof s, "Could not read the reply (%s)", e); problem(s); }
  } else {
    if (code > 0) snprintf(s, sizeof s, "The weather service answered with error %d", code);
    else snprintf(s, sizeof s, "Can't reach the weather service (%s)", HTTPClient::errorToString(code).c_str());
    problem(s);
  }
  http.end();
  return ok;
}

static bool get(const String& url, const JsonDocument& want, JsonDocument& out) {
  return open(url, [&](Reply& r) -> const char* {
    DeserializationError e = deserializeJson(out, r, DeserializationOption::Filter(want), DeserializationOption::NestingLimit(20));
    return e ? e.c_str() : nullptr;
  });
}

static String forecastUrl, hourlyUrl;
static char stations[6][8];
static int stationCount = 0, station = 0;

static bool findPlace() {
  char a[16], b[16];
  auto trim = [](char* s, size_t n, float v) { snprintf(s, n, "%.4f", v); char* e = s + strlen(s) - 1; while (*e == '0') *e-- = 0; if (*e == '.') *e = 0; };
  trim(a, sizeof a, lat); trim(b, sizeof b, lon);         // the service insists on no spare zeros
  JsonDocument want, d;
  want["properties"]["forecast"] = true;
  want["properties"]["forecastHourly"] = true;
  want["properties"]["observationStations"] = true;
  want["properties"]["relativeLocation"]["properties"] = true;
  if (!get(String(NWS_BASE "/points/") + a + "," + b, want, d)) return false;
  forecastUrl = d["properties"]["forecast"] | "";
  hourlyUrl = d["properties"]["forecastHourly"] | "";
  String list = d["properties"]["observationStations"] | "";
  JsonObject near = d["properties"]["relativeLocation"]["properties"];
  { Hold h; snprintf(wx.place, sizeof wx.place, "%s, %s", near["city"] | "?", near["state"] | "?"); }
  JsonDocument want2, d2;
  want2["features"][0]["properties"]["stationIdentifier"] = true;
  if (!forecastUrl.length() || !get(list + "?limit=6", want2, d2)) return false;
  stationCount = 0; station = 0;
  for (JsonObject f : d2["features"].as<JsonArray>()) {
    if (stationCount >= 6) break;
    strlcpy(stations[stationCount++], f["properties"]["stationIdentifier"] | "", sizeof stations[0]);
  }
  if (!stationCount) problem("No weather station found near there");
  return stationCount > 0;
}

static bool getNow() {                                    // tries nearby stations until one has a fresh temperature
  JsonDocument want;
  JsonObject p = want["properties"].to<JsonObject>();
  for (const char* k : {"timestamp", "textDescription"}) p[k] = true;
  for (const char* k : {"temperature", "dewpoint", "relativeHumidity", "windSpeed"}) p[k]["value"] = true;
  for (int n = 0; n < stationCount; n++) {
    int i = (station + n) % stationCount;
    JsonDocument d;
    if (!get(String(NWS_BASE "/stations/") + stations[i] + "/observations/latest", want, d)) { if (!netOnline()) return false; continue; }
    JsonObject o = d["properties"];
    time_t at = isoTime(o["timestamp"] | ""), now = time(nullptr);
    if (o["temperature"]["value"].isNull() || now - at > 2 * 3600) continue;
    Hold h;
    station = i;
    wx.nowOk = true;
    wx.tempF = o["temperature"]["value"].as<float>() * 1.8f + 32;
    wx.dewF = o["dewpoint"]["value"].isNull() ? -999 : (int)lroundf(o["dewpoint"]["value"].as<float>() * 1.8f + 32);
    wx.humidity = o["relativeHumidity"]["value"].isNull() ? -1 : (int)lroundf(o["relativeHumidity"]["value"].as<float>());
    wx.windMph = o["windSpeed"]["value"].isNull() ? -1 : (int)lroundf(o["windSpeed"]["value"].as<float>() * 0.6214f);
    strlcpy(wx.text, o["textDescription"] | "", sizeof wx.text);
    if (*wx.text) wx.sky = skyFrom(wx.text);
    else if (wx.periods) { strlcpy(wx.text, wx.period[0].text, sizeof wx.text); wx.sky = wx.period[0].sky; }
    strlcpy(wx.station, stations[i], sizeof wx.station);
    return true;
  }
  problem("No nearby station has a fresh reading");
  return false;
}
static bool getForecast() {
  JsonDocument want, d;
  JsonObject p = want["properties"]["periods"][0].to<JsonObject>();
  for (const char* k : {"name", "isDaytime", "temperature", "temperatureUnit", "shortForecast", "endTime"}) p[k] = true;
  p["probabilityOfPrecipitation"]["value"] = true;
  if (!get(forecastUrl, want, d)) return false;
  Period list[4] = {}; int n = 0;
  time_t now = time(nullptr);
  JsonArray all = d["properties"]["periods"];
  for (JsonObject o : all) {
    time_t end = isoTime(o["endTime"] | "");
    if (end && end <= now) continue;                      // already over
    Period& q = list[n];
    strlcpy(q.name, o["name"] | "", sizeof q.name);
    strlcpy(q.text, o["shortForecast"] | "", sizeof q.text);
    q.temp = o["temperature"] | 0;
    if (String(o["temperatureUnit"] | "F") == "C") q.temp = (int)lroundf(q.temp * 1.8f + 32);
    q.rain = o["probabilityOfPrecipitation"]["value"] | 0;
    q.day = o["isDaytime"] | true;
    q.sky = skyFrom(q.text);
    if (++n == 4) break;
  }
  if (!n) { problem("The forecast was empty"); return false; }
  Hold h;
  memcpy(wx.period, list, sizeof list);
  wx.periods = n;
  wx.night = !list[0].day;
  return true;
}
static bool getHours() {                                  // the reply holds a week, so read one hour at a time and stop after a day
  Hour list[24]; int n = 0; time_t start = 0;
  bool ok = open(hourlyUrl, [&](Reply& r) -> const char* {
    JsonDocument want, d;
    for (const char* k : {"startTime", "temperature", "temperatureUnit"}) want[k] = true;
    want["probabilityOfPrecipitation"]["value"] = true;
    if (!r.skipTo("\"periods\"")) return "no hours in it";
    while (n < 24) {
      int b;
      do b = r.read(); while (b >= 0 && b != '{' && b != ']');
      if (b == ']') break;
      if (b < 0) return "it ended early";
      r.back(b);
      DeserializationError e = deserializeJson(d, r, DeserializationOption::Filter(want), DeserializationOption::NestingLimit(20));
      if (e) return e.c_str();
      time_t at = isoTime(d["startTime"] | "");
      if (!at || d["temperature"].isNull() || (n && at != start + n * 3600)) { if (n) break; continue; }       // a gap: keep what came before it
      if (!n) start = at;
      float f = d["temperature"].as<float>();
      if (String(d["temperatureUnit"] | "F") == "C") f = f * 1.8f + 32;
      list[n].temp = constrain((int)lroundf(f), -99, 127);
      list[n++].rain = constrain(d["probabilityOfPrecipitation"]["value"] | 0, 0, 100);
    }
    return n ? nullptr : "no hours in it";
  });
  if (!ok) return false;
  Hold h;
  memcpy(wx.hour, list, sizeof list);
  wx.hours = n; wx.hourStart = start;
  return true;
}
static bool getAlerts() {
  JsonDocument want, d;
  JsonObject p = want["features"][0]["properties"].to<JsonObject>();
  for (const char* k : {"event", "severity", "status", "messageType", "ends", "expires"}) p[k] = true;
  if (!get(String(NWS_BASE "/alerts/active?point=") + String(lat, 4) + "," + String(lon, 4), want, d)) return false;
  Alert list[4] = {}; int n = 0;
  for (JsonObject f : d["features"].as<JsonArray>()) {    // keeps the four most serious, worst first
    JsonObject o = f["properties"];
    String sev = o["severity"] | "";
    if (String(o["status"] | "") != "Actual" || String(o["messageType"] | "") == "Cancel") continue;
    Alert a = {};
    a.severity = sev == "Extreme" ? SEV_EXTREME : sev == "Severe" ? SEV_SEVERE : sev == "Moderate" ? SEV_MODERATE : SEV_MINOR;
    strlcpy(a.event, o["event"] | "Weather alert", sizeof a.event);
    a.ends = isoTime(o["ends"] | (o["expires"] | ""));
    if (n == 4 && list[3].severity >= a.severity) continue;
    int at = n < 4 ? n++ : 3;
    for (; at > 0 && list[at - 1].severity < a.severity; at--) list[at] = list[at - 1];
    list[at] = a;
  }
  Hold h;
  memcpy(wx.alert, list, sizeof list);
  wx.alerts = n;
  return true;
}

static void task(void*) {
  struct Job { bool (*run)(); uint32_t every, retry, due, good, stale; };
  // All in milliseconds. Anything older than `stale` is not shown any more.
  Job jobs[] = {{getForecast, 3600000, 120000, 0, 0, 12 * 3600000}, {getNow, 600000, 120000, 0, 0, 9000000}, {getAlerts, 180000, 60000, 0, 0, 3600000}, {getHours, 1800000, 180000, 0, 0, 6 * 3600000}};
  bool placed = false; uint32_t placeDue = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(500));
    uint32_t now = millis();
    if (moved) { moved = false; placed = false; placeDue = now; Hold h; wx = Weather(); }
    if (!netOnline() || matrixUpdating() || gameRunning()) continue;      // leave the Wi-Fi to the players
    if (time(nullptr) < 1700000000) continue;             // certificates can't be checked until the clock is set
    if (!placed) {
      if ((int32_t)(now - placeDue) < 0) continue;
      placed = findPlace();
      placeDue = millis() + 60000;
      for (auto& j : jobs) { j.due = millis(); j.good = 0; }
      continue;
    }
    bool did = false, ok = true;
    for (int i = 0; i < 4; i++) {
      Job& j = jobs[i];
      if ((int32_t)(now - j.due) >= 0 && !did) {
        did = true;
        ok = j.run();
        if (ok) j.good = max(1UL, millis());
        j.due = millis() + (ok ? j.every : j.retry);
      }
      if (j.good && millis() - j.good > j.stale) {
        Hold h; j.good = 0;
        if (i == 0) wx.periods = 0; else if (i == 1) wx.nowOk = false; else if (i == 2) wx.alerts = 0; else wx.hours = 0;
      }
    }
    if (did && ok) { bool all = true; for (auto& j : jobs) all &= j.good != 0; if (all) problem(""); }
  }
}
void weatherBegin() {
  Preferences p;
  if (p.begin("weather", true)) { lat = p.getFloat("lat", lat); lon = p.getFloat("lon", lon); p.getString("contact", contact, sizeof contact); p.end(); }
  xTaskCreatePinnedToCore(task, "weather", 12288, nullptr, 1, nullptr, 0);
}
