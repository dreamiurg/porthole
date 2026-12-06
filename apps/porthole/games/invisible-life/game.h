// Invisible Life: sort the trash. Pick your city (Seattle or Kirkland: they take different things), then ten items
// one at a time: tap the compost, recycling or garbage bin. Right or wrong, a card says where it goes and one thing to
// learn; a wrong answer lights up the right bin. Ten items make a round. The look is the short film it comes from
// ((In)visible Work, used with the author's permission): its skyline, its bins, its chunky labels (tools/invisible_art.py).
// Nothing is saved.
#pragma once
#include <stdint.h>
#include "app.h"
#include "canvas.h"
#include "content.h"
#include "ui.h"

namespace invisible {
constexpr int ROUND = 10;   // items a round

class Game : public App {
 public:
  enum Screen : uint8_t { SC_CITY, SC_PLAY, SC_CARD, SC_DONE, SC_COUNT };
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
  void leave() override {}
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // "seattle" / "kirkland": start a round there; "bin N": answer N

  // For tests.
  Screen screen() const { return screen_; }
  const Item& current() const { return ITEMS[deck_[turn_]]; }
  int right() const { return right_; }
  int turn() const { return turn_; }
  City city() const { return city_; }

 private:
  void start(City c);
  void answer(Bin b);
  void next();
  void draw();
  void drawCity();
  void drawPlay();
  void drawCard();
  void drawDone();
  void drawHome() const;
  uint32_t rand();

  Screen screen_ = SC_CITY;
  City city_ = SEATTLE;
  uint8_t deck_[ROUND] = {};
  int turn_ = 0, right_ = 0;
  Bin picked_ = COMPOST;
  bool wantsHome_ = false, homeDown_ = false;
  uint32_t seed_ = 1, startMs_ = 0, ms_ = 0;
  canvas::Frames<1> frames_;
};
}  // namespace invisible
