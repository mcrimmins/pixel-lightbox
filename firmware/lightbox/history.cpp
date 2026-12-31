#include "history.h"
#include "matrix.h"
#include <Preferences.h>
#include <stdarg.h>
static const int KEEP = 14;
struct Entry { uint32_t at; char what[60]; };
static Entry entry[KEEP] = {};                            // newest first

void historyBegin() {
  Preferences p;
  if (!p.begin("history", true)) return;
  if (p.getBytesLength("list") == sizeof entry) p.getBytes("list", entry, sizeof entry);
  p.end();
  for (auto& e : entry) e.what[sizeof e.what - 1] = 0;
}
void historyAdd(const char* f, ...) {
  memmove(entry + 1, entry, sizeof entry - sizeof entry[0]);
  time_t t = time(nullptr);
  entry[0].at = t > 1700000000 ? t : 0;
  va_list a;
  va_start(a, f); vsnprintf(entry[0].what, sizeof entry[0].what, f, a); va_end(a);
  Serial.printf("History: %s\n", entry[0].what);
  MatrixPause hold;
  Preferences p;
  if (p.begin("history", false)) { p.putBytes("list", entry, sizeof entry); p.end(); }
}
String historyJson() {
  String o = "[";
  for (auto& e : entry) {
    if (!e.what[0]) break;
    String s = e.what;
    s.replace("\\", "/"); s.replace("\"", "'");
    o += String(o.length() > 1 ? "," : "") + "[" + e.at + ",\"" + s + "\"]";
  }
  return o + "]";
}
