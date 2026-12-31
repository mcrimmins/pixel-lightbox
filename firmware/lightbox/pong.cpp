#include "pong.h"
#include <math.h>

static const float HALF = 2, REACH = 2.6f;                // half a paddle, and how far off-centre still counts
static const int   WIN_AT = 5;
static const float BALL_START[3] = {6.5f, 10, 12}, BALL_TOP[3] = {11, 19, 24};     // pixels a second
static const float BOX_SPEED[3] = {4, 7, 10}, BOX_ERROR[3] = {4.0f, 3.1f, 2.8f};
static const float HOLD_PLACE = 5, IDLE_END = 45, OVER_END = 20;                // seconds
static const Rgb   COLOR[2] = {{255, 150, 30}, {50, 150, 255}};

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
float Pong::rnd() {
  seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
  return (seed & 0xFFFF) / 32767.5f - 1;
}
int Pong::side(uint32_t id) const { return !id ? -1 : who[BOTTOM] == id ? BOTTOM : who[TOP] == id ? TOP : -1; }

void Pong::start() {
  score[0] = score[1] = 0;
  pad[0] = pad[1] = goal[0] = goal[1] = 8;
  serveTo = rnd() > 0 ? TOP : BOTTOM;
  state = PONG_COUNT; clock = 0; idle = 0;
}
int Pong::join(uint32_t id) {
  if (!id) return -1;
  int s = side(id);
  if (s >= 0) { away[s] = -1; return s; }                 // back after a dropped connection
  if (!seed) seed = 1;
  s = !who[BOTTOM] ? BOTTOM : !who[TOP] ? TOP : -1;
  if (s < 0) return -1;
  who[s] = id; away[s] = -1;
  start();
  return s;
}
void Pong::leave(uint32_t id) {
  int s = side(id);
  if (s < 0) return;
  who[s] = 0; away[s] = -1;
  if (!who[0] && !who[1]) end();
}
void Pong::lost(uint32_t id) { int s = side(id); if (s >= 0) away[s] = 0; }
void Pong::move(uint32_t id, float at) {
  int s = side(id);
  if (s < 0) return;
  goal[s] = HALF + clampf(at, 0, 1) * (16 - 2 * HALF);
  idle = 0;
}
void Pong::again() { if (state == PONG_OVER) start(); }
void Pong::end() { state = PONG_OFF; who[0] = who[1] = 0; away[0] = away[1] = -1; }

void Pong::serve() {
  x = 8; y = 8;
  speed = BALL_START[skill];
  float a = rnd() * 0.6f;
  vx = speed * sinf(a);
  vy = speed * cosf(a) * (serveTo == BOTTOM ? 1 : -1);
  miss = rnd() * BOX_ERROR[skill];
  state = PONG_PLAY;
}

void Pong::play(float dt) {
  float y0 = y;
  x += vx * dt; y += vy * dt;
  if (x < 0.5f)  { x = 1 - x;  vx = fabsf(vx); }
  if (x > 15.5f) { x = 31 - x; vx = -fabsf(vx); }
  for (int s = 0; s < 2; s++) {
    bool there = s == BOTTOM ? y0 < 14.5f && y >= 14.5f : y0 > 1.5f && y <= 1.5f;
    float off = x - pad[s];
    if (!there || fabsf(off) > REACH) continue;
    speed = fminf(speed * 1.06f, BALL_TOP[skill]);
    float a = clampf(off / REACH, -1, 1) * 0.95f + rnd() * 0.08f;       // hit it off-centre to send it sideways
    vx = speed * sinf(a);
    vy = speed * cosf(a) * (s == BOTTOM ? -1 : 1);
    y = s == BOTTOM ? 14.5f : 1.5f;
    miss = rnd() * BOX_ERROR[skill];
    hits++;
  }
  if (y > -1 && y < 17) return;
  int s = y < 8 ? BOTTOM : TOP;                           // who won the point
  score[s]++;
  serveTo = 1 - s;
  clock = 0;
  state = score[s] >= WIN_AT ? PONG_OVER : PONG_POINT;
  winner = s;
}

void Pong::step(float dt) {
  if (state == PONG_OFF) return;
  dt = clampf(dt, 0, 0.1f);
  clock += dt; idle += dt;
  for (int s = 0; s < 2; s++) if (away[s] >= 0 && (away[s] += dt) > HOLD_PLACE) { leave(who[s]); if (state == PONG_OFF) return; }
  if (idle > IDLE_END || (state == PONG_OVER && clock > OVER_END)) return end();
  for (int s = 0; s < 2; s++) {
    float fast = 260;                                     // a person's paddle keeps up with the finger
    if (!who[s]) {                                        // the lightbox: watches the ball only when it is coming
      bool coming = state == PONG_PLAY && (s == BOTTOM ? vy > 0 : vy < 0);
      goal[s] = clampf(coming ? x + miss : 8, HALF, 16 - HALF);
      fast = coming ? BOX_SPEED[skill] : 4;
    }
    pad[s] += clampf(goal[s] - pad[s], -fast * dt, fast * dt);
  }
  if (state == PONG_COUNT && clock >= 3) serve();
  else if (state == PONG_POINT && clock >= 1.5f) serve();
  else if (state == PONG_PLAY) for (float left = dt; left > 0 && state == PONG_PLAY; left -= 0.01f) play(fminf(left, 0.01f));
}

// Things between two pixels light both, each by its share, so movement looks smooth on 16 pixels.
static Rgb part(Rgb c, float f) {
  f = powf(clampf(f, 0, 1), 1 / 2.2f);
  return {uint8_t(c.r * f), uint8_t(c.g * f), uint8_t(c.b * f)};
}
static float overlap(int cell, float lo, float hi) { return clampf(fminf(hi, cell + 1) - fmaxf(lo, cell), 0, 1); }

void Pong::draw(Canvas& c) const {
  c.clear();
  if (state == PONG_POINT || state == PONG_OVER) {        // each score is on its own player's side
    bool blink = state == PONG_OVER && fmodf(clock, 0.6f) > 0.4f;
    if (!(blink && winner == TOP))    drawDigit(c, 5, 0, score[TOP] % 10, COLOR[TOP]);
    if (!(blink && winner == BOTTOM)) drawDigit(c, 5, 9, score[BOTTOM] % 10, COLOR[BOTTOM]);
    return;
  }
  for (int s = 0; s < 2; s++) for (int i = 0; i < 16; i++) {
    float f = overlap(i, pad[s] - HALF, pad[s] + HALF);
    if (f > 0.02f) c.set(i, s == BOTTOM ? 15 : 0, part(COLOR[s], f));
  }
  if (state == PONG_COUNT) { drawDigit(c, 5, 4, clock < 1 ? 3 : clock < 2 ? 2 : 1, {255, 255, 255}); return; }
  for (int j = (int)floorf(y - 0.5f); j <= y + 0.5f; j++) for (int i = (int)floorf(x - 0.5f); i <= x + 0.5f; i++) {
    float f = overlap(i, x - 0.5f, x + 0.5f) * overlap(j, y - 0.5f, y + 0.5f);
    if (f > 0.03f) c.set(i, j, part({255, 255, 255}, f));
  }
}
