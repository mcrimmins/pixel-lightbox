#include "themes.h"
#include "paint.h"
#include <string.h>

int holidayOn(const tm& t) {
  int m = t.tm_mon + 1, d = t.tm_mday;
  if ((m == 12 && d == 31) || (m == 1 && d == 1)) return TH_NEWYEAR;
  if (m == 2 && (d == 13 || d == 14)) return TH_VALENTINE;
  if (m == 3 && d == 17) return TH_CLOVER;
  if (m == 7 && (d == 3 || d == 4)) return TH_JULY4;
  if (m == 10 && d >= 24) return TH_PUMPKIN;
  if (m == 11) { int ahead = 4 - t.tm_wday, day = d + ahead; if (ahead >= 0 && ahead <= 3 && day >= 22 && day <= 28) return TH_THANKS; }   // Monday to the fourth Thursday
  if (m == 12 && d <= 26) return TH_TREE;
  return TH_NONE;
}
int seasonOn(const tm& t) {
  int md = (t.tm_mon + 1) * 100 + t.tm_mday;
  if (md >= 1201 || md < 301) return TH_WINTER;
  if (md < 501) return TH_SPRING;
  if (md < 615) return TH_SUMMER;
  if (md < 1001) return TH_MONSOON;                       // June 15 to September 30
  return TH_AUTUMN;
}
const char* themeName(int i) {
  static const char* n[THEMES] = {"", "New Year", "Valentine's Day", "St. Patrick's Day", "Independence Day", "Halloween", "Thanksgiving", "Christmas", "Winter", "Spring", "Dry summer", "Monsoon", "Autumn"};
  return n[i];
}
void themeColors(int i, Rgb& a, Rgb& b) {
  switch (i) {
    case TH_NEWYEAR:   a = {255, 200, 60};  b = {200, 210, 255}; break;
    case TH_VALENTINE: a = {255, 40, 70};   b = {255, 130, 180}; break;
    case TH_CLOVER:    a = {40, 220, 70};   b = {150, 255, 120}; break;
    case TH_JULY4:     a = {255, 40, 40};   b = {60, 110, 255}; break;
    case TH_PUMPKIN:   a = {255, 110, 0};   b = {170, 60, 255}; break;
    case TH_THANKS:    a = {255, 120, 20};  b = {255, 200, 80}; break;
    case TH_TREE:      a = {255, 40, 30};   b = {40, 210, 70}; break;
  }
}

// A picture as text: one letter per pixel, looked up in a small colour list. A dot is empty.
struct Ink { char ch; Rgb c; };
static void stamp(Canvas& c, int x, int y, const char* const* rows, int n, const Ink* ink, int inks, float v = 1) {
  for (int j = 0; j < n; j++) for (int i = 0; rows[j][i]; i++)
    for (int k = 0; k < inks; k++) if (ink[k].ch == rows[j][i]) c.set(x + i, y + j, dim(ink[k].c, v));
}

static void saguaro(Canvas& c, int x, Rgb col, bool snow) {
  static const char* s[10] = {"..gg...", "..gg...", "..gg..g", "g.gg..g", "g.gg..g", "g.ggggg", "gggg...", "..gg...", "..gg...", "..gg..."};
  Ink ink[] = {{'g', col}};
  stamp(c, x, 5, s, 10, ink, 1);
  if (snow) { Rgb w = {235, 240, 255}; c.set(x + 2, 4, w); c.set(x + 3, 4, w); c.set(x, 7, w); c.set(x + 6, 6, w); }
}

