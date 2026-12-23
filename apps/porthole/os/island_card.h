// Island's read-only art pack. One reader at a time, closed on sleep and exit.
#pragma once
#include <stdio.h>
#include <stdint.h>

namespace island {
uint32_t runId();
FILE* openPack();   // nullptr if the card or pack is unavailable
void closePack(FILE* pack);
}  // namespace island
