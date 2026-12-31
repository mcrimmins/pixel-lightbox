#include "scenes.h"
#include "paint.h"
#include <math.h>
#include <string.h>

static uint32_t seed = 2463534242u;
void sceneSeed(uint32_t s) { seed = s | 1; }
static uint32_t next() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
float rnd() { return (next() & 0xFFFF) / 65536.0f; }

// ---------------- animations ----------------
static void stars(Canvas& c, float dt, bool fresh) {      // flying through space
  static struct { float x, y, z; uint8_t tint; } s[34];
  c.clear();
  for (auto& p : s) {
    if (fresh || p.z <= 0.12f) { p.x = rnd() * 2 - 1; p.y = rnd() * 2 - 1; p.z = fresh ? 0.15f + rnd() * 0.85f : 1; p.tint = next(); }
    p.z -= dt * 0.22f;
    if (p.z <= 0.12f) continue;
    float x = 8 + p.x * 3.2f / p.z, y = 8 + p.y * 3.2f / p.z, b = 1.15f - p.z;
    if (x < 0 || x >= 16 || y < 0 || y >= 16) { p.z = 0; continue; }
    Rgb tint = p.tint < 40 ? Rgb{255, 190, 120} : p.tint < 110 ? Rgb{130, 170, 255} : Rgb{255, 255, 255};
    brighter(c, (int)x, (int)y, dim(tint, b));
  }
}
static void plasma(Canvas& c, float t) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float v = sinf(x * 0.35f + t * 0.7f) + sinf(y * 0.31f - t * 0.5f) + sinf((x + y) * 0.22f + t * 0.4f)
            + sinf(sqrtf((x - 8) * (x - 8) + (y - 7) * (y - 7) + 1.0f) * 0.55f - t * 0.8f);
    c.px[y * 16 + x] = dim(hue(v * 0.13f + t * 0.02f), 0.75f + 0.25f * sinf(v * 2));
  }
}
static void fire(Canvas& c, float dt, bool fresh) {
  static float h[17][16], wait = 0;
  if (fresh) memset(h, 0, sizeof h);
  for (wait += dt; wait > 0.05f; wait -= 0.05f) {
    for (int x = 0; x < 16; x++) h[16][x] = h[16][x] * 0.4f + (0.55f + rnd() * 0.75f) * 0.6f;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
      int l = x ? x - 1 : 0, r = x < 15 ? x + 1 : 15, two = y < 15 ? y + 2 : 16;
      float v = (h[y + 1][l] + h[y + 1][x] * 2 + h[y + 1][r] + h[two][x]) / 5 - 0.03f - rnd() * 0.13f;
      h[y][x] = v < 0 ? 0 : v;
    }
  }
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float v = h[y][x] > 1 ? 1 : h[y][x];
    c.px[y * 16 + x] = v < 0.35f ? dim({190, 20, 0}, v / 0.35f) : v < 0.7f ? mix({190, 20, 0}, {255, 130, 0}, (v - 0.35f) / 0.35f) : mix({255, 130, 0}, {255, 225, 110}, (v - 0.7f) / 0.3f);
  }
}
static void rain(Canvas& c, float dt, bool fresh, float t) {        // coloured drops with tails
  static float y[16], v[16], tint[16];
  c.clear();
  for (int x = 0; x < 16; x++) {
    if (fresh || y[x] > 24) { y[x] = fresh ? rnd() * 34 - 12 : -rnd() * 10; v[x] = 5 + rnd() * 8; tint[x] = rnd() * 0.18f; }
    y[x] += v[x] * dt;
    for (int k = 0; k < 7; k++) c.set(x, (int)floorf(y[x]) - k, k ? dim(hue(0.5f + tint[x] + t * 0.01f), powf(0.68f, k)) : Rgb{220, 240, 255});
  }
}
static void life(Canvas& c, float dt, bool fresh, float t) {        // Conway's game of life, wrapping at the edges
  static uint8_t a[256], b[256];
  static float glow[256], wait = 0, age = 0;
  static uint32_t past[6]; static int same = 0;
  if (fresh || same > 12 || age > 75) { for (auto& p : a) p = rnd() < 0.33f; same = 0; age = 0; if (fresh) memset(glow, 0, sizeof glow); }
  age += dt;
  for (wait += dt; wait > 0.22f; wait -= 0.22f) {
    uint32_t sum = 0;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
      int n = 0;
      for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if (i || j) n += a[((y + j) & 15) * 16 + ((x + i) & 15)];
      b[y * 16 + x] = n == 3 || (n == 2 && a[y * 16 + x]);
      sum = sum * 31 + b[y * 16 + x];
    }
    memcpy(a, b, sizeof a);
    bool seen = false;
    for (uint32_t p : past) seen |= p == sum;
    memmove(past, past + 1, sizeof past - sizeof past[0]); past[5] = sum;
    same = seen ? same + 1 : 0;
  }
  for (int i = 0; i < 256; i++) {
    glow[i] += ((a[i] ? 1.0f : 0.0f) - glow[i]) * (a[i] ? 0.35f : 0.12f);
    c.px[i] = dim(hue(0.35f + (i % 16 + i / 16) * 0.012f + t * 0.015f), glow[i] < 0.04f ? 0 : glow[i]);
  }
}
static void moon(Canvas& c, float cx, float cy, float r, Rgb col, float v) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float d = hypotf(x + 0.5f - cx, y + 0.5f - cy), e = hypotf(x + 0.5f - cx - r * 0.55f, y + 0.5f - cy + r * 0.3f);
    if (d <= r && e > r * 0.85f) c.set(x, y, dim(col, v));
  }
}
// ---------------- calm ones ----------------
static float grain(int x, int y) { uint32_t h = x * 374761393u + y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f; }
static float noise(float x, float y) {                    // smooth random hills, 0 to 1
  int i = (int)floorf(x), j = (int)floorf(y);
  float a = x - i, b = y - j;
  a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b);
  float u = grain(i, j) + (grain(i + 1, j) - grain(i, j)) * a, v = grain(i, j + 1) + (grain(i + 1, j + 1) - grain(i, j + 1)) * a;
  return u + (v - u) * b;
}
static void aurora(Canvas& c, float t) {
  for (int x = 0; x < 16; x++) {
    float mid = 6.5f + 3.2f * sinf(x * 0.28f + t * 0.23f) + 1.8f * sinf(x * 0.55f - t * 0.17f), v = 0.45f + 0.55f * noise(x * 0.45f + t * 0.35f, t * 0.2f);
    for (int y = 0; y < 16; y++) {
      float d = y - mid, f = d > 0 ? expf(-d * d * 0.35f) : expf(d * 0.24f);      // a sharp lower edge, fading upward
      Rgb col = mix({40, 255, 120}, {130, 50, 220}, fminf(1, fmaxf(0, -d / 8)));
      c.px[y * 16 + x] = mix({2, 4, 18}, col, f * v);
    }
  }
}
static void waves(Canvas& c, float t) {
  static const Rgb deep[4] = {{10, 60, 120}, {10, 95, 160}, {15, 135, 185}, {40, 185, 200}};
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) c.px[y * 16 + x] = mix({20, 14, 50}, {200, 90, 60}, fminf(1, y / 9.0f));
  for (int k = 3; k >= 0; k--) {
    int layer = 3 - k;
    for (int x = 0; x < 16; x++) {
      float top = 5 + layer * 2.8f + 1.3f * sinf(x * (0.42f - layer * 0.04f) + t * (0.45f + layer * 0.17f) + layer * 2) + 0.4f * sinf(x * 0.9f - t * 0.6f);
      for (int y = (int)top; y < 16; y++) { float f = y + 1 - top; if (f > 0) c.set(x, y, mix(c.px[y * 16 + x], mix(deep[k], {190, 240, 245}, f < 1.2f ? 0.35f : 0), f > 1 ? 1 : f)); }
    }
  }
}
static void clouds(Canvas& c, float t) {
  float day = 0.5f + 0.5f * sinf(t * 0.02f);              // drifts between noon and dusk
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    Rgb sky = mix(mix({60, 40, 110}, {240, 110, 60}, y / 15.0f), mix({15, 70, 190}, {80, 160, 235}, y / 15.0f), day);
    float n = 0.65f * noise(x * 0.2f + t * 0.22f, y * 0.33f + t * 0.03f) + 0.35f * noise(x * 0.45f + t * 0.4f, y * 0.6f + 9);
    float f = (n - 0.46f) * 4.5f;
    c.px[y * 16 + x] = mix(sky, mix({250, 170, 150}, {240, 245, 255}, day), f < 0 ? 0 : f > 1 ? 1 : f);
  }
}
static void kaleido(Canvas& c, float t) {
  for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
    float a = x + 0.5f, b = y + 0.5f;
    if (a < b) { float s = a; a = b; b = s; }             // one eighth, mirrored into the rest
    float v = sinf(a * 0.75f - t * 0.6f) + sinf(b * 0.95f + t * 0.45f) + sinf((a + b) * 0.5f - t * 0.35f) + sinf((a - b) * 0.8f + t * 0.5f);
    Rgb col = dim(hue(v * 0.14f + hypotf(a, b) * 0.03f + t * 0.025f), 0.3f + 0.7f * fabsf(sinf(v * 1.2f)));
    for (int k = 0; k < 4; k++) c.set(k & 1 ? 8 + x : 7 - x, k & 2 ? 8 + y : 7 - y, col);
  }
}

