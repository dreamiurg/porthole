// The boot-time network settings reader has already released the slot by the time a game can open it.
#include "island_card.h"
#include "board.h"
#include <SD_MMC.h>
#include <esp_random.h>

namespace island {
uint32_t runId() { return esp_random() % INT32_MAX + 1; }
FILE* openPack() {
  if (!board::mountSd()) return nullptr;
  FILE* pack = fopen("/sdcard/porthole/island.bin", "rb");
  if (!pack) SD_MMC.end();
  return pack;
}

void closePack(FILE* pack) {
  if (!pack) return;
  fclose(pack);
  SD_MMC.end();
}
}  // namespace island
