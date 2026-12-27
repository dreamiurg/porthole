#include "postcard.h"
#include <algorithm>
#include <cstring>
#include <iterator>
#include "gfx565.h"
#include "palette.h"

namespace island {
namespace {
constexpr int SLOT = 108, LEFT = 240 - 3 * SLOT / 2, TOP = 240 - SLOT;
constexpr uint16_t INK = rgb888_to_565(0x102139), PAPER = rgb888_to_565(0xfff4cf);
constexpr uint16_t GOLD = rgb888_to_565(0xffcf45);

bool undealt(const Postcard& p) {
  return std::count(p.tiles, p.tiles + 6, 0) == 6;
}
}  // namespace

bool Postcard::valid() const {
  unsigned seen = 0;
  for (auto tile : tiles) {
    if (tile >= 6) return false;
    seen |= 1u << tile;
  }
  return seen == 63 || seen == 1;
}

void Postcard::deal(unsigned seed) {
  if (!undealt(*this)) return;
  // No piece starts at home. Each picture takes at least four swaps.
  static constexpr uint8_t deals[][6] = {
      {4, 2, 5, 1, 3, 0}, {3, 5, 4, 2, 0, 1}, {2, 3, 1, 5, 0, 4},
      {5, 4, 0, 1, 2, 3}, {1, 3, 5, 0, 2, 4}, {2, 4, 3, 0, 5, 1},
  };
  std::memcpy(tiles, deals[seed % std::size(deals)], sizeof tiles);
}

bool Postcard::swap(int a, int b) {
  std::swap(tiles[a], tiles[b]);
  for (int i = 0; i < 6; ++i)
    if (tiles[i] != i) return false;
  *this = {};
  return true;
}

int Postcard::cell(int x, int y) {
  if (x < LEFT || x >= LEFT + SLOT * 3 || y < TOP || y >= TOP + SLOT * 2) return -1;
  return (x - LEFT) / SLOT + 3 * ((y - TOP) / SLOT);
}

void Postcard::draw(const uint16_t* art, int selected) const {
  if (!art || !valid()) return;
  const bool whole = undealt(*this);
  constexpr int SIZE = SLOT - 4;
  for (int d = 1; d <= 6; ++d)
    gfx565::frame(LEFT - d, TOP - d, 3 * SLOT + 2 * d, 2 * SLOT + 2 * d, d <= 4 ? PAPER : INK);
  for (int i = 0; i < 6; ++i) {
    const int x = LEFT + i % 3 * SLOT, y = TOP + i / 3 * SLOT;
    const int t = whole ? i : tiles[i];
    const int sx = 240 - 3 * SIZE / 2 + t % 3 * SIZE, sy = 240 - SIZE + t / 3 * SIZE;
    for (int row = 0; row < SIZE; ++row)
      std::memcpy(gfx565::fb + (y + row + 2) * gfx565::W + x + 2,
                  art + (sy + row) * gfx565::W + sx, SIZE * sizeof(uint16_t));
    for (int d = 0; d < (i == selected ? 8 : 2); ++d)
      gfx565::frame(x + d, y + d, SLOT - 2 * d, SLOT - 2 * d, d < 2 || d == 7 ? INK : GOLD);
  }
}
}  // namespace island
