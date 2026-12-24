// ESP32-S3 sparse, internal-RAM scan-out. Called only from the loop core that initialized the panel.
#pragma once
#include <stddef.h>
namespace update_scanout {
bool probe(size_t stack, size_t headroom, size_t tlsBlock);
bool begin();
void draw(const char* label, bool cancellable);
void stop();
void release();
bool hitCancel(int logicalX, int logicalY);
}
