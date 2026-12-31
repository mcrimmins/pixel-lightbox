// Fetches the weather from the National Weather Service, in its own task.
#pragma once
#include <Arduino.h>
#include "wx.h"
void    weatherBegin();
Weather weatherNow();                                     // a copy, safe to use from anywhere
void    weatherPlace(float& lat, float& lon);
bool    weatherMove(float lat, float lon);                // false if it can't be right
String  weatherContact();                                 // sent along with each request, may be empty
bool    weatherSetContact(const String& s);
