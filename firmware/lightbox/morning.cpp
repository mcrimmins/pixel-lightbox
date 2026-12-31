#include "morning.h"
#include "paint.h"
#include "themes.h"

static const Rgb ICE = {120, 190, 255}, WATER = {50, 130, 255}, PALE = {225, 230, 240};

static int hoursLeft(const Weather& w, time_t t, int& first) {      // the forecast starts at a fixed hour, so skip those gone by
  first = w.hours && t > w.hourStart ? (int)((t - w.hourStart) / 3600) : 0;
  int n = w.hours - first;
  return n < 0 ? 0 : n > 16 ? 16 : n;
}
static int rainSoon(const Weather& w) { int r = 0; for (int i = 0; i < w.periods && i < 2; i++) if (w.period[i].rain > r) r = w.period[i].rain; return r; }

bool morningHas(int s, const Weather& w, const Today& d) {
  int hi = wxHigh(w), lo = wxLow(w), first;
  switch (s) {
    case W_NOW:    return w.nowOk || w.periods;
    case W_HILO:   return hi >= 0 && lo >= 0;
    case W_HOURS:  return hoursLeft(w, d.t, first) >= 8;
    case W_RAIN:   return rainSoon(w) >= 20;
    case W_WIND:   return w.nowOk && w.windMph >= 15;
    case W_FREEZE: return lo >= 0 && w.period[lo].temp <= 32;
    case W_DEW:    return w.nowOk && w.dewF > -100 && seasonOn(d.local) == TH_MONSOON;
    case W_SUN:    { bool up; return nextSun(d.t, d.local, d.lat, d.lon, up) != 0; }
    default:       return true;
  }
}

static void degree(Canvas& c, int x, int y, Rgb col) { for (int i = 0; i < 4; i++) c.set(x + i % 2, y + i / 2, dim(col, 0.6f)); }
static void below(Canvas& c, int v, Rgb col, char unit) {           // a number along the bottom: ' ', 'd' for degrees or '%'
  int wide = numberWidth(v) + (unit == 'd' ? 3 : unit == '%' ? 4 : 0), x = (16 - wide + 1) / 2;
  drawNumber(c, x, 11, v, col);
  x += numberWidth(v) + 1;
  if (unit == 'd') degree(c, x, 11, col);
  if (unit == '%') { static const uint8_t p[5] = {5, 1, 2, 4, 5}; for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (p[j] >> (2 - i) & 1) c.set(x + i, 11 + j, dim(col, 0.7f)); }
}

static void hours(Canvas& c, const Weather& w, const Today& d, float t) {
  int first, n = hoursLeft(w, d.t, first), lo = 999, hi = -999;
  for (int i = 0; i < n; i++) { int v = w.hour[first + i].temp; if (v < lo) lo = v; if (v > hi) hi = v; }
  float range = hi - lo < 10 ? 10 : hi - lo;
  for (int x = 0; x < n; x++) {
    const Hour& h = w.hour[first + x];
    float tall = 3 + 12 * (h.temp - lo) / range;
    Rgb col = warmth(h.temp);
    if (h.rain >= 20) col = mix(col, {20, 60, 255}, h.rain >= 60 ? 1 : 0.55f + h.rain * 0.0075f);
    float v = x ? 0.8f : 0.75f + 0.25f * sinf(t * 3);     // the first bar is now
    for (int y = 0; y < 16; y++) { float f = tall - y; if (f > 0.1f) c.set(x, 15 - y, dim(col, v * (f > 1 ? 1 : f) * (y + 1 >= tall ? 1 : 0.6f))); }
  }
}
static void drop(Canvas& c, float t, Rgb col) {           // one big drop
  static const uint8_t m[9] = {0b0001000, 0b0001000, 0b0011100, 0b0011100, 0b0111110, 0b1111111, 0b1111111, 0b1111111, 0b0111110};
  for (int j = 0; j < 9; j++) for (int i = 0; i < 7; i++) if (m[j] >> (6 - i) & 1) c.set(5 + i, j, dim(col, 0.75f + 0.25f * sinf(t * 2 - j * 0.6f)));
  c.set(6, 5, PALE); c.set(6, 6, PALE);
}
static void wind(Canvas& c, float t, int mph) {
  static const uint8_t row[4] = {1, 3, 6, 8}, len[4] = {7, 5, 8, 4};
  for (int k = 0; k < 4; k++) {
    float head = fmodf(t * (5 + mph * 0.25f) + k * 9, 16 + len[k] + 3);
    for (int i = 0; i < len[k]; i++) c.set((int)head - i, row[k], dim({170, 215, 235}, 1 - (float)i / len[k]));
  }
}
static void flake(Canvas& c, float t) {
  static const uint16_t m[9] = {0b000010000, 0b010111010, 0b001010100, 0b010111010, 0b111111111, 0b010111010, 0b001010100, 0b010111010, 0b000010000};
  for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (m[j] >> (8 - i) & 1) c.set(4 + i, j, dim(ICE, 0.65f + 0.35f * sinf(t * 2.2f + (i + j) * 0.5f)));
}
static void sunTime(Canvas& c, const Today& d, uint32_t into) {
  bool up;
  time_t at = nextSun(d.t, d.local, d.lat, d.lon, up);
  float f = fminf(1, into / 2500.0f), cy = up ? 11 - 5.5f * f : 5.5f + 5.5f * f;
  for (int y = 0; y < 8; y++) for (int x = 0; x < 16; x++) {
    float r = hypotf(x + 0.5f - 8, y + 0.5f - cy);
    c.set(x, y, r < 3.6f ? Rgb{255, 180, 30} : dim(up ? Rgb{255, 120, 50} : Rgb{230, 50, 70}, fmaxf(0, 0.55f - r * 0.045f)));
  }
  for (int x = 0; x < 16; x++) c.set(x, 8, {90, 45, 15});
  long off = (long)d.local.tm_hour * 3600 + d.local.tm_min * 60 + d.local.tm_sec;       // local midnight, without needing the time zone here
  int m = (int)(((at - d.t + off) % 86400 + 30) / 60), h = m / 60 % 12;
  if (!h) h = 12;
  int x = (16 - numberWidth(h) - 10) / 2;
  Rgb col = up ? Rgb{255, 200, 80} : Rgb{255, 130, 90};
  drawNumber(c, x, 11, h, col);
  x += numberWidth(h) + 1;
  c.set(x, 12, col); c.set(x, 14, col);
  drawNumber(c, x + 2, 11, m % 60 / 10, col);
  drawNumber(c, x + 6, 11, m % 10, col);
}

