#pragma once
#include <save.h>
#include "world.h"
#include "river.h"

namespace dawn {
constexpr const char* STORE = "dawn";
constexpr uint32_t MAGIC = 0x4e574144;
enum Quest : uint16_t { MORNING, RESCUE, SPARKS, TREASURE, POST, QUESTS };
struct Book {
  uint16_t found[ZONES]{};
  uint16_t visited = 0, letters = 0;
  Zone zone = VILLAGE;
  uint8_t awake = 0;
  Quest quest = MORNING;
};
// Quests that explain themselves. A gold rim is for good; the river's boards start over once the house is home.
enum Rim : uint8_t { RIVER_RIM = 1, MINE_RIM = 2 };
struct Marks {
  uint8_t rims, river;
  bool valid() const { return river < BOARDS; }
  void merge(const Marks& other) {
    rims |= other.rims;
    if (other.river > river) river = other.river;
  }
};
struct Save {
  os::save::Head head{};
  Book book{};
  Logbook river{};
  Marks marks{};
  Job job = NO_JOB;  // this player's on the last river trip
  uint8_t spare = 0;
  uint32_t crc = 0;
};
constexpr uint16_t SAVE_VERSION = 3;
constexpr size_t SAVE_V1_SIZE = 44, SAVE_V2_SIZE = 48;
static_assert(offsetof(Save, river) == SAVE_V1_SIZE - 4 && offsetof(Save, marks) == SAVE_V2_SIZE - 4 && sizeof(Save) == 52);
inline void seal(Save& s) { os::save::seal(&s, sizeof s, MAGIC, SAVE_VERSION); }
constexpr unsigned ALL = (1 << ZONES) - 1;
constexpr unsigned FOOD = 0x1c, FAMILY = 0xe0, FIREFLIES = 0xf00, COINS = 0x7000;
constexpr Zone BELLS[] = {BAKERY, WOODS, RUINS, MINE, ECHO, LAKE};
inline int bellIndex(Zone z) {
  for (int i = 0; i < 6; ++i) if (BELLS[i] == z) return i;
  return -1;
}
struct Target { Zone zone; int spot; };
inline bool note(Zone z, int spot) { return z == ECHO && spot >= 2 && spot < 5; }
inline bool floats(Zone z, int spot) { return note(z, spot) || (spot >= 8 && spot < 12); }
inline int count(unsigned mask) { return __builtin_popcount(mask); }
inline bool has(const Book& b, Zone z, unsigned mask) { return (b.found[z] & mask) == mask; }
inline bool good(const Book& b) {
  return b.zone < ZONES && b.awake == ((b.found[HOLLOW] >> 1) & 1) &&
         b.quest < QUESTS && ((b.visited | b.letters) & ~ALL) == 0;
}
void combine(Book& book, const Book& friendBook);
int bells(const Book& book);
int total(const Book& book, unsigned mask = 0xffff);
int kind(Zone z, int spot);
int firstMissing(const Book& b, Zone z, unsigned mask);
// The first six as in BELLS, and seven as in the list of quests.
enum Who : uint8_t { BUN, BEAVER, HARE, BADGER, GHOST, MOOSE, KITS, STAG };
int who(Zone z, int spot);  // waits there, or -1 for a thing
// Somebody at this spot needs the pair. A quest that was rebuilt asks again until it has its gold rim.
bool needs(const Book& b, uint8_t rims, int spot);
Target target(const Book& b, Quest quest, uint8_t rims);
const char* clue(const Book& b, int spot);
const char* story(Zone z);
Zone address(Zone z);
}  // namespace dawn
