// Rimshot's save: the player's best score. Persisted as a raw blob per profile (rimshot/s<id> in nvs2, written by
// the shell). Append-only: a new field goes right before crc, SAVE_VERSION goes up, nothing is reordered or resized.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <save.h>   // os/api's: a quoted "save.h" finds a game's own first

namespace rimshot {
constexpr const char* STORE = "rimshot";      // NVS namespace in nvs2 (os/nvs_stores.h): never renamed or moved
constexpr uint32_t SAVE_MAGIC = 0x544D4952;   // "RIMT"
constexpr uint16_t SAVE_VERSION = 1;
struct Save {
  uint32_t magic;
  uint16_t version, size;
  uint32_t best;   // the most points in one game
  uint32_t crc;
};
static_assert(sizeof(Save) == 16, "Save is persisted: append before crc, never resize");

inline void seal(Save& s) { os::save::seal(&s, sizeof s, SAVE_MAGIC, SAVE_VERSION); }
inline bool loadBlob(const void* data, size_t n, Save& out) {
  if (n != sizeof(Save) || !os::save::mine(data, n, SAVE_MAGIC, SAVE_VERSION, nullptr)) return false;
  memcpy(&out, data, n);
  return true;
}
}  // namespace rimshot
