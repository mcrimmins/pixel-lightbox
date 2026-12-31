// More animations for the mix. No hardware here, so they can be tested on a PC.
#include "scenes.h"
#include "paint.h"
#include "themes.h"
#include <string.h>
#include <initializer_list>

// Only one of these runs at a time, so they share their memory. Each one sets it up when it starts (`fresh`).
struct Dot { float x, y, vx, vy, a, b; };
static union Shared {
  struct { Dot d[10]; Canvas trail; } dots;
  struct { uint8_t cell[256]; float wait, x; int drain; } sand;
  struct { uint8_t body[256]; int len, food, dir; float wait, over; } snake;
  struct { uint8_t open[256], path[256], stack[64]; int depth, mode, step; float wait; } maze;
  Shared() {}
} S;

static void fade(Canvas& c, float dt, float seconds) {    // glowing trails: everything dims a little each time
  float k = expf(-dt / seconds);
  for (Rgb& p : c.px) p = dim(p, k);
}
static void glow(Canvas& c, float x, float y, Rgb col) {  // one soft dot between pixels
  int i = (int)floorf(x - 0.5f), j = (int)floorf(y - 0.5f);
  float a = x - 0.5f - i, b = y - 0.5f - j;
  brighter(c, i, j, dim(col, powf((1 - a) * (1 - b), 0.45f))); brighter(c, i + 1, j, dim(col, powf(a * (1 - b), 0.45f)));
  brighter(c, i, j + 1, dim(col, powf((1 - a) * b, 0.45f)));   brighter(c, i + 1, j + 1, dim(col, powf(a * b, 0.45f)));
}

