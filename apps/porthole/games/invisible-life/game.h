// Invisible Life: sort the trash, arcade style. Pick your city (Seattle, Kirkland, Bellevue or Tacoma: they take different things), then
// ten items fall one at a time toward the compost, recycling and garbage bins: tilt the board to steer the item over a
// bin (or drag it with a finger, or tap a bin to drop it there); one waits over the bins until the kid has chosen (a
// tilt chooses only while held), so nothing is lost for being away or for a bump. Each item has googly eyes and the bins watch it fall.
// Right: the bin hops and sparkles. Wrong: the item bounces back out and hops over to the right bin, whose name pops up
// for a moment, and the next item comes as soon as it has been read. Items fall faster as the round goes.
// The end card shows the score, stars, and one thing to remember about an item that was missed. The look is the short
// film it comes from ((In)visible Work, used with the author's permission): its skyline, its bins, its chunky labels
// (tools/invisible_art.py). Nothing is saved.
#pragma once
#include <stdint.h>
#include "app.h"
#include "canvas.h"
#include "content.h"
#include "font.h"
#include "howto.h"
#include "tilt.h"
#include "ui.h"

namespace invisible {
struct Pt { int x, y; };
constexpr int ROUND = 10;    // items a round
constexpr int SPRITE = 100;  // tools/invisible_art.py SPRITE: an item fits SPRITE x SPRITE physical px
constexpr int SPARKS = 10;

class Game final : public App {
 public:
  enum Screen : uint8_t { SC_CITY, SC_PLAY, SC_DONE, SC_CARD, SC_COUNT };
  // What the falling item is doing: falling, sinking into the bin it landed on, popping back out of a wrong one,
  // hopping over to the right one, sinking into that, and the short gap before the next item.
  enum Phase : uint8_t { FALL, SINK, POP, HOP, SINK_RIGHT, GAP };
  const char* name() const override { return "Invisible Life"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return "invlife"; }   // nothing is saved, but the namespace is taken
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { bool w = wantsHome_; wantsHome_ = false; return w; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  // a city name ("seattle", "tacoma", any case): start a round there; "bin N": drop the falling item into bin N;
  // "cities": the city question.
  void debugCmd(const char* cmd) override;

  // For tests.
  Screen screen() const { return screen_; }
  Phase phase() const { return phase_; }
  const Item& current() const { return ITEMS[deck_[turn_]]; }
  int right() const { return right_; }
  int turn() const { return turn_; }
  City city() const { return city_; }
  int itemX() const { return x_ >> 8; }   // physical px, the item's middle
  int itemY() const { return y_ >> 8; }

 private:
  struct Spark { int16_t x, y, vx, vy; uint8_t color; };
  void deal();
  void start(City c);
  void spawn();
  void play(uint32_t dt, const Input& in);
  int steer(uint32_t dt, const Input& in) const;
  void fall(uint32_t dt, const Input& in);
  void sink(uint32_t t);
  void pouring(const Input& in, float ty);
  void watchKid(const Input& in, int move);
  void nudge();
  bool home(const Input& in);
  int fallSpeed(int landY) const;
  void tick();
  void land();
  void judge(Bin b);
  void popup(int x, const char* text, uint16_t color, uint32_t forMs);
  void sparkle(Bin b);
  void next();
  bool loadBackdrop();
  canvas::Box itemBox() const;
  canvas::Box popupBox() const;
  canvas::Box sparkBox() const;
  void draw();
  void backdrop() const;
  int wobble() const;
  uint32_t binMotion(int b) const;
  Pt pupil(int b, int i) const;
  void drawCity();
  void drawPlay();
  void drawBin(int b);
  int itemLook() const;
  void drawItem();
  void drawStrip();
  int tipItem() const;
  void drawDone();
  void drawCard();
  void card(bool tapped);
  void drawHome() const;
  uint32_t rand();
  uint32_t since(uint32_t at) const { return ms_ - at; }
  bool blinked(uint32_t at) const;   // a blink that started at `at` is over
  Bin wanted() const { return current().bin[city_]; }
  const font::Font& popFont() const;

  Screen screen_ = SC_CITY;
  Phase phase_ = FALL;
  City city_ = SEATTLE;
  uint8_t deck_[ROUND] = {};
  int8_t result_[ROUND] = {};   // per turn: 0 not yet, 1 right, -1 wrong
  int turn_ = 0, right_ = 0, streak_ = 0;
  Bin landed_ = COMPOST;
  // The item: middle and speed in 1/256 physical px, squash in 1/256; the target column while a tap drops it.
  int32_t x_ = 0, y_ = 0, fromX_ = 0, fromY_ = 0;
  int scale_ = 256, dropX_ = -1;
  bool dropping_ = false, acted_ = false, touched_ = false, tiltArmed_ = true;
  int spawnTiltX_ = 0, tiltTravel_ = 0;
  uint32_t pourAt_ = 0;   // since when the board has been tipped toward the bins
  uint32_t waitAt_ = 0, wiggleAt_ = 0;
  int look_ = 0;   // where the item's eyes look: -1 left, 0 down, 1 right
  uint32_t phaseMs_ = 0, blinkAt_ = 0, startMs_ = 0, ms_ = 0;
  // The bins: when each last hopped (joy) or shook (a wrong item), and when it next blinks.
  uint32_t joyAt_[BIN_COUNT] = {}, shakeAt_[BIN_COUNT] = {}, binBlinkAt_[BIN_COUNT] = {};
  bool joyOn_[BIN_COUNT] = {}, shakeOn_[BIN_COUNT] = {};
  // The popup over the bins: a few words for a moment.
  char popText_[40] = {};
  uint16_t popColor_ = 0;
  int popX_ = 0;
  uint32_t popAt_ = 0, popFor_ = 0, hintUntil_ = 0;
  Spark sparks_[SPARKS] = {};
  uint32_t sparkAt_ = 0;
  bool sparking_ = false;
  bool wantsHome_ = false, homeDown_ = false;
  bool demo_ = false;   // AppEnter::demo: a stranger plays Seattle's bins, no city question
  // The how-to card (os/api/howto.h) while this kid is being taught (AppEnter::teach) and in demo mode: Seattle's bins
  // straight after it, the city question once that round is over (never in demo mode).
  howto::Card card_;
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  Teach* teach_ = nullptr;
  bool askCity_ = false;
  ui::Hold hold_;
  ui::FreshGate gate_;
  uint32_t seed_ = 1;
  tilt::Steady steady_;
  tilt::Grav neutral_ = {0, 0, -1000};
  int16_t gx_ = 0, gy_ = 0, gz_ = -1000;
  uint16_t* back_ = nullptr;           // the play backdrop, unpacked once a visit (480 x 480, PSRAM on the board)
  uint16_t sprite_[SPRITE * SPRITE];   // the falling item, unpacked as it spawns
  int spriteW_ = 0, spriteH_ = 0;
  canvas::Frames<8> frames_;
};
}  // namespace invisible