static void fireworks(Canvas& c, float dt, bool fresh, bool flag) {
  static struct { float x, y, top, age, h, hue2; bool up; struct { float x, y, vx, vy; } p[16]; } s[3];
  c.clear();
  for (int n = 0; n < 3; n++) {
    auto& f = s[n];
    if (fresh || (!f.up && f.age > 1.9f)) { f.up = true; f.x = 3 + rnd() * 10; f.y = 16 + (fresh ? n * 7 : rnd() * 9); f.top = 3 + rnd() * 4; f.h = rnd(); f.hue2 = rnd(); }
    auto colour = [&](int i) { return flag ? (int(f.h * 3) == 0 ? Rgb{255, 40, 30} : int(f.h * 3) == 1 ? Rgb{255, 255, 255} : Rgb{50, 90, 255}) : hue(i & 1 ? f.h : f.h + f.hue2 * 0.15f); };
    if (f.up) {
      f.y -= dt * 13;
      for (int k = 0; k < 3; k++) brighter(c, (int)f.x, (int)floorf(f.y) + k, dim({255, 210, 140}, 0.8f - k * 0.3f));
      if (f.y <= f.top) {
        f.up = false; f.age = 0;
        for (int i = 0; i < 16; i++) { float a = i * 0.3927f + rnd() * 0.2f, v = (i & 1 ? 6.5f : 3.6f) * (0.85f + rnd() * 0.3f); f.p[i] = {f.x, f.y, cosf(a) * v, sinf(a) * v}; }
      }
    } else {
      f.age += dt;
      float v = f.age < 0.12f ? 1 : 1 - (f.age - 0.12f) / 1.7f;
      for (int i = 0; i < 16; i++) {
        auto& p = f.p[i];
        p.vx *= 1 - 1.5f * dt; p.vy = p.vy * (1 - 1.5f * dt) + 3.2f * dt;
        p.x += p.vx * dt; p.y += p.vy * dt;
        float tw = f.age > 0.9f ? 0.5f + rnd() * 0.5f : 1;
        if (v > 0.03f) brighter(c, (int)floorf(p.x), (int)floorf(p.y), dim(f.age < 0.12f ? Rgb{255, 255, 255} : colour(i), v * tw));
      }
    }
  }
}
static void heart(Canvas& c, float t) {
  static const char* big[10] = {"..rrr.rrr..", ".rrrrrrrrr.", "rpprrrrrrrr", "rpprrrrrrrr", "rrrrrrrrrrr", ".rrrrrrrrr.", "..rrrrrrr..", "...rrrrr...", "....rrr....", ".....r....."};
  static const char* few[8]  = {".rr...rr.", "rrrr.rrrr", "rpprrrrrr", "rrrrrrrrr", ".rrrrrrr.", "..rrrrr..", "...rrr...", "....r...."};
  static const Ink ink[] = {{'r', {255, 25, 50}}, {'p', {255, 140, 165}}};
  c.clear();
  float b = fmodf(t, 1.15f);                              // lub-dub
  bool on = b < 0.16f || (b > 0.30f && b < 0.46f);
  if (on) stamp(c, 3, 3, big, 10, ink, 2); else stamp(c, 4, 4, few, 8, ink, 2, 0.75f);
}
static void clover(Canvas& c, float t) {
  static const char* s[14] = {"....gg.gg....", "...gggggggg..", "...ggggggg...", "....ggggg....", ".gg..ggg..gg.", "ggggg.g.ggggg", "gggggggggggggg", "ggggg.g.ggggg", ".ggg..g..ggg.", "......s......", "......s......", ".....ss......", "....ss.......", "............."};
  c.clear();
  for (int j = 0; j < 14; j++) for (int i = 0; s[j][i] && i < 14; i++) {
    if (s[j][i] == '.') continue;
    float v = 0.7f + 0.3f * sinf((i + j) * 0.45f - t * 2.2f);           // a slow gleam
    c.set(1 + i, 1 + j, dim(s[j][i] == 'g' ? Rgb{25, 215, 60} : Rgb{20, 130, 40}, v));
  }
}
static void pumpkin(Canvas& c, float t) {
  static const char* s[14] = {".......kk.......", ".......k........", "...oooodoooo....", "..oodooodooodoo.", ".oodoooodoooodoo", ".odyyoodooyydoo.", ".odyyyodoyyydoo.", ".oodoooyyoooodoo", ".oodooooooooodoo", ".odyoyoyoyoyydoo", ".oodyyyyyyyydoo.", "..oodyyyyyydoo..", "...oodooooodoo..", "....ooooooooo..."};
  static float glow = 1;
  glow += (0.55f + 0.45f * rnd() - glow) * 0.22f;         // a candle inside
  Ink ink[] = {{'o', {235, 85, 0}}, {'d', {165, 50, 0}}, {'k', {50, 130, 30}}, {'y', dim({255, 215, 50}, glow)}};
  c.clear();
  stamp(c, 0, 1, s, 14, ink, 4);
  (void)t;
}
static void leaves(Canvas& c, float dt, bool fresh, float t) {
  static struct { float x, y, v, p; uint8_t k; } l[11];
  static const Rgb col[5] = {{255, 90, 0}, {220, 30, 10}, {255, 170, 20}, {170, 70, 10}, {240, 130, 10}};
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = {uint8_t(14 - y / 2), uint8_t(7), uint8_t(12 + y / 2)};
  for (int x = 0; x < 16; x++) { int h = 1 + (x * 7 % 5 > 2) + (x > 9 && x < 14); for (int j = 0; j < h; j++) c.set(x, 15 - j, dim(col[(x * 3 + j * 2) % 5], 0.65f)); }
  for (auto& q : l) {
    if (fresh || q.y > 15) { q.x = rnd() * 16; q.y = fresh ? rnd() * 14 : -2 - rnd() * 4; q.v = 1.6f + rnd() * 1.6f; q.p = rnd() * 6; q.k = uint8_t(rnd() * 4.99f); }
    q.y += q.v * dt;
    float s = sinf(t * 1.6f + q.p);
    int x = (int)floorf(q.x + s * 1.6f), y = (int)floorf(q.y);
    c.set(x, y, col[q.k]);
    c.set(s > 0 ? x + 1 : x, s > 0 ? y : y + 1, dim(col[q.k], 0.7f));
  }
}
static void flakes(Canvas& c, float dt, bool fresh, float t, int floor_) {
  static struct { float x, y, v; } f[16];
  int i = 0;
  for (auto& q : f) {
    if (fresh || q.y > floor_) { q.x = rnd() * 16; q.y = fresh ? rnd() * 14 : -rnd() * 4; q.v = 1.4f + rnd() * 1.8f; }
    q.y += q.v * dt;
    c.set((int)floorf(q.x + 0.8f * sinf(t * 0.9f + i++)), (int)floorf(q.y), dim({225, 235, 255}, 0.35f + q.v * 0.2f));
  }
}
static void tree(Canvas& c, float dt, bool fresh, float t) {
  static const uint8_t half[12] = {0, 1, 2, 1, 2, 3, 2, 3, 4, 5, 6, 0};
  c.clear();
  flakes(c, dt, fresh, t, 14);
  for (int x = 0; x < 16; x++) c.set(x, 15, {190, 205, 235});
  for (int j = 0; j < 11; j++) for (int x = 7 - half[j]; x <= 8 + half[j]; x++) c.set(x, 2 + j, dim({10, 135, 40}, 0.75f + 0.25f * ((x + j) & 1)));
  for (int j = 13; j < 15; j++) { c.set(7, j, {110, 60, 20}); c.set(8, j, {110, 60, 20}); }
  static const uint8_t at[12][2] = {{7, 4}, {9, 4}, {6, 6}, {9, 7}, {5, 7}, {7, 9}, {10, 9}, {4, 10}, {8, 11}, {3, 12}, {11, 11}, {12, 12}};
  static const Rgb bulb[4] = {{255, 40, 30}, {255, 200, 40}, {60, 120, 255}, {255, 70, 200}};
  for (int i = 0; i < 12; i++) { float v = sinf(t * 2.3f + i * 2.1f); if (v > -0.4f) c.set(at[i][0], at[i][1], dim(bulb[i % 4], 0.55f + 0.45f * v)); }
  float s = 0.8f + 0.2f * sinf(t * 3);
  for (int x = 6; x < 10; x++) c.set(x, 1, dim({255, 215, 60}, s));
  c.set(7, 0, dim({255, 235, 130}, s)); c.set(8, 0, dim({255, 235, 130}, s));
}
static void winter(Canvas& c, float dt, bool fresh, float t) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = {uint8_t(4 + y), uint8_t(8 + y * 2), uint8_t(40 + y * 3)};
  flakes(c, dt, fresh, t, 14);
  saguaro(c, 5, {25, 125, 60}, true);
  for (int x = 0; x < 16; x++) { c.set(x, 15, {215, 225, 250}); if (x < 4 || x > 11) c.set(x, 14, {170, 185, 220}); }
}
static void spring(Canvas& c, float t) {
  static const Rgb petal[3] = {{255, 90, 170}, {255, 190, 30}, {150, 110, 255}};
  c.clear();
  for (int i = 0; i < 3; i++) {
    int x = 3 + i * 5 + (int)lroundf(0.7f * sinf(t * 0.9f + i * 1.3f)), y = i == 1 ? 4 : 7;
    for (int j = y + 1; j < 15; j++) { float bend = (float)(14 - j) / (14 - y); c.set((int)lroundf(3 + i * 5 + (x - 3 - i * 5) * bend), j, {30, 150, 45}); }
    c.set(3 + i * 5 + 1, 12, {50, 190, 60}); c.set(3 + i * 5 - 1, 11, {50, 190, 60});
    for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) if (a || b) c.set(x + a, y + b, dim(petal[i], a && b ? 0.55f : 1));
    c.set(x, y, {255, 235, 120});
  }
  for (int x = 0; x < 16; x++) c.set(x, 15, x * 5 % 3 ? Rgb{30, 130, 40} : Rgb{50, 170, 50});
  float f = fmodf(t * 0.12f, 1.6f);                       // a butterfly drifts across
  int bx = (int)(f * 18) - 2, by = 2 + (int)lroundf(1.5f * sinf(t * 1.7f));
  bool flap = fmodf(t, 0.4f) < 0.2f;
  c.set(bx, by, {255, 255, 255});
  if (flap) { c.set(bx - 1, by - 1, {90, 200, 255}); c.set(bx + 1, by - 1, {90, 200, 255}); } else { c.set(bx, by - 1, {60, 150, 220}); }
}
static void summer(Canvas& c, float t) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = mix({120, 30, 70}, {255, 120, 20}, fminf(1, y / 11.0f + 0.05f * sinf(t * 1.5f + x * 0.7f + y)));
  for (int y = 0; y < 13; y++) for (int x = 0; x < 16; x++) if (hypotf(x + 0.5f - 11.5f, y + 0.5f - 6) < 3.3f + 0.15f * sinf(t * 2)) c.set(x, y, {255, 215, 70});
  for (int x = 0; x < 16; x++) for (int y = 13 + (x > 8); y < 16; y++) c.set(x, y, {90, 35, 10});
  saguaro(c, 1, {20, 60, 25}, false);
}
static void monsoon(Canvas& c, float dt, bool fresh, float t) {
  static float drop[14][2], bolt = 0, wait = 1.5f; static int bx[12];
  wait -= dt; bolt -= dt;
  if (fresh) for (auto& d : drop) { d[0] = rnd() * 18; d[1] = rnd() * 16; }
  if (wait <= 0) { wait = 1.8f + rnd() * 5; bolt = 0.45f; int x = 2 + int(rnd() * 12); for (int& b : bx) { b = x; x += int(rnd() * 3) - 1; } }
  bool lit = bolt > 0.34f || (bolt > 0.12f && bolt < 0.24f);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float cloud = y < 5 ? 0.7f + 0.3f * sinf(x * 0.6f + t * 0.5f + y) : 0.35f;
    c.px[y * 16 + x] = dim(lit ? Rgb{150, 140, 210} : Rgb{58, 52, 88}, cloud * (lit ? 0.8f : 1));
  }
  if (lit) for (int y = 3; y < 15; y++) { c.set(bx[y - 3], y, {255, 250, 220}); }
  for (auto& d : drop) {
    d[1] += dt * 17; d[0] -= dt * 4;
    if (d[1] > 15) { d[0] = rnd() * 20; d[1] = 3 + rnd() * 2; }
    c.set((int)d[0], (int)d[1], {80, 130, 230});
  }
  saguaro(c, 7, lit ? Rgb{10, 45, 25} : Rgb{15, 85, 40}, false);
  for (int x = 0; x < 16; x++) c.set(x, 15, {60, 35, 20});
}

