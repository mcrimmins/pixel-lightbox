#include "sensors.h"
#include "config.h"
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP_I2S.h>
#include <driver/gpio.h>
#include <driver/pulse_cnt.h>

static Readings now_ = {};
const Readings& sensors() { return now_; }

// ---------------- temperature (DS18B20) ----------------
static OneWire wire1(PIN_TEMP);
static DallasTemperature probe(&wire1);
static DeviceAddress probeAddr;
static bool probeFound = false;

static void findProbe() {
  probe.begin();
  probe.setWaitForConversion(false);
  probeFound = probe.getAddress(probeAddr, 0);
}
static void tempTick(uint32_t now) {
  static uint32_t at = 0, goodAt = 0, every = 0;
  static bool waiting = false;
  if (now_.tempOk && now - goodAt > TEMP_STALE) now_.tempOk = false;
  if (!waiting) {
    if (now - at < every) return;
    at = now;
    if (!probeFound) { findProbe(); if (!probeFound) { every = 30000; return; } }
    probe.requestTemperatures();
    waiting = true;
  } else if (now - at > 800) {
    waiting = false;
    float c = probe.getTempC(probeAddr);                  // checks the sensor's error code for us
    bool ok = c > -40 && c < 84.9;                        // 85 is what it says before it has measured
    static uint8_t bad = 0;
    if (ok) { now_.tempF = c * 1.8f + 32; now_.tempOk = true; goodAt = now; bad = 0; every = TEMP_EVERY; }
    else    { every = 1500; if (++bad > 10) { probeFound = false; bad = 0; } }
  }
}

// ---------------- light (VEML7700) ----------------
static const uint8_t VEML = 0x10;
static const float LUX_PER_COUNT = 0.0672f;               // gain x1, 100 ms

static bool vemlWrite0() {
  Wire.beginTransmission(VEML);
  Wire.write((uint8_t)0x00); Wire.write((uint8_t)0x00); Wire.write((uint8_t)0x00);
  return Wire.endTransmission() == 0;
}
static bool vemlGet(uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(VEML);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(VEML, (uint8_t)2) != 2) return false;
  uint8_t lo = Wire.read(), hi = Wire.read();
  v = lo | (hi << 8);
  return true;
}
static bool close(float a, float b) { return fabsf(a - b) < 5 || (a < b * 1.4f && b < a * 1.4f); }

static void luxTick(uint32_t now) {
  static uint32_t at = 0, goodAt = 0;
  static bool started = false;
  static float maybe = -1000;
  if (now_.luxOk && now - goodAt > LUX_STALE) now_.luxOk = false;
  if (now - at < (started ? 500u : 2000u)) return;
  at = now;
  if (!started) { started = vemlWrite0(); return; }
  uint16_t conf, raw;
  if (!vemlGet(0x00, conf) || !vemlGet(0x04, raw)) { started = false; return; }
  if (conf != 0) { vemlWrite0(); return; }                // settings got scrambled: fix them, skip this one
  float lux = raw * LUX_PER_COUNT;
  // A sudden jump only counts if the next reading agrees, so one false spike is never shown.
  if (!now_.luxOk || close(lux, now_.lux) || close(lux, maybe)) { now_.lux = lux; now_.luxOk = true; goodAt = now; maybe = -1000; }
  else maybe = lux;
}

// ---------------- sound (INMP441), read by its own small task ----------------
static I2SClass mic;
static volatile float micDb = 0;
static volatile uint32_t micAt = 0, askedAt = 0;
static Spectrum spectrum;

