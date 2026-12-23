#include "together.h"
#include <math.h>
#include <string.h>
#include <algorithm>

namespace tangle::together {
bool valid(const void* p, uint16_t len) {
  if (len != sizeof(Wire)) return false;
  Wire w;
  memcpy(&w, p, sizeof w);
  return w.magic == MAGIC && w.version == VERSION;
}
void held(Wire& w) {
  w.stage = std::min(w.stage, (uint8_t)Stage::Lobby);
  w.tracks = std::min(w.tracks, (uint8_t)TRACKS);
  w.bots &= (1 << MAX_PLAYERS) - 1;
  for (uint8_t& s : w.score) s = std::min(s, (uint8_t)99);
  for (Track& t : w.track) {
    if (t.seat >= MAX_PLAYERS) t.seat = 0xFF;   // nobody's: skipped
    for (auto& q : t.pt) { q[0] = std::clamp(q[0], (int16_t)0, (int16_t)(480 * 16 - 1)); q[1] = std::clamp(q[1], (int16_t)0, (int16_t)(480 * 8 - 1)); }
  }
}
void pack(int16_t* xy, const Ink& k) {
  xy[0] = (int16_t)(std::clamp((int)lroundf(k.x * 8), 0, 480 * 8 - 1) << 1 | (k.pen ? 1 : 0));
  xy[1] = (int16_t)std::clamp((int)lroundf(k.y * 8), 0, 480 * 8 - 1);
}
Ink unpack(const int16_t* xy) { return {(float)(xy[0] >> 1) / 8, (float)xy[1] / 8, (xy[0] & 1) != 0}; }
}  // namespace tangle::together
