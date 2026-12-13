// Rimshot's rules in numbers. Distances are native 480x480 pixels from the glass's centre; the game draws them on
// a 160 grid at 3x. Ported from the approved concept's reference engine, which is the spec for feel. The tilt's
// numbers are in control.h, beside the code that reads them.
#pragma once
#include <math.h>
#include <stdint.h>

namespace rimshot {
constexpr float PI_F = 3.14159265f, TAU = 2 * PI_F;   // not PI: Arduino.h defines it as a macro
inline float wrap(float a) { a = fmodf(a + PI_F, TAU); return (a < 0 ? a + TAU : a) - PI_F; }   // into -PI..PI
constexpr float RIM = 218, PADDLE_T = 10, BALL_R = 6, LOST_R = 250;   // the paddle's outer edge, its depth, the ball
constexpr float HALF_DEG = 17, WIDE_DEG = 27;                       // the paddle's half-width, and while Wide lasts
constexpr float WIDE_S = 12;                                         // how long a Wide capsule lasts
constexpr float SPEED0 = 150, SPEED_WAVE = 18, SPEED_MAX = 330;
constexpr float GUARD_BANK = 0.75f;   // how far from centre a bank shot returns, as a fraction of the opening
constexpr float HOME_ANGLE = PI_F / 2;   // bottom, midway between the two ends of the guard
constexpr int FULL_WAVE = 5;
constexpr float opening(int wave) {   // half the exposed arc, measured from the bottom
  return wave >= FULL_WAVE ? PI_F : (30 + 30 * wave) * PI_F / 180;
}
constexpr float extraWidth(int wave) { return wave < FULL_WAVE ? (FULL_WAVE - wave) * 3.0f : 0; }
// Let the paddle overlap each endpoint just enough to cover it even with a little hand tremor.
// Once fully open it can reach the top from either side without wrapping at the seam.
constexpr float travel(int wave) {
  return opening(wave) - (wave >= FULL_WAVE ? 0.5f : HALF_DEG + extraWidth(wave) - 4) * PI_F / 180;
}
constexpr float SLOW = 0.75f;                                        // a Slow capsule's speed factor
constexpr float BOUNCE_STEER = 1.0f;                                 // radians of aim from paddle centre to its tip
constexpr float BOUNCE_JITTER = 0.12f;                               // +- radians on each catch: no endless loop through a cleared lane
constexpr int LAST_FEW = 6;                                          // with this many bricks left the paddle sends
constexpr float AIM_STEER = 0.2f;                                    // the ball at the farthest, the hit's aim scaled by this
constexpr float DROP_SPEED = 60;                                     // capsules fall outward, px/s
constexpr float GOLD_P = 0.06f, GAP_P = 0.12f;                       // gold bricks, and empty slots past ring 1
constexpr uint8_t LIVES = 3, CHAIN_MAX = 8;
constexpr uint32_t BRICK_POINTS = 10, GOLD_POINTS = 50, WAVE_BONUS = 100, LIFE_BONUS = 50;
constexpr float CLEAR_S = 2.6f;                                      // the wave-clear card
constexpr float AUTO_LAUNCH_S = 2.5f;                                // a held ball goes by itself: no touch needed
constexpr float STEP_S = 1.0f / 60;                                  // one rules step; four collision substeps in it
constexpr int SUBSTEPS = 4;
struct Ring { float r0, r1; uint8_t count; };
constexpr float RING_TURN = 0.37f;   // each ring's slots start this many radians further round than the last's
constexpr Ring RINGS[] = {{40, 62, 8}, {68, 94, 12}, {100, 128, 16}, {134, 160, 20}, {166, 190, 24}};
constexpr int MAX_RINGS = 5, MAX_BRICKS = 8 + 12 + 16 + 20 + 24, MAX_BALLS = 4, MAX_DROPS = 6, MAX_SPARKS = 64;
}  // namespace rimshot
