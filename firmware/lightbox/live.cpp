#include "live.h"
#include "config.h"
#include "matrix.h"
#include "game.h"
#include <WiFi.h>
#include <SHA1Builder.h>
#include <base64.h>
#include <lwip/sockets.h>

static const int VIEWERS = 4;
static const size_t BODY = 768 + 14, HEAD = 4, GAME = 8;     // GAME: the last bytes of BODY, all that a player needs

struct Viewer {
  NetworkClient c;
  bool used = false, open = false;
  String hello;                                           // the request, until it is complete
  uint8_t in[134]; size_t have = 0;                       // one small incoming message
  uint8_t *out = nullptr, *last = nullptr;                // memory only while someone is connected
  size_t room = 0, outLen = 0, outAt = 0;
  uint32_t since = 0, moved = 0, sentAt = 0;
  bool pong = false;                                      // the Pong page
  uint32_t player = 0;                                    // this phone's number, once it plays
};
static Viewer viewers[VIEWERS];
static NetworkServer server(81);

static void drop(Viewer& v) {
  if (v.player) {
    bool same = false;                                    // it may already be back on a new connection
    for (auto& w : viewers) if (&w != &v && w.used && w.player == v.player) same = true;
    if (!same) { GameLock l; l.g.lost(v.player); }
    v.player = 0;
  }
  free(v.out); v.out = v.last = nullptr; v.room = 0;
  v.c.stop(); v.used = v.open = v.pong = false; v.hello = ""; v.have = v.outLen = v.outAt = 0;
}

static String header(const String& all, const char* name) {
  String low = all, want = String("\r\n") + name + ":";
  low.toLowerCase(); want.toLowerCase();
  int i = low.indexOf(want);
  if (i < 0) return "";
  i += want.length();
  String s = all.substring(i, all.indexOf("\r\n", i));
  s.trim();
  return s;
}