void drawTheme(Canvas& c, int th, uint32_t ms) {
  static int last = -1; static uint32_t lastMs = 0;
  float dt = (ms - lastMs) / 1000.0f, t = (ms % 6283185) / 1000.0f;
  bool fresh = th != last || dt > 1;
  if (dt > 0.1f) dt = 0.1f;
  last = th; lastMs = ms;
  switch (th) {
    case TH_NEWYEAR:   fireworks(c, dt, fresh, false); break;
    case TH_JULY4:     fireworks(c, dt, fresh, true); break;
    case TH_VALENTINE: heart(c, t); break;
    case TH_CLOVER:    clover(c, t); break;
    case TH_PUMPKIN:   pumpkin(c, t); break;
    case TH_THANKS: case TH_AUTUMN: leaves(c, dt, fresh, t); break;
    case TH_TREE:      tree(c, dt, fresh, t); break;
    case TH_WINTER:    winter(c, dt, fresh, t); break;
    case TH_SPRING:    spring(c, t); break;
    case TH_SUMMER:    summer(c, t); break;
    case TH_MONSOON:   monsoon(c, dt, fresh, t); break;
    default:           c.clear();
  }
}
void drawCountdown(Canvas& c, int s) {
  Rgb col = s <= 10 ? Rgb{255, 60, 40} : Rgb{255, 200, 60};
  c.clear();
  if (s > 9) { drawDigit(c, 1, 4, s / 10 % 10, col); drawDigit(c, 9, 4, s % 10, col); }
  else drawDigit(c, 5, 4, s, col);
  for (int x = 0; x < 16; x++) if (x < s * 16 / 60 + 1) c.set(x, 14, dim(col, 0.4f));
}

