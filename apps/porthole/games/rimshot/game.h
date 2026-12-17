// Rimshot: a paddle on the rim, bricks in rings, steered by tilting the board. For teens and grown-ups (minAge).
// Brief: games/rimshot/AGENTS.md.
#pragma once
#include "app.h"
#include "control.h"
#include "render.h"
#include "rules.h"
#include "save.h"
#include "steer.h"
#include "ui.h"

namespace rimshot {
class Game final : public App {
 public:
  const char* name() const override { return "Rimshot"; }
  const gfx::Sprite& icon() const override { return paint::icon(); }
  const char* store() const override { return STORE; }
  uint8_t minAge() const override { return 13; }   // AGE_TEEN (shell/profiles.h)
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool wantsHome() override { const bool h = home_; home_ = false; return h; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;
  const World& world() const { return world_; }
  paint::Page page() const { return page_; }

 private:
  paint::Page page_ = paint::Page::Title;
  World world_;
  paint::Map map_;
  Steering steering_;
  steer::Neutral neutral_;
  Input in_;
  ui::FreshGate gate_;
  uint32_t ms_ = 0, holdFrom_ = 0, stepMs_ = 0 /* 1/60 ms */, nowSec_ = 0, games_ = 0, playedMs_ = 0;
  Save save_{};   // this player's, from the shell's slot
  uint32_t* stars_ = nullptr;
  skills::Book* book_ = nullptr;
  bool dirty_ = false, home_ = false, holdWheel_ = false, demo_ = false, newBest_ = false, playing_ = false;
  void go(paint::Page p);
  void start();
  void attract();
  void bot();
  void title(uint32_t dt);
  void hold();
  float holdProgress() const;
  int steps(uint32_t dt);   // 0..1: a still hold, and the page shown long enough to read
  void play(uint32_t dt);
  void over(uint32_t dt);
  void finish();
  void best(uint32_t score);
  bool tapped(paint::Box b) const;
  bool pressing(paint::Box b) const;
};
}  // namespace rimshot
