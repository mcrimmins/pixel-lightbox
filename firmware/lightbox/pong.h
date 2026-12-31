// Pong: the rules and the drawing. It knows nothing about hardware, so it can be tested on a PC.
#pragma once
#include "faces.h"

enum { PONG_OFF, PONG_COUNT, PONG_PLAY, PONG_POINT, PONG_OVER };
enum { BOTTOM, TOP };

struct Pong {
  int state = PONG_OFF;
  uint32_t who[2] = {0, 0};                               // the phone on each side, 0 = the lightbox plays
  int score[2] = {0, 0};
  int skill = 1;                                          // the lightbox: 0 easy, 1 normal, 2 hard
  uint8_t hits = 0;                                       // goes up each time a paddle meets the ball
  int winner = 0;

  int  side(uint32_t id) const;                           // BOTTOM, TOP or -1
  int  join(uint32_t id);                                 // takes a free side and starts a new game
  void leave(uint32_t id);
  void lost(uint32_t id);                                 // connection dropped: keep the place for a moment
  void move(uint32_t id, float at);                       // 0 = far left, 1 = far right
  void again();
  void end();
  void step(float dt);
  void draw(Canvas& c) const;
  uint32_t seed = 1;

private:
  float x = 8, y = 8, vx = 0, vy = 0, speed = 0;
  float pad[2] = {8, 8}, goal[2] = {8, 8}, away[2] = {-1, -1};
  float clock = 0, idle = 0, miss = 0;
  int   serveTo = BOTTOM;
  float rnd();                                            // -1 to 1
  void  start();
  void  serve();
  void  play(float dt);
};
