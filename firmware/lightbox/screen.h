// The small OLED on the back.
#pragma once
#include <Arduino.h>
void screenBegin();
void screenTick();
void screenUpdate(int percent);                           // while an update is arriving
void screenMessage(const char* a, const char* b);
