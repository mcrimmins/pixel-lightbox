// Wi-Fi: joining, reconnecting and the phone setup network.
#pragma once
#include <Arduino.h>

enum JoinState { JOIN_IDLE, JOIN_TRYING, JOIN_OK, JOIN_FAILED };

void   netBegin();
void   netTick();
bool   netOnline();
bool   netHasSavedWifi();
bool   netSetupOpen();
String netSetupPassword();
String netSsid();
bool   netFromSetup();                                    // is this web request from the setup network?
void   netTryJoin(const String& ssid, const String& pass);
JoinState netJoinState();
String netJoinError();
void   netForget();                                       // clears Wi-Fi and the update password, restarts

bool   adminIsSet();
void   adminSet(const String& pw);
bool   adminCheck(const String& pw);                      // locks for a minute after 5 wrong tries