void drawScreen(Canvas& c, int s, const Weather& w, const Today& d, uint32_t ms, uint32_t into) {
  float t = (ms % 6283185) / 1000.0f;
  int hi = wxHigh(w), lo = wxLow(w);
  c.clear();
  switch (s) {
    case W_TIME: drawTimeTemp(c, d.local, w.nowOk, w.tempF, d.a, w.nowOk ? warmth(w.tempF) : d.b); break;
    case W_NOW:
      drawSky(c, w.nowOk ? w.sky : w.period[0].sky, w.night, moonPhase(d.t), t);
      if (w.nowOk) below(c, (int)lroundf(w.tempF), warmth(w.tempF), 'd');
      break;
    case W_HILO:                                          // next high above, next low below
      arrow(c, 2, true, {255, 90, 40});
      drawNumber(c, 6, 2, w.period[hi].temp, warmth(w.period[hi].temp));
      arrow(c, 9, false, {70, 140, 255});
      drawNumber(c, 6, 9, w.period[lo].temp, warmth(w.period[lo].temp));
      break;
    case W_HOURS:  hours(c, w, d, t); break;
    case W_RAIN:   drawSky(c, SKY_RAIN, false, 0, t); below(c, rainSoon(w), {90, 160, 255}, '%'); break;
    case W_WIND:   wind(c, t, w.windMph); below(c, w.windMph, {170, 215, 235}, ' '); break;
    case W_FREEZE: flake(c, t); below(c, w.period[lo].temp, ICE, 'd'); break;
    case W_DEW:    drop(c, t, {30, 190, 160}); below(c, w.dewF, {70, 225, 190}, 'd'); break;
    case W_SUN:    sunTime(c, d, into); break;
    case W_MOON:
      for (int i = 0; i < 6; i++) { static const uint8_t at[6][2] = {{0, 2}, {15, 1}, {1, 13}, {14, 14}, {15, 9}, {4, 0}}; c.set(at[i][0], at[i][1], dim({200, 215, 255}, 0.5f + 0.4f * sinf(t * 1.3f + i * 2))); }
      drawMoon(c, 8, 8, 6.6f, moonPhase(d.t));
      break;
  }
}

int drawMorning(Canvas& c, const Weather& w, const Today& d, uint16_t show, uint32_t ms) {
  static const struct { uint8_t screen, seconds; } order[] = {{W_TIME, 6}, {W_NOW, 7}, {W_HILO, 4}, {W_RAIN, 4}, {W_HOURS, 6}, {W_WIND, 4}, {W_TIME, 4}, {W_FREEZE, 4}, {W_DEW, 4}, {W_SUN, 5}, {W_MOON, 4}};
  static const int N = sizeof order / sizeof order[0];
  static int at = N - 1; static uint32_t since = 0, last = 0;
  if (!(show & W_ALL)) show = 1 << W_NOW;
  auto good = [&](int i) { return (show >> order[i].screen & 1) && morningHas(order[i].screen, w, d); };
  bool fresh = ms - last > 1000;                          // something else was showing: start from the top
  last = ms;
  if (fresh) at = N - 1;
  if (fresh || !good(at) || ms - since >= order[at].seconds * 1000u) {
    int i = 0;
    do at = (at + 1) % N; while (!good(at) && ++i < N);
    since = ms;
  }
  if (!good(at)) { drawWaiting(c, ms); return W_SCREENS; }
  drawScreen(c, order[at].screen, w, d, ms, ms - since);
  return order[at].screen;
}
void drawPeek(Canvas& c, const Weather& w, const Today& d, uint32_t into) {
  int s = into >= 7000 && morningHas(W_HILO, w, d) ? W_HILO : W_NOW;
  if (morningHas(s, w, d)) drawScreen(c, s, w, d, into, into); else drawWaiting(c, into);
}
