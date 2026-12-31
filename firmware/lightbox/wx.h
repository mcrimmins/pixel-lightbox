// What we know about the weather. Filled in by weather.cpp.
#pragma once
#include <stdint.h>
#include <time.h>

enum { SKY_CLEAR, SKY_PARTLY, SKY_CLOUDY, SKY_RAIN, SKY_STORM, SKY_SNOW, SKY_FOG };
enum { SEV_MINOR, SEV_MODERATE, SEV_SEVERE, SEV_EXTREME };

struct Period { char name[20], text[64]; int temp, rain; bool day; uint8_t sky; };
struct Alert  { char event[48]; uint8_t severity; time_t ends; };
struct Hour   { int8_t temp; uint8_t rain; };             // degrees F, percent
struct Weather {
  bool nowOk; float tempF; int humidity, windMph, dewF; char text[40]; uint8_t sky; bool night;
  int periods; Period period[4];
  int alerts; Alert alert[4];
  int hours; time_t hourStart; Hour hour[24];             // one after another from hourStart
  char place[40], station[8], problem[80];
};
int    skyFrom(const char* text);                         // "Partly Cloudy" to SKY_PARTLY
time_t isoTime(const char* s);                            // "2026-12-29T15:00:00-07:00" to clock seconds, 0 if bad
int    wxHigh(const Weather& w);                          // index of the next daytime period, or -1
int    wxLow(const Weather& w);
int    wxWorst(const Weather& w, time_t now);             // index of the most serious alert still running, or -1
float  moonPhase(time_t t);                               // 0 new, 0.25 first quarter, 0.5 full, 0.75 last quarter
time_t nextSun(time_t now, const tm& local, float lat, float lon, bool& rise);     // the next sunrise or sunset, 0 if there is none
