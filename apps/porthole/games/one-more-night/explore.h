#pragma once
#include "cards.h"
#include "globe.h"
#include "postcard.h"
#include "trip_stats.h"

namespace island {
struct Stamp {
  Postcard puzzle;
  uint8_t photos = 0, cards = 0;
  bool complete() const { return photos >= 5 && cards; }
};
struct Passport {
  Stamp stops[6]{};
  void repair();
};

class Explore {
 public:
  enum Page { OFF, WORLD, PLACES, BOOK, HUNT, FOUND, PUZZLE, PEEK, FIXED };
  Page page = OFF;
  int stop = 0;
  bool scenic() const { return page >= HUNT; }
  Card art() const;
  View view(const Passport&) const;
  void draw(const Passport&, const uint16_t* picture, uint32_t ms) const;
  void world(Globe::Result, TripStats&);
  enum Move { CHOOSE, WRITE, RETURN };
  Move input(const Input&, Passport&, TripStats&, uint32_t ms);
  static int entry(Card);
  static void button(int y, bool down, bool fresh);
 private:
  Page list = PLACES;
  int selected = -1, held = -1, misses = 0;
  bool hint = false;
  bool earned = false;
  uint32_t touched = 0;
  bool quiet(const Input&,uint32_t ms) const;
  int hit(int x, int y) const;
  bool find(int x, int y, Stamp&, TripStats&);
  bool swap(const Input&, Stamp&, TripStats&);
  void choose(int key, Stamp&, TripStats&);
  void drawStamp(const Stamp&, int i) const;
  void caption(const Stamp&, uint32_t ms) const;
  void buttons(const char* prompt, int ty) const;
  void drawList(const Passport&) const;
  void drawHunt(const Stamp&, const uint16_t* picture, uint32_t ms) const;
};
}  // namespace island
