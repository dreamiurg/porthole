// Island's art pack. The SD reader and the download worker take turns.
#pragma once
#include "asset_reader.h"
#include "api/island.h"

namespace island {
uint32_t runId();
// Set manual to skip the cache. On return it identifies the file that was opened.
assets::Reader* openPack(bool& manual);
void closePack(assets::Reader* pack);
PackStatus packStatus();
void pollPack();
void repairPack();
bool cancelPack();   // true once it is safe to remove the card
}  // namespace island
