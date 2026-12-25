#pragma once
#include "input.h"
#include "trip_stats.h"

namespace island {
// Both arrays are indexed by board position. A piece carries its angle through a swap.
struct Progress {
  uint8_t order[4]{3, 2, 0, 1};
  uint8_t tiles[4]{3, 1, 2, 0};
  uint16_t paint = 0;

  bool valid() const;
  bool aligned() const;
};

class Puzzles {
 public:
  enum Kind { TILES, PAINT, BOAT, BALCONY, COMPARE };
  enum Result { IDLE, CHANGED, SOLVED };  // CHANGED is a checkpoint without a page turn
  void reset(Kind kind);
  Result update(const Input& in, Progress& progress, TripStats& stats);
  // Draw after the backdrop. base is an immutable copy. extra holds a 276x113 strip
  // for paint or the full second photo for compare. Neither buffer is retained.
  void draw(const Progress& progress, const uint16_t* base, uint32_t ms, const uint16_t* extra) const;

 private:
  Result tiles(const Input& in, Progress& p, TripStats& stats);
  Result paint(const Input& in, Progress& p, TripStats& stats);
  Result camera(const Input& in, TripStats& stats);
  Result compare(const Input& in, TripStats& stats);
  void drawTiles(const Progress& p, const uint16_t* base) const;
  void drawCamera(uint32_t ms) const;

  Kind kind_ = TILES;
  int source_ = -1, target_ = -1, dx_ = 0, dy_ = 0;
  bool dragging_ = false;
  int lastCell_ = -1;
  uint16_t before_ = 0;
  int focus_ = 1, grip_ = 240, slide_ = 0;
  bool hint_ = false, pressed_ = false;
};
}  // namespace island
