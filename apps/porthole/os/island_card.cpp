// The simulator can use the same file that goes on the card. The browser has no card slot.
#include "island_card.h"
#ifndef ESP_PLATFORM
#include <stdlib.h>

namespace island {
uint32_t runId() { static uint32_t run; return ++run; }
FILE* openPack() {
#ifdef __EMSCRIPTEN__
  return nullptr;
#else
  const char* path = getenv("PORTHOLE_ISLAND_PACK");
  return fopen(path ? path : "build/host/island.bin", "rb");
#endif
}
void closePack(FILE* pack) { if (pack) fclose(pack); }
}  // namespace island
#endif
