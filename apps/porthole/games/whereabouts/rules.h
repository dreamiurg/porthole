// Whereabouts' rules, no drawing: what a round asks, what a tap means, what a miss gets, what the passport
// keeps. The screen tells them what lies near a tap. host/test_whereabouts.cpp checks them.
#pragma once
#include <stdint.h>
#include "earth.h"
#include "save.h"

namespace whereabouts {
constexpr int STOPS = 5;        // questions a round
constexpr int NEW_PLACES = 2;   // places not in the passport yet a round, while others can fill it without asking the last round's again
constexpr int CLUES = 3;
// Physical px on the glass; starting values, to be tuned in playtests.
constexpr int CROWD_PX = 26, CROWD = 3, NEAR_PX = 20, NEAR_ZOOMED_PX = 12;
constexpr float REGION = 12;    // degrees: a tap further off than this is wrong, however crowded it is there

enum class Mode : uint8_t { FIND, FLAGS, MYSTERY, TRIP };
enum class Way : uint8_t { FIND, FLAG_ON_MAP, FLAG_IN_BAND, MYSTERY };
inline bool isFlag(Way w) { return w == Way::FLAG_ON_MAP || w == Way::FLAG_IN_BAND; }
struct Question {
  uint8_t place;
  Way way;
  uint8_t choice[3];   // the flag ways: three places, `place` one of them
};
// A named country with land near the tap and how far off that is, 0: right on it. The nameless land and the sea are
// never in the list, so a tap on either is the same.
using Near = earth::Earth::Near;
struct View { earth::Earth::Geo middle; float zoom; };
View lookAtAll(const uint8_t (&three)[3], bool* fits = nullptr);   // in view, none under the question's flag
int under(const Near* near, int n);   // the country a miss names, its map number: only one right under the finger; 0: none

enum class Verdict : uint8_t {
  NOTHING,   // no answer: beside all three lit countries, or a flag already ruled out
  ZOOM,      // too crowded to judge: look closer first
  NUDGE,     // first miss: name it and point the way
  TURN,      // second: the place comes to the middle
  GLOW,      // third and on: it glows
  WRONG,     // the flag ways: that one dims
  FOUND
};

enum class Compass : uint8_t { NORTH, EAST, SOUTH, WEST };
Compass toward(float lon, float lat, const Place& to);   // from where the finger was; the short way round
earth::Earth::Geo between(const Place& a, const Place& b, float t);   // on the shortest way over the globe, t from 0 to 1
float apart(const Place& a, const Place& b);                          // degrees
float apart(const earth::Earth::Geo& a, const Place& b);

uint32_t roll(uint32_t& seed);   // xorshift; any seed will do

struct Stamp {                   // what a find leaves
  uint8_t place, fact;           // the fact to show, 0 or 1
  bool first, gold, openedPack;  // new in the passport; found on the first tap; the next pack is open now
};

class Round {
 public:
  // `last`: the places of the round before, not asked again while there are others.
  Round(Mode mode, Save& s, uint32_t seed, uint64_t last = 0);
  // The trip of a day: the same on every board, whatever its passport holds. day 0: a surprise trip from the seed.
  Round(uint32_t day, uint32_t seed);

  const Question& now() const { return q_[at_ < STOPS ? at_ : STOPS - 1]; }   // over: still the last one
  const Question& stop(int i) const { return q_[i]; }
  int at() const { return at_; }
  bool over() const { return at_ == STOPS; }
  uint64_t places() const;

  int clues() const { return clues_; }                    // shown so far, from 1
  void nextClue() { if (clues_ < CLUES) clues_++; }
  void know() { hunting_ = true; }                        // the card leaves
  bool hunting() const { return hunting_; }               // the globe takes taps

  // FIND and MYSTERY. `off`: how far from the place the tap was, degrees.
  Verdict tap(const Near* near, int n, float off = 0);
  bool on(const Near* near, int n) const;                 // a tap there finds the place asked for
  int lit(const Near* near, int n) const;                 // FLAG_ON_MAP: the choice under the tap, -1: none
  Verdict choose(int i);                                  // the flag ways
  bool dimmed(int i) const { return dimmed_ >> i & 1; }
  int misses() const { return misses_; }
  bool glowing() const { return misses_ >= 3; }
  bool zoomed() const { return zoomed_; }
  void zoom(bool in) { zoomed_ = in; }                    // the key on the rim, at no cost
  void center() { zoomed_ = false; centered_ = true; }     // the globe brought the place to the middle: near it is right at once
  bool centered() const { return centered_; }

  Stamp stamp(Save& s) const;                             // once, when FOUND
  void next();
  void goOn(const Save& s);                               // a trip of the day left halfway, from where it stopped
  void finish(Save& s) const;                             // after the last one

 private:
  int gap(const Near* near, int n) const;   // from the tap to the place asked for, px
  void ask(Mode mode, uint64_t from, uint32_t& seed);
  void begin();
  Question q_[STOPS] = {};
  uint8_t at_ = 0, clues_ = 1, misses_ = 0, dimmed_ = 0;
  uint32_t day_ = 0;                                      // of a trip of the day
  bool hunting_ = true, zoomed_ = false, centered_ = false;
};
}  // namespace whereabouts
