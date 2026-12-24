// Island's art pack. The SD reader and the download worker take turns.
#pragma once
#include <stdio.h>
#include <stdint.h>

namespace island {
enum class Media : uint8_t { Card, Fetch, Verify, Ready, Wifi, Space, Write, Damaged, Cancelled };
struct PackStatus {
  Media state = Media::Card;
  unsigned percent = 0;
  bool busy() const { return state == Media::Fetch || state == Media::Verify; }
};

uint32_t runId();
// Set manual to skip the cache. On return it identifies the file that was opened.
FILE* openPack(bool& manual);
void closePack(FILE* pack);
PackStatus packStatus();
void pollPack();
void repairPack();
bool cancelPack();   // true once it is safe to remove the card
}  // namespace island
