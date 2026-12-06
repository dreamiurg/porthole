#include "game.h"
#include <stdio.h>
#include <string.h>
#include "font.h"
#include "gfx565.h"
#include "launcher_icon.h"
#include "packed_image.h"
#include "palette.h"
#include "telemetry.h"
#include "uk_fonts.h"

namespace invisible {
namespace {
using PackedImage = packed565::Image;
#include "generated/art_data.inc"

constexpr uint16_t rgb(uint32_t c) { return (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F)); }
constexpr uint16_t INK = rgb(0x2e2634), CREAM = rgb(0xf6f0d6), GLOW = rgb(0xfffadc), MUTED = rgb(0x786e78);
constexpr uint16_t GOOD = rgb(0x28783c), MISS = rgb(0xaa3c32);
// Logical px (physical / 3). The home button sits where every game has it.
constexpr int HOME_CX = 80, HOME_CY = 12, HOME_HIT_R = 16;
constexpr ui::Box CITY_BTN[CITY_COUNT] = {{23, 66, 54, 18}, {83, 66, 54, 18}};
// The bins of the film frame, physical px as tools/invisible_art.py places them (BINS), standing on y = 370, labels under.
struct Span { int x0, x1; };
constexpr Span BIN_X[BIN_COUNT] = {{74, 152}, {207, 285}, {339, 416}};
constexpr int BIN_TOP = 272, BIN_BOTTOM = 372, LABEL_BOTTOM = 400;
constexpr int ITEM_X = 165, ITEM_Y = 108;   // tools/invisible_art.py ITEM_BOX
constexpr gfx565::Rect CARD = {62, 96, 356, 166};

bool onHome(const Input& in) { return in.tapInCircle(HOME_CX, HOME_CY, HOME_HIT_R); }
void centered(const font::Font& f, const char* s, int y, uint16_t c) { font::text(f, s, (gfx565::W - font::textWidth(f, s)) / 2, y, c); }
void pill(const ui::Box& b, const char* label) {
  const gfx565::Rect r = {b.x * 3, b.y * 3, b.w * 3, b.h * 3};
  gfx565::roundRect(r, 24, INK);
  gfx565::roundRect({r.x + 4, r.y + 4, r.w - 8, r.h - 8}, 20, CREAM);
  font::text(ukfont::FONT24, label, r.x + (r.w - font::textWidth(ukfont::FONT24, label)) / 2, r.y + (r.h - 29) / 2, INK);
}
void card() {
  gfx565::roundRect(CARD, 24, INK);
  gfx565::roundRect({CARD.x + 4, CARD.y + 4, CARD.w - 8, CARD.h - 8}, 20, CREAM);
}
void ring(Bin b) {
  const int x = BIN_X[b].x0 - 6, w = BIN_X[b].x1 - BIN_X[b].x0 + 12, y = BIN_TOP - 6, h = BIN_BOTTOM - BIN_TOP + 6;
  gfx565::rect(x, y, w, 5, GLOW); gfx565::rect(x, y + h - 5, w, 5, GLOW);
  gfx565::rect(x, y, 5, h, GLOW); gfx565::rect(x + w - 5, y, 5, h, GLOW);
}
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  ms_ = e.ms;
  seed_ ^= e.ms * 2654435761u + e.nowSec + 1;
  screen_ = SC_CITY;
  wantsHome_ = homeDown_ = false;
  frames_.reset();
}

uint32_t Game::rand() {   // xorshift32
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return seed_;
}

