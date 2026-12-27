#include "art.h"
#include <string.h>
#include "gfx565.h"

namespace lemon::art {
namespace {
#include "generated/scenes.inc"
}  // namespace

void Picture::prepare(Scene scene) {
  pixels_ = image_.get(SCENES[static_cast<unsigned>(scene)]);
}

void Picture::draw() const {
  const uint8_t* pixels = pixels_;
  if (!pixels) { gfx565::clear(PALETTE[0]); return; }

  // Expand each row locally so the panel buffer is only written, never read.
  uint16_t row[gfx565::W];
  for (int y = 0; y < gfx565::H; y += 2) {
    for (int x = 0; x < gfx565::W; x += 2) row[x] = row[x + 1] = PALETTE[*pixels++];
    memcpy(gfx565::fb + y * gfx565::W, row, sizeof row);
    memcpy(gfx565::fb + (y + 1) * gfx565::W, row, sizeof row);
  }
}
}  // namespace lemon::art
