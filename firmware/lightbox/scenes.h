// Everything the matrix can show besides the clock faces. No hardware here, so it can be tested on a PC.
#pragma once
#include "faces.h"
#include "wx.h"
#include "spectrum.h"

enum { SC_BIG, SC_TEMP, SC_WEATHER, SC_STARS, SC_PLASMA, SC_FIRE, SC_RAIN, SC_LIFE, SC_MIX, SC_NIGHT, SC_OFF, SC_BARS, SC_PULSE, SC_ART, SC_SEASON, SC_AURORA, SC_WAVES, SC_CLOUDS, SC_KALEIDO,
  SC_LAVA, SC_RIPPLES, SC_FIREFLIES, SC_BALLS, SC_SPARKLES, SC_FIREWORKS, SC_TUNNEL, SC_PLANETS, SC_FISH, SC_SAND, SC_SNAKE, SC_MAZE, SC_HELIX, SC_CODE, SCENES };   // saved by number: add new ones at the end

void drawAnimation(Canvas& c, int scene, uint32_t ms);    // SC_STARS to SC_LIFE, SC_NIGHT, SC_AURORA to SC_KALEIDO
void drawExtra(Canvas& c, int scene, uint32_t ms);        // SC_LAVA to SC_CODE
void drawSound(Canvas& c, int scene, const SoundView& v, uint32_t ms);
void drawSky(Canvas& c, int kind, bool dark, float phase, float t);           // the top ten rows
void drawMoon(Canvas& c, float cx, float cy, float r, float phase);
void arrow(Canvas& c, int y, bool up, Rgb col);
Rgb  warmth(float f);                                     // blue when cold, orange when hot
void drawAlert(Canvas& c, const char* text, int severity, uint32_t ms);
uint32_t alertMs(const char* text);                       // how long that takes to scroll past once
int  textWidth(const char* s);
void sceneSeed(uint32_t s);