static void lava(Canvas& c, float t) {
  float bx[6], by[6], br[6];
  for (int i = 0; i < 6; i++) { bx[i] = 8 + 4.8f * sinf(t * (0.13f + i * 0.021f) + i * 1.9f); by[i] = 8 + 8.2f * sinf(t * (0.21f + i * 0.033f) + i * 2.7f); br[i] = 2.0f + (i % 3) * 0.65f; }
  Rgb hot = hue(0.02f + 0.06f * sinf(t * 0.05f)), cool = hue(0.86f + 0.05f * sinf(t * 0.04f));
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float f = 0;
    for (int i = 0; i < 6; i++) { float dx = x + 0.5f - bx[i], dy = y + 0.5f - by[i]; f += br[i] * br[i] / (dx * dx + dy * dy + 0.4f); }
    Rgb back = mix({26, 4, 46}, {60, 8, 40}, y / 15.0f);
    c.px[y * 16 + x] = mix(back, mix(cool, mix(hot, {255, 210, 90}, fminf(1, fmaxf(0, f - 1.6f) * 0.4f)), y / 15.0f), fminf(1, fmaxf(0, (f - 0.75f) * 2.6f)));
  }
}
static void ripples(Canvas& c, float dt, bool fresh, float t) {
  for (int i = 0; i < 5; i++) {
    Dot& d = S.dots.d[i];
    if (fresh || d.a > d.b) { d.x = rnd() * 16; d.y = rnd() * 16; d.a = fresh ? -i * 0.9f : -rnd() * 1.5f; d.b = 4 + rnd(); }
    d.a += dt;
  }
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float h = 0.12f * sinf(x * 0.5f + t * 0.7f) * sinf(y * 0.4f - t * 0.5f);
    for (int i = 0; i < 5; i++) {
      const Dot& d = S.dots.d[i];
      if (d.a <= 0) continue;
      float r = hypotf(x + 0.5f - d.x, y + 0.5f - d.y), edge = d.a * 4.2f - r;
      if (edge > 0) h += sinf(edge * 1.9f) * expf(-edge * 0.32f) * (1 - d.a / d.b);
    }
    Rgb water = {8, 50, 105};
    c.px[y * 16 + x] = h > 0 ? mix(water, {190, 240, 255}, fminf(1, h)) : mix(water, {0, 8, 40}, fminf(1, -h));
  }
}
static void fireflies(Canvas& c, float dt, bool fresh, float t) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = mix({4, 6, 26}, {5, 24, 20}, y / 15.0f);
  for (int i = 0; i < 9; i++) {
    Dot& d = S.dots.d[i];
    if (fresh) d = {rnd() * 16, 2 + rnd() * 11, 0, 0, rnd() * 6, 0.7f + rnd() * 0.9f};
    d.vx += (rnd() - 0.5f) * dt * 14 - d.vx * dt * 1.2f + (8 - d.x) * dt * 0.06f; d.vy += (rnd() - 0.5f) * dt * 11 - d.vy * dt * 1.2f + (7 - d.y) * dt * 0.08f;
    d.x += d.vx * dt; d.y += d.vy * dt;
    float p = sinf(t * d.b + d.a);
    if (p > 0) glow(c, d.x, d.y, dim({215, 255, 70}, p * p));
  }
  for (int x = 0; x < 16; x++) { int h = 1 + (x * 5 % 7) / 2 + (sinf(t * 0.8f + x * 0.6f) > 0.6f); for (int k = 0; k < h; k++) c.set(x, 15 - k, {3, 34, 12}); }
}
static void balls(Canvas& c, float dt, bool fresh) {
  if (fresh) { S.dots.trail.clear(); for (int i = 0; i < 6; i++) S.dots.d[i] = {2 + rnd() * 12, rnd() * 8, (rnd() - 0.5f) * 14, 0, i / 6.0f, 0}; }
  fade(S.dots.trail, dt, 0.16f);
  for (int i = 0; i < 6; i++) {
    Dot& d = S.dots.d[i];
    d.vy += 26 * dt; d.x += d.vx * dt; d.y += d.vy * dt;
    if (d.x < 0.5f) { d.x = 0.5f; d.vx = fabsf(d.vx); } else if (d.x > 15.5f) { d.x = 15.5f; d.vx = -fabsf(d.vx); }
    if (d.y > 15.5f) { d.y = 15.5f; d.vy = -fabsf(d.vy) * 0.9f; if (d.vy > -9) { d.vy = -(19 + rnd() * 8); d.vx = (rnd() - 0.5f) * 16; } }
    glow(S.dots.trail, d.x, d.y, hue(d.a));
  }
  c = S.dots.trail;
}
static void sparkles(Canvas& c, float dt, bool fresh, float t) {
  if (fresh) S.dots.trail.clear();
  fade(S.dots.trail, dt, 0.55f);
  for (float n = dt * 26; n > 0; n--) if (rnd() < n) {
    float r = rnd();
    brighter(S.dots.trail, int(rnd() * 16), int(rnd() * 16), r < 0.25f ? Rgb{255, 255, 255} : mix(hue(t * 0.03f + r * 0.22f), {255, 255, 255}, 0.15f));
  }
  c = S.dots.trail;
}
static void tunnel(Canvas& c, float t) {
  float cx = 8 + 2.4f * sinf(t * 0.5f), cy = 8 + 2.4f * cosf(t * 0.37f);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = hypotf(dx, dy), deep = 9 / (d + 0.9f), a = atan2f(dy, dx);
    float v = 0.5f + 0.5f * sinf(deep * 2.4f + t * 3.2f), w = 0.65f + 0.35f * sinf(a * 4 + deep * 0.9f + t * 0.7f);
    c.px[y * 16 + x] = dim(hue(deep * 0.07f + t * 0.04f), v * w * fminf(1, d / 3.5f));
  }
}
static void planets(Canvas& c, float dt, bool fresh, float t) {
  static const Rgb col[4] = {{190, 170, 150}, {70, 150, 255}, {255, 80, 40}, {240, 190, 110}};
  if (fresh) S.dots.trail.clear();
  fade(S.dots.trail, dt, 0.7f);
  float ex = 0, ey = 0;
  for (int i = 0; i < 4; i++) {
    float r = 3.2f + i * 1.45f, a = t * 2.6f / powf(1 + i * 0.45f, 1.5f) + i * 2.1f, x = 8 + r * cosf(a), y = 8 + r * sinf(a);
    glow(S.dots.trail, x, y, col[i]);
    if (i == 1) { ex = x; ey = y; }
  }
  c = S.dots.trail;
  static const uint8_t star[7][2] = {{1, 1}, {14, 2}, {0, 9}, {12, 15}, {3, 14}, {15, 11}, {6, 0}};
  for (int i = 0; i < 7; i++) brighter(c, star[i][0], star[i][1], dim({150, 160, 200}, 0.35f + 0.25f * sinf(t + i * 2)));
  for (int y = 5; y < 11; y++) for (int x = 5; x < 11; x++) { float d = hypotf(x + 0.5f - 8, y + 0.5f - 8); if (d < 2.6f) c.set(x, y, mix({255, 235, 130}, {255, 130, 10}, fminf(1, d / 2.6f + 0.1f * sinf(t * 3)))); }
  glow(c, ex + 1.3f * cosf(t * 5), ey + 1.3f * sinf(t * 5), {140, 140, 150});
}
static void fishtank(Canvas& c, float dt, bool fresh, float t) {
  static const Rgb col[4] = {{255, 120, 10}, {255, 220, 40}, {255, 70, 140}, {120, 240, 220}};
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = dim(mix({10, 95, 160}, {0, 22, 70}, y / 14.0f), 0.85f + 0.15f * sinf(x * 0.7f + t * 0.9f + y * 0.3f));
  for (int k = 0; k < 4; k++) { int x = 1 + k * 4 + (k == 2 ? 2 : 0), h = 4 + k * 3 % 5; for (int j = 0; j < h; j++) c.set(x + (int)lroundf(0.8f * sinf(t * 1.1f + j * 0.6f + k)), 14 - j, {12, uint8_t(95 + j * 14), 50}); }
  for (int x = 0; x < 16; x++) c.set(x, 15, x * 3 % 5 < 2 ? Rgb{190, 150, 80} : Rgb{160, 120, 60});
  for (int i = 0; i < 4; i++) {
    Dot& d = S.dots.d[i];
    if (fresh || d.x < -6 || d.x > 22) { bool right = rnd() < 0.5f; float v = 1.4f + rnd() * 2.2f; d = {fresh ? rnd() * 16 : right ? -5 : 21, 1.5f + i * 3 + rnd() * 1.5f, right ? v : -v, 0, rnd() * 6, 0}; }
    d.x += d.vx * dt;
    int x = (int)floorf(d.x), y = (int)lroundf(d.y + 0.7f * sinf(t * 0.9f + d.a)), f = d.vx > 0 ? 1 : -1;
    Rgb k = col[i];
    for (int j = 0; j < 3; j++) c.set(x - j * f, y, k);
    c.set(x - f, y - 1, dim(k, 0.8f)); c.set(x - f, y + 1, dim(k, 0.65f));
    int wag = sinf(t * 9 + i) > 0;
    c.set(x - 3 * f, y - wag, dim(k, 0.75f)); c.set(x - 3 * f, y + 1 - wag, dim(k, 0.75f));
    c.set(x, y, {15, 15, 25});
  }
  for (int i = 4; i < 9; i++) {
    Dot& d = S.dots.d[i];
    if (fresh || d.y < 0) d = {2 + rnd() * 12, fresh ? rnd() * 15 : 15, 0, 2 + rnd() * 2, rnd() * 6, 0};
    d.y -= d.vy * dt;
    brighter(c, (int)(d.x + 0.6f * sinf(t * 3 + d.a)), (int)d.y, {150, 215, 240});
  }
}
static void sandfall(Canvas& c, float dt, bool fresh, float t) {
  auto& s = S.sand;
  if (fresh) memset(&s, 0, sizeof s);
  for (s.wait += dt; s.wait > 0.035f; s.wait -= 0.035f) {
    if (s.drain) { bool any = false; for (uint8_t v : s.cell) any |= v != 0; s.drain = any ? s.drain - 1 : 0; for (int x = 0; x < 16; x++) if (rnd() < 0.55f) s.cell[240 + x] = 0; }      // the floor opens
    for (int y = 14; y >= 0; y--) for (int k = 0; k < 16; k++) {
      int x = y & 1 ? k : 15 - k;
      uint8_t v = s.cell[y * 16 + x];
      if (!v) continue;
      int side = rnd() < 0.5f ? 1 : -1, to = -1;
      if (!s.cell[(y + 1) * 16 + x]) to = x;
      else for (int q : {side, -side}) if (to < 0 && x + q >= 0 && x + q < 16 && !s.cell[(y + 1) * 16 + x + q] && !s.cell[y * 16 + x + q]) to = x + q;
      if (to >= 0) { s.cell[(y + 1) * 16 + to] = v; s.cell[y * 16 + x] = 0; }
    }
    if (!s.drain) {
      int x = (int)(8 + 6.5f * sinf(t * 0.55f) * cosf(t * 0.21f));
      if (s.cell[x]) s.drain = 90;                        // the last grain could not fall: full
      else if (rnd() < 0.6f) s.cell[x] = 1 + (int)(fmodf(t * 0.05f, 1) * 250) + int(rnd() * 5);
    }
  }
  for (int i = 0; i < 256; i++) c.px[i] = s.cell[i] ? dim(hue(s.cell[i] / 250.0f), 0.8f + 0.2f * ((i * 7 + s.cell[i]) % 3) / 2) : Rgb{0, 0, 0};
}

