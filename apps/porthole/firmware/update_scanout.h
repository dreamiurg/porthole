// ESP32-S3 sparse, internal-RAM scan-out. Called only from the loop core that initialized the panel.
#pragma once
#include <stddef.h>
#include "esp_private/gdma.h"
namespace board { struct UpdateProgress; }
namespace update_scanout {
bool probe(size_t stack, size_t headroom, size_t tlsBlock);
bool begin();
void draw(const board::UpdateProgress& progress);
void stop();
void release();
gdma_channel_handle_t lcdDma();   // the panel's DMA channel, from the moment the driver makes it
bool hitCancel(int logicalX, int logicalY);
}
