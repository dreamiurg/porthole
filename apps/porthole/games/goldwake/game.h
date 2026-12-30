#pragma once
#include <array>
#include "app.h"
#include "canvas.h"
#include "save.h"
#include "sea.h"
#include "ui.h"

namespace goldwake {
enum class Page {
  How, Cover, Sail, Chart, Log, Clue, Port, Job, Trade, Yard, Fleet, Inspect,
  Water, Treasure, Rival, Aim, Battle, Prize, Retreat
};
using Keys = std::array<ui::Box,4>;

class Game final : public App {
 public:
  const char* name() const override { return "Goldwake"; }
  const gfx::Sprite& icon() const override;
  const char* store() const override { return STORE; }
  void enter(const AppEnter& e) override;
  void update(uint32_t, uint32_t ms, const Input& in) override;
  void render() override;
  Surface surface() const override { return SURFACE_RGB565; }
  Tint tint() const override { return TINT_DAY; }
  bool asleep() const override { return false; }
  bool soundOn(uint32_t) override { return false; }
  bool takeSave(const void** data, size_t* len, bool allowed) override;
  bool saveUrgent() const override { return urgent_; }
  bool wantsHome() override { bool h = exit_; exit_ = false; return h; }
  void leave() override;
  const char* screenName() const override;
  void debugPrint() override;
  void debugCmd(const char*) override {}

 private:
  void show(Page next);
  void back();
  void sail(int course);
  void arrive(int at);
  void reward(int pay);
  void choose(int key);
  void shop(int key);
  void browse(int key);
  void shoot(int key);
  int rivalX() const;
  bool ready() const;
  int guide() const;
  int clueStart() const;
  bool escorted() const { return v_.turtle || v_.spark; }
  bool home() const { return page_ == Page::Cover || page_ == Page::How; }
  void saveNow() { dirty_ = urgent_ = true; }
  bool controls(const Input& in);
  Keys battleKeys() const;
  Keys keys() const;
  Keys portKeys() const;
  void draw();
  void drawPort();
  void drawShop();
  void drawLog();
  void drawClue();
  void drawBattle();
  void drawDuel();
  void drawPrize();
  void drawLoot();
  void steer(const Input& in);
  void drawSea();
  void button(int i, const char* label, bool gold = true, int pic = -1);
  Voyage v_;
  Sea sea_;
  const pt_services* svc_ = nullptr;
  Teach* teach_ = nullptr;
  Page page_ = Page::How, return_ = Page::Chart;
  int place_ = Bay, index_ = 0, gear_ = Sails, down_ = 0, pay_ = 0;
  Job jobs_[6]{}, offers_[2]{};
  int count_ = 0;
  bool trading_ = false, dirty_ = false, urgent_ = false, exit_ = false;
  uint32_t ms_ = 0, since_ = 0, fired_ = 0;
  Duel duel_;
  Battle battle_, before_;
  int shot_ = 0;
  bool effect_ = false, hit_ = false;
  ui::FreshGate gate_;
  canvas::Frames<1> frames_;
};
}  // namespace goldwake
