// The 16x16 LED matrix: its settings, brightness, power limit and the task that draws it.
#pragma once
#include <Arduino.h>
#include "config.h"
#include "scenes.h"
#include "morning.h"
#include "plan.h"

struct LightSettings {
  bool     on = true;
  uint8_t  bright = 50;                                   // 4 to 100
  bool     autoDim = true;                                // follow the light sensor
  uint8_t  scene = SC_BIG;                                // the schedule changes this and `bright`
  uint32_t hour = 0xFFB040, minute = 0x40A0FF;            // clock colours
  bool     drift = false;                                 // colours change slowly by themselves
  bool     plan = true;                                   // follow the daily schedule
  bool     alerts = true;                                 // show serious alerts over other pictures
  bool     festive = true;                                // holidays: clock colours, and New Year's countdown
  uint8_t  art = 255;                                     // which drawing, 255 = all in turn
  uint32_t mix = 0xFFFFFFFF;                              // which animations are in the mix, by their place in MIX
  uint16_t mixSec = 60;                                   // how long each one stays
  uint8_t  turn = 0;                                      // quarter turns clockwise, 0 to 3
  bool     mirror = false;
  uint16_t limitMa = LIMIT_START_MA;
  uint16_t wx = W_ALL;                                    // which weather screens to show
};
extern LightSettings light;
static const uint8_t MIX[] = {SC_STARS, SC_AURORA, SC_PLASMA, SC_SEASON, SC_WAVES, SC_FIRE, SC_CLOUDS, SC_RAIN, SC_KALEIDO, SC_LIFE, SC_LAVA, SC_RIPPLES,
  SC_FIREFLIES, SC_BALLS, SC_SPARKLES, SC_FIREWORKS, SC_TUNNEL, SC_PLANETS, SC_FISH, SC_SAND, SC_SNAKE, SC_MAZE, SC_HELIX, SC_CODE};   // add new ones at the end
static const int MIX_N = sizeof MIX;
static const uint32_t MIX_ALL = (1UL << MIX_N) - 1;
void mixSkip();                                           // on to the next one
extern Plan plan;
void planChanged();                                       // saves it and starts it afresh
bool planNext(PlanItem& next);                            // what comes next; false when not following it
bool planHeld();                                          // somebody picked something else for now
void planResume();
bool lightShowing();
void lightTurn(bool on);

void matrixBegin();                                       // first thing at start-up: turns stray pixels off
void matrixTick();
void lightChanged();                                      // call after changing `light`; saves it a little later
void matrixUpdate(int percent);                           // while an update is arriving
void matrixWhiteTest(bool start);                         // all white for a minute, within the power limit
bool matrixTesting();
void matrixPeek();                                        // show the weather for a few seconds
enum { HEAT_FINE, HEAT_DIM, HEAT_OFF, HEAT_UNKNOWN };
int  matrixHeat();                                        // UNKNOWN: no sensor, so the power limit stays at its lowest
bool matrixUpdating();
void matrixDraft(int first, const uint8_t* rgb, int pixels);        // what someone is drawing right now, shown while it keeps coming
int  matrixMa();                                          // estimated current
int  matrixLevel();                                       // brightness after dimming, 0 to 100
void matrixCopy(uint8_t* rgb768);                         // what is showing now, before dimming

// Saving to flash pauses the whole chip and would garble a picture on its way out. Hold this while saving.
struct MatrixPause { MatrixPause(); ~MatrixPause(); };
