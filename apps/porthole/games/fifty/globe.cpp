#include "globe.h"
#include <math.h>
#include <string.h>
#include <iterator>
#include "earth_data.h"
#include "palette.h"
#include "parts.h"

namespace fifty {
namespace {
constexpr uint8_t WILD = ELSEWHERE + 1;   // the world map's nameless land: forest, like anywhere nobody asks about
constexpr uint32_t COLORS[INKS] = {
  0x1d4c63, 0x5f8f97, 0x0c2a39, 0x5a3d2b, 0x5f8f97, 0, 0,              // shelf, sunny coast, far coast, border
  0x12374a, 0x3d5a5f, 0x2f5a46, 0x3a6d53,                              // sea, other countries, trees, crowns
  0xf2b35a, 0x8dc4a9, 0x7fb4d8, 0xf4e0a0, 0xc9a0cd, 0xe67c5a,          // the tints
  0xffffff, 0xffd21f, 0x8b969b};                                       // lit, glow, a wrong pick

struct Tints {   // each state the first tint that no neighbor has, those with most neighbors first
  uint8_t of[N_STATES];
  constexpr Tints() : of{} {
    for (uint8_t& t : of) t = TINTS;
    for (int most = 8; most >= 0; most--) for (int s = 0; s < N_STATES; s++) {
      if (count(LANDS[s].touches) != most) continue;
      bool taken[TINTS + 1] = {};
      for (int o = 0; o < N_STATES; o++) if (has(LANDS[s].touches, o)) taken[of[o]] = true;
      int t = s % TINTS;   // spread, or the first tint would be everywhere
      for (int k = 0; k < TINTS && taken[t]; k++) t = (t + 1) % TINTS;
      of[s] = (uint8_t)t;
    }
  }
};
constexpr Tints TINT;
constexpr bool apart() {
  for (int a = 0; a < N_STATES; a++) for (int b = 0; b < N_STATES; b++) if (has(LANDS[a].touches, b) && TINT.of[a] == TINT.of[b]) return false;
  return true;
}
static_assert(apart(), "neighbors never share a tint");

struct Around {
  uint8_t of[std::size(earth::NAMES)];
  Around() {
    for (size_t i = 0; i < std::size(of); i++) {
      auto is = [&](const char* name) { return earth::NAMES[i] && !strcmp(earth::NAMES[i], name); };
      of[i] = earth::NAMES[i] ? (uint8_t)ELSEWHERE : WILD;
      if (!i || is("United States of America")) of[i] = 0;
      if (is("Canada")) of[i] = CANADA;
      if (is("Mexico")) of[i] = MEXICO;
    }
  }
};
}  // namespace

const earth::View COUNTRY = {{-96, 37.5f}, WHOLE};

int tint(int state) { return TINT.of[state]; }

Paint::Paint() : Look(inks, 0) { for (int i = 0; i < INKS; i++) inks[i] = rgb888_to_565(COLORS[i]); }

uint8_t Paint::land(uint8_t id, int col, int row) const {
  if (id <= N_STATES) return (uint8_t)(LAND + tint(id - 1));
  if (id == DC) return LIT;
  constexpr int WEST = 220, NORTH = 390;   // cells: in Alaska's window that land has the others' number
  if (id != WILD && !(id == ELSEWHERE && col < WEST && row < NORTH)) return ABROAD;
  const int x = (col + row / 5 % 2 * 3) % 6, y = row % 5;   // trees in rows: a crown, wider toward its foot
  return y && abs(x - 2) < (y + 1) / 2 ? CROWNS : TREES;
}

earth::Earth::Geo middleOf(int state) { return {LANDS[state].lon, LANDS[state].lat}; }

earth::View lookAt(int state, int up, float zoom) {
  constexpr float RAD = 0.01745329252f;
  return {{LANDS[state].lon, LANDS[state].lat - asinf(up / (240 * zoom)) / RAD}, zoom};
}

bool openGlobe(earth::Spin& globe, const pt_services* svc, const Paint& paint) {
  static const Around AROUND;
  static const earth::Fine FINE = {WINDOWS, std::size(WINDOWS), RUNS, MEXICO, AROUND.of};
  globe.within(stay);
  return globe.open(svc, paint, COUNTRY, &FINE);
}

const char* landName(int land) {
  return land >= 1 && land <= N_STATES ? STATES[land - 1].name : land == DC ? "Washington, D.C." : land == CANADA ? "Canada" : land == MEXICO ? "Mexico" : "";
}
}  // namespace fifty
