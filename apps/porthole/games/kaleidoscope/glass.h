// Kaleidoscope's glass: the five sets, the chamber the pieces drift in, and the picture. A frame is two passes, each
// split over the board's two cores by rows (os/api/both.h): the wedge between two mirrors is drawn once, smooth, into a
// small texture (Wedge), and every row of the panel is then folded out of it (fold), a straight walk through the texture
// per mirror. No game state here beyond the glass, no allocation; deterministic. Lengths are panel px.
#pragma once
#include <stdint.h>

namespace kaleido {
constexpr int SETS = 5, COLS = 6, MAX_PIECES = 88;
constexpr float R = 240;               // the panel's radius
constexpr float CHAMBER = 172;         // the pieces live in this circle, its middle VIEW * R out along the wedge's middle line
constexpr float VIEW = 0.5f;
constexpr float RIM = 34;              // within this of the chamber's edge a piece shrinks away, and grows back in across from it
constexpr float DRIFT = 150;           // a full tilt carries a piece this fast (px/s)...
constexpr float EASE = 2.5f;           // ...taking up this share of the difference a second
constexpr float SPIN_KEEP = 0.55f;     // share of a shake's spin left after a second
constexpr float TURN = 0.05f;          // the whole pattern turns this fast (rad/s)
constexpr float TUBE = 80;              // a finger going round further out than this mostly turns the pattern, nearer in mostly moves the glass
constexpr float KICK = 700, KICK_SPIN = 4;   // a shake: up to this much speed and spin on each piece

enum Kind : uint8_t { DISC, SHARD, PETAL, RING };
struct Set {
  const char* name;
  int mirrors;           // the pattern's symmetry; twice as many wedges
  uint32_t bg;
  bool candy;            // see-through sweets on cream; else glass glowing on the dark
  uint32_t cols[COLS];
  uint8_t mix[4];        // shares of disc, shard, petal, ring
  int n;                 // pieces
};
extern const Set SET[SETS];

struct Piece { float x, y, vx, vy, a, w, s, m; Kind kind; uint8_t col; };   // from the chamber's middle; s size, m pace
struct Flow { float x, y, turn; };      // glass carried in the chamber (px), and the pattern turned (rad)
inline Flow operator*(const Flow& f, float k) { return {f.x * k, f.y * k, f.turn * k}; }
struct Chamber {
  int set = 0, n = 0;
  float rot = 0;         // the pattern's turn, 0..2 pi
  uint32_t seed = 7;
  Piece p[MAX_PIECES];
  void pour(int which);
  void step(float dt, float gx, float gy);   // gx, gy: the current, 1 a full tilt
  void shake();
  Flow drag(float x0, float y0, float x1, float y1) const;   // what keeps the picture under a finger going from 0 to 1 (px from the panel's middle)
  void carry(const Flow& f);
  float rnd();           // 0..1
};

// One wedge's picture: RGB565 texels, rows v along the mirror's normal, u along the mirror, only the texels between the
// mirrors (and a margin) kept. The rim's shade is in it.
constexpr int ROWS = 148, TEXELS = 19700;   // the widest wedge is five mirrors' (36 degrees); host/test_kaleidoscope.cpp holds both
struct Wedge {
  int mirrors;
  int rows;              // row k is v = k - 1
  int16_t u0[ROWS];      // each row's first texel...
  int16_t u1[ROWS];      // ...and past its last
  uint16_t* line[ROWS];  // texel (u, row k) is line[k][u]
  uint16_t* tex;         // TEXELS of them, wherever the game keeps them: set by on()
  void shape(int m);     // lays the rows out for m mirrors
  int texels() const { return (int)(line[rows - 1] - tex) + u1[rows - 1]; }
  void on(uint16_t* t);
};

// What drawing a wedge needs, made once per set: each colour's light at each depth of the glass, and the rim.
constexpr int DEPTHS = 128, RIMS = 940;
struct Paint {
  uint16_t lay[COLS][DEPTHS + 2][6];    // keep r g b, add r g b (glass.cpp, mix); the last depth is a ring's
  uint16_t ground[3], flip;             // the bare background; flip: 65535 when a row holds the dark left, not the light
  uint8_t rim[RIMS][3], rimAdd[RIMS][3];   // by radius squared / 64: what is left of each channel, of 256, and the shade's own colour
  void mix(const Set& s);
};

// A frame's pieces as the wedge's rows meet them: place, axes over size, and how far each reaches. Kept off the stack:
// the board's loop has 8 KB of it.
// ic, is: 1 / c and 1 / s (0 for none). none0..none1 and all0..all1: the squared radii of a disc or ring that hold any
// of it, and that are wholly in it.
struct Cut {
  float x, y, c, s, size, reach, hx, hy, ic, is, none0, none1, all0, all1;
  const uint16_t (*lay)[6]; int soft; Kind kind;
};
struct Cuts { Cut of[MAX_PIECES]; int n; void cut(const Chamber& c, const Paint& paint, const Wedge& to); };
void drawWedge(const Cuts& cuts, const Paint& paint, const Wedge& to, int part);   // part 0 or 1: its every other row

// The mirrors at a turn: fold() reads one panel row (480 px, black outside the glass) out of a wedge.
struct Fan { int n; float rot, th, c[25], s[25], cot[25]; int32_t du[25], dv[25]; void open(int mirrors, float turn); };
void fold(const Wedge& w, const Fan& f, int y, uint16_t* row);
void crossFade(uint16_t* row, const uint16_t* over, int share, int n = 480);   // row towards over, share of 32
}  // namespace kaleido
