#pragma once
#include <stdint.h>

namespace dawn {
enum Post : uint8_t { NO_POST, SHORT, MIDDLE, TALL };
constexpr int PILES = 3;

// One player digs in the tunnel and sees how far the roof sags. The other has the posts and sees where the hole is.
// Only the host advances this.
struct Mine {
  enum Act : uint8_t { DIG, SAGGING, HOLE, DROP, HELD, LIFT, FREE };
  uint8_t pile;   // 0 is the story card, FREE comes after the last one
  uint8_t read;   // a bit for each seat that has tapped the card, or the party at the end
  Act act;
  uint8_t mix;    // which roofs this visit has
  Post post;      // being fetched, carried or dropped
  uint8_t carried, going;  // in the paws, and on the way to the hole
  uint8_t tries;
  int16_t x[2];   // on the grass and in the tunnel, in tenths of a pixel
  uint16_t ms;
  bool valid() const;
  bool card() const { return !pile || act == LIFT; }
  int digger() const { return pile <= 2 ? 1 : 0; }  // a seat; they trade places in the lift
};

struct Stretch { int16_t hole, rocks; };
constexpr Stretch SPAN[PILES + 1] = {{36, 55}, {36, 55}, {66, 85}, {96, 115}};
constexpr int BLOCK = 12;  // the numbers in Post count these
constexpr int FALL_MS = 450, SAG_MS = 900, FREE_MS = 2500;

// Beside the hole on the side clear of the posts, so both players can see one go down.
inline int brink(const Mine& m) { return SPAN[m.pile].hole + (m.pile == 2 ? -15 : 15); }
Post needed(const Mine& m, int pile);
inline Post needed(const Mine& m) { return needed(m, m.pile); }
int lying(const Mine& m, Post p);  // where it stands on the grass, or 0
void enterMine(Mine& m, int mix);
void mineTap(Mine& m, int seat, int x, int y);
bool work(Mine& m, uint32_t dt);  // true when the badger comes free
const char* mineView(const Mine& m, int me, int beat);
const char* mineCard(const Mine& m, int me, int beat);
void badger(int x, int foot, bool whole);
}  // namespace dawn