// Finds the shortest way from `from` to `to` through cells where open(cell) is true. Returns the first step's cell, or -1.
template <class F> static int way(int from, int to, F open) {
  static uint8_t q[257]; static bool seen[256];
  static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
  memset(seen, 0, sizeof seen);
  int a = 0, b = 0;
  q[b++] = to; seen[to] = true;
  while (a < b) {                                         // search backwards, so the step out of `from` is known at once
    int p = q[a++];
    for (int k = 0; k < 4; k++) {
      int x = (p & 15) + dx[k], y = (p >> 4) + dy[k], n = y * 16 + x;
      if (x < 0 || x > 15 || y < 0 || y > 15 || seen[n]) continue;
      if (n == from) return p;
      if (!open(n)) continue;
      seen[n] = true; q[b++] = n;
    }
  }
  return -1;
}
static void snakeFood() { auto& s = S.snake; for (int tries = 0; tries < 400; tries++) { s.food = int(rnd() * 255.9f); bool on = false; for (int i = 0; i < s.len; i++) on |= s.body[i] == s.food; if (!on) return; } }
static void snakeGame(Canvas& c, float dt, bool fresh, float t) {
  auto& s = S.snake;
  if (fresh || s.over > 1.6f) { memset(&s, 0, sizeof s); s.len = 4; for (int i = 0; i < 4; i++) s.body[i] = 8 * 16 + 6 - i; snakeFood(); }
  if (s.over > 0) s.over += dt;
  else for (s.wait += dt; s.wait > 0.11f && s.over <= 0; s.wait -= 0.11f) {
    auto open = [&s](int n) { for (int i = 0; i < s.len - 1; i++) if (s.body[i] == n) return false; return true; };
    int step = way(s.body[0], s.food, open);
    if (step < 0) step = way(s.body[0], s.body[s.len - 1], open);        // no way to the food: follow the tail
    if (step < 0 || s.len > 90) { s.over = 0.01f; break; }
    bool ate = step == s.food;
    if (ate) s.len++;
    memmove(s.body + 1, s.body, s.len - 1);
    s.body[0] = step;
    if (ate) snakeFood();
  }
  c.clear();
  float v = s.over > 0 ? fmaxf(0, 1 - s.over / 1.5f) : 1;
  for (int i = s.len - 1; i >= 0; i--) c.px[s.body[i]] = dim(i ? hue(0.33f + i * 0.007f) : Rgb{220, 255, 200}, v * (i ? 1 - 0.55f * i / s.len : 1));
  c.px[s.food] = dim({255, 40, 40}, v * (0.75f + 0.25f * sinf(t * 7)));
}
static void mazes(Canvas& c, float dt, bool fresh, float t) {
  auto& m = S.maze;
  static const int d2[4] = {2, -2, 32, -32};
  if (fresh || (m.mode == 2 && m.wait > 4)) { memset(&m, 0, sizeof m); m.stack[0] = 0; m.depth = 1; m.open[0] = 1; }
  m.wait += dt;
  while (m.mode == 0 && m.wait > 0.045f) {                // dig passages, backing up at dead ends
    m.wait -= 0.045f;
    int at = m.stack[m.depth - 1], can[4], n = 0, x = at & 15, y = at >> 4;
    if (x < 14 && !m.open[at + 2]) can[n++] = 0;
    if (x > 1 && !m.open[at - 2]) can[n++] = 1;
    if (y < 14 && !m.open[at + 32]) can[n++] = 2;
    if (y > 1 && !m.open[at - 32]) can[n++] = 3;
    if (n) { int k = d2[can[int(rnd() * (n - 0.01f))]]; m.open[at + k / 2] = m.open[at + k] = 1; m.stack[m.depth++] = at + k; }
    else if (!--m.depth) { m.mode = 1; m.step = 0; m.wait = -0.6f; m.path[0] = 0; }
  }
  while (m.mode == 1 && m.wait > 0.06f) {                 // then walk to the far corner
    m.wait -= 0.06f;
    int n = way(m.path[m.step], 14 * 16 + 14, [&m](int p) { return m.open[p] != 0; });
    if (n < 0 || m.step > 253) { m.mode = 2; break; }
    m.path[++m.step] = n;
    if (n == 14 * 16 + 14) { m.mode = 2; m.wait = 0; }
  }
  for (int i = 0; i < 256; i++) c.px[i] = m.open[i] ? Rgb{35, 45, 95} : Rgb{0, 0, 0};
  if (m.mode == 0 && m.depth) c.px[m.stack[m.depth - 1]] = {255, 255, 255};
  else for (int i = 0; i <= m.step; i++) c.px[m.path[i]] = dim(hue(0.12f + i * 0.006f), m.mode == 2 ? 0.7f + 0.3f * sinf(t * 5 - i * 0.35f) : 1);
  c.px[14 * 16 + 14] = {60, 255, 90};
}
static void helix(Canvas& c, float t) {
  static const Rgb rung[4] = {{255, 80, 80}, {80, 200, 255}, {255, 210, 60}, {110, 240, 120}};
  c.clear();
  for (int y = 0; y < 16; y++) {
    float a = y * 0.42f + t * 1.3f, x = 5.2f * sinf(a), z = cosf(a);
    int row = y + (int)(t * 1.3f / 0.42f);
    if (((y + 1) & 1) && fabsf(x) > 1.6f) for (float k = -fabsf(x) + 1; k < fabsf(x); k++) c.set((int)(8 + k), y, dim(rung[(row / 2 + (k > 0)) & 3], 0.38f));
    for (int s = 0; s < 2; s++) {                         // the strand in front is drawn last
      float side = (z > 0) == (s == 1) ? 1 : -1, near_ = z * side;
      glow(c, 8 + x * side, y + 0.5f, dim(side > 0 ? Rgb{70, 160, 255} : Rgb{255, 90, 200}, 0.62f + 0.38f * near_));
    }
  }
}
static void code(Canvas& c, float dt, bool fresh, float t) {
  if (fresh) { S.dots.trail.clear(); for (int x = 0; x < 16; x++) S.dots.trail.px[x] = {uint8_t(rnd() * 200), uint8_t(60 + rnd() * 120), 0}; }
  Rgb* col = S.dots.trail.px;                             // per column: r = how far down (x 0.1), g = speed (x 0.1)
  c.clear();
  for (int x = 0; x < 16; x++) {
    float y = fmodf(col[x].r * 0.13f + t * col[x].g * 0.07f, 27);
    for (int j = 0; j < 16; j++) {
      float d = y - j;
      if (d < 0 || d > 11) continue;
      float flick = 0.7f + 0.3f * sinf(j * 12.9f + x * 7.7f + floorf(t * 5 + x) * 2.4f);
      c.set(x, j, d < 1 ? Rgb{190, 255, 200} : dim({15, 230, 60}, powf(1 - d / 11, 1.4f) * flick));
    }
  }
  (void)dt;
}