static void night(Canvas& c, float t) {                   // warm, and dark enough to sleep near
  static const uint8_t at[5][2] = {{13, 2}, {11, 6}, {14, 9}, {2, 13}, {9, 14}};
  c.clear();
  moon(c, 6.5f, 7, 5, {255, 140, 30}, 1);
  for (int i = 0; i < 5; i++) c.set(at[i][0], at[i][1], dim({255, 120, 20}, 0.6f + 0.4f * sinf(t * 0.5f + i * 1.7f)));
}

void drawAnimation(Canvas& c, int scene, uint32_t ms) {
  static int last = -1; static uint32_t lastMs = 0;
  float dt = (ms - lastMs) / 1000.0f, t = (ms % 6283185) / 1000.0f;
  bool fresh = scene != last || dt > 1;
  if (dt > 0.1f) dt = 0.1f;
  last = scene; lastMs = ms;
  switch (scene) {
    case SC_STARS:  stars(c, dt, fresh); break;
    case SC_PLASMA: plasma(c, t); break;
    case SC_FIRE:   fire(c, dt, fresh); break;
    case SC_RAIN:   rain(c, dt, fresh, t); break;
    case SC_LIFE:   life(c, dt, fresh, t); break;
    case SC_NIGHT:  night(c, t); break;
    case SC_AURORA: aurora(c, t); break;
    case SC_WAVES:  waves(c, t); break;
    case SC_CLOUDS: clouds(c, t); break;
    case SC_KALEIDO: kaleido(c, t); break;
    default:        c.clear();
  }
}

