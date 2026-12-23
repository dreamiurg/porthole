// Windup's rules, no drawing: the program on the rim, the robot on its board, and the run that plays one on the other a
// tile at a time. host/test_windup.cpp checks them.
#pragma once
#include <stdint.h>
#include <string.h>
#include "levels.h"

namespace windup {
constexpr int SLOTS = 9;   // on the rim; a level opens the first Level::slots of them
enum Tile : uint8_t { FORWARD, LEFT, RIGHT, LOOP2, LOOP3, LOOP4, END };
constexpr char LETTERS[] = "FLR234E";   // a tile each, as Level::par writes them
inline bool isLoop(uint8_t t) { return t >= LOOP2 && t <= LOOP4; }
inline int times(uint8_t t) { return t - LOOP2 + 2; }

// The kid's tiles in order, with no hole: the slots tiles were taken out of are `gaps`, below.
struct Program {
  uint8_t t[SLOTS] = {};
  int n = 0;
  bool add(uint8_t tile, int open) { return insert(n, tile, open); }
  bool insert(int i, uint8_t tile, int open);   // before tile i; the ones from there on move along
  void count(int i);            // a loop's count, one on: x2, x3, x4 and round to x2
  void remove(int i);           // the ones after it slide back
  int closer(int i) const;      // the slot of loop i's end tile, or n when it runs to the end of the program
  int openLoops(int i) const;   // loops before tile i with no end tile yet: what an end tile put there could close
  bool takes(int i, uint8_t tile, int open) const { return n < open && (tile != END || openLoops(i)); }   // an end needs a loop to end
  static Program from(const char* par);   // Level::par's letters
  bool operator==(const Program& o) const { return n == o.n && !memcmp(t, o.t, n); }
};

// The rim while the kid edits: a bit in `gaps` for each open place, so the tiles after it stay in their slots.
inline bool gapAt(uint16_t gaps, int slot) { return gaps >> slot & 1; }
inline int tileAt(uint16_t gaps, int slot) { return slot - __builtin_popcount(gaps & ((1u << slot) - 1)); }   // the tile in a slot that is no gap
inline int seat(uint16_t gaps, int i) { int s = 0; while (gapAt(gaps, s) || tileAt(gaps, s) < i) s++; return s; }   // tile i's slot
inline int afterLast(uint16_t gaps, int n) { return n ? seat(gaps, n - 1) + 1 : 0; }   // the slot after n tiles
inline int firstOpen(uint16_t gaps, int n) { return gaps ? __builtin_ctz(gaps) : n; }

inline bool earnsKey(const Program& p, int level) { return p.n <= par(level); }
inline bool taught(int level, uint8_t tile) { return level >= (tile == END ? FIRST_END : isLoop(tile) ? FIRST_LOOP : 0); }   // in the tray yet

struct Robot { int8_t x = 0, y = 0; uint8_t dir = 0; };   // dir: 0 up, 1 right, 2 down, 3 left
struct Board {
  uint32_t blocks = 0;          // a bit a square, y * GRID + x
  Robot start; int8_t starX = 0, starY = 0;
  explicit Board(int level);
  bool block(int x, int y) const { return x < 0 || y < 0 || x >= GRID || y >= GRID || (blocks >> (y * GRID + x) & 1); }
  bool star(const Robot& r) const { return r.x == starX && r.y == starY; }
};

enum class Step : uint8_t { MOVED, BUMPED, WON, LOOPED, DONE };   // LOOPED: a loop or its end lit; DONE: no tile left
class Run {
 public:
  Run(const Board& b, const Program& p) : b_(b), p_(p), r_(b.start) {}
  int tile() const { return pc_; }     // the slot lit next, Program::n once done
  Step step();                         // lights tile() and does it; the robot stays put on a bump
  const Robot& robot() const { return r_; }
  int loop() const { return depth_ ? stack_[depth_ - 1].from - 1 : -1; }   // the slot of the innermost loop the run is in; -1: none
  int left(int i) const;               // rounds loop i still has to go, this one included; its whole count when not in it
 private:
  struct Frame { uint8_t from, left; };   // the loop's first tile, and its rounds left
  Board b_;
  Program p_;
  Robot r_;
  Frame stack_[SLOTS] = {};
  int depth_ = 0, pc_ = 0;
  void again(int after);               // the end of a loop's round: back to its first tile, or on to `after`
};
constexpr int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
}  // namespace windup
