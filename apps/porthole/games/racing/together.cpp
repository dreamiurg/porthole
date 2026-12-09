#include "together.h"
#include <string.h>

namespace racing::together {
bool valid(const void* p, uint16_t len) {
  Wire w;
  if (len != sizeof w) return false;
  memcpy(&w, p, sizeof w);
  return w.magic == MAGIC && w.version == VERSION;
}
}  // namespace racing::together
