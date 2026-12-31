// Pixel lightbox firmware, stages so far: Wi-Fi setup, clock, sensors, small screen, updates over Wi-Fi, matrix clock, Pong,
// weather, animations, a daily schedule, pictures that follow sound, drawings, holidays and seasons.
//
// Board: ESP32 Dev Module.  Libraries: U8g2, OneWire, DallasTemperature, ArduinoJson.  Hardware settings are in config.h.
// Hold the BOOT button for 5 seconds to forget Wi-Fi and set it up again.
#include "config.h"
#include "net.h"
#include "web.h"
#include "screen.h"
#include "trial.h"
#include "sensors.h"
#include "matrix.h"
#include "live.h"
#include "weather.h"
#include "art.h"
#include "history.h"
#include <esp_task_wdt.h>

void setup() {
  matrixBegin();                                          // first, to turn stray pixels off
  Serial.begin(115200);
  delay(200);
  Serial.printf("\nLightbox %s\n", FW_VERSION);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  historyBegin();
  trialBegin();
  historyAdd("Started %s: %s%s", FW_VERSION, resetName(), trialRunning() ? ", new update on trial" : trialLastUpdateUndone() ? ", last update was undone" : "");
  screenBegin();
  sensorsBegin();
  netBegin();
  artBegin();
  webBegin();
  liveBegin();
  weatherBegin();
  configTzTime(TIME_ZONE, NTP_1, NTP_2);

  esp_task_wdt_config_t wdt = { .timeout_ms = WATCHDOG_MS, .idle_core_mask = 0, .trigger_panic = true };
  if (esp_task_wdt_reconfigure(&wdt) == ESP_ERR_INVALID_STATE) esp_task_wdt_init(&wdt);
  enableLoopWDT();
}

void loop() {
  netTick();
  webTick();
  trialTick();
  sensorsTick();
  matrixTick();
  artTick();
  screenTick();
  static bool noted = false;                              // once per start: running this low can upset the Wi-Fi
  if (!noted && ESP.getMinFreeHeap() < 25000) { noted = true; historyAdd("Memory got low: %u KB", (unsigned)(ESP.getMinFreeHeap() / 1024)); }
  delay(2);
}
