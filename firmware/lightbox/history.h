// The last few important events, kept through restarts and power cuts. Shown on the web page.
#pragma once
#include <Arduino.h>
void   historyBegin();
void   historyAdd(const char* format, ...) __attribute__((format(printf, 1, 2)));     // call from the main loop only
String historyJson();                                     // [[time, "what"], ...], newest first. Time is 0 if the clock wasn't set
