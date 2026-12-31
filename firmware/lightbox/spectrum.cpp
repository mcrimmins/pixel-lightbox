#include "spectrum.h"
#include <math.h>
#include <stdlib.h>

static const int N = 512, HOP = 256;
static float *re, *im, *window_, *co, *si;                // all in one block, together with the ring
static int edge[17];
static const float RANGE = 30, QUIET_TOP = 60, HOP_S = HOP / 16000.0f;   // decibels; the scale never zooms in further than QUIET_TOP

static void prepare() {
  for (int i = 0; i < N; i++) window_[i] = 0.5f - 0.5f * cosf(2 * (float)M_PI * i / N);
  for (int i = 0; i < N / 2; i++) { co[i] = cosf(2 * (float)M_PI * i / N); si[i] = -sinf(2 * (float)M_PI * i / N); }
  for (int k = 0; k <= 16; k++) edge[k] = (int)lroundf(4 * powf(56, k / 16.0f));       // 125 Hz to 7 kHz, evenly spaced to the ear
  for (int k = 1; k <= 16; k++) if (edge[k] <= edge[k - 1]) edge[k] = edge[k - 1] + 1;
}
static void fft() {
  for (int i = 1, j = 0; i < N; i++) {
    int bit = N >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; }           // the imaginary part is still all zero
  }
  for (int len = 2; len <= N; len <<= 1) {
    int half = len / 2, step = N / len;
    for (int i = 0; i < N; i += len) for (int k = 0; k < half; k++) {
      float c = co[k * step], s = si[k * step], &ar = re[i + k], &ai = im[i + k], &br = re[i + k + half], &bi = im[i + k + half];
      float x = br * c - bi * s, y = br * s + bi * c;
      br = ar - x; bi = ai - y; ar += x; ai += y;
    }
  }
}

void Spectrum::rest() { free(ring); ring = nullptr; view = {}; }
void Spectrum::feed(const float* s, int n) {
  if (!ring) {
    ring = (float*)calloc(5 * N, sizeof(float));
    if (!ring) return;
    re = ring + N; im = re + N; window_ = im + N; co = window_ + N; si = co + N / 2;
    at = fresh = 0;
    prepare();
  }
  for (int i = 0; i < n; i++) {
    ring[at] = s[i];
    at = (at + 1) % N;
    if (++fresh >= HOP) { fresh = 0; work(); }
  }
}
void Spectrum::work() {
  for (int i = 0; i < N; i++) { re[i] = ring[(at + i) % N] * window_[i]; im[i] = 0; }
  fft();
  float db[16], peak = 0;
  for (int k = 0; k < 16; k++) {
    float e = 0;
    for (int i = edge[k]; i < edge[k + 1]; i++) e += re[i] * re[i] + im[i] * im[i];
    db[k] = 123 + 10 * log10f(fmaxf(e, 1) * 16 / ((float)N * N * 1.5f) / 2) - 138.47f + k * 0.9f;    // high notes carry less energy, so lift them a little
    if (db[k] > peak) peak = db[k];
  }
  top = fmaxf(fmaxf(top - 4 * HOP_S, peak), QUIET_TOP);                 // adapts to how loud the music is
  float sum = 0, bass = 0;
  for (int k = 0; k < 16; k++) {
    float v = (db[k] - (top - RANGE)) / RANGE;
    v = v < 0 ? 0 : v > 1 ? 1 : v;
    view.band[k] = v; sum += v;
    if (k < 6) bass += v / 6;
  }
  view.loud += (sum / 16 - view.loud) * 0.3f;
  since += HOP_S;
  if (bass > average + 0.16f && since > 0.24f) { view.beats++; since = 0; }
  average += (bass - average) * 0.06f;
}
