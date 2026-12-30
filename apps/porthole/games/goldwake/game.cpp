#include "game.h"
#include <cmath>
#include <stdio.h>
#include "art.h"
#include "launcher_icon.h"
#include "telemetry.h"

namespace goldwake {
namespace {
constexpr ui::Box key(int x, int y, int w, int h = 22) { return {x-w/2,y-h/2,w,h}; }
constexpr ui::Box BOTTOM = key(80,131,74);
constexpr Keys ONE = {BOTTOM}, PAIR = {key(80,103,84), BOTTOM};
constexpr Keys BROWSE = {BOTTOM, key(30,66,24,24), key(130,66,24,24)};
constexpr int ORIGINS[] = {Bay, Falls, Dock, Mill, Skull};
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }
const char* Game::screenName() const {
  static const char* const screens[] = {
    "gold_how", "gold_cover", "gold_sea", "gold_map", "gold_log", "gold_clue", "gold_port", "gold_job",
    "gold_trade", "gold_yard", "gold_fleet", "gold_gear", "gold_falls", "gold_chest", "gold_rival",
    "gold_duel", "gold_battle", "gold_prize", "gold_retreat"
  };
  return screens[int(page_)];
}
void Game::debugPrint() {
  printf("[goldwake coins=%u flags=%u pie=%u pearls=%u islands=%u fleet=%d resting=%d sails=%d x=%d y=%d]\n",
         v_.coins, v_.flags, v_.pie, v_.pearls, v_.discoveries, 1+v_.turtle+v_.spark,
         v_.resting, v_.sails, int(v_.x), int(v_.y));
}
void Game::enter(const AppEnter& e) {
  v_ = {};
  for (int i = 0; e.who && e.all && e.saves && i < e.n; ++i)
    if (e.who->id == e.all[i].id) load(v_, e.saves[i].data, e.saves[i].len);
  sea_ = {};
  svc_ = e.svc;
  teach_ = e.teach;
  ms_ = e.ms;
  dirty_ = urgent_ = exit_ = false;
  show(e.demo || !teach_ || teach_->due() ? Page::How : Page::Cover);
}
void Game::leave() { art::drop(); }
bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!dirty_ || !allowed) return false;
  seal(v_);
  *data = &v_;
  *len = sizeof v_;
  urgent_ = dirty_ = false;
  return true;
}

void Game::show(Page next) {
  sea_.stop();
  page_ = next;
  since_ = ms_;
  down_ = 0;
  effect_ = false;
  gate_.shown(ms_);
  frames_.reset();
  if (next == Page::Trade) trading_ = v_.offers(place_, offers_);
  if (next == Page::Log || next == Page::Chart) count_ = v_.jobs(jobs_);
}
void Game::sail(int course) {
  sea_.course = course;
  show(Page::Sail);
}
void Game::back() {
  if (home()) { exit_ = true; return; }
  switch (page_) {
    case Page::Sail: show(Page::Cover); break;
    case Page::Job: case Page::Trade: case Page::Yard: case Page::Fleet: show(Page::Port); break;
    case Page::Inspect: show(gear_ < Turtle ? Page::Yard : Page::Fleet); break;
    case Page::Clue: case Page::Log: show(return_); break;
    case Page::Prize: show(place_ <= Dock ? Page::Port : Page::Sail); break;
    default: show(Page::Sail); break;
  }
}
void Game::reward(int pay) {
  pay_ = pay;
  saveNow();
  if (teach_) teach_->done();
  show(Page::Prize);
}
void Game::arrive(int at) {
  place_ = at;
  if (at == Chest) { show(Page::Treasure); return; }
  int pay = v_.visit(at);
  saveNow();
  if (pay || at >= Shell1) { reward(pay); return; }
  if (at <= Dock) show(Page::Port);
  else if (at == Falls) show(Page::Water);
  else if (at <= Shadow) show(Page::Rival);
  else {
    index_ = at == Bottle ? 0 : at - Wreck;
    return_ = Page::Sail;
    show(Page::Clue);
  }
}

Keys Game::portKeys() const {
  switch (page_) {
    case Page::Port: return {key(80,103,70), BOTTOM, key(111,74,48)};
    case Page::Trade: return trading_ ? Keys{PAIR[0],key(80,131,84)} : ONE;
    case Page::Yard: return {key(80,77,78), key(80,104,78), BOTTOM};
    case Page::Fleet: return {key(80,63,98,28), key(80,96,98,28), BOTTOM};
    default: return ONE;
  }
}
Keys Game::keys() const {
  if (page_ >= Page::Port && page_ <= Page::Inspect) return portKeys();
  switch (page_) {
    case Page::How: return {};
    case Page::Sail: return {key(80,133,64)};
    case Page::Chart: return {key(60,133,36),key(100,133,36)};
    case Page::Clue: return BROWSE;
    case Page::Log: return count_ > 1 ? BROWSE : ONE;
    case Page::Treasure: return {BOTTOM, key(80,75,58,54)};
    case Page::Rival: return escorted() ? PAIR : ONE;
    case Page::Battle: return battleKeys();
    default: return ONE;
  }
}
Keys Game::battleKeys() const {
  Keys out{};
  if (!battle_.charged) out[0] = BOTTOM;
  for (int i = 0; i < 3; ++i)
    if (battle_.foes[i].hull) out[i+1] = key((battle_.foes[2].pic ? 40 : 60) + i*40,59,34,30);
  return out;
}
void Game::update(uint32_t, uint32_t ms, const Input& raw) {
  ms_ = ms;
  Input in = raw;
  gate_.filter(in, ms);
  down_ = ui::pressingSign(in) ? -1 : 0;
  if (ui::clicked(in,ui::SIGN_CX,ui::SIGN_CY,ui::SIGN_HIT_R)) { back(); return; }
  if (effect_) {
    if (ms - fired_ < 600) return;
    effect_ = false;
    frames_.reset();
    if (pay_ > 0) { show(Page::Prize); return; }
    if (pay_ < 0) { show(Page::Retreat); return; }
  }
  if (page_ == Page::How && in.tap) { sail(Nothing); return; }
  if (controls(in)) return;
  if (page_ == Page::Chart && sea_.mapTap(v_,in)) { show(Page::Sail); return; }
  if (page_ != Page::Sail) return;
  steer(in);
}
void Game::steer(const Input& in) {
  float x = v_.x, y = v_.y;
  int at = sea_.update(v_,in,ms_);
  if (x != v_.x || y != v_.y) dirty_ = true;
  if (at != Nothing) arrive(at);
}

