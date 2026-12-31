#include "config.h"
#include "matrix.h"
#include "sensors.h"
#include "game.h"
#include "weather.h"
#include "themes.h"
#include "art.h"
#include "history.h"
#include <Preferences.h>
#include <driver/rmt_tx.h>
#include <math.h>

LightSettings light;
Plan plan;
static Canvas shown = {};                                 // the last picture, for the web page
static SemaphoreHandle_t lock = nullptr;
static volatile int estMa = 0, levelPc = 0, updatePc = -1;
static volatile uint32_t updateAt = 0, testEnd = 0;
static volatile bool testing = false;
static volatile float room = 1;                           // 0.25 in the dark, 1 in a lit room
static Canvas draft = {};
static volatile uint32_t draftAt = 0;
static volatile uint32_t peekAt = 0;
static volatile int heat = HEAT_UNKNOWN;
static volatile float heatCap = 1;                        // 1 = no dimming, 0 = off
static uint32_t changedAt = 0;
static bool changed = false;

MatrixPause::MatrixPause()  { if (lock) xSemaphoreTakeRecursive(lock, portMAX_DELAY); }
MatrixPause::~MatrixPause() { if (lock) xSemaphoreGiveRecursive(lock); }

// ---------------- sending colours down the data wire ----------------
static rmt_channel_handle_t chan = nullptr;
static rmt_encoder_handle_t enc = nullptr;
static uint8_t wireData[768];

static bool wireBegin() {
  rmt_tx_channel_config_t c = {};
  c.gpio_num = (gpio_num_t)PIN_LED;
  c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 10000000;                             // 0.1 us steps
  c.mem_block_symbols = 512;                              // all of it: a long buffer rides out Wi-Fi interruptions
  c.trans_queue_depth = 1;
  if (rmt_new_tx_channel(&c, &chan) != ESP_OK) return false;
  rmt_bytes_encoder_config_t b = {};
  b.bit0.level0 = 1; b.bit0.duration0 = 4; b.bit0.level1 = 0; b.bit0.duration1 = 9;
  b.bit1.level0 = 1; b.bit1.duration0 = 8; b.bit1.level1 = 0; b.bit1.duration1 = 5;
  b.flags.msb_first = 1;
  return rmt_new_bytes_encoder(&b, &enc) == ESP_OK && rmt_enable(chan) == ESP_OK;
}
static void wireSend() {
  if (!enc) return;
  rmt_transmit_config_t t = {};
  t.flags.queue_nonblocking = 1;
  if (rmt_transmit(chan, enc, wireData, sizeof wireData, &t) == ESP_OK && rmt_tx_wait_all_done(chan, 50) == ESP_OK) return;
  rmt_disable(chan);                                      // stuck: start over with the next picture
  rmt_enable(chan);
}

// The strip runs down the first column, up the second, and so on.
static int wireIndex(int x, int y) {
  if (light.mirror) x = 15 - x;
  for (int i = 0; i < (light.turn & 3); i++) { int nx = 15 - y; y = x; x = nx; }
  return (x & 1) ? x * 16 + 15 - y : x * 16 + y;
}

// ---------------- brightness and power ----------------
static float curve[256];                                  // screen colour to real light

static void send(const Canvas& c, float level) {
  float sum = 0;
  for (const Rgb& p : c.px) sum += curve[p.r] + curve[p.g] + curve[p.b];
  float ma = sum * level * LED_CHANNEL_MA, room_ = (heat == HEAT_UNKNOWN ? LIMIT_START_MA : light.limitMa) - 256 * LED_IDLE_MA;
  if (ma > room_) { level *= room_ / ma; ma = room_; }
  int total = 0;
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    const Rgb& p = c.px[y * 16 + x];
    float v[3] = { curve[p.g] * level * 255, curve[p.r] * level * 255, curve[p.b] * level * 255 };   // wire order is green, red, blue
    float top = max(v[0], max(v[1], v[2]));
    uint8_t* o = wireData + 3 * wireIndex(x, y);
    for (int i = 0; i < 3; i++) {
      int q = (int)(v[i] + 0.5f);
      if (!q && top > 0 && top < 0.5f && v[i] == top && max(p.r, max(p.g, p.b)) > 100) q = 1;        // very dim, but not gone
      o[i] = q; total += q;
    }
  }
  estMa = (int)(256 * LED_IDLE_MA + total * LED_CHANNEL_MA / 255);
  wireSend();
}

