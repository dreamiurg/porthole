#pragma once
#include "voyage.h"

namespace goldwake {
constexpr const char* STORE = "goldwake";
constexpr uint32_t MAGIC = 0x474F4C44;
inline void seal(Voyage& v) { os::save::seal(&v, sizeof v, MAGIC, 1); }
inline bool load(Voyage& v, const void* data, size_t len) {
  if (len != sizeof v || !os::save::mine(data, len, MAGIC, 1)) return false;
  Voyage saved;
  memcpy(&saved, data, len);
  if (!saved.valid()) return false;
  v = saved;
  return true;
}
}  // namespace goldwake
