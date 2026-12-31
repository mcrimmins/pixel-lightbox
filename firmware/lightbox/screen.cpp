#include "screen.h"
#include "config.h"
#include "net.h"
#include "trial.h"
#include "sensors.h"
#include "matrix.h"
#include "game.h"
#include "weather.h"
#include <U8g2lib.h>
#include <Wire.h>
#include <WiFi.h>
#include <time.h>

static U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);
static uint32_t holdUntil = 0;

void screenBegin() {
  oled.setBusClock(I2C_HZ);
  oled.begin();
  oled.setContrast(OLED_CONTRAST);
  Wire.setTimeOut(30);
  screenMessage("Lightbox", FW_VERSION);
  holdUntil = 0;
}

static void centre(int y, const char* s) { oled.drawStr((128 - oled.getStrWidth(s)) / 2, y, s); }

// This screen is yellow for rows 0-15 and blue below, with a gap between. Nothing may cross that line.
static void title(const char* t, int dx = 0, int dy = 0) {
  oled.setFont(u8g2_font_helvB08_tr);
  oled.drawStr(4 + dx, 11 + dy, t);
}
void screenMessage(const char* a, const char* b) {
  oled.clearBuffer();
  title("Lightbox");
  oled.setFont(u8g2_font_helvB10_tr); centre(37, a);
  oled.setFont(u8g2_font_6x10_tr);    centre(55, b);
  oled.sendBuffer();
  holdUntil = millis() + 3000;
}

void screenUpdate(int pc) {
  char s[16];
  pc = constrain(pc, 0, 100);
  snprintf(s, sizeof s, "%d%%", pc);
  oled.clearBuffer();
  title("Updating, wait");
  oled.drawFrame(4, 24, 120, 14);
  oled.drawBox(6, 26, 116 * pc / 100, 10);
  oled.setFont(u8g2_font_helvB10_tr); centre(56, s);
  oled.sendBuffer();
  holdUntil = millis() + 15000;                          // stays up between pieces
}


static void setupScreen() {
  title("Join this Wi-Fi:");
  oled.setFont(u8g2_font_helvB10_tr); oled.drawStr(4, 29, SETUP_SSID);
  oled.setFont(u8g2_font_6x10_tr);    oled.drawStr(4, 44, "Pass");
  oled.setFont(u8g2_font_helvB12_tr); oled.drawStr(34, 46, netSetupPassword().c_str());
  oled.setFont(u8g2_font_6x10_tr);    oled.drawStr(4, 60, "http://192.168.4.1");
}

static void clockScreen() {
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  int dx = lt.tm_min % 5, dy = (lt.tm_min / 5) % 3;       // drift a little so nothing burns in
  bool set = lt.tm_year > 125;
  char a[12] = "--:--", b[24] = "Setting the clock", c[40];
  if (set) {
    int h = lt.tm_hour % 12; if (!h) h = 12;
    snprintf(a, sizeof a, "%d:%02d", h, lt.tm_min);
    strftime(b, sizeof b, "%a %b %d", &lt);
  }
  title(b, dx, dy);
  if (set && sensors().tempOk) {
    char f[10];
    snprintf(f, sizeof f, "%.0f\xb0" "F", sensors().tempF);
    oled.setFont(u8g2_font_helvB08_tf);
    oled.drawStr(120 - oled.getStrWidth(f) + dx, 11 + dy, f);
  }
  oled.setFont(u8g2_font_logisoso28_tn);
  int w = oled.getStrWidth(a);
  oled.drawStr(4 + dx, 47 + dy, a);
  oled.setFont(u8g2_font_helvB08_tr);
  if (set) oled.drawStr(8 + dx + w, 47 + dy, lt.tm_hour < 12 ? "AM" : "PM");
  oled.setFont(u8g2_font_6x10_tr);
  if (matrixHeat() == HEAT_OFF)      snprintf(c, sizeof c, "TOO HOT, matrix off");
  else if (matrixHeat() == HEAT_DIM) snprintf(c, sizeof c, "Warm, matrix dimmed");
  else if (!netOnline())       snprintf(c, sizeof c, "No Wi-Fi, retrying");
  else if (trialRunning())     snprintf(c, sizeof c, "On trial, 1 minute");
  else if ((millis() / 8000) % 2) snprintf(c, sizeof c, "%s.local", HOST_NAME);
  else                         snprintf(c, sizeof c, "%s", WiFi.localIP().toString().c_str());
  oled.drawStr(4 + dx, 60 + dy, c);
}

