#include "art.h"
#include <algorithm>
#include <string.h>
#include "gfx565.h"
#include "packed_image.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace goldwake::art {
namespace {
#include "generated/art.inc"
constexpr int TILE = 96, SHEET = 8;
packed565::Kept background, sprites;
}  // namespace

void drop() {
  background.drop();
  sprites.drop();
}

void scene(int id) {
  const uint8_t* pixels = id >= -1 && id <= 6 ? background.get(ART[id + 1]) : nullptr;
  if (!pixels) { gfx565::clear(PALETTE[0]); return; }

  // Write each expanded row twice, without reading the panel buffer.
  uint16_t row[gfx565::W];
  for (int y = 0; y < gfx565::H; y += 2) {
    for (int x = 0; x < gfx565::W; x += 2) row[x] = row[x + 1] = PALETTE[*pixels++];
    auto* out = gfx565::fb + y * gfx565::W;
    memcpy(out, row, sizeof row);
    memcpy(out + gfx565::W, row, sizeof row);
  }
}

void sprite(int id, int x, int y, int size, bool flip) {
  if (id < 0 || id >= 22 || size < 2 || size > gfx565::W) return;
  const uint8_t* sheet = sprites.get(ART[SHEET]);
  if (!sheet) return;
  const int n = size / 2;
  const int left = (x - n) / 2, top = (y - n) / 2;
  const int start = std::max(0, -left), end = std::min(n, gfx565::W / 2 - left);
  if (start >= end) return;
  uint8_t columns[gfx565::W / 2];
  for (int u = start; u < end; ++u)
    columns[u] = (2 * (flip ? n - u - 1 : u) + 1) * TILE / (2 * n);
  for (int v = std::max(0, -top); v < std::min(n, gfx565::H / 2 - top); ++v) {
    const int sy = (2 * v + 1) * TILE / (2 * n);
    const auto* row = sheet + (id * TILE + sy) * TILE;
    auto* out = gfx565::fb + (top + v) * 2 * gfx565::W + (left + start) * 2;
    for (int u = start; u < end; ++u, out += 2) {
      const auto index = row[columns[u]];
      if (index != 255) out[0] = out[1] = out[gfx565::W] = out[gfx565::W + 1] = PALETTE[index];
    }
  }
}
}  // namespace goldwake::art
