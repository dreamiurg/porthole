// Rimshot's rules: a paddle on the rim, a ball, rings of bricks. Pure and seeded (no clock, no input but the
// paddle's angle and a launch), so a host test or a bot can play it exactly. Angles are screen radians, 0 to the
// right, +PI_F/2 straight down (y points down).
#pragma once
#include "tune.h"

namespace rimshot {
enum class State : uint8_t { Play, Clear, Over };
enum Power : uint8_t { WIDE, MULTI, SLOWER, POWERS };
struct Brick { float r0 = 0, r1 = 0, a0 = 0, a1 = 0, hitT = -9; uint8_t ring = 0, col = 0, hp = 0; bool gold = false, alive = false; };
struct Ball { float x = 0, y = 0, vx = 0, vy = 0; bool held = false, active = false; };
struct Drop { float a = 0, r = 0; uint8_t kind = 0; bool active = false; float drift = 0; };
struct Spark { float x = 0, y = 0, vx = 0, vy = 0, age = 0, life = 0; uint8_t col = 0; bool gold = false, active = false; };
struct World {
  State state = State::Play;
  uint32_t seed = 1, score = 0, bonus = 0;
  float t = 0, pa = HOME_ANGLE, wide = 0, clearUntil = 0, heldT = 0;
  uint8_t lives = LIVES, wave = 1, chain = 0;
  bool attract = false;                 // the title's demo: no score, no lives, waves loop
  uint32_t catches = 0, lost = 0, waves = 0;   // for telemetry and the tests
  uint32_t built = 0;                   // walls built so far: a drawing of the bricks is stale when it moves
  Brick bricks[MAX_BRICKS];
  int nBricks = 0;
  Ball balls[MAX_BALLS];
  Drop drops[MAX_DROPS];
  Spark sparks[MAX_SPARKS];
};
void newGame(World& w, uint32_t seed, bool attract = false);
void step(World& w);            // STEP_S of play; the paddle is wherever w.pa says
void launch(World& w);          // every held ball goes; also by itself after AUTO_LAUNCH_S
int alive(const World& w);      // bricks left
bool held(const World& w);      // a ball waits on the paddle
float halfWidth(const World& w);
float speed(const World& w);
float rand01(uint32_t& seed);
}  // namespace rimshot
