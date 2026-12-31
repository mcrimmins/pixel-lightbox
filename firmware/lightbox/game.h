// Shares one Pong game between the task that draws it and the task that hears from the phones.
#pragma once
#include "pong.h"
void gameBegin();
bool gameRunning();
bool gameDraw(Canvas& c);                                 // moves the game on and draws it; false when there is none
struct GameLock { Pong& g; GameLock(); ~GameLock(); };
