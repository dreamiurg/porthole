// Rimshot's look: the approved concept's Pixel arcade. A 160 grid drawn 3x, its own warm palette on aubergine with
// faint scanlines, bricks rasterised from the ring data into a map once a wave, a 3x5 pixel font. Nothing borrowed.
#pragma once
#include <stdint.h>
#include "gfx.h"
#include "howto.h"
#include "rules.h"

namespace rimshot::paint {
enum class Page : uint8_t { Title, Hold, Play, Pause, Over };
constexpr int N = 160;
// Which brick covers each logical pixel (NONE: none) and where in it (its outer rows light, inner rows dark, the
// seam a tough brick shows): built once a wave, since the bricks never move.
constexpr uint8_t NONE = 255;
enum Part : uint8_t { BODY, LIGHT, DARK, SEAM };
struct Map { uint8_t brick[N * N]; uint8_t part[N * N]; uint32_t built = 0; };
void build(Map& m, const World& w);
struct View {
  Page page = Page::Title;
  const World* w = nullptr;
  const Map* map = nullptr;
  uint32_t best = 0;
  const howto::Card* card = nullptr;   // the Hold page: the how-to card over the field
  float signHold = 0;                  // Play: how far a hold on the home sign has got, 0..1
  bool newBest = false, signDown = false, pressPlay = false;
};
void draw(const View& v);
const gfx::Sprite& icon();
// Tap targets, logical px: the play buttons on the title, pause and game-over cards, and the centre disc that pauses a
// game. The way home is the shell's sign at 12 o'clock (ui::sign565) on every page.
struct Box { int x, y, w, h; };
constexpr Box PLAY = {50, 104, 60, 24}, RESUME = {50, 98, 60, 24};
constexpr howto::Lines LINES = {"Turn to move the paddle.", "Keep the ball in.", howto::WHEEL};   // the how-to card
constexpr int DISC_R = 13;
}  // namespace rimshot::paint
