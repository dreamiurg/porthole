// Fifty's own globe: the shared one (os/api/earth.h, spin.h) with a finer map of the states, in this game's colors.
#pragma once
#include "rules.h"
#include "spin.h"

namespace fifty {
constexpr int TINTS = 6;            // of the states, no two neighbors alike
enum Ink : uint8_t { SEA = earth::OWN, ABROAD, TREES, CROWNS, LAND, LIT = LAND + TINTS, GLOW, OUT, INKS };   // LAND + a tint, from 0

constexpr float WHOLE = 2.4f;       // the zoom that shows the lower 48 at once
constexpr float CLOSE = 3 * PLAY;   // of the small states

int tint(int state);                // from 0
struct Paint final : earth::Look {
  uint16_t inks[INKS];
  Paint();
  uint8_t land(uint8_t id, int col, int row) const override;
  uint8_t water(int, int) const override { return SEA; }
  bool keep(int, int) const override { return false; }
};
extern const earth::View COUNTRY;   // the whole of it
earth::Earth::Geo middleOf(int state);
earth::View lookAt(int state, int up = 0, float zoom = PLAY);   // the state this many px above the middle of the glass
bool openGlobe(earth::Spin& globe, const pt_services* svc, const Paint& paint);
const char* landName(int land);     // of a number on the map, from 1; what can be tapped: "Ohio", "Canada"
}  // namespace fifty
