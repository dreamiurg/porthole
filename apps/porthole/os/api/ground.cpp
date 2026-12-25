#include "ground.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include "canvas.h"
#include "gfx565.h"

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this draws every frame
#endif

namespace ground {
namespace {
constexpr uint32_t ROW = (1u << TILES) - 1;
struct Held {
  const uint16_t *fb, *picture;
  uint32_t over[TILES];
};
Held held[2];
uint32_t copied[TILES], epoch;
int at;
bool kept;

void copy(const uint16_t* picture, int row, uint32_t tiles) {
  if (!picture) return;
  while (tiles) {
    const int from = __builtin_ctz(tiles), n = __builtin_ctz(~(tiles >> from));
    tiles &= ~(((1u << n) - 1) << from);
    int pos = row * TILE * gfx565::W + from * TILE;
    for (int y = 0; y < TILE; ++y, pos += gfx565::W)
      memcpy(gfx565::fb + pos, picture + pos, n * TILE * sizeof(uint16_t));
  }
}
}  // namespace

void forget() { held[0] = held[1] = {}; kept = false; }
void keep() { kept = true; }

void show(const uint16_t* picture) {
  if (epoch != canvas::overdrawn()) { forget(); epoch = canvas::overdrawn(); }
  at = held[1].fb == gfx565::fb || (held[0].fb && held[0].fb != gfx565::fb);
  Held& h = held[at];
  const bool known = h.fb == gfx565::fb && h.picture == picture;
  for (int row = 0; row < TILES; ++row) {
    copied[row] = known ? h.over[row] : ROW;
    copy(picture, row, copied[row]);
    h.over[row] = 0;
  }
#ifdef HOST_BUILD
  assert(kept || !picture || !memcmp(gfx565::fb, picture, gfx565::W * gfx565::H * sizeof *picture));   // a drawing without its mark()
#endif
  h.fb = gfx565::fb;
  h.picture = picture;
}

void mark(int x, int y, int w, int h) {
  const int x0 = std::max(x, 0) / TILE, x1 = std::min(x + w - 1, gfx565::W - 1) / TILE;
  const int y0 = std::max(y, 0) / TILE, y1 = std::min(y + h - 1, gfx565::H - 1) / TILE;
  if (x + w <= 0 || y + h <= 0 || x0 > x1) return;
  const uint32_t bits = (ROW >> (TILES - 1 - x1)) & ~((1u << x0) - 1);
  for (int row = y0; row <= y1; ++row) held[at].over[row] |= bits;
}

int buffer() { return at; }
uint32_t touched(int row) { return copied[row] | held[at].over[row]; }
}  // namespace ground
