#include "net.h"
#include "history.h"
#include "trial.h"
#include "config.h"
#include "web.h"
#include "screen.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_random.h>

static Preferences prefs;
static DNSServer dns;
static String ssid, pass, admin, apPass;
static String trySsid, tryPass, joinError;
static JoinState join = JOIN_IDLE;
static uint32_t joinAt = 0, lostAt = 0, retryAt = 0, closeAt = 0;
static bool setupOpen = false, mdnsUp = false, wasOnline = false;

static void saveString(const char* key, const String& v) {
  prefs.begin("lightbox", false);
  if (v.length()) prefs.putString(key, v); else prefs.remove(key);
  prefs.end();
}

static volatile uint8_t lostWhy = 1;                      // the last reason the radio gave

static void openSetup() {
  if (setupOpen) return;
  Serial.println("Setup network: opening");
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  if (!WiFi.softAP(SETUP_SSID, apPass)) { Serial.println("Setup network: FAILED"); return; }
  dns.start(53, "*", IPAddress(192, 168, 4, 1));
  setupOpen = true;
  WiFi.scanNetworks(true);
}
static void closeSetup() {
  if (!setupOpen) return;
  Serial.println("Setup network: closing");
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  setupOpen = false;
}

void netBegin() {
  prefs.begin("lightbox", false);
  ssid   = prefs.getString("ssid", "");
  pass   = prefs.getString("pass", "");
  admin  = prefs.getString("admin", "");
  apPass = prefs.getString("appass", "");
  if (apPass.length() != 8) {                             // 8 digits, made once, shown on the small screen
    apPass = "";
    for (int i = 0; i < 8; i++) apPass += char('0' + esp_random() % 10);
    prefs.putString("appass", apPass);
  }
  prefs.end();

  WiFi.persistent(false);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t i) { if (i.wifi_sta_disconnected.reason != WIFI_REASON_ASSOC_LEAVE) lostWhy = i.wifi_sta_disconnected.reason; }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.setHostname(HOST_NAME);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                                   // always plugged in, so answer quickly
  WiFi.setAutoReconnect(false);                           // netTick() does the retrying
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);              // with several access points, pick the strongest
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  lostAt = millis();
  if (ssid.length()) {
    Serial.printf("Wi-Fi: joining %s\n", ssid.c_str());
    WiFi.begin(ssid.c_str(), pass.c_str());
    retryAt = millis();
  } else openSetup();
}

// Starts the radio over. Trying again isn't always enough: it can get stuck until it has been switched off.
static void resetRadio() {
  Serial.println("Wi-Fi: resetting the radio");
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  delay(150);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
}

void netTryJoin(const String& s, const String& p) {
  trySsid = s; tryPass = p; joinError = "";
  join = JOIN_TRYING;
  joinAt = millis() + 800;                                // let the web reply go out first
}

static void tickJoin(uint32_t now) {
  static bool started = false;
  static uint32_t startedAt = 0;
  if (!started) {
    if ((int32_t)(now - joinAt) < 0) return;
    Serial.printf("Wi-Fi: trying %s\n", trySsid.c_str());
    WiFi.scanDelete();
    WiFi.disconnect();
    WiFi.begin(trySsid.c_str(), tryPass.length() ? tryPass.c_str() : nullptr);
    started = true; startedAt = now;
    return;
  }
  if (now - startedAt < 1500) return;                     // ignore the status of the previous network
  if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == trySsid) {
    ssid = trySsid; pass = tryPass;
    saveString("ssid", ssid); saveString("pass", pass);
    join = JOIN_OK; started = false;
    closeAt = now + 45000;                                // time for the phone to show the new address
    if (!closeAt) closeAt = 1;
  } else if (now - startedAt > JOIN_TIMEOUT) {
    joinError = WiFi.status() == WL_NO_SSID_AVAIL
      ? "That network was not found. It must be 2.4 GHz."
      : "Could not join. Check the Wi-Fi password.";
    Serial.printf("Wi-Fi: %s\n", joinError.c_str());
    WiFi.disconnect();
    join = JOIN_FAILED; started = false;
    retryAt = now;
    WiFi.scanNetworks(true);
  }
}

static void tickBootButton(uint32_t now) {
  static uint32_t downAt = 0;
  if (digitalRead(PIN_BOOT) == HIGH) { downAt = 0; return; }
  if (!downAt) downAt = now ? now : 1;
  if (now - downAt > FORGET_HOLD) netForget();
}

