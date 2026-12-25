#pragma once
#include "north_map.h"
#include "cards.h"

namespace island {
namespace north { struct Hint; }
struct NorthSave {
  uint32_t solved = 0;
  NorthMapSave maps;
  uint8_t active = 0, at = 0, far = 0, seen = 0;
  uint8_t page[20]{};
  uint8_t harbour = 0, post = 0;
  bool valid() const;
  unsigned marks() const;
  unsigned act() const;
  Card card(bool retry) const;
  Card upcoming(bool retry) const;
  Card photos() const;
  const char* art() const;
  const char* name(Card showing) const;
  void restart();
  void next();
  void win(unsigned choice = 0);
  const north::Hint* choose(unsigned index);
};
}  // namespace island