// The mix goes through its animations in a random order, and repeats none until all have had a turn.
static volatile bool skip_ = false;
static int mixAt = -1;
void mixSkip() { skip_ = true; }
static int mixScene(uint32_t now) {
  static uint32_t since = 0, played = 0;
  uint32_t in = light.mix & MIX_ALL;
  if (!in) in = MIX_ALL;
  if (mixAt < 0 || skip_ || !(in >> mixAt & 1) || now - since >= light.mixSec * 1000UL) {
    skip_ = false; since = now;
    uint32_t left = in & ~played;
    if (!left) { played = 0; left = in; }
    if (mixAt >= 0 && (left & ~(1UL << mixAt))) left &= ~(1UL << mixAt);        // never the same one twice running
    int n = esp_random() % __builtin_popcount(left);
    for (mixAt = 0; !(left >> mixAt & 1) || n--; mixAt++) {}
    played |= 1UL << mixAt;
  }
  return MIX[mixAt];
}

static Today today(uint32_t now) {
  Today d;
  d.t = time(nullptr);
  localtime_r(&d.t, &d.local);
  weatherPlace(d.lat, d.lon);
  d.a = rgb(light.hour); d.b = rgb(light.minute);
  if (light.festive) themeColors(holidayOn(d.local), d.a, d.b);
  if (light.drift) { float h = (now % 600000) / 600000.0f; d.a = hue(h); d.b = hue(h + 0.4f); }      // once round in 10 minutes
  return d;
}
static void draw(Canvas& c, const Weather& w, uint32_t now) {
  Today d = today(now);
  const tm& lt = d.local;
  Rgb a = d.a, b = d.b;
  int scene = light.scene;
  if (scene == SC_MIX) scene = mixScene(now);
  if (scene == SC_TEMP) drawTimeTemp(c, lt, w.nowOk, w.tempF, a, b);          // outdoors: the sensor in the box only knows the box
  else if (scene == SC_BIG) drawBig(c, lt, a, b);
  else if (scene == SC_BARS || scene == SC_PULSE) drawSound(c, scene, soundNow(), now);
  else if (scene == SC_ART) drawArt(c, light.art, now);
  else if (scene == SC_SEASON) { int h = holidayOn(lt); drawTheme(c, h ? h : seasonOn(lt), now); }
  else if (scene >= SC_LAVA) drawExtra(c, scene, now);
  else drawAnimation(c, scene, now);
}

// Everything that can be on the matrix, most important first. Returns which one it was, so changes can be blended.
enum { K_UPDATE = 100, K_WHITE, K_GAME, K_WAIT, K_ALERT, K_DRAFT, K_PARTY, K_PARTY2, K_PEEK };
static int drawAll(Canvas& c, uint32_t now) {
  static Weather w; static uint32_t wAt = 0, alertAt = 0; static char alertText[48] = "";
  if (updatePc >= 0) { drawProgress(c, updatePc); return K_UPDATE; }
  if (testing) { drawWhite(c); return K_WHITE; }
  if (gameDraw(c)) return K_GAME;
  time_t t = time(nullptr);
  if (t < 1700000000) { drawWaiting(c, now); return K_WAIT; }
  if (draftAt && now - draftAt < 3500) { MatrixPause hold; c = draft; return K_DRAFT; }
  if (light.festive && light.scene != SC_OFF) {            // the last minute of the year, then five minutes of fireworks
    tm lt; localtime_r(&t, &lt);
    if (lt.tm_mon == 11 && lt.tm_mday == 31 && lt.tm_hour == 23 && lt.tm_min == 59) { drawCountdown(c, 60 - min(lt.tm_sec, 59)); return K_PARTY; }
    if (lt.tm_mon == 0 && lt.tm_mday == 1 && lt.tm_hour == 0 && lt.tm_min < 5) { drawTheme(c, TH_NEWYEAR, now); return K_PARTY2; }
  }
  if (!wAt || now - wAt > 1000) { w = weatherNow(); wAt = max((uint32_t)1, now); }
  if (peekAt && now - peekAt < PEEK_MS) { drawPeek(c, w, today(now), now - peekAt); return K_PEEK; }
  int i = wxWorst(w, t);
  if (i < 0) alertText[0] = 0;
  else {
    const Alert& a = w.alert[i];
    if (strcmp(alertText, a.event)) { strcpy(alertText, a.event); alertAt = now; }       // new: show it straight away
    bool page = light.scene == SC_WEATHER;
    int least = light.scene == SC_NIGHT ? SEV_EXTREME : SEV_SEVERE;   // at night only the most dangerous ones
    uint32_t into = (now - alertAt) % (page ? 90000 : ALERT_EVERY);
    if (light.alerts && (page || a.severity >= least) && into < alertMs(a.event)) { drawAlert(c, a.event, a.severity, into); return K_ALERT; }
  }
  if (light.scene == SC_WEATHER) return 300 + drawMorning(c, w, today(now), light.wx, now);
  draw(c, w, now);
  return light.scene == SC_MIX ? 200 + mixAt : light.scene;
}

