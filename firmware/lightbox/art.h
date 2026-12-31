// The drawings and GIFs from the web page, kept in the chip's storage area. A drawing has 1 to 5 pictures. A GIF has up
// to 40, stored as 256 colours followed by one byte per pixel. Places 0-23 are for drawings, 24-39 for GIFs.
#pragma once
#include <Arduino.h>
#include "faces.h"
static const int ART_DRAWINGS = 24, ART_CLIPS = 16, ART_SLOTS = ART_DRAWINGS + ART_CLIPS, ART_FRAMES = 5, CLIP_FRAMES = 40, ART_ALL = 255;
struct ArtHead { uint32_t magic, crc, made; char name[32]; uint8_t frames, spare; uint16_t ms; };
inline bool artIsClip(int slot) { return slot >= ART_DRAWINGS; }
inline size_t artBytes(bool clip, int frames) { return clip ? 768 + frames * 256 : frames * 768; }
void artBegin();
bool artReady();                                          // false if the storage area is missing
bool artHead(int slot, ArtHead& h);                       // false for an empty place
bool artRead(int slot, uint8_t* rgb, int frames);          // of a GIF, only the first picture
int  artSave(int slot, const char* name, uint16_t ms, int frames, const uint8_t* data, bool clip = false);     // slot -1 = a new one. Returns the slot, or -1
void artRemove(int slot);
void artTick();
void drawArt(Canvas& c, int which, uint32_t now);         // one drawing, or all of them in turn