void netTick() {
  uint32_t now = millis();
  tickBootButton(now);
  if (setupOpen) dns.processNextRequest();
  if (join == JOIN_TRYING) { tickJoin(now); return; }

  if (netOnline()) {
    if (!wasOnline) {
      wasOnline = true;
      WiFi.setSleep(false);                               // again, in case changing modes turned it back on
      Serial.printf("Wi-Fi: online at http://%s  (http://%s.local)\n", WiFi.localIP().toString().c_str(), HOST_NAME);
      if (mdnsUp) MDNS.end();
      mdnsUp = MDNS.begin(HOST_NAME);
      if (millis() - lostAt > 15000) historyAdd("Wi-Fi back after %u s, %d dBm", (unsigned)((millis() - lostAt) / 1000), (int)WiFi.RSSI());
      if (mdnsUp) MDNS.addService("http", "tcp", 80);
    }
    if (setupOpen && (closeAt == 0 || (int32_t)(now - closeAt) >= 0)) {
      closeSetup(); closeAt = 0; join = JOIN_IDLE;
      wasOnline = false;                                  // announce lightbox.local again now the setup network is gone
    }
    return;
  }

  static bool everOnline = false;
  static int tries = 0;
  if (wasOnline) {
    wasOnline = false; everOnline = true; lostAt = now; tries = 0; retryAt = now - RETRY_EVERY + 2000;
    historyAdd("Wi-Fi lost: %s, %u KB free", WiFi.disconnectReasonName((wifi_err_reason_t)lostWhy), (unsigned)(ESP.getFreeHeap() / 1024));
  }
  if (!ssid.length()) return;
  // Retrying makes the setup network hop channels, so leave it alone while a phone is using it.
  bool phoneBusy = setupOpen && WiFi.softAPgetStationNum() > 0;
  // A restart during a trial would undo the update, and trial.cpp already takes care of that case.
  if (!phoneBusy && !trialRunning() && now - lostAt > (everOnline ? RESTART_AFTER : RESTART_AGAIN)) {
    historyAdd("Still no Wi-Fi (%s), restarting", WiFi.disconnectReasonName((wifi_err_reason_t)lostWhy));
    delay(100);
    ESP.restart();
  }
  if (!setupOpen && now - lostAt > SETUP_AFTER) { openSetup(); historyAdd("No Wi-Fi for 5 minutes, setup network opened"); }
  if (!phoneBusy && now - retryAt > RETRY_EVERY) {
    retryAt = now;
    if (++tries % 3 == 0 && !setupOpen) resetRadio();
    Serial.println("Wi-Fi: retrying");
    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), pass.length() ? pass.c_str() : nullptr);
  }
}

bool netOnline()        { return WiFi.status() == WL_CONNECTED; }
bool netHasSavedWifi()  { return ssid.length() > 0; }
bool netSetupOpen()     { return setupOpen; }
String netSetupPassword() { return apPass; }
String netSsid()        { return ssid; }
bool netFromSetup()     { return setupOpen && web.client().localIP() == WiFi.softAPIP(); }
JoinState netJoinState() { return join; }
String netJoinError()   { return joinError; }

void netForget() {
  Serial.println("Forgetting Wi-Fi and the update password");
  prefs.begin("lightbox", false);
  prefs.remove("ssid"); prefs.remove("pass"); prefs.remove("admin");
  prefs.end();
  screenMessage("Wi-Fi forgotten", "Let go of BOOT");
  uint32_t t = millis();                                  // restarting with BOOT held can block the start-up
  while (digitalRead(PIN_BOOT) == LOW && millis() - t < 15000) delay(20);
  delay(1000);
  ESP.restart();
}

bool adminIsSet() { return admin.length() > 0; }
void adminSet(const String& pw) { admin = pw; saveString("admin", admin); }
bool adminCheck(const String& pw) {
  static uint8_t wrong = 0;
  static uint32_t lockedAt = 0;
  if (wrong >= 5) {
    if (millis() - lockedAt < 60000) return false;
    wrong = 0;
  }
  bool same = admin.length() > 0 && pw.length() == admin.length();
  uint8_t diff = 0;
  for (size_t i = 0; same && i < pw.length(); i++) diff |= pw[i] ^ admin[i];
  if (same && diff == 0) { wrong = 0; return true; }
  if (++wrong >= 5) lockedAt = millis();
  return false;
}