void drawExtra(Canvas& c, int scene, uint32_t ms) {
  static int last = -1; static uint32_t lastMs = 0;
  float dt = (ms - lastMs) / 1000.0f, t = (ms % 6283185) / 1000.0f;
  bool fresh = scene != last || dt > 1;
  if (dt > 0.1f) dt = 0.1f;
  last = scene; lastMs = ms;
  switch (scene) {
    case SC_LAVA:      lava(c, t); break;
    case SC_RIPPLES:   ripples(c, dt, fresh, t); break;
    case SC_FIREFLIES: fireflies(c, dt, fresh, t); break;
    case SC_BALLS:     balls(c, dt, fresh); break;
    case SC_SPARKLES:  sparkles(c, dt, fresh, t); break;
    case SC_FIREWORKS: drawTheme(c, TH_NEWYEAR, ms); break;
    case SC_TUNNEL:    tunnel(c, t); break;
    case SC_PLANETS:   planets(c, dt, fresh, t); break;
    case SC_FISH:      fishtank(c, dt, fresh, t); break;
    case SC_SAND:      sandfall(c, dt, fresh, t); break;
    case SC_SNAKE:     snakeGame(c, dt, fresh, t); break;
    case SC_MAZE:      mazes(c, dt, fresh, t); break;
    case SC_HELIX:     helix(c, t); break;
    case SC_CODE:      code(c, dt, fresh, t); break;
    default:           c.clear();
  }
}
