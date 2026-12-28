#include "game.h"
#include <stdio.h>
#include "day.h"
#include "launcher_icon.h"

namespace lemon {
namespace {
constexpr Page RETURN[] = {Page::Home, Page::Price, Page::Pour, Page::Extra, Page::Sign, Page::Till, Page::Story};
constexpr Key ONE = {80, 132, 64};
constexpr Keys PAIR = {Key{57, 130, 42}, Key{103, 130, 42}};
constexpr Keys ARROWS = {Key{34, 78, 26, 26}, Key{126, 78, 26, 26}};
constexpr int FLOW_MS = 900;
ui::Box box(const Key& k) { return {k.x - k.w / 2, k.y - k.h / 2, k.w, k.h}; }
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }
const char* Game::screenName() const {
  if (page_ == Page::BestDay) return "lemon_best_day";
  if (page_ == Page::FirstFive) return "lemon_first_five";
  if (page_ == Page::Replay) return "lemon_replay";
  if (page_ == Page::Live) return liveScreen();
  if (page_ == Page::Cart) return cartScreen();
  static const char* const N[] = {
    "lemon_home", "lemon_price", "lemon_pour", "lemon_extra", "lemon_sign", "lemon_till",
    "lemon_story", "lemon_how", "lemon_map", "lemon_why", "lemon_build", "lemon_menu",
    "lemon_gear", "lemon_preview", "lemon_berries", "lemon_crate", "lemon_paint", "lemon_square", "lemon_move"
  };
  return N[(int)page_];
}
void Game::debugPrint() {
  if (page_ == Page::Live) {
    const Live& l = s_.cart();
    printf("[lemon day=%d coins=%d lemons=%d cups=%d red=%d blue=%d price=%d guests=%d projects=%d]\n",
           l.day, int(l.cash), l.lemons, l.mixed, l.red, l.blue, l.price, remaining(l), l.projects);
    return;
  }
  if (page_ == Page::Cart) {
    const Daily& d = s_.daily;
    printf("[lemon day=%d coins=%d lemons=%d cubes=%d turns=%d price=%d sweet=%d]\n",
           d.day, int(d.cash), d.lemons, d.cubes, d.turns, price(), sweet());
    return;
  }
  printf("[lemon cash=%d turn=%d gear=%d fruit=%d stamps=%d mark=%d branch=%d]\n",
         (int)s_.cash, s_.turn, (int)s_.gear, s_.berries, s_.stamps, s_.stamp, s_.branch);
}

void Game::enter(const AppEnter& e) {
  board_.enter(e,s_);
  news_ = e.news;
  today_ = os::dayOf(e.nowSec);
  if (s_.head.version < 2) s_.daily.seed = e.nowSec ^ (e.ms * 2654435761u);
  teach_ = e.teach;
  ms_ = e.ms;
  exit_ = dirty_ = urgent_ = fromMenu_ = newStamp_ = false;
  if (e.demo || !teach_ || teach_->due()) show(Page::How);
  else resumeGame();
}
bool Game::startCart() const {
  return s_.daily.active || (s_.step == Step::Home && os::newDay(today_,s_.daily.today));
}
void Game::resumeGame() {
  if (startCart()) openCart();
  else show(RETURN[(int)s_.step]);
}
void Game::leave() { picture_.drop(); }
bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!dirty_ || !allowed) return false;
  seal(s_);
  *data = &s_;
  *len = sizeof s_;
  dirty_ = urgent_ = false;
  return true;
}

Keys Game::layout() const {
  switch (page_) {
    case Page::Live: return liveKeys();
    case Page::Cart: return cartKeys();
    case Page::Home: return {PAIR[0], PAIR[1], {76, 103, 26, 22}, {110, 103, 36, 22}};
    case Page::Map: return {Key{40, 74, 50, 50}, {120, 74, 50, 50}, {80, 125, 52, 36}};
    case Page::Price: case Page::Till: case Page::Sign: return PAIR;
    case Page::Pour: case Page::Extra: case Page::Why: return {ONE};
    case Page::Story: return {Key{49, 82, 58}, {111, 82, 58}};
    case Page::Paint: return {ARROWS[0], ARROWS[1], {53, 121, 48}, {107, 121, 48}};
    case Page::Square: return {Key{41, 76, 40}, {112, 43, 46}};
    case Page::Move: return {ARROWS[0], ARROWS[1], ONE};
    default: return shopKeys();
  }
}
Keys Game::shopKeys() const {
  switch (page_) {
    case Page::Menu: return {Key{51, 65, 56, 36}, {109, 65, 56, 36}, {51, 105, 56, 36}, {109, 105, 56, 36}};
    case Page::Build: case Page::Gear: return {Key{50, 81, 56, 48}, {110, 81, 56, 48}, {80, 124, 78}};
    case Page::FirstFive: return canReplay(s_) ? PAIR : Keys{ONE};
    case Page::Replay: return {Key{80,123,62,24}};
    case Page::BestDay: case Page::Preview: return {ONE};
    case Page::Berries: return {ONE, s_.berries ? Key{80, 101, 88} : Key{}};
    case Page::Crate: return {Key{53, 112, 48}, {107, 112, 48}};
    default: return {};
  }
}

