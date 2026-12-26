// Fifty's save, one per player: the plate wall and what a round still owes. A state is its position in
// generated/states.h, so states are only ever appended once the game has shipped, and the struct below is never
// resized. Bits for 64 leave room for more places than states without a new version.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "generated/states.h"
#include <save.h>   // os/api's: a quoted "save.h" finds a game's own first

namespace fifty {
constexpr const char* STORE = "fifty";        // NVS namespace in nvs2 (os/nvs_stores.h): never renamed or moved
constexpr uint32_t SAVE_MAGIC = 0x59544646;   // "FFTY"
constexpr uint16_t SAVE_VERSION = 1;
struct Save {
  uint32_t magic;
  uint16_t version, size;
  uint64_t found, gold;        // on the plate wall; with the gold frame of a first-tap find
  uint64_t soon, next;         // to ask again: within two rounds, in the very next one
  uint64_t second;             // the next find shows its second fact
  uint32_t trip;               // the day of the last road trip of the day finished (os::dayOf), 0: none
  uint32_t crc;
};
static_assert(sizeof(Save) == 56, "Save is persisted: append before crc, never resize");
static_assert(N_STATES == 50, "a bit a state");

constexpr uint64_t bitOf(int state) { return 1ull << state; }
constexpr bool has(uint64_t set, int state) { return set >> state & 1; }
constexpr int count(uint64_t set) { return __builtin_popcountll(set); }
constexpr uint64_t packBits(int pack) {   // from 0
  uint64_t set = 0;
  for (int i = 0; i < N_STATES; i++) if (STATES[i].pack == pack) set |= bitOf(i);
  return set;
}
constexpr int packOpens(int pack) { return (2 * count(packBits(pack)) + 2) / 3; }   // finds in it that open the one after: two thirds
inline int packsOpen(const Save& s) {
  int n = 1;
  while (n < N_PACKS && count(s.found & packBits(n - 1)) >= packOpens(n - 1)) n++;
  return n;
}
inline uint64_t open(const Save& s) {
  uint64_t set = 0;
  for (int i = packsOpen(s); i--;) set |= packBits(i);
  return set;
}

inline void seal(Save& s) { os::save::seal(&s, sizeof s, SAVE_MAGIC, SAVE_VERSION); }
inline bool loadBlob(const void* data, size_t n, Save& out) {
  if (n != sizeof(Save) || !os::save::mine(data, n, SAVE_MAGIC, SAVE_VERSION, nullptr)) return false;
  memcpy(&out, data, n);
  return true;
}
}  // namespace fifty
