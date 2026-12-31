#include "wx.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#include <math.h>

int skyFrom(const char* text) {
  char s[64]; size_t n = 0;
  for (; text[n] && n < sizeof s - 1; n++) s[n] = tolower((unsigned char)text[n]);
  s[n] = 0;
  if (char* then = strstr(s, " then ")) *then = 0;        // "Sunny then Slight Chance Rain": what comes first
  auto any = [&s](std::initializer_list<const char*> l) { for (auto w : l) if (strstr(s, w)) return true; return false; };
  if (any({"thunder", "tornado"})) return SKY_STORM;
  if (any({"snow", "flurr", "blizzard", "sleet", "freezing", "wintry", "ice", "hail"})) return SKY_SNOW;
  if (any({"rain", "shower", "drizzle", "hurricane", "tropical"})) return SKY_RAIN;
  if (any({"fog", "mist", "haz", "smoke", "dust", "sand", "ash"})) return SKY_FOG;
  if (any({"partly", "mostly sunny", "mostly clear", "few clouds"})) return SKY_PARTLY;
  if (any({"cloud", "overcast"})) return SKY_CLOUDY;
  return SKY_CLEAR;
}

static long dayNumber(int Y, int M, int D) {              // days since 1970
  int y = M <= 2 ? Y - 1 : Y, era = y / 400, yoe = y - era * 400;
  int doy = (153 * (M + (M > 2 ? -3 : 9)) + 2) / 5 + D - 1;
  return era * 146097L + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
time_t isoTime(const char* s) {
  int Y, M, D, h, m, sec = 0, oh = 0, om = 0;
  if (!s || sscanf(s, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &sec) < 5) return 0;
  const char* z = strlen(s) > 19 ? strpbrk(s + 19, "+-") : nullptr;
  int sign = z && *z == '-' ? -1 : 1;
  if (z) sscanf(z + 1, "%d:%d", &oh, &om);
  long days = dayNumber(Y, M, D);
  return (time_t)days * 86400 + h * 3600 + m * 60 + sec - sign * (oh * 3600 + om * 60);
}
int wxHigh(const Weather& w) { for (int i = 0; i < w.periods; i++) if (w.period[i].day) return i; return -1; }
int wxLow(const Weather& w)  { for (int i = 0; i < w.periods; i++) if (!w.period[i].day) return i; return -1; }
int wxWorst(const Weather& w, time_t now) {
  int best = -1;
  for (int i = 0; i < w.alerts; i++) {
    if (w.alert[i].ends && w.alert[i].ends < now) continue;
    if (best < 0 || w.alert[i].severity > w.alert[best].severity) best = i;
  }
  return best;
}

float moonPhase(time_t t) {                               // from the moon's and sun's positions, good to about an hour or two
  const double rad = M_PI / 180, d = (t - 946728000) / 86400.0;      // days since noon on 1 January 2000
  double l = 297.8502 + 12.19074912 * d, m = (357.5291 + 0.98560028 * d) * rad, n = (134.9634 + 13.06499295 * d) * rad;
  double e = l + 6.289 * sin(n) - 2.100 * sin(m) + 1.274 * sin(2 * l * rad - n) + 0.658 * sin(2 * l * rad) + 0.214 * sin(2 * n) + 0.110 * sin(l * rad);
  double p = fmod(e / 360, 1);
  return (float)(p < 0 ? p + 1 : p);
}
time_t nextSun(time_t now, const tm& local, float lat, float lon, bool& rise) {
  const float rad = (float)M_PI / 180;
  long today = dayNumber(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
  for (int k = 0; k < 4; k++) {                           // today's rise and set, then tomorrow's
    rise = !(k & 1);
    float g = 2 * (float)M_PI / 365 * (local.tm_yday + k / 2 + (rise ? -0.25f : 0.25f));
    float eq = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) - 0.040849f * sinf(2 * g));
    float dec = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) + 0.000907f * sinf(2 * g) - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
    float x = cosf(90.833f * rad) / (cosf(lat * rad) * cosf(dec)) - tanf(lat * rad) * tanf(dec);
    if (x < -1 || x > 1) continue;                        // the sun stays up, or down, all day
    float minutes = 720 - 4 * (lon + (rise ? 1 : -1) * acosf(x) / rad) - eq;
    time_t at = (time_t)(today + k / 2) * 86400 + (time_t)(minutes * 60);
    if (at > now) return at;
  }
  return 0;
}