static void task(void*) {                                 // on its own, so slow web pages never make it stutter
  static Canvas next;
  float level = 0;
  TickType_t tick = xTaskGetTickCount();
  for (;;) {
    int frame = gameRunning() || light.scene == SC_BARS || light.scene == SC_PULSE ? 16 : 33;       // twice as smooth when timing matters
    if (xTaskDelayUntil(&tick, pdMS_TO_TICKS(frame)) == pdFALSE) { tick = xTaskGetTickCount(); vTaskDelay(1); }   // fell behind: don't race to catch up
    uint32_t now = millis();
    if (testing && (int32_t)(now - testEnd) >= 0) testing = false;
    if (updatePc >= 0 && now - updateAt > 60000) updatePc = -1;       // the upload was abandoned
    static Canvas old; static int kind = -1; static float blend = 1;
    int k = drawAll(next, now);
    if (k != kind) { old = shown; blend = kind < 0 || k == K_GAME || k == K_UPDATE || k == K_DRAFT ? 1 : 0; kind = k; }
    if (blend < 1) {                                      // melt from the last picture into this one
      blend = min(1.0f, blend + frame / 700.0f);
      for (int i = 0; i < 256; i++) {
        Rgb &p = next.px[i], &q = old.px[i];
        p = { uint8_t(q.r + (p.r - q.r) * blend), uint8_t(q.g + (p.g - q.g) * blend), uint8_t(q.b + (p.b - q.b) * blend) };
      }
    }
    bool dimmed = light.autoDim && (light.scene != SC_NIGHT || k == K_DRAFT);             // the nightlight has its own low level
    float want = testing ? 1 : lightShowing() || k == K_UPDATE || k == K_GAME || k == K_DRAFT || k == K_PEEK ? light.bright / 100.0f * (dimmed ? room : 1) : 0;
    want *= heatCap;
    level += constrain(want - level, -0.0015f * frame, 0.0015f * frame);                   // fades take about half a second
    levelPc = (int)lroundf(level * 100);
    MatrixPause hold;
    shown = next;
    send(next, level <= 0.001f ? 0 : powf(level, 2.2f));
  }
}

// ---------------- settings ----------------
static void load() {
  Preferences p;
  plan.standard();
  if (!p.begin("light", true)) return;
  LightSettings d;
  light.on = p.getBool("on", d.on);
  light.bright = constrain(p.getUChar("bright", d.bright), 4, 100);
  light.autoDim = p.getBool("auto", d.autoDim);
  light.scene = p.getUChar("face", d.scene) % SCENES;
  light.plan = p.getBool("plan", d.plan);
  light.alerts = p.getBool("alerts", d.alerts);
  light.festive = p.getBool("festive", d.festive);
  light.art = p.getUChar("art", d.art);
  light.mix = p.getULong("mix", d.mix);
  light.mixSec = constrain(p.getUShort("mixsec", d.mixSec), 10, 3600);
  light.wx = p.getUShort("wx", d.wx) & W_ALL;
  Plan saved;
  if (p.getBytesLength("items") == sizeof saved && p.getBytes("items", &saved, sizeof saved) && saved.count && saved.count <= Plan::MOST) plan = saved;
  light.hour = p.getUInt("hour", d.hour) & 0xFFFFFF;
  light.minute = p.getUInt("minute", d.minute) & 0xFFFFFF;
  light.drift = p.getBool("drift", d.drift);
  light.turn = p.getUChar("turn", d.turn) & 3;
  light.mirror = p.getBool("mirror", d.mirror);
  light.limitMa = constrain(p.getUShort("limit", d.limitMa), LIMIT_START_MA, LIMIT_TOP_MA);
}
static void save() {
  MatrixPause hold;
  Preferences p;
  if (!p.begin("light", false)) return;
  p.putBool("on", light.on);       p.putUChar("bright", light.bright); p.putBool("auto", light.autoDim);
  p.putUChar("face", light.scene);  p.putBool("plan", light.plan); p.putBool("alerts", light.alerts);
  p.putBool("festive", light.festive); p.putUChar("art", light.art); p.putUShort("wx", light.wx); p.putULong("mix", light.mix); p.putUShort("mixsec", light.mixSec);
   p.putUInt("hour", light.hour);      p.putUInt("minute", light.minute);
  p.putBool("drift", light.drift); p.putUChar("turn", light.turn);     p.putBool("mirror", light.mirror);
  p.putUShort("limit", light.limitMa);
}

