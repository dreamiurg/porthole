// Windup's look: a clockwork toy on a workbench, drawn in code at native 480x480. A brass ring with the program's slots,
// a cream paper board with soft squares, a red tin robot with a key on its back, enamel tiles (teal forward, amber
// turns, blue jump, violet and berry repeats). Its own palette and its own lettering (Lilita One). Nothing borrowed from another game.
#pragma once
#include <math.h>
#include <stdint.h>
#include "canvas.h"
#include "rules.h"
#include "save.h"
#include "ui.h"

namespace windup::paint {
enum class Page : uint8_t { Map, Build, Run, Win, Ending };   // Ending: after the last level
enum class Card : uint8_t { None, HowTo };   // over a level

// Tap targets, logical px (160 across): circles of radius HIT, all inside the glass.
struct Spot { int x, y; };
constexpr int HIT = 12;
constexpr Spot SLOT[SLOTS] = {{121, 27}, {144, 61}, {143, 102}, {120, 135}, {80, 147}, {40, 135}, {17, 102}, {16, 61}, {39, 27}};
constexpr Spot BADGE[WORLD_LEVELS] = {{121, 27}, {146, 67}, {139, 112}, {103, 143}, {57, 143}, {21, 112}, {14, 67}, {39, 27}};
constexpr int TRAY = 6;   // an arc under the board, world 1 shows its middle three; world 3's jump is up the board's side
constexpr Spot TRAY_AT[TRAY] = {{34, 81}, {54, 89}, {80, 89}, {106, 89}, {126, 81}, {42, 58}};
constexpr uint8_t TRAY_TILE[TRAY] = {AGAIN2, LEFT, FORWARD, RIGHT, ALL2, JUMP};
inline bool trayShown(int level, int i) { return taught(level, TRAY_TILE[i]); }
constexpr Spot AGAIN = {80, 89}, PREV = {44, 80}, NEXT_WORLD = {116, 80};
constexpr Spot FACE = {80, 81};                // the map's robot
inline bool nextPage(const Save& s, int world) { return world < N_WORLDS - 1 ? worldOpen(s, world + 1) : finished(s); }   // the ending is after the last world
// A repeat tile just tapped has a cross that takes it out: right beside it, each slot its own (one place for two slots took
// the wrong one out), clear of the board's squares, the tray, WIND UP and STEP. Where it answers, and where it is drawn, nearer its tile.
struct Cross { ui::Box hit; int x, y; };
constexpr int REPEAT_SLOTS = 7;   // the most a level with repeats opens
constexpr Cross CROSS[REPEAT_SLOTS] = {{{109, 41, 24, 22}, 121, 47}, {{109, 49, 24, 22}, 123, 60}, {{111, 105, 24, 22}, 126, 112},
                                     {{88, 131, 24, 22}, 103, 142}, {{48, 131, 24, 22}, 62, 143}, {{25, 105, 24, 22}, 36, 114},
                                     {{2, 69, 24, 22}, 14, 80}};
constexpr bool crossesFit() {
  for (int i = FIRST_AGAIN; i < N_LEVELS; i++) if (LEVELS[i].slots > REPEAT_SLOTS) return false;
  return true;
}
static_assert(crossesFit(), "a level with repeats and more slots needs more crosses");
constexpr ui::Box GO = {45, 100, 42, 24};      // WIND UP
constexpr ui::Box STEP = {89, 100, 26, 24};    // one command, then stop
constexpr ui::Box RESET = {107, 43, 26, 22};   // the robot back to the start: beside the board, by the first slot
constexpr bool meet(const ui::Box& a, const ui::Box& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
constexpr ui::Box NEXT = {56, 100, 48, 24};    // after a level solved
constexpr ui::Box STOP = {56, 78, 48, 22};     // not where WIND UP was: a double tap there must not stop the run
constexpr ui::Box BOARD = {53, 26, 64, 50};    // a tap here while it runs, the fast-forward mark at its side included: twice as fast
constexpr uint32_t WIGGLE_MS = 500, POINT_MS = 2500;   // a locked level tapped: it wiggles, and the hand points at the one to solve first

struct Pose { float x = 0, y = 0, deg = 0, up = 0; };   // the robot between squares: in squares, degrees clockwise from up, and off the ground, 1 the top of a jump
struct View {
  Page page = Page::Map;
  Card card = Card::None;
  uint32_t ms = 0;
  int level = 0;
  const Save* save = nullptr;
  int world = 0;                      // Map: the page shown
  const Board* board = nullptr;
  const Program* prog = nullptr;
  Pose robot;
  bool moving = false;                // the key on its back turns
  uint64_t trail = 0;                 // the edges walked, trailBit()
  uint64_t hops = 0;                  // the jumps made, hopBit()
  uint16_t gaps = 0;                  // Build: a bit a slot a tile was taken out of, open for another
  int next = 0;                       // Build: the slot the next tray tile drops into
  int lit = -1, glow = -1;            // the slot of the tile running now; of the one where the robot stands still
  bool bumped = false;                // that tile walked into something
  int round = 0, loop = 0;            // "2 OF 4": this time round, 0 for none, of the repeat tile at work
  int band = -1;                      // the repeat tile (not its slot) the hand sweeps back from, its band lit
  int cross = -1;                     // Build: the slot of the repeat tile with a cross by it
  float hand = -1;                    // the hand's angle, degrees clockwise from up; -1: no hand. On the map it points at the level to solve first
  uint32_t winMs = 0;                 // Win: since the star was reached
  bool nudge = false;                 // the tray asks for a tile, or a full rim for RESET
  bool reset = false;                 // Build: RESET is there
  bool askStep = false;               // STEP glows: there was a miss, and it was never tried
  bool mark = false, fast = false;    // Run: the fast-forward mark is up, and it was tapped
  int locked = -1;                    // Map: the locked level just tapped
  uint32_t lockedMs = 0;              // since then
  const Input* in = nullptr;
};
constexpr uint32_t DANCE_MS = 900;    // Win: the robot spins on the star, then the reward card comes up
inline int trailBit(int x, int y, int dir) {   // the edge left (x, y) by, the same bit from both its ends
  if (dir == 0) y--;
  if (dir == 3) x--;
  return (y * GRID + x) * 2 + (dir == 0 || dir == 2);
}
inline int hopBit(int x, int y, int dir) { return trailBit(x - (dir == 3), y - (dir == 0), dir); }   // a jump from (x, y), the same bit from both its ends
inline float slotDeg(int i) { return 38 + 35.5f * i; }
inline float badgeDeg(int i) { return atan2f(BADGE[i].x - 80, 80 - BADGE[i].y) * 57.2958f + (BADGE[i].x < 80 ? 360 : 0); }

constexpr int MOVERS = 1 + 1 + 1 + SLOTS + 5;   // the board, the robot, the hand, the slots; the tray and buttons, STEP, RESET, the counter, the lit band
int movers(const View& v, canvas::Mover* out);   // what moves on this page, for canvas::Frames
uint32_t look(const View& v);                    // the rest of the page's state: a change repaints it whole
void draw(const View& v);
}  // namespace windup::paint
