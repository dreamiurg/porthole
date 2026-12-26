#pragma once
#include <stdint.h>
#include "ui.h"

namespace dawn {
// The first River trip's marks. Nothing adds to them now, and every pair keeps the ones it earned.
enum Route : uint8_t { FORK, FERRY, MILL };
struct Logbook {
  uint8_t clear[3];
  Route ending;
  bool valid() const;
  void merge(const Logbook& other);
};

enum Job : uint8_t { NO_JOB, STEER, SLUICE };
enum Block : uint8_t { OPEN, SAND, BRIDGE, BOTH };
constexpr int BOARDS = 4;
constexpr ui::Box GATE = {54, 105, 53, 27};

// High water floats the house over sand, low water gets it under a bridge. Only the host advances this.
struct River {
  uint8_t board;       // 0 is the story card, where the pair also picks its jobs
  uint8_t read;        // a bit for each seat that has tapped the story
  Job job[2];
  uint8_t at, to;      // pools; the house is moving while they differ
  Block bump;          // what stopped the last try
  uint8_t high, tide;  // where the gate is, and the water following it from 0 to 100
  uint8_t tries;
  uint8_t shut;        // the Blocks met where neither water is right; BOTH once the pair has seen why
  uint16_t ms;
  bool valid() const;
  bool arrived() const;
  bool knocked() const;  // knocking on something right now
  bool gateAt(int x, int y) const;
  bool home() const;   // the family has had its party, and a tap goes back to the valley
  int kits() const;    // baby beavers on the house
};

struct Pool { int16_t x, bed; };
struct Link { uint8_t a, b; Block block = OPEN; int16_t x = 0; };
struct Reach {
  Pool pools[8];
  Link links[8];
  uint8_t last;  // the house drifts in from pool 0 and leaves the board here
  uint8_t baby;  // the pool where a baby beaver hops on
  bool high;     // the water the trip arrives with, so coming back meets the same river
};
const Reach& reach(const River& r);
int waterline(const River& r, int bed);
Block stops(const River& r, Block b);  // the part of b this water does not get past
bool turnedBack(const River& r);       // the pair has met both the sand and the bridge of the closed way

struct Touch { int seat, x, y; };
void launch(River& r, int board);
void riverTap(River& r, Touch tap);
bool drift(River& r, uint32_t dt);  // true once the pair has seen this board done and another follows
Pool house(const River& r);         // the middle of its waterline
bool ahead(const River& r, int pool);
float hop(const River& r);          // a baby beaver jumping from the bank to the house, 0 to 1

const char* riverView(const River& r, int me, int beat);
const char* riverStory(const River& r, int me, Job last, int beat);
void baby(int x, int foot, int beat);  // waving
void beaverHome(int x, int foot, int beat);
Job jobTouch(const Input& in, Job last);  // the card tapped just now
}  // namespace dawn
