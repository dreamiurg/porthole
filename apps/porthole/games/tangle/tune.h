// Every number that sets how Tangle plays and steers, in one place. Panel px, seconds and milliseconds. Why each
// steering value is what it is: docs/tangle/steering.md.
#pragma once
#include <stdint.h>

namespace tangle {
// The arena: a disc on the round glass. Trails are drawn and collide on a grid of CELL px squares.
constexpr int CX = 240, CY = 240;
constexpr float ARENA_R = 224;                  // the wall before it starts closing
constexpr int CELL = 4, GRID = 480 / CELL;      // 120 x 120 cells
constexpr int MAX_PLAYERS = 4;

// The race: a fixed 20 ms step, so a round plays the same on any frame rate and the seeded bots replay exactly.
constexpr uint32_t STEP_MS = 20, MAX_FRAME_MS = 100;
constexpr float DT = STEP_MS / 1000.0f;
constexpr float SPEED = 50;                     // px a second: the arena's width in about 9 s
constexpr float TURN = 2.1f;                    // rad a second at full steer: a circle about 48 px across (2 SPEED / TURN)
constexpr float TRAIL_HALF = 2;                 // a trail's core is 4 px wide, one cell
constexpr uint32_t SELF_GRACE_MS = 350;         // your own newest trail behind your head does not stop you
constexpr uint32_t HOP_MS = 500;                // one hop a round: over any line, leaving no trail
constexpr uint32_t GAP_MS = 640, GAP_EVERY_MS = 2400, GAP_SPREAD_MS = 1200;   // holes in every trail, now and then: 32 px long
constexpr float SPAWN_R = 150;                  // where the players start, a quarter turn apart

// The wall closes from WALL_AT_MS to WALL_END_MS, down to WALL_MIN, so no round stalls.
constexpr uint32_t WALL_AT_MS = 15000, WALL_END_MS = 35000;
constexpr float WALL_MIN = 70;

// A match: rounds until one player alone has WIN_POINTS. A round pays a point for each player you outlast (the last
// one left gets 3), so a player who never wins a round still sees the score move.
constexpr int WIN_POINTS = 10;
constexpr uint32_t COUNT_MS = 1500;             // 3, 2, 1 before a round: hold the board as you'll play it
constexpr uint32_t COUNT_MAX_MS = 3000;         // a board that never holds still starts anyway after this
constexpr uint32_t NEUTRAL_FROM_END_MS = 500;   // straight ahead is taken from the count's last half second
constexpr float NEUTRAL_MAX_DEG = 18;           // and stays this close to level on the steering axis
constexpr uint32_t HINT_MS = 1500;              // "HOP USED", "HOLD TO LEAVE" after a tap that did nothing
constexpr uint32_t OVER_MS = 2600;              // the round's result, then the next round
constexpr uint32_t OVER_CARD_MS = 600;          // the crash shows on its own first, then the result card over it
constexpr int FAST_FORWARD = 3;                 // once you are out, the bots finish the round this many times faster
constexpr int SKIP_FORWARD = 12;                // and this many after a tap
constexpr int MAX_STEPS = 24;                   // steps a frame at most: under INK_RING, so every line gets drawn

// Bots: every THINK_MS each looks down seven ways for the longest clear run.
constexpr uint32_t BOT_THINK_MS = 80;
constexpr float BOT_LOOK = 130, BOT_STEP = 5;
constexpr float BOT_SKILL_MIN = 0.85f;

// Steering by tilt (docs/tangle/steering.md): the tilt in degrees from how the board was held at the round's start
// sets the turn rate (rate control), through a dead zone and an expo curve. A wheel turns about the screen's normal;
// a hand tips the right edge down to turn right.
constexpr float STEER_DEAD_DEG = 2.5f;          // filtered tremor stays under it
constexpr float STEER_FULL_DEG = 22;            // full turn: a comfortable wrist
constexpr float STEER_EXPO = 0.35f;             // fine near the middle, quick near full
constexpr float POINT_EASE_DEG = 25;            // hand grip: within this of the way tipped, the turn eases off
// The smoother after the spike median (os/steer.h, a One Euro filter): its cutoff while still, and how fast it opens
// for a quick turn.
constexpr float STEER_MIN_HZ = 1.5f;            // Hz: tremor and noise gone while the board is still
constexpr float STEER_BETA = 0.006f;            // Hz per mg/s: a flick gets through at once
}  // namespace tangle