// ---------------- pictures that follow the sound ----------------
static void bars(Canvas& c, const SoundView& v, float dt, float t) {
  static float h[16], peak[16], hang[16];
  c.clear();
  for (int x = 0; x < 16; x++) {
    float want = v.band[x] * 16;
    h[x] = want > h[x] ? h[x] + (want - h[x]) * fminf(1, dt * 28) : fmaxf(want, h[x] - dt * 26);
    if (h[x] >= peak[x]) { peak[x] = h[x]; hang[x] = 0.35f; } else if ((hang[x] -= dt) < 0) peak[x] = fmaxf(h[x], peak[x] - dt * 11);
    for (int y = 0; y < 16; y++) {
      float f = h[x] - y;
      if (f > 0.08f) c.set(x, 15 - y, dim(hue(0.36f - y * 0.024f + t * 0.01f), f > 1 ? 1 : powf(f, 0.45f)));
    }
    int p = (int)peak[x];
    if (peak[x] > 0.8f) c.set(x, 15 - (p > 15 ? 15 : p), {235, 235, 255});
  }
}
static void pulse(Canvas& c, const SoundView& v, float dt, float t) {
  static struct { float r, h; } ring[5];
  static uint32_t beats = 0; static int nextRing = 0; static float core = 0;
  if (v.beats != beats) { beats = v.beats; ring[nextRing] = {1, t * 0.05f + nextRing * 0.13f}; nextRing = (nextRing + 1) % 5; }
  float want = 1.1f + v.loud * 5 + 0.35f * sinf(t * 1.3f);          // breathes when it is quiet
  core += (want - core) * fminf(1, dt * 14);
  for (auto& q : ring) if (q.r > 0) { q.r += dt * 11; if (q.r > 13) q.r = 0; }
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float d = hypotf(x - 7.5f, y - 7.5f);
    Rgb o = {0, 0, 0};
    for (auto& q : ring) if (q.r > 0) { float e = 1 - fabsf(d - q.r) / 1.3f; if (e > 0) { Rgb k = dim(hue(q.h), e * (1 - q.r / 13)); if (k.r + k.g + k.b > o.r + o.g + o.b) o = k; } }
    float e = core - d + 0.5f;
    if (e > 0) { Rgb k = dim(hue(t * 0.05f + d * 0.03f), fminf(1, e) * (0.55f + 0.45f * v.loud)); if (k.r + k.g + k.b > o.r + o.g + o.b) o = k; }
    c.px[y * 16 + x] = o;
  }
}
void drawSound(Canvas& c, int scene, const SoundView& v, uint32_t ms) {
  static uint32_t last = 0;
  float dt = fminf((ms - last) / 1000.0f, 0.1f), t = (ms % 6283185) / 1000.0f;
  last = ms;
  if (scene == SC_BARS) bars(c, v, dt, t); else pulse(c, v, dt, t);
}

