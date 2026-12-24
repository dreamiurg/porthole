// sim --record FILE: what a run showed and kept, one line each in the order it happened, for tools/same.py to compare
// two builds with. A refactor must leave every line as it was:
//   F <ms> <screen> <hash> <sound>          every presented frame: its pixels, palette, backlight and dark glass
//   T <utc> <name> <player> key=value ...   every event telemetry::Queue takes, with its props
//   S <what> <ns>-<key> <bytes in hex>      every blob written or erased, then what the open game still had to save
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "telemetry_queue.h"

namespace record {
inline FILE* out = nullptr;   // nullptr: not recording

// FNV-1a a word at a time: each step is a bijection of the state, so one changed word always changes the hash. Four
// lanes, folded at the end, keep a full-size frame cheap: a run hashes over 500,000 of them.
inline uint64_t mix(uint64_t h, uint64_t w) { h = (h ^ w) * 0x100000001B3ull; return h ^ h >> 32; }
inline uint64_t hash(uint64_t h, const void* data, size_t len) {
  const uint8_t* p = (const uint8_t*)data;
  uint64_t lane[4] = {h, 1, 2, 3}, w[4];
  for (; len >= sizeof w; p += sizeof w, len -= sizeof w) {
    memcpy(w, p, sizeof w);
    for (int i = 0; i < 4; i++) lane[i] = mix(lane[i], w[i]);
  }
  h = lane[0];
  for (int i = 1; i < 4; i++) h = mix(h, lane[i]);
  for (; len; p++, len--) h = mix(h, *p);
  return h;
}
inline void frame(uint32_t ms, const char* screen, uint64_t h, bool sound) {
  fprintf(out, "F %u %s %016llx %d\n", (unsigned)ms, screen, (unsigned long long)h, sound);
}
inline void event(const telemetry::Event& e) {
  fprintf(out, "T %u %s %s", (unsigned)e.utc, e.name, e.player[0] ? e.player : "-");
  for (int i = 0; i < e.n; i++) {
    if (e.p[i].text) fprintf(out, " %s=\"%s\"", e.p[i].key, e.p[i].str);
    else fprintf(out, " %s=%d", e.p[i].key, (int)e.p[i].num);
  }
  fputc('\n', out);
}
inline void blob(const char* what, const char* ns, const char* key, const void* data = nullptr, size_t len = 0) {
  if (!out) return;
  fprintf(out, "S %s %s-%s ", what, ns, key);
  for (size_t i = 0; i < len; i++) fprintf(out, "%02x", ((const uint8_t*)data)[i]);
  fputc('\n', out);
}
inline bool begin(const char* path) {
  out = fopen(path, "w");
  if (!out) { perror(path); return false; }
  telemetry::onTaken = event;
  return true;
}
// The run is over: a game still open is left, and hands over its last bytes as Shell::closeApp has it do.
inline void end(App* open) {
  if (!out) return;
  if (open) {
    const void* data = nullptr; size_t len = 0;
    open->leave();
    if (open->takeSave(&data, &len, true)) blob("takeSave", open->store(), "end", data, len);
    if (open->takeSide(&data, &len, true)) blob("takeSide", open->sideStore(), "end", data, len);
  }
  fclose(out);
  out = nullptr;
}
}  // namespace record
