#include "game.h"
#include <Arduino.h>
static Pong pong;
static SemaphoreHandle_t gate = nullptr;
GameLock::GameLock() : g(pong) { if (gate) xSemaphoreTake(gate, portMAX_DELAY); }
GameLock::~GameLock() { if (gate) xSemaphoreGive(gate); }
void gameBegin() { gate = xSemaphoreCreateMutex(); pong.seed = esp_random() | 1; }
bool gameRunning() { return pong.state != PONG_OFF; }
bool gameDraw(Canvas& c) {
  static uint32_t at = 0;
  uint32_t now = micros();
  float dt = (now - at) / 1e6f;
  at = now;
  GameLock l;
  if (l.g.state == PONG_OFF) return false;
  l.g.step(dt);
  if (l.g.state == PONG_OFF) return false;
  l.g.draw(c);
  return true;
}