// ---------------- weather ----------------
static const Rgb SUN = {255, 190, 30}, MOON = {225, 225, 190}, CLOUD = {150, 165, 185}, STORM = {85, 95, 120};

static void cloud(Canvas& c, int x, int y, Rgb col) {
  static const uint16_t m[5] = {0b0001110000, 0b0111111100, 0b1111111110, 0b1111111111, 0b0111111110};
  for (int j = 0; j < 5; j++) for (int i = 0; i < 10; i++) if (m[j] >> (9 - i) & 1) c.set(x + i, y + j, j == 4 ? dim(col, 0.7f) : col);
}
static void sun(Canvas& c, float cx, float cy, float r, float t) {
  for (int y = 0; y < 10; y++) for (int x = 0; x < 16; x++) {
    float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = hypotf(dx, dy);
    if (d <= r) c.set(x, y, SUN);
    else if (d > r + 0.7f && d < r + 2.4f) {              // rays, turning slowly
      float ray = cosf((atan2f(dy, dx) + t * 0.35f) * 8);
      if (ray > 0.1f) c.set(x, y, dim(SUN, 0.65f * ray));
    }
  }
}
void drawMoon(Canvas& c, float cx, float cy, float r, float p) {   // lit from the right while it grows, from the left while it shrinks
  float edge = cosf(2 * (float)M_PI * p);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
    if (hypotf(dx, dy) > r) continue;
    float line = sqrtf(r * r - dy * dy) * edge, f = (p < 0.5f ? dx - line : -line - dx) + 0.5f;
    c.set(x, y, mix({22, 26, 42}, MOON, f < 0 ? 0 : f > 1 ? 1 : f));   // the dark part stays faintly visible
  }
}
static void nightSky(Canvas& c, float t) {
  static const uint8_t at[5][2] = {{2, 1}, {13, 2}, {1, 6}, {14, 7}, {4, 9}};
  for (int i = 0; i < 5; i++) c.set(at[i][0], at[i][1], dim({200, 215, 255}, 0.5f + 0.4f * sinf(t * 1.3f + i * 2)));
}
void drawSky(Canvas& c, int kind, bool dark, float phase, float t) {          // the top ten rows
  int sway = (int)lroundf(sinf(t * 0.6f));
  if (dark && (kind == SKY_CLEAR || kind == SKY_PARTLY)) nightSky(c, t);
  switch (kind) {
    case SKY_CLEAR:
      if (dark) drawMoon(c, 8, 5, 4.4f, phase); else sun(c, 8, 5, 2.7f, t);
      break;
    case SKY_PARTLY:
      if (dark) drawMoon(c, 11, 4, 3.6f, phase); else sun(c, 10.5f, 3.8f, 2.3f, t);
      cloud(c, 2 + sway, 5, CLOUD);
      break;
    case SKY_CLOUDY:
      cloud(c, 5 - sway, 1, dim(CLOUD, 0.55f)); cloud(c, 1 + sway, 4, CLOUD);
      break;
    case SKY_RAIN: case SKY_STORM: {
      cloud(c, 3, 0, kind == SKY_STORM ? STORM : CLOUD);
      for (int i = 0; i < 5; i++) {
        float f = fmodf(t * 1.6f + i * 0.37f, 1);
        int y = 5 + (int)(f * 5);
        c.set(4 + i * 2 - (y > 7), y, {60, 130, 255});
      }
      float b = fmodf(t, 3.1f);
      if (kind == SKY_STORM && (b < 0.12f || (b > 0.22f && b < 0.45f))) {
        static const uint8_t z[6][2] = {{9, 4}, {8, 5}, {7, 6}, {8, 6}, {7, 7}, {6, 8}};
        for (auto& p : z) c.set(p[0], p[1], {255, 235, 110});
      }
      break;
    }
    case SKY_SNOW:
      cloud(c, 3, 0, CLOUD);
      for (int i = 0; i < 5; i++) {
        float f = fmodf(t * 0.45f + i * 0.43f, 1);
        c.set(4 + i * 2 + (int)lroundf(0.7f * sinf(t + i * 2)), 5 + (int)(f * 5), {235, 240, 255});
      }
      break;
    default:                                              // fog, haze, dust
      for (int j = 0; j < 4; j++) for (int x = 0; x < 16; x++) {
        float v = 0.55f + 0.45f * sinf(x * 0.5f + j * 1.9f + t * (j & 1 ? 0.7f : -0.5f));
        c.set(x, 1 + j * 2, dim({170, 165, 150}, v));
      }
  }
}

