#pragma once
#include <save.h>

namespace goldwake {
enum Place : int8_t {
  Nothing = -1, Bay, Beacon, Skull, Mill, Pearl, Dock, Falls, Plum, Storm, Shadow, Bottle,
  Chest, Wreck, Peak, Arch, Rock, Temple, Shell1, Shell2, Shell3, PlaceCount
};
inline constexpr const char* NAMES[PlaceCount] = {
  "Sun Bay", "Beacon", "Skull Key", "Mill Isle", "Pearl Bay", "Oak Dock", "Falls", "Plum", "Storm", "Shadow",
  "Bottle", "Treasure", "Wreck", "Fire Peak", "Stone Arch", "Turtle Rock", "Sun Temple", "Pearl", "Pearl", "Pearl"
};
inline constexpr int PICS[PlaceCount] = {0, 1, 2, 9, 10, 11, 8, 5, 5, 5, 6, 7, 16, 17, 18, 19, 20, -1, -1, -1};
inline constexpr const char* GOODS[6] = {"Fish", "Oil", "Gems", "Bananas", "Pearls", "Wood"};
enum Gear { Sails, Cannon, Hold, Turtle, Spark };
constexpr int COST[] = {5, 5, 9, 8, 8};

struct Job { const char* kind; int to, pay; };

// Append before crc. A haul stores the route (6 * origin + destination), -1 for an empty slot.
struct Voyage {
  os::save::Head head{};
  float x = 0, y = 0;
  uint16_t coins = 0, flags = 0;
  int8_t resting = -1, hauls[2] = {-1, -1};
  uint8_t pie = 0, spring = 0, pearls = 0, discoveries = 0;
  uint8_t sails = 0, cannon = 0, hold = 0, turtle = 0, spark = 0;
  uint8_t clue = 0, chest = 0, club = 0, hunt = 0, started = 0;
  uint32_t crc = 0;

  bool valid() const;
  bool visible(int place) const;
  int visit(int place);  // Gold earned. Call for Chest only on Open.
  bool story(int port) const;
  int accept(int port); // Gold earned on claiming the flag prize.
  int jobs(Job out[6]) const;
  bool offers(int port, Job out[2]) const;  // Cheap and dear, false when full or already carrying.
  bool book(int port, int to);
  bool owns(int gear) const;
  bool buy(int gear);
  int win(int rival, bool fleet);  // rival is the place id Plum..Shadow.
};
static_assert(sizeof(Voyage) == 44);

struct Duel {
  int rival, left;
  explicit Duel(int place = Plum) : rival(place), left(place - Plum + 2) {}
  int hit(Voyage& ship);  // Gold earned on a successful shot.
};

struct Boat { int pic, hull; };
struct Battle {
  Boat ours[3]{}, foes[3]{};
  int rival = Plum, turn = 0, gunner = 0, mark = 0, incoming = 1, power = 1;
  bool charged = false;
  Battle() = default;
  Battle(const Voyage& ship, int place);
  int move(Voyage& ship, int aim);  // -1 for guard. Returns gold on victory, -1 on retreat, 0 otherwise.
};
}  // namespace goldwake
