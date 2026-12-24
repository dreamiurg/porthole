#pragma once
#include "gfx.h"
#include "howto.h"
#include "rules.h"
#include "services.h"

namespace starfighter::paint {
enum class Page : uint8_t { Title, Calibrate, Brief, Flight };
// Logical pixels. All four corners fit the round glass; targets are >=24x24. The way home is the shell's sign
// (ui::sign565) at 12 o'clock on every page.
struct Box { int x, y, w, h; };
constexpr Box MAIN{43,106,74,24};
constexpr howto::Lines LINES = {"Lean to fly.", "Tap to fire.", howto::WHEEL};   // the how-to card
struct View {
  Page page = Page::Title;
  const Run* run = nullptr;
  uint32_t ms = 0;
  float bank = 0;
  uint16_t holdPermille = 0;           // flight: how far a hold on the home sign has got
  const howto::Card* card = nullptr;   // Calibrate: the how-to card over the page
  bool signDown = false;               // the home sign is pressed
  bool ready = true;                   // the end screen: its button works
};
void open(const pt_services* svc);   // enter(): who lends the scene its internal RAM
void draw(const View& view);
void release();   // the scene's internal-RAM loan goes back (leave())
const gfx::Sprite& icon();
}  // namespace starfighter::paint
