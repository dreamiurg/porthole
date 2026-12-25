#include "host/check.h"
#include "games/dawn/world.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <vector>

using namespace dawn;

static bool floorTile(char tile) {
  return !solid(tile) && exitTo(tile) < 0;
}

// A route must work without stepping on another door, even when both players
// walk in lockstep. Check all the side passages as well as the mission items.
static void walkable(const World& w) {
  std::vector<Cell> queue = {w.start};
  std::vector<bool> seen(w.width * w.height);
  assert(floorTile(w.at(w.start.x, w.start.y)));
  seen[w.start.y * w.width + w.start.x] = true;
  constexpr Cell steps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (size_t i = 0; i < queue.size(); ++i) {
    for (Cell d : steps) {
      const int x = queue[i].x + d.x, y = queue[i].y + d.y;
      if (!floorTile(w.at(x, y)) || seen[y * w.width + x]) continue;
      seen[y * w.width + x] = true;
      queue.push_back({x, y});
    }
  }
  for (int y = 0; y < w.height; ++y) {
    assert(strlen(w.map[y]) == (size_t)w.width);
    for (int x = 0; x < w.width; ++x) {
      const char tile = w.at(x, y);
      assert(strchr(".:+,^#~XTF0123456789AB", tile));
      if (floorTile(tile)) assert(seen[y * w.width + x]);
    }
  }
}

static void discoveries(const World& w) {
  for (int i = 0; i < SPOTS + (w.zone == CREEK); ++i) {
    const Cell p = w.place(i);
    assert(floorTile(w.at(p.x, p.y)));
    for (int j = 0; j < i; ++j) {
      const int dx = p.x - w.spots[j].x, dy = p.y - w.spots[j].y;
      assert(dx * dx + dy * dy >= 4);
    }
    if (i != 1 && i < 15) continue;
    for (int y = p.y - 1; y <= p.y + 1; ++y)
      for (int x = p.x - 1; x <= p.x + 1; ++x)
        assert(floorTile(w.at(x, y)));  // room to gather at a bell, a final chest or the beavers
  }
}

static void doors(const World& w) {
  for (int y = 0; y < w.height; ++y) {
    for (int x = 0; x < w.width; ++x) {
      const int z = exitTo(w.at(x, y));
      if (z < 0) continue;
      assert(z != w.zone && z < ZONES);
      const Cell p = w.door((Zone)z);
      assert(p.x == x && p.y == y);  // a unique arrival point
      const World& other = world((Zone)z);
      const Cell back = other.door(w.zone);
      assert(exitTo(other.at(back.x, back.y)) == w.zone);
      for (int dx = -1; dx <= 1; ++dx) assert(floorTile(w.at(x + dx, y + 1)));
    }
  }
}

static void guide() {
  int distance[ZONES][ZONES];
  for (int i = 0; i < ZONES; ++i)
    for (int j = 0; j < ZONES; ++j)
      distance[i][j] = i == j ? 0 : world((Zone)i).door((Zone)j).x >= 0 ? 1 : ZONES;
  for (int k = 0; k < ZONES; ++k)
    for (int i = 0; i < ZONES; ++i)
      for (int j = 0; j < ZONES; ++j)
        distance[i][j] = std::min(distance[i][j], distance[i][k] + distance[k][j]);
  for (int i = 0; i < ZONES; ++i) {
    for (int j = 0; j < ZONES; ++j) {
      const int hop = nextHop((Zone)i, (Zone)j);
      if (i == j) {
        assert(hop == -1);
        continue;
      }
      assert(hop >= 0 && hop < ZONES && distance[i][hop] == 1);
      assert(distance[i][j] < ZONES && distance[i][j] == distance[hop][j] + 1);
    }
  }
}

int main() {
  for (int i = 0; i < ZONES; ++i) {
    const World& w = world((Zone)i);
    assert(w.zone == i);
    walkable(w);
    discoveries(w);
    doors(w);
  }
  const World& village = world(VILLAGE);
  const Cell start = village.start, bakery = village.door(BAKERY);
  assert(start.x == bakery.x && start.y == bakery.y + 1);
  assert(start.x == village.spots[0].x && start.y == village.spots[0].y - 1);
  guide();
  printf("Dawn: %d rooms, %d discoveries and all routes reachable\n", ZONES, SPOTS * ZONES);
}
