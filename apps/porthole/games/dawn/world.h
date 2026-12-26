#pragma once
#include <stdint.h>

namespace dawn {
constexpr int TILE = 32;
enum Zone : uint8_t {
  VILLAGE, WOODS, CREEK, RUINS, HEIGHTS, MINE, LAKE, ECHO, BAKERY, LOFT, LODGE, HOLLOW, ZONES
};
constexpr int SPOTS = 16;
constexpr int BEAVERS = SPOTS;  // where the beavers wait, in Creek. Not a discovery, so no save bit.
struct Cell {
  int x, y;
  constexpr int cx() const { return x * TILE + TILE / 2; }
  constexpr int cy() const { return y * TILE + TILE / 2; }
};

struct World {
  Zone zone;
  const char* name;
  const char* const* map;
  int width, height;
  Cell start;
  Cell spots[SPOTS];
  char at(int x, int y) const {
    return x < 0 || y < 0 || x >= width || y >= height ? '#' : map[y][x];
  }
  Cell door(Zone to) const;
  Cell place(int spot) const { return spot == BEAVERS ? Cell{5, 20} : spots[spot]; }
};
const World& world(Zone zone);
int nextHop(Zone from, Zone target);

constexpr int exitTo(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  return c == 'A' ? LODGE : c == 'B' ? HOLLOW : -1;
}
constexpr bool solid(char c) {
  return c == '#' || c == '~' || c == 'X' || c == 'T' || c == 'F';
}
}  // namespace dawn