// ---------------- schedule ----------------
static int planAt = -1;                                   // which one was last started
static int minuteNow() { time_t t = time(nullptr); tm lt; localtime_r(&t, &lt); return t < 1700000000 ? -1 : lt.tm_hour * 60 + lt.tm_min; }
static void planTick() {                                  // acts only at a change, so anything picked by hand stays until then
  if (!light.plan) { planAt = -1; return; }
  int m = minuteNow();
  if (m < 0) return;
  int i = plan.current(m);
  if (i < 0 || i == planAt) return;
  planAt = i;
  light.scene = plan.item[i].scene;
  light.bright = plan.item[i].bright;
  lightChanged();
}
bool planHeld() {
  if (!light.plan || planAt < 0 || planAt >= plan.count) return false;
  return !light.on || light.scene != plan.item[planAt].scene || light.bright != plan.item[planAt].bright;
}
void planResume() { light.on = true; planAt = -1; }
bool planNext(PlanItem& next) {
  int m = minuteNow();
  if (!light.plan || m < 0) return false;
  int i = plan.after(plan.current(m));
  if (i < 0) return false;
  next = plan.item[i];
  return true;
}
void planChanged() {
  MatrixPause hold;
  Preferences p;
  if (p.begin("light", false)) p.putBytes("items", &plan, sizeof plan);
  planAt = -1;
}
bool lightShowing() { return light.on && light.scene != SC_OFF; }
void lightTurn(bool on) { light.on = on; if (on && light.scene == SC_OFF) light.scene = SC_BIG; }

void lightChanged() { changed = true; changedAt = millis(); }

void matrixBegin() {
  for (int i = 0; i < 256; i++) curve[i] = powf(i / 255.0f, 2.2f);
  load();
  lock = xSemaphoreCreateRecursiveMutex();
  if (!wireBegin()) Serial.println("Matrix: could not start");
  wireSend();                                             // all off
  gameBegin();
  sceneSeed(esp_random());
  xTaskCreatePinnedToCore(task, "matrix", 6144, nullptr, 2, nullptr, 1);
}

// The sensor sits inside the box. Warm: dim. Too hot: off until it has cooled down. This holds for everything,
// the white test and Pong included.
static void heatTick() {
  static bool off = false, wasDim = false;
  const Readings& r = sensors();
  if (!r.tempOk) {                                        // no sensor: stay careful with power instead, but keep an "off" that was already due
    heat = off ? HEAT_OFF : HEAT_UNKNOWN;
    heatCap = off ? 0 : 1;
    return;
  }
  float f = r.tempF;
  if (!off && f >= HOT_OFF_F) { off = true; historyAdd("Too hot: %.0f F in the box, matrix off", f); }
  else if (off && f <= HOT_BACK_F) { off = false; historyAdd("Cooled to %.0f F, matrix back on", f); }
  bool dim = !off && f > HOT_DIM_F;
  if (dim && !wasDim && f > HOT_DIM_F + 1) { wasDim = true; historyAdd("Warm: %.0f F in the box, matrix dimmed", f); }
  if (f < HOT_DIM_F - 4) wasDim = false;
  heat = off ? HEAT_OFF : dim ? HEAT_DIM : HEAT_FINE;
  heatCap = off ? 0 : dim ? 1 - 0.7f * constrain((f - HOT_DIM_F) / (HOT_OFF_F - HOT_DIM_F), 0.0f, 1.0f) : 1;
}

void matrixTick() {
  static uint32_t at = 0;
  uint32_t now = millis();
  if (changed && now - changedAt > 3000) { changed = false; save(); }  // wait until the knob stops
  if (now - at < 100) return;
  at = now;
  planTick();
  heatTick();
  // Room light to dimming: 1 lux or less gives the lowest, 300 lux or more gives full. It moves slowly on
  // purpose, so the matrix lighting up its own sensor can't make it pump up and down.
  static float goal = 1;
  if (sensors().luxOk) {
    float f = ROOM_DARK + (1 - ROOM_DARK) * constrain(log10f(max(sensors().lux, 1.0f)) / 2.477f, 0.0f, 1.0f);
    if (fabsf(f - goal) > 0.04f) goal = f;
  } else goal = 1;
  room = room + (goal - room) * 0.03f;
}

void matrixDraft(int first, const uint8_t* rgb, int n) {
  MatrixPause hold;
  if (first >= 0 && n > 0 && first + n <= 256) memcpy(&draft.px[first], rgb, n * 3);
  draftAt = max(1UL, millis());
}
void matrixUpdate(int pc) { updateAt = millis(); updatePc = pc; }
void matrixWhiteTest(bool start) { testEnd = millis() + 60000; testing = start; }
void matrixPeek() { peekAt = max(1UL, millis()); }
int  matrixHeat() { return heat; }
bool matrixUpdating() { return updatePc >= 0; }
bool matrixTesting() { return testing; }
int  matrixMa() { return estMa; }
int  matrixLevel() { return levelPc; }
void matrixCopy(uint8_t* out) { MatrixPause hold; memcpy(out, shown.px, 768); }
