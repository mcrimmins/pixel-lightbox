// The daily schedule: what to show from what time, and how bright.
#pragma once
#include <stdint.h>
struct PlanItem { uint16_t start; uint8_t scene, bright; };         // start in minutes after midnight
struct Plan {
  static const int MOST = 10;
  uint8_t count = 0;
  PlanItem item[MOST];
  void standard();
  bool read(const char* s);                               // "360:2:60;540:8:50": start:scene:brightness. False if it makes no sense
  int  current(int minute) const;                         // -1 when empty
  int  after(int i) const;
};
