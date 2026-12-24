// Kiwi: finish my sentence. The kid picks a "who" and a "doing" word from tiles; Kiwi, a parrot on a branch, thinks
// and finishes the line with words from its own list (the on-device language model, os/api/lines.h). Tap the bubble to
// hear it again, Kiwi or Again for a new ending of the same start, New for a new start. Nothing saved, no sound.
// Brief: games/kiwi/AGENTS.md.
#pragma once
#include <stdint.h>
#include "app.h"
#include "canvas.h"
#include "line.h"
#include "render.h"

namespace kiwi {
constexpr uint32_t WORD_MS = 280;      // the typewriter: a word this often
constexpr uint32_t THINK_MS = 700;     // Kiwi thinks at least this long (the board writes a line in 0.4-0.8 s)
constexpr uint32_t GIVE_UP_MS = 8000;  // a line not made by then (the board takes 0.4-0.8 s a try): the stock line
constexpr uint32_t HOP_MS = 400;       // Kiwi tapped before there is a start: a little hop
constexpr int STAR_LINES = 5;          // the day's fifth line pays a play star
class Game final : public App {
 public:
  const char* name() const override { return "Kiwi"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return "kiwi"; }   // nothing is saved yet; the name is kept for when it is
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { const bool h = home_; home_ = false; return h; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char* cmd) override;   // "line <seed>": ask with that seed (snapshots)
  const char* line() const { return line_; }

 private:
  const pt_services* svc_ = nullptr;   // AppEnter::svc
  void hush() { if (svc_) svc_->lines_cancel(); }
  paint::Page page_ = paint::Page::Who;
  Input in_;
  ui::FreshGate gate_;
  canvas::Frames<1> frames_;
  uint32_t ms_ = 0, nowSec_ = 0, hopFrom_ = 0x80000000u, seed_ = 0, asked_ = 0, sayFrom_ = 0, askedMs_ = 0;
  int who_ = -1, doing_ = -1, tilePage_ = 0, tries_ = 0, repeats_ = 0;
  Recent recent_;         // this start's last topics
  bool spare_ = false;    // line_ holds a usable line on a recent topic, said if nothing fresher comes
  char line_[96] = {};
  uint32_t* stars_ = nullptr;
  skills::Book* book_ = nullptr;
  uint8_t player_ = 0;
  struct Day { uint8_t id; uint32_t day; uint8_t lines; };
  Day days_[MAX_PROFILES] = {};   // lines made today per kid, in RAM: the fifth pays a star
  bool home_ = false, pending_ = false;   // pending_: a line to ask the engine for, once it takes one
  void go(paint::Page p);
  void ask();
  void think();
  void judge(const char* ending);
  void said();
  void stock();
  void restart();
  void pick(int i);
  void tileTaps();   // Who and Doing
  void sayTaps();
  int tiles() const;   // how many words the page's tiles choose from
};
}  // namespace kiwi
