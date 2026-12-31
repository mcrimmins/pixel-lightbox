// A new update runs "on trial". If it crashes, hangs or can't get online, the old version comes back.
#pragma once
#include <Arduino.h>
void trialBegin();
void trialTick();
bool trialRunning();
bool trialLastUpdateUndone();
