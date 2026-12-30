// Fifty's rules, no drawing: what a round asks, what a tap means, what a miss gets, where the car may drive, what the
// plate wall keeps. The screen tells them what lies near a tap. host/test_fifty.cpp checks them.
#pragma once
#include <stdint.h>
#include "generated/map.h"
#include "save.h"

namespace fifty {
constexpr int STOPS = 5;        // questions a round
constexpr int NEW_STATES = 2;   // states not on the wall yet a round, while others can fill it without asking the last round's again
constexpr int CLUES = 3;
constexpr int MIN_HOPS = 3, MAX_HOPS = 7;   // borders crossed on a road trip's shortest way
// Physical px on the glass; starting values, to be tuned in playtests.
constexpr int CROWD_PX = 26, NEAR_PX = 20, NEAR_ZOOMED_PX = 12, EDGE_PX = 7;
constexpr int RIM = 190, CARD_HALF = 85, CARD_FOOT = 58;   // from the middle of the glass: where a lit state's middle may be, the shape card above
constexpr float REGION = 5;     // degrees: a tap further off than this is wrong, whatever small states are there

enum class Mode : uint8_t { FIND, SHAPE, MYSTERY };
enum class Way : uint8_t { FIND, SHAPE_ON_MAP, SHAPE_IN_BAND, MYSTERY };
inline bool isShape(Way w) { return w == Way::SHAPE_ON_MAP || w == Way::SHAPE_IN_BAND; }
struct Question {
  uint8_t state;
  Way way;
  uint8_t choice[3];   // the shape ways: three states, `state` one of them
};
// A state with land near the tap and how far off that is, 0: right on it. `land` is its number on the map, from 1.
struct Near { uint8_t land, px; };
constexpr uint8_t landOf(int state) { return (uint8_t)(state + 1); }
int under(const Near* near, int n);   // what a miss names: only one right under the finger; 0: none

struct View { float lon, lat; };      // the middle of the glass, at the play scale
View lookAtAll(const uint8_t (&three)[3], bool* fits = nullptr);   // in view, none under the question's card

enum class Verdict : uint8_t {
  NOTHING,   // no answer: beside all that is lit, or a shape already ruled out
  ZOOM,      // small states there: look closer first
  NUDGE,     // first miss: name it and point the way
  TURN,      // second: the state comes to the middle
  GLOW,      // third and on: it glows
  WRONG,     // the shape ways: that one dims
  FOUND
};

uint32_t roll(uint32_t& seed);   // xorshift; any seed will do

struct Plate {                   // what a find leaves
  uint8_t state, fact;           // the fact to show, 0 or 1
  bool first, gold, openedPack;  // new on the wall; found on the first tap; the next pack is open now
};

class Round {
 public:
  // `last`: the states of the round before, not asked again while there are others.
  Round(Mode mode, Save& s, uint32_t seed, uint64_t last = 0);

  const Question& now() const { return q_[at_ < STOPS ? at_ : STOPS - 1]; }   // over: still the last one
  int at() const { return at_; }
  bool over() const { return at_ == STOPS; }
  uint64_t states() const;

  int clues() const { return clues_; }                    // shown so far, from 1
  void nextClue() { if (clues_ < CLUES) clues_++; }
  void know() { hunting_ = true; }                        // the card leaves
  bool hunting() const { return hunting_; }               // the map takes taps

  // FIND and MYSTERY. `off`: how far from the state the tap was, degrees.
  Verdict tap(const Near* near, int n, float off = 0);
  bool near(const Near* near, int n, float off) const;    // on land, right beside the state asked for, or among small ones
  int lit(const Near* near, int n) const;                 // SHAPE_ON_MAP: the choice under the tap, -1: none
  Verdict choose(int i);                                  // the shape ways
  bool dimmed(int i) const { return dimmed_ >> i & 1; }
  int misses() const { return misses_; }
  bool glowing() const { return misses_ >= 3; }
  bool zoomed() const { return zoomed_; }
  void zoomOut() { zoomed_ = false; }

  Plate stamp(Save& s) const;                             // once, when FOUND
  void next();

 private:
  void begin();
  Question q_[STOPS] = {};
  uint8_t at_ = 0, clues_ = 1, misses_ = 0, dimmed_ = 0;
  bool centered() const { return misses_ >= 2; }           // the map turned to the state: no more zooming
  bool looksCloser(const Near* near, int n, float off) const;
  int reach() const { return zoomed_ ? NEAR_ZOOMED_PX : NEAR_PX; }
  bool hunting_ = true, zoomed_ = false;
};

// Borders to cross from one state to another on the shortest way, 0: none, or no way there.
int hops(int from, int to);

// A car drives from state to state. Every state it can reach is lit, so no tap is wrong; ways are only longer or shorter.
class Trip {
 public:
  // `day`: every board gets the same trip, whatever is open on it, since only neighbours light up and a sign points to
  // the goal; 0: a surprise. Neither starts or ends in the last pack, the small states.
  Trip(uint32_t day, uint32_t seed);

  int start() const { return start_; }
  int goal() const { return goal_; }
  int at() const { return at_; }
  int crossed() const { return crossed_; }                // borders so far
  int shortest() const { return hops(start_, goal_); }
  int onward(int from) const;                             // the next state on a shortest way to the goal
  bool over() const { return at_ == goal_; }
  bool lit(int state) const { return !over() && state >= 0 && state < N_STATES && has(LANDS[at_].touches, state); }

  enum class Tap : uint8_t { NOTHING, ZOOM, DROVE, ARRIVED };
  Tap tap(const Near* near, int n);
  bool zoomed() const { return zoomed_; }
  void zoomOut() { zoomed_ = false; }

  Plate stamp(Save& s) const;                             // once, when ARRIVED: the goal's plate, never a gold one

 private:
  uint32_t day_;
  uint8_t start_ = 0, goal_ = 0, at_ = 0;
  uint16_t crossed_ = 0;
  bool zoomed_ = false;
};
}  // namespace fifty
