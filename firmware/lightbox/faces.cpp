#include "faces.h"
#include <math.h>
#include <string.h>

void Canvas::clear() { memset(px, 0, sizeof px); }
void Canvas::set(int x, int y, Rgb c) { if (x >= 0 && x < 16 && y >= 0 && y < 16) px[y * 16 + x] = c; }
Rgb rgb(uint32_t h) { return { uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h) }; }
Rgb hue(float turn) {
  auto part = [turn](float shift) {
    float h = turn + shift;
    h = (h - floorf(h)) * 6;
    float v = fabsf(h - 3) - 1;
    return uint8_t(255 * (v < 0 ? 0 : v > 1 ? 1 : v));
  };
  return { part(0), part(2 / 3.0f), part(1 / 3.0f) };
}
static Rgb dim(Rgb c, float f) { return { uint8_t(c.r * f), uint8_t(c.g * f), uint8_t(c.b * f) }; }

// Bold digits, 6 wide and 7 tall
static const uint8_t BIG[10][7] = {
  {0b011110,0b110011,0b110011,0b110011,0b110011,0b110011,0b011110},
  {0b001100,0b011100,0b001100,0b001100,0b001100,0b001100,0b111111},
  {0b011110,0b110011,0b000011,0b000110,0b001100,0b011000,0b111111},
  {0b011110,0b110011,0b000011,0b001110,0b000011,0b110011,0b011110},
  {0b000110,0b001110,0b011110,0b110110,0b111111,0b000110,0b000110},
  {0b111111,0b110000,0b111110,0b000011,0b000011,0b110011,0b011110},
  {0b011110,0b110000,0b110000,0b111110,0b110011,0b110011,0b011110},
  {0b111111,0b000011,0b000110,0b000110,0b001100,0b001100,0b001100},
  {0b011110,0b110011,0b110011,0b011110,0b110011,0b110011,0b011110},
  {0b011110,0b110011,0b110011,0b011111,0b000011,0b000011,0b011110}};
// Small digits, 3 wide and 5 tall
static const uint8_t SMALL[10][5] = {
  {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};

static void big(Canvas& c, int x, int y, int d, Rgb col) {
  for (int r = 0; r < 7; r++) for (int i = 0; i < 6; i++) if (BIG[d][r] >> (5 - i) & 1) c.set(x + i, y + r, col);
}
void drawDigit(Canvas& c, int x, int y, int d, Rgb col) { big(c, x, y, d, col); }
static void small(Canvas& c, int x, int y, int d, Rgb col) {
  for (int r = 0; r < 5; r++) for (int i = 0; i < 3; i++) if (SMALL[d][r] >> (2 - i) & 1) c.set(x + i, y + r, col);
}
static int hour12(const tm& t) { int h = t.tm_hour % 12; return h ? h : 12; }
static void seconds(Canvas& c, int y, const tm& t, Rgb col) {       // a dim line that grows once a minute
  int n = t.tm_sec * 16 / 60;
  for (int x = 0; x <= n && x < 16; x++) c.set(x, y, dim(col, x == n ? 0.65f : 0.35f));
}

void drawBig(Canvas& c, const tm& t, Rgb hour, Rgb minute) {
  c.clear();
  int h = hour12(t);
  if (h > 9) { big(c, 1, 0, h / 10, hour); big(c, 9, 0, h % 10, hour); }
  else big(c, 5, 0, h, hour);
  big(c, 1, 9, t.tm_min / 10, minute);
  big(c, 9, 9, t.tm_min % 10, minute);
}

void drawTimeTemp(Canvas& c, const tm& t, bool ok, float f, Rgb hour, Rgb minute) {
  c.clear();
  int h = hour12(t), x = h > 9 ? 0 : 1;
  if (h > 9) { for (int y = 0; y < 5; y++) c.set(0, 1 + y, hour); x = 2; }     // a thin 1, so 12:59 fits
  small(c, x, 1, h % 10, hour);
  c.set(x + 4, 2, hour); c.set(x + 4, 4, hour);
  small(c, x + 6, 1, t.tm_min / 10, hour);
  small(c, x + 10, 1, t.tm_min % 10, hour);
  seconds(c, 8, t, hour);
  if (!ok) { for (int i = 0; i < 3; i++) { c.set(4 + i, 12, minute); c.set(9 + i, 12, minute); } return; }
  int v = (int)lroundf(f), wide = numberWidth(v) + 3;
  x = (16 - wide + 1) / 2;
  drawNumber(c, x, 10, v, minute);
  for (int i = 0; i < 4; i++) c.set(x + wide - 2 + i % 2, 10 + i / 2, minute); // degree sign
}
int numberWidth(int v) { int a = v < 0 ? -v : v; return (v < 0 ? 3 : 0) + (a > 99 ? 2 : 0) + (a > 9 ? 7 : 3); }
void drawNumber(Canvas& c, int x, int y, int v, Rgb col) {
  if (v < 0) { c.set(x, y + 2, col); c.set(x + 1, y + 2, col); x += 3; v = -v; }
  if (v > 199) v = 199;
  bool hundred = v > 99;
  if (hundred) { for (int i = 0; i < 5; i++) c.set(x, y + i, col); x += 2; }   // a thin 1
  if (v > 9) { small(c, x, y, v / 10 % 10, col); x += 4; }
  small(c, x, y, v % 10, col);
}

void drawWaiting(Canvas& c, uint32_t ms) {
  c.clear();
  for (int i = 0; i < 3; i++) {
    float v = 0.15f + 0.85f * fmaxf(0, sinf(ms / 300.0f - i * 0.9f));
    for (int k = 0; k < 4; k++) c.set(2 + i * 5 + k % 2, 7 + k / 2, dim({90, 160, 255}, v));
  }
}
void drawProgress(Canvas& c, int pc) {
  c.clear();
  int n = pc * 14 / 100;
  for (int x = 0; x < 16; x++) { c.set(x, 5, {60, 60, 60}); c.set(x, 10, {60, 60, 60}); }
  for (int y = 6; y < 10; y++) { c.set(0, y, {60, 60, 60}); c.set(15, y, {60, 60, 60}); for (int x = 0; x < n; x++) c.set(1 + x, y, {60, 220, 110}); }
}
void drawWhite(Canvas& c) { memset(c.px, 255, sizeof c.px); }
