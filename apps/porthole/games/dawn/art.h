#pragma once
#include "gfx.h"
#include "world.h"

namespace dawn::art {
enum : uint8_t {
  INK, MILK, GOLD, FOX, MOLE, GRASS, SUN, SHADE,
  FIR, IVY, LEAF, LIME, LIGHT, SHADOW, BARK, WOOD,
  RUSSET, OAK, PATH, EARTH, SLATE, ASH, QUARTZ, EMBER,
  ORANGE, POPPY, INDIGO, MAUVE, ROSE, PEACH, WATER, FOAM
};
extern const uint16_t palette[32];

template<int W, int H>
struct Tile {
  uint8_t px[W * H]{};
  constexpr Tile(const char (&rows)[W * H + 1]) {
    constexpr char key[] = "#WGRBgYdfmlaLstbchPpuvVoOrjknNIw.";
    for (int i = 0; i < W * H; ++i) {
      int slot = 0;
      while (key[slot] != rows[i]) ++slot;
      px[i] = slot == 32 ? C_T : slot;
    }
  }
  constexpr gfx::Sprite sprite() const { return {W, H, px}; }
};

void grove(int scroll = 0);
void landscape(const World& world, int left, int top, bool lit);
void token(int kind, int x, int y);
void hero(int seat, int x, int y, bool step);
void deer(int x, int y, bool awake);
void kit(int x, int y);
void cabin(int x, int y, int beat, bool awake);
}  // namespace dawn::art
