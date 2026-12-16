// Tangle's rules, apart from input and drawing: up to four trails on a disc, each turning at its own steer; a trail
// that runs into any line or the wall is out, and the last one left takes the round. Deterministic from a seed with a
// fixed step (tune.h), so the bots and the tests replay exactly. Panel px, y down, heading in radians (0 = right,
// growing clockwise on the glass).
#pragma once
#include <stdint.h>
#include "tune.h"

namespace tangle {
struct Player {
  float x, y, a;          // where the head is and where it heads
  float steer;            // -1..1: the turn this step, + clockwise
  float skill;            // a bot's steadiness, BOT_SKILL_MIN..1
  float way;              // a bot's last pick of its seven ways, kept unless another is clearly better
  bool alive, bot, hopped;   // hopped: this round's one hop is used
  bool remote;            // a puppet: another board moves it (place, putOut), step() leaves it alone
  uint32_t airMs, gapMs, nextGapMs, thinkMs;   // in a hop; in a hole; until the next hole; until a bot looks again
  int cell;               // the grid cell the head is in (-1 before the first)
  uint32_t outMs;         // when it went out, round ms
};
// A point a trail went through, for drawing: inked unless the head was hopping or in a hole there.
struct Ink { float x, y; bool pen; };
constexpr int INK_RING = 32;                    // a renderer reads them every frame, at most MAX_STEPS steps apart
enum FxKind : uint8_t { FX_CRASH, FX_HOP };
struct Fx { uint8_t kind, who; int16_t x, y; uint32_t ms; };
constexpr int FX_RING = 8;

struct Round {
  Player p[MAX_PLAYERS];
  int8_t own[GRID * GRID];    // who inked each cell, -1 none
  uint16_t at[GRID * GRID];   // when, in 10 ms ticks of the round
  uint32_t ms, rng;
  int winner;                 // the last one left once over(), -1 when nobody is
  Ink ink[MAX_PLAYERS][INK_RING];
  uint32_t inked[MAX_PLAYERS];   // points pushed so far, per player (the ring holds the last INK_RING)
  Fx fx[FX_RING];
  uint32_t fxCount;
};

// A new round: player i is a bot unless human[i]. The seed decides where everyone starts and how the bots play.
void start(Round& r, uint32_t seed, const bool human[MAX_PLAYERS]);
// One STEP_MS: the humans' steer (-1..1) and hop taps; bots steer themselves. Nothing moves once over().
void step(Round& r, const float steer[MAX_PLAYERS], const bool hop[MAX_PLAYERS]);
int alive(const Round& r);
inline bool over(const Round& r) { return alive(r) <= 1; }
float wall(const Round& r);                     // the wall's radius now
// What a round pays player i once over(): one point for each player out before it (a draw pays nothing between them).
int points(const Round& r, int i);
// A puppet's next point, from the board that moves it: the grid is marked all the way from where it was, so a gap of
// lost frames is bridged by a straight line, and the point is inked. Nothing moves once over().
void place(Round& r, int i, float x, float y, bool pen);
// Player i out now, at outMs on its own board's round clock (a puppet its board says is out, or whose board went).
void putOut(Round& r, int i, uint32_t outMs);
// Would a head at (x, y) be stopped there? The wall, or a line that is not `who`'s own newest.
bool blocked(const Round& r, float x, float y, int who);
int leader(const uint8_t* score);   // the one player with the most points, -1 on a tie
}  // namespace tangle
