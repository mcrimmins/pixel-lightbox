#include "art.h"
#include "matrix.h"
#include "themes.h"
#include <esp_partition.h>
#include <esp_rom_crc.h>

static const uint32_t MAGIC = 0x3141504C, SECTOR = 4096, TURN_MS = 20000;
static const esp_partition_t* part = nullptr;
static ArtHead head[ART_SLOTS];                           // magic is 0 for an empty place
static SemaphoreHandle_t gate = xSemaphoreCreateMutex();
static int loaded = -1; static uint8_t* shown_ = nullptr;          // the drawing that is showing, in memory only while it shows
static uint32_t shownAt = 0;
struct Hold { Hold() { xSemaphoreTake(gate, portMAX_DELAY); } ~Hold() { xSemaphoreGive(gate); } };

static uint32_t place(int s) { return (artIsClip(s) ? ART_DRAWINGS + (s - ART_DRAWINGS) * 3 : s) * SECTOR; }
static uint32_t room(int s) { return artIsClip(s) ? 3 * SECTOR : SECTOR; }
static const uint32_t STORE = (ART_DRAWINGS + ART_CLIPS * 3) * SECTOR;

static uint32_t sumHead(const ArtHead& h) { ArtHead x = h; x.crc = 0; return esp_rom_crc32_le(0, (const uint8_t*)&x, sizeof x); }
static bool whole(int s, const ArtHead& h) {              // does what is stored match its checksum?
  uint8_t b[256];
  uint32_t crc = sumHead(h);
  size_t n = artBytes(artIsClip(s), h.frames);
  for (size_t o = 0; o < n; o += sizeof b) {
    if (esp_partition_read(part, place(s) + sizeof h + o, b, sizeof b) != ESP_OK) return false;
    crc = esp_rom_crc32_le(crc, b, sizeof b);
  }
  return crc == h.crc;
}
void artBegin() {
  static_assert(sizeof(ArtHead) + ART_FRAMES * 768 <= SECTOR && sizeof(ArtHead) + 768 + CLIP_FRAMES * 256 <= 3 * SECTOR, "each one must fit its place");
  part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (part && part->size < STORE) part = nullptr;
  if (!part) { Serial.println("Drawings: no storage area"); return; }
  for (int i = 0; i < ART_SLOTS; i++) {
    ArtHead& h = head[i];
    if (esp_partition_read(part, place(i), &h, sizeof h) != ESP_OK || h.magic != MAGIC || !h.frames || h.frames > (artIsClip(i) ? CLIP_FRAMES : ART_FRAMES)
      || h.ms < 20 || !whole(i, h)) h.magic = 0;
    h.name[sizeof h.name - 1] = 0;
  }
}
bool artReady() { return part; }
bool artHead(int s, ArtHead& h) {
  if (!part || s < 0 || s >= ART_SLOTS) return false;
  Hold hold;
  h = head[s];
  return h.magic == MAGIC;
}
bool artRead(int s, uint8_t* rgb, int frames) {
  ArtHead h;
  if (!artHead(s, h)) return false;
  uint32_t from = place(s) + sizeof h;
  if (!artIsClip(s)) return esp_partition_read(part, from, rgb, min(frames, (int)h.frames) * 768) == ESP_OK;
  uint8_t* b = (uint8_t*)malloc(1024);                    // the colours, then the first picture
  bool ok = b && esp_partition_read(part, from, b, 1024) == ESP_OK;
  for (int i = 0; ok && i < 256; i++) memcpy(rgb + i * 3, b + b[768 + i] * 3, 3);
  free(b);
  return ok;
}
int artSave(int s, const char* name, uint16_t ms, int frames, const uint8_t* data, bool clip) {
  if (!part || frames < 1 || frames > (clip ? CLIP_FRAMES : ART_FRAMES) || s >= ART_SLOTS || (s >= 0 && artIsClip(s) != clip)) return -1;
  Hold hold;
  uint32_t newest = 0;
  for (auto& h : head) if (h.magic && h.made > newest) newest = h.made;
  for (int i = clip ? ART_DRAWINGS : 0; s < 0 && i < (clip ? ART_SLOTS : ART_DRAWINGS); i++) if (!head[i].magic) { s = i; break; }
  if (s < 0) return -1;                                   // full
  ArtHead h = {};
  h.magic = MAGIC; h.frames = frames; h.ms = constrain(ms, 30, 5000); h.made = head[s].magic ? head[s].made : newest + 1;
  strlcpy(h.name, name, sizeof h.name);
  size_t n = artBytes(clip, frames);
  h.crc = esp_rom_crc32_le(sumHead(h), data, n);
  MatrixPause pause;
  loaded = -1; head[s].magic = 0;
  // The heading goes last, so losing power half way leaves an empty place, not a broken picture.
  if (esp_partition_erase_range(part, place(s), room(s)) != ESP_OK || esp_partition_write(part, place(s) + sizeof h, data, n) != ESP_OK
    || esp_partition_write(part, place(s), &h, sizeof h) != ESP_OK) return -1;
  head[s] = h;
  return s;
}
void artRemove(int s) {
  if (!part || s < 0 || s >= ART_SLOTS) return;
  Hold hold;
  MatrixPause pause;
  head[s].magic = 0;
  if (loaded == s) loaded = -1;
  esp_partition_erase_range(part, place(s), room(s));
}

void drawArt(Canvas& c, int which, uint32_t now) {
  Hold hold;
  int s = which;
  if (which < 0 || which >= ART_SLOTS || !head[which].magic) {
    int have = 0, list[ART_SLOTS];
    for (int i = 0; part && i < ART_SLOTS; i++) if (head[i].magic) list[have++] = i;
    if (!have) { drawSample(c, now / TURN_MS); return; }
    s = list[now / TURN_MS % have];
  }
  shownAt = now;
  if (loaded != s) {                                      // read it once, not for every frame
    free(shown_);
    loaded = -1;
    size_t n = artBytes(artIsClip(s), head[s].frames);
    shown_ = (uint8_t*)malloc(n);
    if (!shown_ || esp_partition_read(part, place(s) + sizeof(ArtHead), shown_, n) != ESP_OK) { c.clear(); return; }
    loaded = s;
  }
  int f = now / head[s].ms % head[s].frames;
  if (!artIsClip(s)) memcpy(c.px, shown_ + f * 768, 768);
  else for (int i = 0; i < 256; i++) memcpy(&c.px[i], shown_ + shown_[768 + f * 256 + i] * 3, 3);
}

void artTick() {                                          // gives the memory back once something else is showing
  static uint32_t at = 0;
  if (millis() - at < 1000) return;
  at = millis();
  Hold hold;
  if (shown_ && millis() - shownAt > 5000) { free(shown_); shown_ = nullptr; loaded = -1; }
}