static bool handshake(Viewer& v) {
  String key = header(v.hello, "Sec-WebSocket-Key"), host = header(v.hello, "Host"), from = header(v.hello, "Origin");
  if (key.length() != 24) return false;
  int colon = host.indexOf(':');
  if (colon >= 0) host = host.substring(0, colon);
  if (from != "http://" + host && !from.startsWith("http://" + host + ":")) return false;   // only our own page may connect
  v.pong = v.hello.startsWith("GET /pong");
  size_t body = v.pong ? GAME : BODY;
  v.room = v.pong ? 200 : HEAD + BODY;
  v.out = (uint8_t*)malloc(v.room + body);
  if (!v.out) return false;
  v.last = v.out + v.room;
  memset(v.last, 0xA5, body);                             // makes the first picture go out
  SHA1Builder s;
  s.begin(); s.add(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"); s.calculate();
  uint8_t d[20];
  s.getBytes(d);
  v.c.print("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + base64::encode(d, 20) + "\r\n\r\n");
  v.open = true;
  v.hello = "";
  return true;
}

static void queue(Viewer& v, const uint8_t* m, uint8_t n) {         // a short message, sent as soon as possible
  if (v.outAt >= v.outLen) { v.outAt = v.outLen = 0; v.sentAt = millis(); }
  if (v.outLen + n + 2 > v.room) return;
  v.out[v.outLen++] = 0x82; v.out[v.outLen++] = n;
  memcpy(v.out + v.outLen, m, n); v.outLen += n;
}

// Messages: 1 + phone number = join, 2 + place + count = move (the count is sent straight back, so the phone knows it arrived),
// 6 + first pixel + colours = part of a drawing in progress, 7 = still drawing, 3 = play again, 4 = leave, 5 + level = how good the lightbox is
static void message(Viewer& v, const uint8_t* m, size_t n) {
  if (!n) return;
  if (m[0] == 6 && n >= 5) return matrixDraft(m[1], m + 2, (n - 2) / 3);
  if (m[0] == 7) return matrixDraft(0, nullptr, 0);
  if (m[0] == 2 && n == 3) queue(v, m + 2, 1);
  GameLock l;
  if (m[0] == 1 && n == 5) {
    uint32_t id; memcpy(&id, m + 1, 4);
    if (l.g.join(id) >= 0) v.player = id;
  }
  else if (m[0] == 5 && n == 2 && m[1] < 3 && (!gameRunning() || v.player)) l.g.skill = m[1];
  else if (!v.player) return;
  else if (m[0] == 2 && n >= 2) l.g.move(v.player, m[1] / 255.0f);
  else if (m[0] == 3) l.g.again();
  else if (m[0] == 4) { l.g.leave(v.player); v.player = 0; }
}
static bool readMessages(Viewer& v) {
  for (;;) {
    if (v.have >= 6) {
      size_t n = v.in[1] & 0x7F;
      if (!(v.in[1] & 0x80) || n > 125 || (v.in[0] & 0x0F) == 8) return false;
      if (v.have >= n + 6) {
        for (size_t i = 0; i < n; i++) v.in[6 + i] ^= v.in[2 + i % 4];
        if ((v.in[0] & 0x0F) == 2) message(v, v.in + 6, n);
        v.have -= n + 6; memmove(v.in, v.in + n + 6, v.have); continue; }
    }
    int got = recv(v.c.fd(), v.in + v.have, sizeof v.in - v.have, MSG_DONTWAIT);
    if (got == 0) return false;
    if (got < 0) return errno == EAGAIN || errno == EWOULDBLOCK;
    v.have += got;
  }
}

static bool sendSome(Viewer& v) {                         // never waits for a slow phone
  if (v.outAt < v.outLen) {
    int n = send(v.c.fd(), v.out + v.outAt, v.outLen - v.outAt, MSG_DONTWAIT);
    if (n < 0) return errno == EAGAIN || errno == EWOULDBLOCK ? millis() - v.sentAt < 15000 : false;
    v.outAt += n;
  }
  return v.outAt >= v.outLen || millis() - v.sentAt < 15000;
}

static void liveTick() {
  static uint32_t at = 0;
  uint32_t now = millis();
  NetworkClient c = server.accept();
  if (c) {
    Viewer* v = &viewers[0];
    for (auto& w : viewers) { if (!w.used) { v = &w; break; } if (!w.player && (v->player || (int32_t)(w.since - v->since) < 0)) v = &w; }   // full: the oldest that isn't playing makes room
    drop(*v);
    v->c = c; v->used = true; v->since = v->moved = now;
  }
  bool frame = now - at >= (matrixUpdating() ? 2000 : 100), any = false;       // leave the Wi-Fi to an update
  if (frame) at = now;
  static uint8_t body[BODY];
  auto game = [](uint8_t* b) {
    GameLock l;
    b[0] = l.g.state; b[1] = l.g.score[BOTTOM]; b[2] = l.g.score[TOP]; b[3] = (l.g.who[0] != 0) | (l.g.who[1] != 0) << 1;
    b[4] = l.g.skill; b[5] = l.g.hits; b[6] = l.g.winner;
  };
  auto side = [](Viewer& v) { GameLock l; int s = l.g.side(v.player); if (s < 0) v.player = 0; return uint8_t(s < 0 ? 255 : s); };
  for (auto& v : viewers) {
    if (!v.used) continue;
    if (!v.open) {
      while (v.c.available() && v.hello.length() < 1500 && !v.hello.endsWith("\r\n\r\n")) v.hello += (char)v.c.read();
      bool whole = v.hello.endsWith("\r\n\r\n");
      if ((whole && !handshake(v)) || (!whole && (v.hello.length() >= 1500 || now - v.since > 5000))) drop(v);
      continue;
    }
    if (!readMessages(v)) { drop(v); continue; }
    if (v.pong) {
      uint8_t b[GAME];
      game(b); b[7] = side(v);
      if (memcmp(b, v.last, GAME) || now - v.moved > 2000) { memcpy(v.last, b, GAME); v.moved = now; queue(v, b, GAME); }
      if (!sendSome(v)) drop(v);
      continue;
    }
    if (!sendSome(v)) { drop(v); continue; }
    if (!frame || v.outAt < v.outLen) continue;
    if (!any) {
      any = true;
      matrixCopy(body);
      int ma = matrixMa();
      body[768] = lightShowing(); body[769] = light.bright; body[770] = matrixLevel(); body[771] = ma >> 8; body[772] = ma & 255; body[773] = matrixTesting();
      game(body + 774);
    }
    body[781] = side(v);
    if (!memcmp(body, v.last, BODY) && now - v.sentAt < 5000) continue;   // nothing new
    memcpy(v.last, body, BODY);
    v.out[0] = 0x82; v.out[1] = 126; v.out[2] = BODY >> 8; v.out[3] = BODY & 255;
    memcpy(v.out + HEAD, body, BODY);
    v.outLen = HEAD + BODY; v.outAt = 0; v.sentAt = now;
    if (!sendSome(v)) drop(v);
  }
}

static void task(void*) { for (;;) { liveTick(); vTaskDelay(pdMS_TO_TICKS(gameRunning() ? 2 : 5)); } }
void liveBegin() {
  server.begin();
  server.setNoDelay(true);
  xTaskCreatePinnedToCore(task, "live", 6144, nullptr, 3, nullptr, 1);
}
