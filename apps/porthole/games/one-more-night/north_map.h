#pragma once
#include <stdint.h>
#include "trip_stats.h"

namespace island {
struct NorthMapSave {
  // Low five bits hold the cell, bit 5 the direction, bits 6 to 11 the ducklings.
  // Cell zero is a rock, so an empty slot can end the undo trail.
  uint16_t flock[11]{9};
  uint16_t turns = 1 | (2 << 2) | (1 << 4) | (1 << 6) | (1 << 8) | (2 << 10);

  bool valid() const;
  bool drive() const { return turns == 0; }
  void reset(bool ducks);
};
static_assert(sizeof(NorthMapSave) == 24);

// Stuck is a duck tap or swipe that leads nowhere. It changes nothing and asks for the arrows to light up.
enum class MapMove : uint8_t { None, Stuck, Won };
MapMove northMapTap(NorthMapSave&, bool ducks, int x, int y, TripStats&);
MapMove duckSwipe(NorthMapSave&, int fromX, int fromY, int x, int y, TripStats&);
void drawNorthMap(const NorthMapSave&, bool ducks, uint32_t elapsed, bool lit);
}  // namespace island
