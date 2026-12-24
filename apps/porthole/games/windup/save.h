// Windup's save: which levels are solved, which of them with a gold key, and the last one opened. A raw blob per profile
// (windup/s<id> in nvs2, written by the shell). Append-only: a new field goes right before crc, SAVE_VERSION goes up,
// nothing is reordered or resized. Bits for six worlds from the start, so more levels need no new version.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "levels.h"
#include <save.h>   // os/api's: a quoted "save.h" finds a game's own first

namespace windup {
constexpr const char* STORE = "windup";       // NVS namespace in nvs2 (os/nvs_stores.h): never renamed or moved
constexpr uint32_t SAVE_MAGIC = 0x55444E57;   // "WNDU"
constexpr uint16_t SAVE_VERSION = 1;
constexpr int SAVE_LEVELS = 48;
struct Save {
  uint32_t magic;
  uint16_t version, size;
  uint8_t solved[SAVE_LEVELS / 8], keys[SAVE_LEVELS / 8];   // a bit a level, level 1 the lowest
  uint8_t last;                                             // the level last opened, from 0
  uint8_t pad[3];
  uint32_t crc;
};
static_assert(sizeof(Save) == 28, "Save is persisted: append before crc, never resize");
static_assert(N_LEVELS <= SAVE_LEVELS, "a bit a level");

inline bool hasBit(const uint8_t* bits, int i) { return bits[i / 8] >> (i % 8) & 1; }
inline void setBit(uint8_t* bits, int i) { bits[i / 8] = (uint8_t)(bits[i / 8] | 1 << (i % 8)); }
inline int countIn(const uint8_t* bits, int world) {   // of a world's levels
  int n = 0;
  for (int i = 0; i < WORLD_LEVELS; i++) n += hasBit(bits, world * WORLD_LEVELS + i);
  return n;
}
inline int solvedIn(const Save& s, int world) { return countIn(s.solved, world); }
// A world opens after WORLD_OPENS of the one before it, so one hard level never blocks the next; inside a world a level
// opens once the one before it is solved.
constexpr int WORLD_OPENS = 6;
inline bool worldOpen(const Save& s, int world) { return world == 0 || solvedIn(s, world - 1) >= WORLD_OPENS; }
inline bool levelOpen(const Save& s, int i) {
  return hasBit(s.solved, i) || (i % WORLD_LEVELS ? hasBit(s.solved, i - 1) : worldOpen(s, i / WORLD_LEVELS));
}
inline int toSolve(const Save& s, int world) {   // an open world's first level not solved, which is open; -1: none left
  for (int i = world * WORLD_LEVELS; i < (world + 1) * WORLD_LEVELS; i++) if (!hasBit(s.solved, i)) return i;
  return -1;
}
inline bool finished(const Save& s) { return hasBit(s.solved, N_LEVELS - 1); }   // the last level: the ending is there to see

inline void seal(Save& s) { os::save::seal(&s, sizeof s, SAVE_MAGIC, SAVE_VERSION); }
inline bool loadBlob(const void* data, size_t n, Save& out) {
  if (n != sizeof(Save) || !os::save::mine(data, n, SAVE_MAGIC, SAVE_VERSION, nullptr)) return false;
  memcpy(&out, data, n);
  if (out.last >= N_LEVELS) out.last = 0;   // a level this build does not have
  return true;
}
}  // namespace windup
