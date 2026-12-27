#pragma once
#include <stdint.h>

namespace island {
struct Postcard {
  uint8_t tiles[6]{};  // Source tile in each slot, row by row. All zero between games.

  bool valid() const;
  void deal(unsigned seed);
  bool swap(int a, int b);  // Solving clears the deal.
  void draw(const uint16_t* art, int selected) const;
  static int cell(int x, int y);  // Physical pixels.
};
}  // namespace island
