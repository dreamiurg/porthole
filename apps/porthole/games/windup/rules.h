// Windup's rules, no drawing: the program on the rim, the robot on its board, and the run that plays one on the other a
// tile at a time. host/test_windup.cpp checks them.
#pragma once
#include <stdint.h>
#include <string.h>
#include "levels.h"

namespace windup {
constexpr int SLOTS = 9;   // on the rim; a level opens the first Level::slots of them
// The repeats come after what they repeat: "again" the one tile before it, "all again" everything before it.
enum Tile : uint8_t { FORWARD, LEFT, RIGHT, JUMP, AGAIN2, AGAIN3, AGAIN4, ALL2, ALL3, ALL4, TILES };
constexpr char LETTERS[] = "FLRJ234XYZ";   // a tile each, as Level::par writes them
inline bool isRepeat(uint8_t t) { return t >= AGAIN2; }
inline bool isAll(uint8_t t) { return t >= ALL2; }
inline int times(uint8_t t) { return (t - AGAIN2) % 3 + 2; }   // in all, the first time too

// The kid's tiles in order, with no hole: the slots tiles were taken out of are `gaps`, below.
struct Program {
  uint8_t t[SLOTS] = {};
  int n = 0;
  bool add(uint8_t tile, int open) { return insert(n, tile, open); }
  bool insert(int i, uint8_t tile, int open);   // before tile i; the ones from there on move along
  void count(int i);            // a repeat's count, one on: x2, x3, x4 and round to x2
  void remove(int i);           // the ones after it slide back
  int from(int i) const;        // the first tile repeat i repeats, up to itself; -1: nothing before it, so it does nothing, or no repeat
  int within(int i, int k = 0) const;   // the innermost repeat that repeats tile i, or is it, from tile k on; -1: none
  static Program from(const char* par);   // Level::par's letters
  bool operator==(const Program& o) const { return n == o.n && !memcmp(t, o.t, n); }
};

// The rim while the kid edits: a bit in `gaps` for each open place, so the tiles after it stay in their slots.
inline bool gapAt(uint16_t gaps, int slot) { return gaps >> slot & 1; }
inline int tileAt(uint16_t gaps, int slot) { return slot - __builtin_popcount(gaps & ((1u << slot) - 1)); }   // the tile in a slot that is no gap
inline int seat(uint16_t gaps, int i) { int s = 0; while (gapAt(gaps, s) || tileAt(gaps, s) < i) s++; return s; }   // tile i's slot
inline int afterLast(uint16_t gaps, int n) { return n ? seat(gaps, n - 1) + 1 : 0; }   // the slot after n tiles
inline int firstOpen(uint16_t gaps, int n, int from, int slots) {   // from slot `from` on; then the one after the last tile; with that off the rim, any
  const int ahead = gaps >> from << from, end = afterLast(gaps, n);
  return ahead ? __builtin_ctz(ahead) : end < slots || !gaps ? end : __builtin_ctz(gaps);
}

inline bool earnsKey(const Program& p, int level) { return p.n <= par(level); }
inline bool taught(int level, uint8_t tile) { return level >= (isAll(tile) ? FIRST_ALL : isRepeat(tile) ? FIRST_AGAIN : tile == JUMP ? FIRST_JUMP : 0); }   // in the tray yet

struct Robot { int8_t x = 0, y = 0; uint8_t dir = 0; };   // dir: 0 up, 1 right, 2 down, 3 left
struct Board {
  uint32_t blocks = 0;          // a bit a square, y * GRID + x
  Robot start; int8_t starX = 0, starY = 0;
  explicit Board(int level);
  bool block(int x, int y) const { return x < 0 || y < 0 || x >= GRID || y >= GRID || (blocks >> (y * GRID + x) & 1); }
  bool star(const Robot& r) const { return r.x == starX && r.y == starY; }
};

enum class Step : uint8_t { MOVED, BUMPED, WON, LOOPED, DONE };   // LOOPED: a repeat lit; DONE: no tile left
class Run {
 public:
  Run(const Board& b, const Program& p) : b_(b), p_(p), r_(b.start) {}
  int tile() const { return pc_; }     // the slot lit next, Program::n once done
  Step step();                         // lights tile() and does it; the robot stays put on a bump
  const Robot& robot() const { return r_; }
  int pass(int i) const { return passes_[i] + 1; }   // which time round repeat i is on, from 1; asked before it lights
  bool over() const;                   // nothing left that moves the robot
  void change(const Program& p) { p_ = p; }   // on with this one: the same as before up to where the run is
  void recount(int i);                 // the hand is on repeat i, whose count changed: it was done and has a go more now, or has as many as it did
 private:
  Board b_;
  Program p_;
  Robot r_;
  uint8_t passes_[SLOTS] = {};         // a repeat's, done and followed by another
  int pc_ = 0;
};
constexpr int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
}  // namespace windup