bool Game::controls(const Input& in) {
  Keys layout = keys();
  for (int i = 0; i < 4; ++i) {
    const auto& b = layout[i];
    if (!b.w) continue;
    if (ui::pressing(in,b)) down_ = i+1;
    if (ui::clicked(in,b)) { choose(i); return true; }
  }
  return false;
}
int Game::guide() const {
  int start = clueStart();
  if (start == Nothing) start = Wreck + index_;
  return sea_.nearby(v_,start) ? Nothing : start;
}
int Game::clueStart() const {
  if (!index_ && !v_.clue) return Bay;
  return v_.discoveries & (1 << index_) ? Nothing : ORIGINS[index_];
}
void Game::browse(int i) {
  if (page_ == Page::Chart) {
    return_ = Page::Chart;
    index_ = 0;
    show(i ? Page::Log : Page::Clue);
  } else if (i) {
    int n = page_ == Page::Clue ? 5 : count_;
    index_ = (index_ + (i == 1 ? n-1 : 1)) % n;
    frames_.reset();
  } else if (page_ == Page::Clue) sail(guide());
  else if (!count_) sail(Bay);
  else if (jobs_[index_].to != Nothing) sail(jobs_[index_].to);
  else { index_ = 0; show(Page::Clue); }
}
void Game::shop(int i) {
  if (page_ == Page::Port) {
    if (i) show(i == 1 ? Page::Yard : Page::Fleet);
    else show(v_.story(place_) ? Page::Job : Page::Trade);
  } else if (page_ == Page::Job) {
    int pay = v_.accept(place_);
    saveNow();
    if (pay) reward(pay);
    else show(Page::Chart);
  } else if (page_ == Page::Trade) {
    if (!trading_) { index_ = 0; return_ = Page::Trade; show(Page::Log); }
    else if (v_.book(place_,offers_[i].to)) { saveNow(); show(Page::Chart); }
  } else if (page_ == Page::Inspect) {
    if (v_.buy(gear_)) saveNow();
    back();
  } else if (page_ == Page::Fleet && i == 2) show(Page::Chart);
  else {
    gear_ = (page_ == Page::Fleet ? Turtle : Sails) + i;
    show(Page::Inspect);
  }
}
void Game::choose(int i) {
  if (page_ >= Page::Port && page_ <= Page::Inspect) { shop(i); return; }
  switch (page_) {
    case Page::Cover: show(Page::Sail); break;
    case Page::Sail: case Page::Water: show(Page::Chart); break;
    case Page::Clue: case Page::Log: case Page::Chart: browse(i); break;
    case Page::Treasure: reward(v_.visit(Chest)); break;
    case Page::Rival: case Page::Retreat:
      if (escorted() && !i) { battle_ = Battle(v_,place_); show(Page::Battle); }
      else { duel_ = Duel(place_); show(Page::Aim); }
      break;
    case Page::Prize: back(); break;
    default: shoot(i); break;
  }
}
int Game::rivalX() const {
  float t = float(ms_ - since_) * .001f;
  return 240 + int(144*cosf(t * (.96f + .12f*(place_-Plum))));
}
bool Game::ready() const { return std::abs(rivalX()-240) <= 44; }
void Game::shoot(int keyIndex) {
  fired_ = ms_;
  effect_ = true;
  if (page_ == Page::Aim) {
    hit_ = ready();
    shot_ = rivalX();
    pay_ = hit_ ? duel_.hit(v_) : 0;
  } else {
    before_ = battle_;
    shot_ = keyIndex-1;
    pay_ = battle_.move(v_,shot_);
  }
  if (!pay_) return;
  int flags = place_-Plum+2;
  telemetry::roundFinished(svc_, {name(), flags-1, pay_ > 0 ? "won" : "lost",
                                  long((ms_-since_)/1000), pay_ > 0 ? flags : 0});
  // Back or sleep during the volley must keep the prize and the captain's absence together.
  if (pay_ > 0) {
    saveNow();
    if (teach_) teach_->done();
  }
}
}  // namespace goldwake
