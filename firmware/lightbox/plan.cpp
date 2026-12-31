#include "plan.h"
#include "scenes.h"
#include <stdlib.h>

void Plan::standard() {
  static const PlanItem s[] = {{6 * 60, SC_WEATHER, 60}, {9 * 60, SC_MIX, 45}, {15 * 60, SC_BIG, 60}, {18 * 60, SC_SEASON, 50}, {20 * 60, SC_ART, 45}, {22 * 60, SC_NIGHT, 20}};
  count = 6;
  for (int i = 0; i < 6; i++) item[i] = s[i];
}
bool Plan::read(const char* s) {
  Plan p;
  while (*s) {
    char* e;
    long a = strtol(s, &e, 10); if (e == s || *e != ':') return false;
    s = e + 1; long b = strtol(s, &e, 10); if (e == s || *e != ':') return false;
    s = e + 1; long c = strtol(s, &e, 10); if (e == s || (*e && *e != ';')) return false;
    s = *e ? e + 1 : e;
    if (a < 0 || a > 1439 || b < 0 || b >= SCENES || c < 4 || c > 100 || p.count >= MOST) return false;
    int i = p.count++;
    for (; i > 0 && p.item[i - 1].start > a; i--) p.item[i] = p.item[i - 1];
    if (i > 0 && p.item[i - 1].start == a) return false;  // two things at the same time
    p.item[i] = {uint16_t(a), uint8_t(b), uint8_t(c)};
  }
  if (!p.count) return false;
  *this = p;
  return true;
}
int Plan::current(int m) const {
  if (!count) return -1;
  int r = count - 1;                                      // before the first one, last night's is still running
  for (int i = 0; i < count; i++) if (item[i].start <= m) r = i;
  return r;
}
int Plan::after(int i) const { return count ? (i + 1) % count : -1; }
