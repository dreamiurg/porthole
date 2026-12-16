// Tangle: four trails on a round arena, steered by tilting the board; a round pays a point for each trail you
// outlast, and the first to WIN_POINTS alone takes the match. Solo against three bots. For teens and grown-ups (App::minAge). Nothing saved.
#pragma once
#include "app.h"
#include "controls.h"
#include "render.h"
#include "rules.h"
#include "ui.h"

namespace tangle {
class Game final : public App {
 public:
  const char* name() const override { return "Tangle"; }
  const gfx::Sprite& icon() const override { return paint::icon(); }
  const char* store() const override { return "tangle"; }
  uint8_t minAge() const override { return 13; }   // shell/profiles.h AGE_TEEN
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { const bool h = home_; home_ = false; return h; }
  void leave() override { paint::release(); }
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;

  enum class Screen : uint8_t { Title, Count, Play, Over, Win };
  const Round& round() const { return round_; }
  const uint8_t* score() const { return score_; }
  float steering() const { return steer_; }
  const controls::Stick& stick() const { return stick_; }

 private:
  Screen screen_ = Screen::Title;
  Round round_{};
  controls::Stick stick_;
  uint8_t score_[MAX_PLAYERS] = {};
  uint32_t seed_ = 1, roundNo_ = 0, rounds_ = 0, matchMs_ = 0;
  uint32_t rawMs_ = 0, ms_ = 0, pageMs_ = 0, stepMs_ = 0, taps_ = 0;
  bool skip_ = false;                      // out, and tapped to see the round end sooner
  uint32_t noHopMs_ = 0, exitTapMs_ = 0;   // a tap with the hop used, a tap on the home sign: their hints
  float steer_ = 0;
  bool home_ = false, demo_ = false;
  Input in_{};
  ui::FreshGate gate_;
  ui::Hold hold_;

  void go(Screen s);
  void startMatch();
  void newRound();
  bool leaving();
  void updateTitle(uint32_t dt);
  void updateCount();
  void updatePlay(uint32_t dt);
  void updateOver();
  void endRound();
  int leader() const;
};
}  // namespace tangle