// Keep allocation and decompression off the paint path, including the two-buffer redraw on press.
void Game::prepare() {
  using art::Scene;
  if (page_ == Page::Cart) { prepareCart(); return; }
  static constexpr Scene stores[] = {Scene::Cart, Scene::Cafe, Scene::Press, Scene::Both};
  switch (page_) {
    case Page::Live: prepareLive(); break;
    case Page::Home: picture_.prepare(stores[(int)s_.gear]); break;
    case Page::Preview: picture_.prepare(stores[(int)pick_]); break;
    case Page::Map: picture_.prepare(Scene::Map); break;
    case Page::Price: case Page::Pour: picture_.prepare(crowdScene()); break;
    case Page::Extra: picture_.prepare(readers() ? Scene::Readers : Scene::Pair); break;
    case Page::Square: case Page::Story: picture_.prepare(s_.dogs ? Scene::Dogs : Scene::Picnic); break;
    case Page::Move: picture_.prepare(pets_ ? Scene::Dogs : Scene::Picnic); break;
    default: break;
  }
}

void Game::show(Page p) {
  page_ = p; counts_ = 0;
  gate_.shown(ms_);
  pouring_ = false;
  down_ = 0;
  frames_.reset();
  keys_ = layout();
  prepare();
  if (p == Page::How || p >= Page::Cart) return;
  const Step step = p == Page::Why ? Step::Till : p <= Page::Story ? Step(p) : Step::Home;
  if (s_.step != step) dirty_ = true;
  s_.step = step;
}

int Game::guestX(int i, int n) const {
  if (readers()) return 41 + i*72;
  return n == 2 ? 52+i*56 : 28+i*34;
}
void Game::countCoins(const Input& in) {
  const int n = page_ == Page::Extra ? 2 : crowd(stand(s_)).n;
  for (int i = 0; i < n; ++i) {
    const int x = guestX(i,n);
    if (ui::clicked(in, {x-14,43,28,22})) counts_ ^= 1 << i;
  }
}

void Game::update(uint32_t now, uint32_t ms, const Input& raw) {
  ms_ = ms;
  today_ = os::dayOf(now);
  checkMorning();
  Input in = raw;
  gate_.filter(in, ms);
  down_ = ui::pressingSign(in) ? -1 : 0;
  if (ui::clicked(in, ui::SIGN_CX, ui::SIGN_CY, ui::SIGN_HIT_R)) { goBack(); return; }
  if (page_ == Page::How) {
    if (in.tap) resumeGame();
    return;
  }
  if (pouring_) {
    if (page_ == Page::Cart) {
      if (pourMs() >= 450 * orders().sold + 480) cartPage(Stage::Receipt);
    } else if (ms - pouredAt_ >= FLOW_MS) pour();
    return;
  }
  choose(in);
}
void Game::choose(const Input& in) {
  if (page_ == Page::Price || page_ == Page::Pour || page_ == Page::Extra) countCoins(in);
  int chosen = 0;
  for (int i = 0; i < int(keys_.size()); ++i) {
    if (!keys_[i].w) continue;
    if (ui::pressing(in, box(keys_[i]))) down_ = i + 1;
    if (ui::clicked(in, box(keys_[i]))) chosen = i + 1;
  }
  if (!chosen) return;
  if (page_ == Page::Live) {
    const Stop step = s_.cart().step;
    liveAction(chosen);
    if (page_ == Page::Live && s_.cart().step != step) gate_.shownAt(ms_,in.x,in.y);
  } else if (page_ == Page::Cart) cartAction(chosen);
  else if (onBoard()) boardAction(chosen);
  else act(chosen);
}

void Game::goBack() {
  if (onBoard()) { show(page_ == Page::Replay ? Page::FirstFive : Page::Live); return; }
  if (page_ == Page::Live) { liveBack(); return; }
  if (page_ == Page::Cart) { cartBack(); return; }
  if (page_ == Page::How || page_ == Page::Home) { exit_ = true; return; }
  if (page_ == Page::Paint) { show(fromMenu_ ? Page::Menu : Page::Home); return; }
  if (page_ == Page::Preview) { show(shop() ? Page::Gear : Page::Build); return; }
  backOne();
}
void Game::backOne() {
  switch (page_) {
    case Page::Price: show(Page::Map); break;
    case Page::Pour: show(Page::Price); break;
    case Page::Extra: case Page::Sign: show(Page::Pour); break;
    case Page::Why: show(Page::Till); break;
    case Page::Story: case Page::Move: show(Page::Square); break;
    case Page::Crate: show(Page::Berries); break;
    case Page::Square: case Page::Gear: case Page::Berries: show(Page::Menu); break;
    default: show(Page::Home); break;
  }
}