static void line(int y, int dx, const char* name, const char* value) {
  oled.setFont(u8g2_font_6x10_tr);  oled.drawStr(4 + dx, y, name);
  oled.setFont(u8g2_font_helvB14_tf); oled.drawStr(121 - oled.getStrWidth(value) + dx, y, value);
}
static void sensorScreen() {
  const Readings& r = sensors();
  int dx = (millis() / 60000) % 5;
  char t[16] = "--", l[16] = "--", s[16] = "--";
  if (r.tempOk)  snprintf(t, sizeof t, "%.1f\xb0" "F", r.tempF);
  if (r.luxOk)   snprintf(l, sizeof l, r.lux < 10 ? "%.1f lx" : "%.0f lx", r.lux);
  if (r.soundOk) snprintf(s, sizeof s, "%.0f dB", r.soundDb);
  title("Temp", dx, 1);
  oled.setFont(u8g2_font_helvB12_tf); oled.drawStr(121 - oled.getStrWidth(t) + dx, 14, t);
  line(36, dx, "Light", l);
  line(57, dx, "Sound", s);
  if (r.soundOk) {                                        // 30 to 100 dB
    int w = constrain((int)((r.soundDb - 30) * 118 / 70), 0, 118);
    oled.drawBox(4 + dx, 61, w, 3);
  }
}
static void weatherScreen() {
  Weather w = weatherNow();
  int dx = (millis() / 60000) % 5, hi = wxHigh(w), lo = wxLow(w), a = wxWorst(w, time(nullptr));
  char s[40] = "--";
  title("Outside", dx, 1);
  if (w.nowOk) snprintf(s, sizeof s, "%.0f\xb0" "F", w.tempF);
  oled.setFont(u8g2_font_helvB12_tf); oled.drawStr(121 - oled.getStrWidth(s) + dx, 14, s);
  auto fit = [dx](int y, const char* t) {                 // long words get cut to the screen's width
    char b[32]; strlcpy(b, t, sizeof b);
    while (*b && oled.getStrWidth(b) > 119) b[strlen(b) - 1] = 0;
    oled.drawStr(4 + dx, y, b);
  };
  oled.setFont(u8g2_font_helvB08_tf);
  fit(29, w.nowOk ? w.text : *w.problem ? "No weather yet" : "Getting weather");
  if (hi >= 0 && lo >= 0) {                               // in the order they will happen
    oled.setFont(u8g2_font_helvB12_tf);
    snprintf(s, sizeof s, hi < lo ? "Hi %d  Lo %d" : "Lo %d  Hi %d", w.period[min(hi, lo)].temp, w.period[max(hi, lo)].temp);
    fit(46, s);
  }
  oled.setFont(u8g2_font_6x10_tr);
  if (a >= 0) fit(61, w.alert[a].event);
  else fit(61, w.place);
}
static void systemScreen() {
  int dx = (millis() / 60000) % 5;
  uint32_t m = (uint32_t)(esp_timer_get_time() / 60000000);
  char s[28];
  snprintf(s, sizeof s, "Lightbox %s", FW_VERSION);
  title(s, dx);
  oled.setFont(u8g2_font_6x10_tr);
  if (netOnline()) snprintf(s, sizeof s, "Wi-Fi %d dBm", (int)WiFi.RSSI()); else snprintf(s, sizeof s, "Wi-Fi off");
  oled.drawStr(4 + dx, 27, s);
  snprintf(s, sizeof s, "%s", netOnline() ? WiFi.localIP().toString().c_str() : "No address"); oled.drawStr(4 + dx, 38, s);
  snprintf(s, sizeof s, "Up %lud %luh %lum", (unsigned long)(m / 1440), (unsigned long)(m / 60 % 24), (unsigned long)(m % 60)); oled.drawStr(4 + dx, 49, s);
  snprintf(s, sizeof s, "Memory %lu KB", (unsigned long)(ESP.getFreeHeap() / 1024)); oled.drawStr(4 + dx, 60, s);
}

// If the screen stops answering, free the wires and start it again.
static bool screenAlive() {
  static uint32_t triedAt = 0;
  Wire.beginTransmission((uint8_t)OLED_ADDR);
  if (Wire.endTransmission() == 0) return true;
  if (triedAt && millis() - triedAt < 10000) return false;
  triedAt = millis();
  Serial.println("Small screen is not answering, restarting it");
  Wire.end();
  pinMode(PIN_SDA, INPUT_PULLUP);
  pinMode(PIN_SCL, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9; i++) { digitalWrite(PIN_SCL, LOW); delayMicroseconds(10); digitalWrite(PIN_SCL, HIGH); delayMicroseconds(10); }
  oled.setBusClock(I2C_HZ);
  oled.begin();
  oled.setContrast(OLED_CONTRAST);
  Wire.setTimeOut(30);
  return true;
}

