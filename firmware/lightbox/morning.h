// The weather cycle: time, conditions, forecast, and screens that only appear when they matter.
#pragma once
#include "scenes.h"
enum { W_TIME, W_NOW, W_HILO, W_HOURS, W_RAIN, W_WIND, W_FREEZE, W_DEW, W_SUN, W_MOON, W_SCREENS };
static const uint16_t W_ALL = (1 << W_SCREENS) - 1;
struct Today { time_t t; tm local; float lat, lon; Rgb a, b; };     // a, b: the clock colours
int  drawMorning(Canvas& c, const Weather& w, const Today& d, uint16_t show, uint32_t ms);      // returns the screen it drew
void drawPeek(Canvas& c, const Weather& w, const Today& d, uint32_t into);                       // a quick look: now, then high and low
bool morningHas(int screen, const Weather& w, const Today& d);      // is there anything to show on it?
void drawScreen(Canvas& c, int screen, const Weather& w, const Today& d, uint32_t ms, uint32_t into);
