#include "chapter.h"

namespace dawn {
// Independent stamps can be shared in either order, including after a lost final packet.
void combine(Book& b, const Book& peer) {
  if (!b.visited && peer.visited) {
    b.zone = peer.zone;
    b.quest = peer.quest;
  }
  for (int i = 0; i < ZONES; ++i) b.found[i] |= peer.found[i];
  b.visited |= peer.visited;
  b.letters |= peer.letters;
  b.awake |= peer.awake;
}

int bells(const Book& b) {
  int n = 0;
  for (Zone z : BELLS) if (has(b, z, 2)) n++;
  return n;
}

int total(const Book& b, unsigned mask) {
  int n = 0;
  for (auto f : b.found) n += count(f & mask);
  return n;
}

// Each family sends a letter to a different part of the valley.
Zone address(Zone z) {
  static constexpr Zone to[] = {MINE, LOFT, RUINS, BAKERY, VILLAGE, CREEK, LODGE, WOODS, LAKE, ECHO, HOLLOW, HEIGHTS};
  return to[z];
}

int kind(Zone z, int spot) {
  static constexpr int goods[] = {1, 2, 6, 5, 4, 3, 6, 3, 1, 5, 4, 2};
  if (!spot) return 9 + z % 4;
  if (spot == 1) return 7;
  if (spot < 5) return goods[z];
  if (spot < 8) return 9 + z % 4;
  return spot < 12 ? 0 : 8;
}

int firstMissing(const Book& b, Zone z, unsigned mask) {
  const unsigned bits = mask & ~b.found[z];
  return bits ? __builtin_ctz(bits) : -1;
}

static int bellTask(const Book& b, Zone z) {
  return bellIndex(z) >= 0 || has(b, z, FOOD) ? 1 : firstMissing(b, z, FOOD);
}

static int local(const Book& b, Zone z, Quest q) {
  if (q == RESCUE || q == POST)
    return firstMissing(b, z, has(b, z, FAMILY) ? 1 : FAMILY);
  if (q == SPARKS) return firstMissing(b, z, FIREFLIES);
  if (q == TREASURE) return firstMissing(b, z, has(b, z, COINS) ? 0x8000 : COINS);
  return -1;
}

int who(Zone z, int spot) {
  if (spot == BEAVERS) return KITS;
  if (spot != 1) return -1;
  return z == HOLLOW ? (int)STAG : bellIndex(z);
}

bool needs(const Book& b, uint8_t rims, int spot) {
  if (spot == BEAVERS) return b.zone == CREEK && !(rims & RIVER_RIM);
  if (spot != 1 || bellIndex(b.zone) < 0) return false;
  return !has(b, b.zone, 2) || (b.zone == MINE && !(rims & MINE_RIM));
}

Target target(const Book& b, Quest q, uint8_t rims) {
  if (q == MORNING) {
    if (!(rims & RIVER_RIM)) return {CREEK, BEAVERS};
    if (!(rims & MINE_RIM)) return {MINE, 1};
    if (b.awake) return {b.zone, -1};
    for (Zone z : BELLS) if (!has(b, z, 2)) return {z, bellTask(b, z)};
    return {HOLLOW, bellTask(b, HOLLOW)};
  }
  // Route priorities stay fixed across doors, or two outstanding letters can send the pair in circles.
  if (q == POST) for (int i = 0; i < ZONES; i++) {
    if (has(b, (Zone)i, 1) && !(b.letters & (1 << i))) return {address((Zone)i), 0};
  }
  const int here = local(b, b.zone, q);
  if (here >= 0) return {b.zone, here};
  for (int i = 0; i < ZONES; i++) {
    const Zone z = (Zone)i;
    int spot = local(b, z, q);
    if (spot >= 0) return {z, spot};
  }
  return {b.zone, -1};
}

const char* clue(const Book& b, int spot) {
  if (spot < 0) return "All done!";
  if (!spot) return has(b, b.zone, FAMILY) ? "Go home" : "Find 3 babies";
  if (const int w = who(b.zone, spot); w >= 0) {
    static const char* const to[] = {"Both to bun!", "Both to beaver!", "Both to bunny!", "Both to badger!",
                                     "Both to ghost!", "Both to moose!", "Both to beavers!", "Meet the stag"};
    return to[w];
  }
  if (note(b.zone, spot)) return "Catch notes";
  if (spot < 5) {
    static const char* const find[] = {"", "Find honey", "Find nuts", "Find gems", "Find hats", "Find quills", "Find fish"};
    return find[kind(b.zone, spot)];
  }
  if (spot < 8) return b.quest == POST ? "Help family" : "Find babies";
  if (spot < 12) return "Catch lights";
  return spot == 15 ? "Both at chest" : "Find chests";
}

const char* story(Zone z) {
  static const char* const lines[] = {
    "Sun on roofs!", "Buds unfold!", "Frogs sing!", "Wings flap!",
    "Mist rises!", "Gems sparkle!", "Fish dance!", "Echo sings!",
    "Bread rises!", "Owls stir!", "Tea is hot!", "Day breaks!"
  };
  return lines[z];
}
}  // namespace dawn
