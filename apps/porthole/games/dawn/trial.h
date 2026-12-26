#pragma once
#include "walk.h"

namespace dawn {
// Shared progress in the current bell encounter. Only the host advances it.
struct Trial {
  uint16_t ms, hold, reversed;
  uint8_t stage, step, choice, flags;
};

struct Stick {
  Point aim;
  bool active, tilt;
};

struct Run {
  Trial& t;
  Point p[2];
  Stick input[2];
  uint32_t dt;
  float slide(int seat, bool vertical, float lo, float hi) const;
};

struct View {
  const Trial& t;
  Point p[2];
  int me, beat;
};

void targetRing(int x, int y, int beat);
void marker(int x, int y);  // the arrow over this player's own animal
void traveler(const View& v, int seat);
void steps(int done, int total);
void kit(int x, int y);
void ghost(int seat, int x, int y, int beat);

bool house(Run& r);
bool shadow(Run& r);
bool twins(Run& r);
bool giant(Run& r);
const char* drawHouse(const View& v);
const char* drawShadow(const View& v);
const char* drawTwins(const View& v);
const char* drawGiant(const View& v);
}  // namespace dawn