Rgb warmth(float f) {                              // blue when cold, orange when hot
  static const struct { float at; Rgb c; } k[] = {{25, {90, 130, 255}}, {50, {70, 200, 255}}, {68, {90, 235, 130}}, {82, {255, 205, 50}}, {98, {255, 110, 20}}, {110, {255, 40, 30}}};
  if (f <= k[0].at) return k[0].c;
  for (int i = 1; i < 6; i++) if (f < k[i].at) return mix(k[i - 1].c, k[i].c, (f - k[i - 1].at) / (k[i].at - k[i - 1].at));
  return k[5].c;
}
void arrow(Canvas& c, int y, bool up, Rgb col) {
  for (int j = 0; j < 3; j++) for (int x = 2 - j; x <= 2 + j; x++) c.set(x, up ? y + 1 + j : y + 3 - j, col);
}

// ---------------- alerts: a warning sign and the name going past ----------------
static const struct { char ch; uint8_t w, row[5]; } FONT[] = {
  {'A',3,{2,5,7,5,5}},{'B',3,{6,5,6,5,6}},{'C',3,{3,4,4,4,3}},{'D',3,{6,5,5,5,6}},{'E',3,{7,4,6,4,7}},{'F',3,{7,4,6,4,4}},{'G',3,{3,4,5,5,3}},
  {'H',3,{5,5,7,5,5}},{'I',1,{1,1,1,1,1}},{'J',3,{1,1,1,5,2}},{'K',3,{5,5,6,5,5}},{'L',3,{4,4,4,4,7}},{'M',5,{17,27,21,17,17}},{'N',4,{9,13,11,9,9}},
  {'O',3,{2,5,5,5,2}},{'P',3,{6,5,6,4,4}},{'Q',3,{2,5,5,6,3}},{'R',3,{6,5,6,5,5}},{'S',3,{3,4,2,1,6}},{'T',3,{7,2,2,2,2}},{'U',3,{5,5,5,5,7}},
  {'V',3,{5,5,5,5,2}},{'W',5,{17,17,21,27,17}},{'X',3,{5,5,2,5,5}},{'Y',3,{5,5,2,2,2}},{'Z',3,{7,1,2,4,7}},{'-',2,{0,0,3,0,0}},{'/',3,{1,1,2,4,4}}};
static int letter(Canvas* c, int x, int y, char ch, Rgb col) {      // returns its width
  if (ch >= 'a' && ch <= 'z') ch -= 32;
  if (ch >= '0' && ch <= '9') { if (c) drawNumber(*c, x, y, ch - '0', col); return 3; }
  for (auto& f : FONT) if (f.ch == ch) {
    if (c) for (int j = 0; j < 5; j++) for (int i = 0; i < f.w; i++) if (f.row[j] >> (f.w - 1 - i) & 1) c->set(x + i, y + j, col);
    return f.w;
  }
  return 1;
}
int textWidth(const char* s) { int n = 0; for (; *s; s++) n += letter(nullptr, 0, 0, *s, {}) + 1; return n; }
static const float SCROLL = 13;                           // pixels a second
uint32_t alertMs(const char* s) { return (uint32_t)((textWidth(s) + 17) * 1000 / SCROLL); }

void drawAlert(Canvas& c, const char* text, int sev, uint32_t ms) {
  c.clear();
  Rgb col = sev >= SEV_SEVERE ? Rgb{255, 45, 25} : sev == SEV_MODERATE ? Rgb{255, 140, 0} : Rgb{255, 220, 40};
  float v = 0.7f + 0.3f * sinf(ms / 1000.0f * 5);
  for (int j = 0; j < 8; j++) for (int x = 0; x < 16; x++) if (fabsf(x + 0.5f - 8) <= 0.6f + j * 0.8f) c.set(x, j, dim(col, v));
  for (int j = 2; j < 7; j++) if (j != 5) { c.set(7, j, {0, 0, 0}); c.set(8, j, {0, 0, 0}); }
  int x = 16 - (int)(ms * SCROLL / 1000);
  for (const char* p = text; *p; p++) x += letter(&c, x, 10, *p, {255, 255, 255}) + 1;
}
