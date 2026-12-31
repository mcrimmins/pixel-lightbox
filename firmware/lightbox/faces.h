// The pictures drawn on the matrix. This file knows nothing about hardware, so it can be tested on a PC.
#pragma once
#include <stdint.h>
#include <time.h>

struct Rgb { uint8_t r, g, b; };
struct Canvas {
  Rgb px[256];                                            // row by row, top left first
  void clear();
  void set(int x, int y, Rgb c);
};
Rgb rgb(uint32_t hex);
Rgb hue(float turn);                                      // 0 to 1 goes once around the colour wheel

void drawBig(Canvas& c, const tm& t, Rgb hour, Rgb minute);
void drawTimeTemp(Canvas& c, const tm& t, bool tempOk, float tempF, Rgb hour, Rgb minute);
void drawWaiting(Canvas& c, uint32_t ms);                 // no time yet
void drawProgress(Canvas& c, int percent);                // an update is arriving
void drawDigit(Canvas& c, int x, int y, int digit, Rgb col);    // bold, 6 wide and 7 tall
void drawNumber(Canvas& c, int x, int y, int v, Rgb col);      // small, 5 tall, up to 199, minus numbers too
int  numberWidth(int v);
void drawWhite(Canvas& c);
