// The web page and the update upload.
#pragma once
#include <WebServer.h>
extern WebServer& web;
void webBegin();
void webTick();
const char* resetName();                                  // why the chip last started
