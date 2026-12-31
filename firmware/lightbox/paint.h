// Small helpers shared by everything that draws.
#pragma once
#include "faces.h"
#include <math.h>
float rnd();                                              // 0 to 1
inline Rgb dim(Rgb c, float f) { f = f < 0 ? 0 : f > 1 ? 1 : f; return { uint8_t(c.r * f), uint8_t(c.g * f), uint8_t(c.b * f) }; }
inline Rgb mix(Rgb a, Rgb b, float f) { return { uint8_t(a.r + (b.r - a.r) * f), uint8_t(a.g + (b.g - a.g) * f), uint8_t(a.b + (b.b - a.b) * f) }; }
inline void brighter(Canvas& c, int x, int y, Rgb p) {    // keeps whichever is brighter
  if (x < 0 || x > 15 || y < 0 || y > 15) return;
  Rgb& q = c.px[y * 16 + x];
  if (p.r > q.r) q.r = p.r;
  if (p.g > q.g) q.g = p.g;
  if (p.b > q.b) q.b = p.b;
}
