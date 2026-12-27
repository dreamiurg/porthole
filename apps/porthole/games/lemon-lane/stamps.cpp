#include "stamps.h"
#include "canvas.h"
#include "palette.h"

namespace lemon {
namespace {
constexpr auto ink = rgb888_to_565(0x123b55), cream = rgb888_to_565(0xfffce7);
constexpr auto blue = rgb888_to_565(0x1b5283), sky = rgb888_to_565(0x97d5fb);
constexpr auto red = rgb888_to_565(0xd54138), coral = rgb888_to_565(0xfa684c);
constexpr auto ochre = rgb888_to_565(0xcf5b17), gold = rgb888_to_565(0xffbc23);
constexpr auto teal = rgb888_to_565(0x096858), sea = rgb888_to_565(0x087d94);
constexpr auto brown = rgb888_to_565(0x9b4532);

// All stamps share the browser artwork's 60-unit square.
struct Motif {
  int left, top, size;
  int scale(int v) const { return (v * size + 30) / 60; }
  void dot(uint16_t c, int x, int y, int r) const {
    canvas::disc(left + scale(x), top + scale(y), scale(r), c);
  }
  template<int N>
  void shape(uint16_t c, const int (&points)[N]) const {
    int p[N];
    for (int i = 0; i < N; i += 2) {
      p[i] = left + scale(points[i]);
      p[i+1] = top + scale(points[i+1]);
    }
    canvas::poly(p, N/2, c);
  }
};

void cat(const Motif& m) {
  m.shape(brown, {7,8, 26,19, 7,33});
  m.shape(brown, {53,8, 34,19, 53,33});
  m.shape(coral, {11,15, 20,20, 11,25});
  m.shape(coral, {49,15, 40,20, 49,25});
  m.shape(brown, {7,30, 15,20, 23,17, 37,17, 45,20, 53,30, 51,41, 42,49, 30,52, 18,49, 9,41});
  m.dot(cream,20,32,3);
  m.dot(cream,40,32,3);
  m.shape(cream, {26,37, 34,37, 30,42});
}

void book(const Motif& m) {
  m.shape(ink, {2,11, 58,11, 58,50, 30,54, 2,50});
  m.shape(ochre, {5,7, 17,6, 30,11, 30,51, 5,46});
  m.shape(ochre, {30,11, 43,6, 55,7, 55,46, 30,51});
  m.shape(cream, {8,10, 17,9, 28,14, 28,46, 8,43});
  m.shape(cream, {32,14, 43,9, 52,10, 52,43, 32,46});
  m.shape(red, {40,8, 48,7, 48,27, 40,27});
  m.shape(cream, {40,27, 44,23, 48,27});
}

void moon(const Motif& m) {
  // Leave the cutout untouched so the cart's tint shows through.
  for (int y = m.top; y < m.top + m.size; ++y) {
    const auto full = canvas::discRun(m.left + m.scale(30), m.top + m.scale(30), m.scale(26), y);
    const auto cut = canvas::discRun(m.left + m.scale(51), m.top + m.scale(17), m.scale(24), y);
    const int right = cut.r > cut.l && cut.l < full.r ? cut.l : full.r;
    canvas::span(y, full.l, right, blue);
  }
  m.dot(gold,44,17,4);
}
}  // namespace

void stamp(int id, int x, int y, int size) {
  const Motif m{x - size/2, y - size/2, size};
  switch (id) {
    case 0:  // Palette
      m.dot(teal,20,37,16);
      m.dot(teal,44,25,13);
      m.shape(teal, {4,37, 6,25, 13,15, 23,9, 34,7, 45,10, 52,15, 44,38, 20,44});
      m.dot(gold,17,25,6);
      m.dot(coral,31,18,6);
      m.dot(cream,45,25,5);
      m.dot(sky,21,41,5);
      break;
    case 1:  // Sailboat
      m.shape(red, {29,4, 5,35, 29,35});
      m.shape(gold, {34,11, 34,35, 53,35});
      m.shape(blue, {3,40, 57,40, 46,52, 14,52});
      break;
    case 2:  // Heart
      m.dot(red,18,21,14);
      m.dot(red,42,21,14);
      m.shape(red, {10,24, 50,24, 52,31, 30,54, 8,31});
      m.dot(cream,14,17,3);
      break;
    case 3: cat(m); break;
    case 4: book(m); break;
    case 5:  // Fish
      m.shape(sea, {3,17, 23,30, 3,43});
      m.shape(sea, {12,30, 22,18, 32,15, 43,17, 57,30, 43,43, 32,45, 22,42});
      m.dot(cream,42,27,4);
      break;
    case 6: moon(m); break;
    case 7:  // Paw
      m.dot(ink,10,25,6); m.dot(ink,22,14,6);
      m.dot(ink,50,25,6); m.dot(ink,38,14,6);
      m.dot(ink,30,36,12); m.dot(ink,23,43,10); m.dot(ink,37,43,10);
      break;
    case 8:  // Boot
      m.shape(ochre, {10,8, 32,8, 32,48, 10,48});
      m.shape(ochre, {30,29, 44,32, 52,38, 55,48, 30,48});
      m.shape(ink, {7,5, 35,5, 35,11, 7,11});
      m.shape(ink, {7,46, 56,46, 56,52, 7,52});
      break;
    case 9:  // Star
      m.shape(ochre, {30,2, 39,20, 21,20});
      m.shape(ochre, {2,23, 21,20, 39,20, 58,23, 44,37, 30,47, 16,37});
      m.shape(ochre, {16,37, 30,47, 13,57});
      m.shape(ochre, {44,37, 30,47, 47,57});
      break;
    case 10:  // Tent
      m.shape(teal, {30,6, 2,51, 58,51});
      m.shape(gold, {30,26, 18,51, 42,51});
      break;
  }
}
}  // namespace lemon
