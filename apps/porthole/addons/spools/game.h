#pragma once
#include "app.h"
#include "canvas.h"
#include "spools.h"
#include "ui.h"

namespace spools {

constexpr ui::Box HOME = {68, 6, 24, 22};   // logical px: the shell's sign at 12 o'clock (ui::sign565)

// What the page shows, all of it from the spool scanner (AppEnter::svc) but the home button's press.
struct View {
  bool reader;              // false: no scanner (a board without a reader never lists the app; tests do)
  spool::Status status;
  bool hasSalt, replaced, again, homeDown;
  int count;
  const pt_spool* last;   // the spool scanned last, nullptr while the log is empty
  spool::Lan lan;
  const char* addr;
};
void draw(const View& v);
const gfx::Sprite& icon();

// Spools: a grown-up's tool, not a game. Touch a Bambu Lab spool's tag to the back of the board and it is read and
// logged; the log goes to a computer over the LAN (while this page is open) or USB serial (docs: export.md). One page:
// what the last tag did, the last spool, how many are logged and where to fetch them. Nothing per kid is saved.
class Game final : public App {
 public:
  const char* name() const override { return "Spools"; }
  const gfx::Sprite& icon() const override { return spools::icon(); }
  const char* store() const override { return spool::NS; }   // the log's namespace; the shell finds no s<id> in it
  void enter(const AppEnter& e) override;
  void update(uint32_t nowSec, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void**, size_t*, bool) override { return false; }
  bool wantsHome() override { bool h = home_; home_ = false; return h; }
  void leave() override;
  bool addon() const override { return true; }   // the Workshop: a maker build, listed after the games
  const char* screenName() const override { return reader() ? "spools" : "spools_noreader"; }
  void debugPrint() override;
  void debugCmd(const char*) override {}

 private:
  bool reader() const { return svc_ && svc_->spools_present(); }

  const pt_services* svc_ = nullptr;   // AppEnter::svc
  Input in_;
  ui::FreshGate gate_;
  canvas::Frames<1> frames_;
  char addr_[48] = "";
  spool::Lan lan_ = spool::LAN_OFF;
  bool home_ = false;
};

}  // namespace spools
