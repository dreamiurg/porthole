// What a handheld controller answers when the puck reads it over I2C. The controller's own program includes this file too
// (accessories/handheld at the repo root), so the two cannot disagree; it lives here so that a change to it releases a
// firmware. Plain C++, no Arduino. The README there describes the same five bytes for a controller in another language.
#pragma once
#include <stdint.h>

namespace handheld {
constexpr uint8_t ADDRESS = 0x42;   // 7-bit. The puck's own chips are at 0x15, 0x20, 0x51 and 0x6A/0x6B, its NFC reader at 0x24.
constexpr uint8_t VERSION = 1;
constexpr int FRAME = 5;            // version, buttons, x, y, check
constexpr uint8_t LEFT = 1, RIGHT = 2;   // the buttons byte
constexpr int FULL = 127;           // the stick pushed all the way

struct Sample {
  uint8_t buttons = 0;
  int8_t x = 0, y = 0;   // -FULL..FULL, 0 at rest: +x to the right, +y toward the player (down on the screen)
};

// All zeros (a dead chip) and all ones (nobody answering) both fail it, and both fail the version.
inline uint8_t check(const uint8_t* f) { return (uint8_t)(0x5A ^ f[0] ^ f[1] ^ f[2] ^ f[3]); }

inline void pack(const Sample& s, uint8_t f[FRAME]) {
  f[0] = VERSION; f[1] = s.buttons; f[2] = (uint8_t)s.x; f[3] = (uint8_t)s.y; f[4] = check(f);
}
inline bool unpack(const uint8_t f[FRAME], Sample& s) {   // false, s untouched: not a frame of this version
  if (f[0] != VERSION || f[4] != check(f)) return false;
  s.buttons = f[1]; s.x = (int8_t)f[2]; s.y = (int8_t)f[3];
  return true;
}
}  // namespace handheld