void Game::finish(bool post) {
  if (!settle(s_, post)) return;
  dirty_ = urgent_ = true;
  if (teach_) teach_->done();
  show(Page::Till);
}
void Game::pour() {
  if (page_ == Page::Pour && crowd(stand(s_)).more) show(Page::Extra);
  else if (sale(stand(s_), false).offer) show(Page::Sign);
  else finish(false);
}
void Game::act(int i) {
  switch (page_) {
    case Page::Home:
      if (i == 4) { openCart(); break; }
      if (i == 3) paint(0);
      else show(i == 1 ? menu() : Page::Map);
      break;
    case Page::Story: story(i); break;
    case Page::Paint: paint(i); break;
    case Page::Square: case Page::Move: explore(i); break;
    case Page::Build: case Page::Menu: case Page::Gear: goShop(i); break;
    case Page::Preview: case Page::Berries: case Page::Crate: buy(i); break;
    default: serve(i); break;
  }
}
void Game::serve(int i) {
  switch (page_) {
    case Page::Map: s_.place = Place(i - 1); show(Page::Price); break;
    case Page::Price: s_.price = i + 1; show(Page::Pour); break;
    case Page::Extra: case Page::Pour:
      if (page_ == Page::Extra && !sale(stand(s_), false).more) pour();
      else { pouring_ = true; pouredAt_ = ms_; frames_.reset(); }
      break;
    case Page::Sign: finish(i == 2); break;
    case Page::Till: show(i == 1 ? Page::Why : !shop() && s_.cash >= SHOP ? Page::Build : Page::Home); break;
    case Page::Why: show(Page::Home); break;
    default: break;
  }
}

void Game::preview(Gear gear) {
  if (s_.gear == Gear::Both) { show(Page::Menu); return; }
  pick_ = gear;
  show(Page::Preview);
}
void Game::goShop(int i) {
  switch (page_) {
    case Page::Menu:
      if (i == 3) paint(0);
      else show(i == 1 ? Page::Gear : i == 2 ? Page::Berries : Page::Square);
      break;
    case Page::Build: case Page::Gear:
      if (i == 3 && !shop()) show(s_.cash < SHOP ? Page::Map : Page::Home);
      else preview(Gear(i));
      break;
    default: break;
  }
}
void Game::buy(int i) {
  switch (page_) {
    case Page::Preview:
      if (fit(s_, pick_)) { dirty_ = urgent_ = true; show(Page::Home); }
      else show(Page::Map);
      break;
    case Page::Berries:
      if (i == 2) { s_.special ^= 1; dirty_ = true; show(page_); }
      else show(canStock() ? Page::Crate : s_.cash < 2 ? Page::Map : Page::Menu);
      break;
    case Page::Crate:
      if (i == 2 && restock(s_)) { dirty_ = urgent_ = true; show(Page::Home); }
      else show(Page::Berries);
      break;
    default: break;
  }
}

void Game::paint(int i) {
  if (!i) {
    fromMenu_ = page_ == Page::Menu;
    stamp_ = s_.stamp;
    tint_ = s_.tint;
    show(Page::Paint);
    return;
  }
  if (i == 4) {
    s_.stamp = stamp_;
    s_.tint = tint_;
    dirty_ = urgent_ = true;
    show(Page::Home);
    return;
  } else if (i == 3) tint_ = (tint_ + 1) % 3;
  else do { stamp_ = (stamp_ + (i == 1 ? STAMPS - 1 : 1)) % STAMPS; } while (!(s_.stamps & (1 << stamp_)));
  frames_.reset();
}
void Game::explore(int i) {
  if (page_ == Page::Square) {
    if (i == 2) { s_.branch = 0; show(Page::Story); }
    else { pets_ = s_.dogs; show(Page::Move); }
  } else if (i == 3) {
    s_.dogs = pets_;
    dirty_ = true;
    show(Page::Square);
  } else { pets_ = !pets_; show(Page::Move); }
}
void Game::story(int i) {
  if (s_.branch >= 3) {
    if (i == 2) s_.stamp = award(s_);
    dirty_ = true;
    show(i == 1 ? Page::Square : Page::Home);
    return;
  }
  s_.branch = 2 * s_.branch + i;
  if (s_.branch >= 3) {
    const int bit = 1 << award(s_);
    newStamp_ = !(s_.stamps & bit);
    s_.stamps |= bit;
    urgent_ = true;
  }
  dirty_ = true;
  show(Page::Story);
}
}  // namespace lemon
