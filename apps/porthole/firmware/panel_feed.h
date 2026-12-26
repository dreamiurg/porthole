// Feeds the panel. It scans two small buffers in internal RAM; when it finishes one, an interrupt has the DMA engine
// refill it from the frame in PSRAM while the other is on its way out (342 us). The CPU used to copy, a cache miss a
// line: with the other core drawing, a copy took up to 450 us and the picture below it jumped 20 rows.
// The interrupt runs while flash is busy too: a flash erase (a save, the usage log) takes 4 to 16 ms at a time, and each
// one used to make the picture jump. So everything it calls is IRAM_ATTR, and the CPU reads only internal RAM in it.
#pragma once
#include <stdint.h>
namespace panel_feed {
void init();    // before the driver starts the panel
void refill(void* to, const void* from);   // BOUNCE_ROWS rows, from the driver's callback. `from`: written back from the cache
bool finish();  // waits for the last refill. False: it hung and was given up
void vsync();   // from the panel's vsync callback, before the driver's own check for a short refresh
void yieldToFlash();   // from the loop, each frame: once the engine hung and the CPU copies, the interrupt waits out flash work
void print();   // the counts since the last print, for serial "M"
}
