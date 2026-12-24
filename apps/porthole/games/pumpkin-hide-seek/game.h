#pragma once
#include "app.h"
#include "howto.h"
#include "render.h"
#include "rules.h"
#include "tilt.h"
#include "ui.h"

namespace pumpkin {
class Game final : public App {
 public:
  const char* name() const override { return "Spooky"; }
  const gfx::Sprite& icon() const override { return paint::icon(); }
  const char* store() const override { return "pumpkin"; }
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { bool home = home_; home_ = false; return home; }
  void leave() override {}
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char*) override {}
  const Round& round() const { return round_; }

 private:
  Page page_ = Page::Intro;
  Round round_;
  Input in_;
  ui::FreshGate gate_;
  bool fingerDown_ = false;   // this frame's touch before gate_ hid it
  ui::Hold hold_;
  howto::Card card_;   // Calibrate: the how-to card; its ring's grip is the round's neutral
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  Teach* teach_ = nullptr;
  tilt::Grav neutral_ = {0, 0, -1000};
  uint32_t ms_ = 0, pageMs_ = 0, animationMs_ = 0, stepMs_ = 0, plays_ = 0;
  // The sign's "no" (away from cover) lingers REFUSE_MS once a finger stops asking: five frames at 200 ms, long enough
  // to see, short enough to retry. refuseMs_ is what is left of it, REFUSE_MS while the finger still asks.
  static constexpr uint32_t REFUSE_MS = 1000;
  uint32_t refuseMs_ = 0;
  bool home_ = false, holding_ = false, ghostPending_ = false;
  void go(Page page);
  void start();
  void calibrate();
  void play(uint32_t dt);
  void sign(uint32_t dt, float roll);
  bool action() const;
  bool leaving();
};
}  // namespace pumpkin