void drawSample(Canvas& c, int i) {
  static const char* smile[12] = {"...yyyyyy...", ".yyyyyyyyyy.", ".yyyyyyyyyy.", "yyykyyyykyyy", "yyykyyyykyyy", "yyyyyyyyyyyy", "yykyyyyyykyy", "yyykyyyykyyy", "yyyykkkkyyyy", ".yyyyyyyyyy.", ".yyyyyyyyyy.", "...yyyyyy..."};
  static const char* rocket[14] = {"......ww......", ".....wwww.....", ".....wwww.....", "....wwbbww....", "....wbbbbw....", "....wwbbww....", "....wwwwww....", "....wwwwww....", "...rwwwwwwr...", "..rrwwwwwwrr..", "..rr.oooo.rr..", ".....oyyo.....", "......yy......", "......y......."};
  static const char* fish[9] = {"......ooo......", "o...oooooooo...", "oo.ooowoooooo..", "ooooowwoooookoo", ".oooowwoooooooo", "ooooowwooooooo.", "oo.ooowoooooo..", "o...oooooooo...", "......ooo......"};
  static const Ink ink[] = {{'y', {255, 205, 30}}, {'k', {25, 15, 0}}, {'w', {225, 230, 240}}, {'b', {50, 130, 255}}, {'r', {230, 35, 35}}, {'o', {255, 110, 10}}};
  c.clear();
  switch (i % SAMPLES) {
    case 0: stamp(c, 2, 2, smile, 12, ink, 6); break;
    case 1: stamp(c, 1, 1, rocket, 14, ink, 6); break;
    case 2: for (int k = 0; k < 256; k++) c.px[k] = {0, 12, 40}; stamp(c, 0, 3, fish, 9, ink, 6); break;
    default: for (int k = 0; k < 256; k++) c.px[k] = mix({30, 10, 70}, {255, 100, 30}, k / 16 / 15.0f); saguaro(c, 5, {15, 70, 30}, false); for (int x = 0; x < 16; x++) c.set(x, 15, {60, 25, 10});
  }
}
