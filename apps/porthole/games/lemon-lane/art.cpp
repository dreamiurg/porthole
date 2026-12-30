#include "art.h"
#include <algorithm>
#include <span>
#include <string.h>
#include "gfx565.h"

namespace lemon::art {
namespace {
#include "generated/scenes.inc"

// Hand-traced on the Buyers scene at 165px. Each strip covers [left,right) without storing another picture.
struct Strip { uint8_t y, left, right; };
constexpr int SIDE = 240, LINE = 165, COUNTER = 228, PAWS = 117, MAX_LIFT = 9;
constexpr int STALL = 244;
constexpr Strip MOUSE[] = {
  {74,31,39}, {75,30,40}, {76,6,13}, {76,29,41}, {77,5,15}, {77,29,42}, {78,4,16}, {78,28,42}, {79,3,17},
  {79,28,42}, {80,3,18}, {80,28,43}, {81,2,18}, {81,21,43}, {82,2,42}, {83,2,42}, {84,1,42}, {85,2,42},
  {86,2,41}, {87,2,40}, {88,2,39}, {89,3,40}, {90,4,40}, {91,5,40}, {92,7,42}, {93,11,41}, {94,11,41},
  {95,11,41}, {96,11,41}, {97,10,40}, {98,12,39}, {99,12,39}, {100,14,37}, {101,15,36}, {102,16,34}, {103,18,34},
  {104,14,35}, {105,11,35}, {106,10,35}, {107,9,36}, {108,12,36}, {109,12,38}, {110,11,38}, {111,11,38}, {112,10,13},
  {112,15,39}, {113,10,11}, {113,15,39}, {114,15,39}, {115,15,40}, {116,16,25}, {116,29,40}, {117,17,22}, {117,31,36},
};
constexpr Strip BEAR[] = {
  {60,60,65}, {61,58,67}, {62,57,69}, {63,55,72}, {64,53,73}, {65,51,73}, {66,49,73}, {67,48,72}, {68,48,72},
  {68,74,80}, {69,47,72}, {69,73,81}, {70,47,82}, {71,48,82}, {72,45,82}, {73,44,82}, {74,43,82}, {75,43,82},
  {76,42,80}, {77,42,80}, {78,42,80}, {79,43,81}, {80,44,82}, {81,45,82}, {82,46,82}, {83,45,82}, {84,45,83},
  {85,45,83}, {86,45,83}, {87,44,83}, {88,44,83}, {89,44,83}, {90,45,82}, {91,45,82}, {92,45,82}, {93,45,81},
  {94,46,80}, {95,46,80}, {96,47,78}, {97,48,77}, {98,50,74}, {99,52,73}, {100,53,74}, {101,53,76}, {102,51,79},
  {103,49,79}, {104,49,80}, {105,48,80}, {106,47,81}, {107,46,82}, {108,46,82}, {109,45,83}, {110,45,83}, {111,44,84},
  {112,44,84}, {113,44,84}, {114,44,84}, {115,44,84}, {116,46,58}, {116,70,82}, {117,49,56}, {117,70,80},
};
constexpr Strip RABBIT[] = {
  {58,91,96}, {58,111,114}, {59,90,96}, {59,109,115}, {60,89,98}, {60,108,116}, {61,89,98}, {61,107,116}, {62,89,98},
  {62,107,116}, {63,89,98}, {63,106,116}, {64,88,99}, {64,105,116}, {65,88,99}, {65,104,116}, {66,88,99}, {66,104,116},
  {67,89,100}, {67,104,115}, {68,89,100}, {68,104,115}, {69,89,100}, {69,103,115}, {70,89,100}, {70,103,115}, {71,89,100},
  {71,103,114}, {72,90,100}, {72,103,113}, {73,90,100}, {73,102,113}, {74,91,100}, {74,102,112}, {75,91,99}, {75,102,111},
  {76,91,111}, {77,92,110}, {78,91,109}, {79,91,110}, {80,90,111}, {81,89,111}, {82,88,112}, {83,87,113}, {84,87,113},
  {85,86,114}, {86,85,114}, {87,85,115}, {88,84,115}, {89,84,115}, {90,84,115}, {91,84,115}, {92,84,115}, {93,84,115},
  {94,85,115}, {95,85,115}, {96,86,114}, {97,86,114}, {98,88,113}, {99,89,112}, {100,91,109}, {101,93,108}, {102,92,108},
  {103,91,109}, {104,91,109}, {105,89,111}, {106,88,112}, {107,88,113}, {108,87,114}, {109,88,114}, {110,86,115}, {111,86,115},
  {112,86,116}, {113,86,116}, {114,86,116}, {115,86,116}, {116,86,98}, {116,105,116}, {117,89,96}, {117,105,114},
};
constexpr Strip FOX[] = {
  {66,125,128}, {67,124,130}, {68,124,131}, {69,123,132}, {69,156,161}, {70,123,133}, {70,154,161}, {71,123,134}, {71,152,161},
  {72,122,135}, {72,150,161}, {73,122,136}, {73,149,162}, {74,122,137}, {74,147,162}, {75,122,145}, {75,146,162}, {76,122,161},
  {77,122,161}, {78,122,161}, {79,121,161}, {80,121,161}, {81,121,161}, {82,121,161}, {83,121,160}, {84,120,160}, {85,119,159},
  {86,118,159}, {87,117,159}, {88,117,159}, {89,118,159}, {90,119,159}, {91,120,159}, {92,120,160}, {93,120,160}, {94,121,161},
  {95,122,160}, {96,123,159}, {97,124,157}, {98,126,157}, {99,127,156}, {100,129,154}, {101,131,151}, {102,129,149}, {103,128,151},
  {104,126,152}, {105,125,153}, {106,124,153}, {107,123,155}, {108,122,155}, {109,122,156}, {110,121,157}, {111,121,157}, {112,120,158},
  {113,120,158}, {114,120,159}, {115,120,159}, {116,121,133}, {116,145,157}, {117,146,155},
};
struct Guest { int center; std::span<const Strip> strips; };
constexpr Guest GUESTS[] = {{22, MOUSE}, {64, BEAR}, {100, RABBIT}, {139, FOX}};
static_assert([] {
  for (auto guest : GUESTS) for (auto strip : guest.strips) {
    if (strip.left >= strip.right || strip.right > LINE || strip.y >= LINE) return false;
    const int y = COUNTER + 2*(strip.y - PAWS);
    if (y < MAX_LIFT || y+1 >= gfx565::H) return false;
    const int front = STALL + 3*(strip.y - PAWS);
    if (front < MAX_LIFT || front+2 >= gfx565::H) return false;
  }
  return true;
}());

void putRow(int y, const uint16_t* row) {
  uint16_t* out = gfx565::fb + y * gfx565::W;
  memcpy(out, row, gfx565::W * sizeof *row);
  memcpy(out + gfx565::W, row, gfx565::W * sizeof *row);
}

// Sample the center of each 2x2 art pixel. Only the column map and one output row live on the stack.
struct Crop { int side, left, top; };
void backdrop(const uint8_t* pixels, Crop source, int first, int end) {
  uint8_t columns[SIDE];
  for (int x = 0; x < SIDE; ++x) columns[x] = (source.left + 2*x + 1) * SIDE / source.side;
  uint16_t row[gfx565::W];
  for (int y = first; y < end; y += 2) {
    const int sy = (source.top + y - first + 1) * SIDE / source.side;
    const auto* line = pixels + sy * SIDE;
    for (int x = 0; x < SIDE; ++x) row[2*x] = row[2*x+1] = PALETTE[line[columns[x]]];
    putRow(y, row);
  }
}

int sample(int x) { return (2*x + 1) * SIDE / (LINE*2); }
void drawGuest(const uint8_t* pixels, const Guest& guest, int x, int baseline, int scale) {
  const int dx = x/scale - guest.center;
  const int limit = gfx565::W/scale - dx;
  for (auto strip : guest.strips) {
    const int y = baseline + scale*(strip.y - PAWS);
    const int end = std::min<int>(strip.right, limit);
    const auto* src = pixels + sample(strip.y) * SIDE;
    auto* row = gfx565::fb + y * gfx565::W;
    for (int u = std::max<int>(strip.left, -dx); u < end; ++u) {
      const int col = scale*(dx + u);
      for (int i = 0; i < scale; ++i)
        std::fill_n(row + i*gfx565::W + col, scale, PALETTE[src[sample(u)]]);
    }
  }
}
}  // namespace

void Picture::prepare(Scene scene) {
  pixels_ = image_.get(SCENES[static_cast<unsigned>(scene)]);
}

void Picture::draw() const {
  const uint8_t* pixels = pixels_;
  if (!pixels) { gfx565::clear(PALETTE[0]); return; }

  // Expand each row locally so the panel buffer is only written, never read.
  uint16_t row[gfx565::W];
  for (int y = 0; y < gfx565::H; y += 2) {
    for (int x = 0; x < gfx565::W; x += 2) row[x] = row[x + 1] = PALETTE[*pixels++];
    putRow(y, row);
  }
}

static void market(const uint8_t* pixels, int y) {
  if (!pixels) { gfx565::clear(PALETTE[0]); return; }
  backdrop(pixels, {700, 110, 10}, 0, y-2);
  gfx565::rect(0, y-2, gfx565::W, 2, PALETTE[103]);
  backdrop(pixels, {1000, 260, 715}, y, gfx565::H);
}

void Picture::counter(const int* xs, int hopMask, int lift) const {
  market(pixels_, COUNTER);
  if (!pixels_) return;
  lift = std::clamp(lift, 0, MAX_LIFT);
  for (int i = 0; i < 4; ++i)
    drawGuest(pixels_, GUESTS[i], xs[i], COUNTER - ((hopMask & (1 << i)) ? lift/2*2 : 0), 2);
}

void Picture::stall() const { market(pixels_, STALL); }

void Picture::guest(int face, int x, int lift, bool first) const {
  if (pixels_) drawGuest(pixels_, GUESTS[face], x, STALL - std::clamp(lift, 0, MAX_LIFT), first ? 3 : 2);
}

void Picture::mouse() const {
  if (!pixels_) { gfx565::clear(PALETTE[0]); return; }
  backdrop(pixels_, {1020, 135, 374}, 0, gfx565::H);
}
}  // namespace lemon::art
