// The live connection to the web page (a WebSocket on port 81). It sends the picture that is on the matrix
// and brings in the Pong players' moves. The Pong page (/pong) gets only the score, to keep moves quick. It has its own task, so slow parts elsewhere never delay a move.
#pragma once
void liveBegin();