static void micTask(void*) {
  static int32_t buf[256];                                // 128 left/right pairs, 8 ms
  static float clean[128];
  float x1 = 0, y1 = 0, level = 30;
  double sum = 0;
  uint32_t n = 0;
  bool alive = false;
  for (;;) {
    size_t frames = mic.readBytes((char*)buf, sizeof buf) / 8;
    if (!frames) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    for (size_t i = 0; i < frames; i++) {
      if (buf[2 * i] != buf[0]) alive = true;             // an unplugged mic reads the same value forever
      float x = buf[2 * i] / 256.0f, y = 0.94f * (y1 + x - x1);   // drops rumble below about 150 Hz
      x1 = x; y1 = y; sum += (double)y * y; clean[i] = y;
    }
    static bool busy = false;
    if (askedAt && millis() - askedAt < 3000) { busy = true; spectrum.feed(clean, frames); }
    else if (busy) { busy = false; spectrum.rest(); }
    n += frames;
    if (n >= 2048) {                                      // about 8 times a second
      if (alive) {
        float db = 123.0f + 20 * log10f(max((float)sqrt(sum / n), 1.0f) / 8388608.0f);
        level = db > level ? db : level * 0.85f + db * 0.15f;     // jumps up, settles slowly
        micDb = level; micAt = millis();
      }
      sum = 0; n = 0; alive = false;
    }
  }
}
SoundView soundNow() {
  askedAt = max(1UL, millis());
  return micAt && askedAt - micAt < 2000 ? spectrum.view : SoundView{};
}
static void micBegin() {
  mic.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
  if (!mic.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) { Serial.println("Mic: could not start"); return; }
  gpio_set_drive_capability((gpio_num_t)PIN_MIC_SCK, GPIO_DRIVE_CAP_0);   // gentle edges, less noise on nearby wires
  gpio_set_drive_capability((gpio_num_t)PIN_MIC_WS, GPIO_DRIVE_CAP_0);
  gpio_pulldown_en((gpio_num_t)PIN_MIC_SD);               // steady value when no mic is plugged in
  xTaskCreatePinnedToCore(micTask, "mic", 4096, nullptr, 1, nullptr, 0);
}

// ---------------- knob, counted by hardware so noise can never flood the program ----------------
static pcnt_unit_handle_t knob = nullptr;

static bool knobBegin() {
  pcnt_unit_config_t uc = {};
  uc.low_limit = -1000; uc.high_limit = 1000; uc.flags.accum_count = 1;
  if (pcnt_new_unit(&uc, &knob) != ESP_OK) { knob = nullptr; return false; }
  pcnt_glitch_filter_config_t gf = {};
  gf.max_glitch_ns = 10000;
  pcnt_unit_set_glitch_filter(knob, &gf);
  pcnt_chan_config_t a = {}, b = {};
  a.edge_gpio_num = PIN_ENC_CLK; a.level_gpio_num = PIN_ENC_DT;
  b.edge_gpio_num = PIN_ENC_DT;  b.level_gpio_num = PIN_ENC_CLK;
  pcnt_channel_handle_t ca, cb;
  if (pcnt_new_channel(knob, &a, &ca) != ESP_OK || pcnt_new_channel(knob, &b, &cb) != ESP_OK) { knob = nullptr; return false; }
  pcnt_channel_set_edge_action(ca, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);
  pcnt_channel_set_edge_action(cb, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
  for (auto c : {ca, cb}) pcnt_channel_set_level_action(c, PCNT_CHANNEL_LEVEL_ACTION_INVERSE, PCNT_CHANNEL_LEVEL_ACTION_KEEP);
  pcnt_unit_add_watch_point(knob, uc.low_limit);          // needed for counting past the limits
  pcnt_unit_add_watch_point(knob, uc.high_limit);
  gpio_pullup_en((gpio_num_t)PIN_ENC_CLK);
  gpio_pullup_en((gpio_num_t)PIN_ENC_DT);
  return pcnt_unit_enable(knob) == ESP_OK && pcnt_unit_clear_count(knob) == ESP_OK && pcnt_unit_start(knob) == ESP_OK;
}
int knobTurned() {
  static int last = 0;
  int raw = 0;
  if (!knob || pcnt_unit_get_count(knob, &raw) != ESP_OK) return 0;
  int click = (raw + 2) >> 2, d = click - last;           // four counts per click
  last = click;
  return d;
}
int knobButton() {
  static bool down = false, held = false, one = false;
  static uint32_t at = 0, oneAt = 0;
  uint32_t now = millis();
  bool d = digitalRead(PIN_ENC_SW) == LOW;
  if (d != down && now - at >= 40) {
    down = d; at = now;
    if (d) held = false;
    else if (!held) {
      if (one) { one = false; return KNOB_DOUBLE; }
      one = true; oneAt = now;
    }
  } else if (d && down && !held && now - at > KNOB_HOLD_MS) { held = true; one = false; return KNOB_HOLD; }
  if (one && !down && now - oneAt > KNOB_DOUBLE_MS) { one = false; return KNOB_PRESS; }
  return KNOB_NOTHING;
}

void sensorsBegin() {
  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  if (!knobBegin()) Serial.println("Knob: could not start");
  micBegin();
  findProbe();
  Serial.printf("Temperature sensor: %s\n", probeFound ? "found" : "not found");
}
void sensorsTick() {
  uint32_t now = millis();
  tempTick(now);
  luxTick(now);
  now_.soundOk = micAt && now - micAt < 2000;
  now_.soundDb = micDb;
}
