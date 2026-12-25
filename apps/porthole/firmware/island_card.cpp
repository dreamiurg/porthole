#include "island_card.h"
#include "board.h"
#include "island_download.h"
#include "island_install.h"
#include <SD_MMC.h>
#include <esp_random.h>
#include <errno.h>

namespace island {
static bool queued = false;  // main loop only
uint32_t runId() { return esp_random() % INT32_MAX + 1; }
PackStatus packStatus() { return {download::state.load(), download::percent.load()}; }

void repairPack() {
  if (packStatus().busy()) return;
  download::cancelled = false;
  download::percent = 0;
  download::state = Media::Fetch;
  queued = true;
}

void pollPack() {
  if (queued && net::startIsland()) queued = false;
}
bool cancelPack() {
  download::cancelled = true;
  if (queued) download::state = Media::Cancelled;
  queued = false;
  return !download::writing.load();
}

assets::Reader* openPack(bool& manual) {
  if (packStatus().busy()) return nullptr;
  download::state = Media::Card;
  if (!board::mountSd()) return nullptr;
  auto* pack = openCard("/sdcard", manual);
  if (!pack) {
    const bool missing = errno == ENOENT;
    SD_MMC.end();
    download::state = missing ? Media::Damaged : Media::Write;
  } else download::state = Media::Damaged;   // only used if the reader rejects the file
  return pack;
}

void closePack(assets::Reader* pack) {
  if (!pack) return;
  pack->close();
  SD_MMC.end();
}
}  // namespace island
