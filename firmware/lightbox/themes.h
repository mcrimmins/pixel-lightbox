// Holidays, seasons and the pictures that go with them.
#pragma once
#include "faces.h"
enum { TH_NONE, TH_NEWYEAR, TH_VALENTINE, TH_CLOVER, TH_JULY4, TH_PUMPKIN, TH_THANKS, TH_TREE, TH_WINTER, TH_SPRING, TH_SUMMER, TH_MONSOON, TH_AUTUMN, THEMES };
int  holidayOn(const tm& t);                              // TH_NONE on ordinary days
int  seasonOn(const tm& t);                               // Tucson's five seasons
const char* themeName(int theme);
void themeColors(int theme, Rgb& a, Rgb& b);              // for the clock, holidays only
void drawTheme(Canvas& c, int theme, uint32_t ms);
void drawCountdown(Canvas& c, int seconds);               // the last minute of the year
void drawSample(Canvas& c, int i);                        // shown until someone draws something
enum { SAMPLES = 4 };
