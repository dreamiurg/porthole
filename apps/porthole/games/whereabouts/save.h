// Whereabouts' passport: a bit a place, by its position in PLACES. A raw blob per profile (whereabouts/s<id> in nvs2,
// written by the shell). Append-only: a new field goes right before crc, SAVE_VERSION goes up, nothing is reordered or
// resized. Bits for 64 places from the start, so a third pack needs no new version.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "generated/places.h"
#include <save.h>   // os/api's: a quoted "save.h" finds a game's own first

namespace whereabouts {
constexpr const char* STORE = "whereabouts";   // NVS namespace in nvs2 (os/nvs_stores.h): never renamed or moved
constexpr uint32_t SAVE_MAGIC = 0x54424857;    // "WHBT"
constexpr uint16_t SAVE_VERSION = 1;
struct Save {
  uint32_t magic;
  uint16_t version, size;
  uint64_t found, gold;        // stamped, stamped on a first tap; every question ends in a find, so found is also met
  uint64_t soon, next;         // to ask again: within two rounds, in the very next one
  uint64_t second;             // the next find shows its second fact
  uint32_t trip;               // the day of the last trip finished (os::dayOf), 0: none
  uint16_t rounds;             // finished, up to 65535
  uint8_t tripAt, pad;         // where the trip of tripDay goes on, 0..4
  uint32_t tripDay, crc;
};
static_assert(sizeof(Save) == 64, "Save is persisted: append before crc, never resize");
static_assert(N_PLACES <= 64, "a bit a place");

constexpr uint64_t bitOf(int place) { return 1ull << place; }
inline bool has(uint64_t set, int place) { return set >> place & 1; }
inline int count(uint64_t set) { return __builtin_popcountll(set); }
constexpr uint64_t packBits(int pack) { return ((1ull << PACK_PLACES) - 1) << pack * PACK_PLACES; }   // from 0
constexpr int PACKS = N_PLACES / PACK_PLACES, PACK_OPENS = 14;   // finds in a pack that open the one after it
inline int packsOpen(const Save& s) {
  int n = 1;
  while (n < PACKS && count(s.found & packBits(n - 1)) >= PACK_OPENS) n++;
  return n;
}
inline uint64_t open(const Save& s) { return (1ull << packsOpen(s) * PACK_PLACES) - 1; }

inline void seal(Save& s) { os::save::seal(&s, sizeof s, SAVE_MAGIC, SAVE_VERSION); }
inline bool loadBlob(const void* data, size_t n, Save& out) {
  if (n != sizeof(Save) || !os::save::mine(data, n, SAVE_MAGIC, SAVE_VERSION, nullptr)) return false;
  memcpy(&out, data, n);
  return true;
}
}  // namespace whereabouts
