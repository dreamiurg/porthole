#pragma once
#include <stdint.h>
#include "input.h"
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

// Swam moved the ducks: the save already holds where the swim ends. Won means the road is done, ducksHome the rescue.
// Stuck is a duck tap or swipe that leads nowhere. It changes nothing and asks for the arrows to light up.
enum class MapMove : uint8_t { None, Stuck, Swam, Won };
MapMove northMapTap(NorthMapSave&, bool ducks, int x, int y, TripStats&);
MapMove duckSwipe(NorthMapSave&, const Input&, TripStats&);
uint32_t duckSwimMs(const NorthMapSave&);
bool ducksHome(const NorthMapSave&);
void drawNorthMap(const NorthMapSave&, bool ducks, uint32_t elapsed, bool lit, uint32_t left = 0);   // ms until the ducks arrive
}  // namespace island
