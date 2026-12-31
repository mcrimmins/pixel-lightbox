// Temperature, light, sound and the knob. Each one is optional: a missing part just shows "--".
#pragma once
#include <Arduino.h>
#include "spectrum.h"

struct Readings {
  bool  tempOk;  float tempF;                             // inside the box
  bool  luxOk;   float lux;
  bool  soundOk; float soundDb;                           // rough loudness, not a calibrated meter
};

void sensorsBegin();                                      // call after screenBegin(), which starts I2C
void sensorsTick();
const Readings& sensors();
SoundView soundNow();                                     // bars and beats. Worked out only while somebody keeps asking
int  knobTurned();                                        // clicks since the last call, clockwise is +
enum { KNOB_NOTHING, KNOB_PRESS, KNOB_DOUBLE, KNOB_HOLD };
int  knobButton();                                        // a hold counts as soon as it is long enough, a single press once no second one follows