static void brightScreen() {
  char s[16];
  title("Brightness");
  oled.setFont(u8g2_font_helvB18_tr);
  if (lightShowing()) snprintf(s, sizeof s, "%d%%", light.bright); else snprintf(s, sizeof s, "Off");
  centre(43, s);
  oled.drawFrame(4, 52, 120, 10);
  if (lightShowing()) oled.drawBox(6, 54, 116 * light.bright / 100, 6);
}

// Turn the knob: matrix brightness. Press: next page on this screen. Press twice: a quick look at the weather.
// Hold: matrix off or on.
// Left alone, the clock, weather and sensor pages take turns.
enum { PAGE_CLOCK, PAGE_WEATHER, PAGE_SENSORS, PAGE_SYSTEM, PAGES };
static uint8_t page = PAGE_CLOCK;
static uint32_t brightAt = 0;
static bool brightUp = false;
static bool pageTick(uint32_t now) {                      // true when there is something new to show
  static uint32_t since = 0;
  static bool chosen = false;
  int turn = knobTurned(), button = knobButton();
  if (button == KNOB_HOLD && gameRunning()) { GameLock l; l.g.end(); return false; }     // a long hold ends Pong
  if (turn || button == KNOB_HOLD) {
    if (button == KNOB_HOLD) lightTurn(!lightShowing());
    else if (!lightShowing()) { if (turn > 0) lightTurn(true); }              // the first click up just switches it on
    else light.bright = constrain(light.bright + turn * KNOB_STEP, KNOB_STEP, 100);
    lightChanged();
    brightUp = true; brightAt = now;
    return true;
  }
  if (button == KNOB_DOUBLE) {                            // a quick look at the weather, here and on the matrix
    if (!gameRunning()) matrixPeek();
    page = PAGE_WEATHER; brightUp = false; chosen = true; since = now - PAGE_KNOB_MS + PEEK_MS;
    return true;
  }
  if (button == KNOB_PRESS) {
    if (!brightUp) page = (page + 1) % PAGES;
    brightUp = false; chosen = true; since = now;
    return true;
  }
  if (brightUp) {
    if (now - brightAt < BRIGHT_SHOW_MS) return false;
    brightUp = false; since = now;
    return true;
  }
  uint32_t stay = chosen ? PAGE_KNOB_MS : page == PAGE_WEATHER ? PAGE_WEATHER_MS : page == PAGE_SENSORS ? PAGE_SENSORS_MS : PAGE_CLOCK_MS;
  if (now - since < stay) return false;
  page = chosen || page >= PAGE_SENSORS ? PAGE_CLOCK : page + 1;
  if (page == PAGE_WEATHER && !weatherNow().nowOk) page = PAGE_SENSORS;
  chosen = false; since = now;
  return true;
}

void screenTick() {
  static uint32_t at = 0;
  static uint32_t bootAt = 0;
  static uint8_t lastKind = 255;
  uint32_t now = millis();
  bool turned = pageTick(now);
  if ((int32_t)(now - holdUntil) < 0 || (!turned && now - at < 1000)) return;
  at = now;

  bool boot = digitalRead(PIN_BOOT) == LOW;
  if (!boot) bootAt = 0; else if (!bootAt) bootAt = now;
  bool joining = netJoinState() == JOIN_TRYING;
  uint8_t kind = boot ? 0 : joining ? 1 : (netSetupOpen() && !netOnline()) ? 2 : 3;
  if (kind == 2 && lastKind == 2) return;                 // the setup screen never changes
  lastKind = kind;
  if (!screenAlive()) { lastKind = 255; return; }

  oled.clearBuffer();
  if (kind == 0) {
    char s[24];
    int left = (int)(FORGET_HOLD / 1000) - (int)((now - bootAt) / 1000);
    snprintf(s, sizeof s, "Keep holding: %d", max(left, 0));
    title("BOOT button");
    oled.setFont(u8g2_font_helvB10_tr); centre(37, "Forget Wi-Fi?");
    oled.setFont(u8g2_font_6x10_tr);    centre(55, s);
  } else if (kind == 1) {
    title("Wi-Fi");
    oled.setFont(u8g2_font_helvB10_tr); centre(37, "Connecting");
    oled.setFont(u8g2_font_6x10_tr);    centre(55, "Up to 30 seconds");
  } else if (kind == 2) setupScreen();
  else if (brightUp) brightScreen();
  else if (page == PAGE_WEATHER) weatherScreen();
  else if (page == PAGE_SENSORS) sensorScreen();
  else if (page == PAGE_SYSTEM) systemScreen();
  else clockScreen();
  oled.sendBuffer();
}