// A round: ten different items, shuffled, with at least two of those the cities sort differently (the point of the
// city choice).
void Game::start(City c) {
  city_ = c;
  uint8_t pool[64];
  int n = 0;
  for (int i = 0; i < ITEM_COUNT && n < 64; i++) pool[n++] = (uint8_t)i;
  for (int i = n - 1; i > 0; i--) { const int j = (int)(rand() % (uint32_t)(i + 1)); const uint8_t t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  int differ = 0;
  for (int i = 0; i < ROUND; i++) differ += citiesDiffer(ITEMS[pool[i]]);
  for (int i = ROUND; i < n && differ < 2; i++)   // swap a differing item in for an ordinary one
    if (citiesDiffer(ITEMS[pool[i]]))
      for (int k = 0; k < ROUND; k++)
        if (!citiesDiffer(ITEMS[pool[k]])) { const uint8_t t = pool[k]; pool[k] = pool[i]; pool[i] = t; differ++; break; }
  memcpy(deck_, pool, ROUND);
  turn_ = right_ = 0;
  startMs_ = ms_;
  screen_ = SC_PLAY;
}

void Game::answer(Bin b) {
  picked_ = b;
  if (current().bin[city_] == b) right_++;
  screen_ = SC_CARD;
}

void Game::next() {
  if (++turn_ < ROUND) { screen_ = SC_PLAY; return; }
  screen_ = SC_DONE;
  telemetry::roundFinished({name(), city_, "done", (long)((ms_ - startMs_) / 1000), right_});   // level: the city
}

void Game::update(uint32_t, uint32_t ms, const Input& in) {
  ms_ = ms;
  homeDown_ = in.down && ui::pressing(in, HOME_CX, HOME_CY, HOME_HIT_R);
  if (onHome(in)) { wantsHome_ = true; return; }
  if (!in.tap) return;
  switch (screen_) {
    case SC_CITY:
      for (int c = 0; c < CITY_COUNT; c++)
        if (in.tapIn(CITY_BTN[c].x, CITY_BTN[c].y, CITY_BTN[c].w, CITY_BTN[c].h)) start((City)c);
      break;
    case SC_PLAY:
      for (int b = 0; b < BIN_COUNT; b++)
        if (in.tapIn(BIN_X[b].x0 / 3, BIN_TOP / 3, (BIN_X[b].x1 - BIN_X[b].x0) / 3, (LABEL_BOTTOM - BIN_TOP) / 3)) answer((Bin)b);
      break;
    case SC_CARD: next(); break;
    case SC_DONE: start(city_); break;
    default: break;
  }
}

void Game::render() {
  const uint32_t look = (uint32_t)screen_ | (uint32_t)turn_ << 4 | (uint32_t)picked_ << 12 | (uint32_t)city_ << 16 | (uint32_t)homeDown_ << 20;
  frames_.render(nullptr, 0, look, [&] { draw(); });
}

void Game::draw() {
  switch (screen_) {
    case SC_CITY: drawCity(); break;
    case SC_PLAY: drawPlay(); break;
    case SC_CARD: drawCard(); break;
    default: drawDone(); break;
  }
  drawHome();
}

void Game::drawCity() {
  packed565::draw(TITLE, 0, 0, 1);
  centered(ukfont::FONT24, "Where do you live?", 160, INK);
  for (int c = 0; c < CITY_COUNT; c++) pill(CITY_BTN[c], CITY_NAMES[c]);
}

void Game::drawPlay() {
  packed565::draw(PLAY, 0, 0, 1);
  const Item& it = current();
  packed565::draw(*ITEM_ART[it.art], ITEM_X, ITEM_Y, 1);
  char line[40];
  snprintf(line, sizeof line, "%s  %d of %d", CITY_NAMES[city_], turn_ + 1, ROUND);
  centered(ukfont::FONT24, line, 408, CREAM);
  centered(ukfont::FONT24, it.name, 74, INK);
}

void Game::drawCard() {
  packed565::draw(PLAY, 0, 0, 1);
  const Item& it = current();
  const Bin want = it.bin[city_];
  char head[40];
  if (picked_ == want) snprintf(head, sizeof head, "Yes! %s", BIN_NAMES[want]);
  else if (citiesDiffer(it)) snprintf(head, sizeof head, "In %s: %s", CITY_NAMES[city_], BIN_NAMES[want]);
  else snprintf(head, sizeof head, "Not quite: %s", BIN_NAMES[want]);
  card();
  centered(ukfont::FONT24, head, CARD.y + 12, picked_ == want ? GOOD : MISS);
  font::textBox({&ukfont::FONT24, (int16_t)(CARD.w - 40), 96, 0, font::Align::CENTER}, it.fact[city_], CARD.x + 20, CARD.y + 46, INK);
  ring(want);
}

void Game::drawDone() {
  packed565::draw(TITLE, 0, 0, 1);
  card();
  char line[40];
  snprintf(line, sizeof line, "%d of %d sorted right!", right_, ROUND);
  centered(ukfont::FONT24, right_ >= ROUND - 1 ? "Super sorter!" : "Round done!", CARD.y + 16, GOOD);
  centered(ukfont::FONT24, line, CARD.y + 60, INK);
  centered(ukfont::FONT24, "Tap to play again", CARD.y + 112, MUTED);
}

// ui::drawHome at 3x, as Sand Jar draws it, sunk while pressed.
void Game::drawHome() const {
  const int dy = homeDown_ ? 3 : 0;
  gfx565::circle(HOME_CX * 3 + 1, HOME_CY * 3 + 1, 34, rgb(PALETTE_RGB[C_DKBROWN]));
  gfx565::circle(HOME_CX * 3 + 1, HOME_CY * 3 - 2 + dy, 31, homeDown_ ? rgb(0xdf8e00) : rgb(PALETTE_RGB[C_ORANGE]));
  const gfx::Sprite& gl = ui::HOME_GLYPH;
  for (int y = 0; y < gl.h; y++)
    for (int x = 0; x < gl.w; x++)
      if (gl.px[y * gl.w + x] != C_T) gfx565::rect((HOME_CX - 4 + x) * 3, (HOME_CY - 5 + y) * 3 + dy, 3, 3, rgb(PALETTE_RGB[C_WHITE]));
}

const char* Game::screenName() const {
  static const char* const N[SC_COUNT] = {"invisible_city", "invisible_play", "invisible_card", "invisible_done"};
  return N[screen_ < SC_COUNT ? screen_ : 0];
}
void Game::debugPrint() {
  printf("[invisible screen=%s city=%s turn=%d right=%d item=%s]\n", screenName(), CITY_NAMES[city_], turn_, right_,
         screen_ == SC_PLAY || screen_ == SC_CARD ? current().name : "-");
  printf("screen=%s\n", screenName());
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "seattle")) start(SEATTLE);
  else if (!strcmp(cmd, "kirkland")) start(KIRKLAND);
  else if (!strncmp(cmd, "bin ", 4) && screen_ == SC_PLAY && cmd[4] >= '0' && cmd[4] < '0' + BIN_COUNT) answer((Bin)(cmd[4] - '0'));
  else if (!strcmp(cmd, "next") && screen_ == SC_CARD) next();
}
}  // namespace invisible
