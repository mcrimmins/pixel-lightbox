// Turns sound into 16 bars, a loudness and beats. No hardware here, so it can be tested on a PC.
#pragma once
#include <stdint.h>
struct SoundView { float band[16]; float loud; uint32_t beats; };   // bars and loudness run from 0 to 1
struct Spectrum {
  SoundView view = {};
  void feed(const float* s, int n);                       // samples from the mic, 16000 a second
  void rest();                                            // gives its 10 KB of memory back until the next feed
private:
  float *ring = nullptr, top = 60, average = 0; int at = 0, fresh = 0; float since = 1;
  void work();
};
