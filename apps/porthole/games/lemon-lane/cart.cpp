#include "game.h"

namespace lemon {
namespace {
constexpr Key GO = {80, 132, 72, 22};
constexpr Keys TWO = {Key{56, 131, 44, 22}, {104, 131, 44, 22}};
constexpr Key TOWN = {41, 34, 28, 22};
constexpr Key UP = {80, 108, 56, 22};
constexpr Key LESS = {35, 89, 26}, MORE = {125, 89, 26};
}

const char* Game::cartScreen() const {
  static const char* const N[] = {
    "lemon_gift", "lemon_mix", "lemon_mouse", "lemon_thanks", "lemon_stand", "lemon_shop",
    "lemon_line", "lemon_bill", "lemon_sample", "lemon_taste", "lemon_sweet", "lemon_compare", "lemon_serve"
  };
  return N[comparing_ ? int(Stage::Sweet)+1 : pouring_ ? int(Stage::Sweet)+2 : int(s_.daily.stage)];
}

void Game::openCart() {
  Daily& d = s_.daily;
  if (!d.active) { d.active = 1; dirty_ = urgent_ = true; }
  // Let an outstanding group quote or receipt finish on its original terms.
  if (s_.live.day || (d.stage == Stage::Stand && !hasRest(d)) || d.stage >= Stage::Sample) {
    beginLive();
    return;
  }
  if (d.stage <= Stage::Thanks && dawn(d,today_)) dirty_ = true;
  comparing_ = false;
  show(Page::Cart);
}

void Game::cartPage(Stage stage) {
  s_.daily.stage = stage;
  if (stage == Stage::Stand && !hasRest(s_.daily)) { beginLive(); return; }
  comparing_ = false;
  dirty_ = true;
  show(Page::Cart);
}

void Game::prepareCart() {
  using art::Scene;
  Stage stage = s_.daily.stage;
  if (comparing_ || stage == Stage::Line || stage == Stage::Taste || stage == Stage::Receipt) {
    picture_.prepare(Scene::Buyers);
    oldMask_ = orders().mask;
    movedAt_ = ms_ - 400;
  } else if (stage == Stage::Mouse || stage == Stage::Thanks || stage == Stage::Sweet) {
    picture_.prepare(Scene::Pair);
  } else if (stage != Stage::Shop) picture_.prepare(Scene::Cart);
}

Quote Game::orders() const {
  const Daily& d = s_.daily;
  if (comparing_) return quote(d, tryPrice_, trySweet_, true);
  if (d.stage == Stage::Receipt) return quote(d, d.last.price, d.last.sweet, true);
  if (d.stage == Stage::Taste) return sampleQuote(d.trial);
  return quote(d, d.price, d.sweet);
}

Keys Game::standKeys() const {
  const Daily& d = s_.daily;
  if (closed(d)) return TWO;
  Keys k = maxBuy(d,true) && (!d.cubes || !d.lemons) ? TWO : Keys{GO};
  if (d.town) k[2] = TOWN;
  return k;
}

Keys Game::priceKeys() const {
  const Daily& d = s_.daily;
  const bool sugar = comparing_ ? d.last.cubes : d.cubes;
  Keys k = {price() > 1 ? LESS : Key{}, price() < 6 ? MORE : Key{}};
  if (sugar) k[2] = {56, 132, 40, 22};
  if (!comparing_ && !d.changed) k[3] = UP;
  else if (comparing_ || orders().sold) k[3] = sugar ? Key{102,132,46,22} : GO;
  return k;
}

Keys Game::cartKeys() const {
  const Daily& d = s_.daily;
  if (comparing_) return priceKeys();
  switch (d.stage) {
    case Stage::Gift: return {GO, {80,104,90,28}, d.town ? TOWN : Key{}};
    case Stage::Mix: return {GO, {80,104,90,28}};
    case Stage::Mouse: return {Key{80,124,76,30}};
    case Stage::Stand: return standKeys();
    case Stage::Shop: return {d.qty > 1 ? Key{35,73,26} : Key{},
                              d.qty < maxBuy(d,d.sugarShop) ? Key{125,73,26} : Key{}, {80,109,68,22}};
    case Stage::Line: return priceKeys();
    case Stage::Receipt: return TWO;
    case Stage::Taste: return d.trial ? TWO : Keys{Key{80,132,46,22}};
    default: return {GO};
  }
}

void Game::cartBack() {
  Daily& d = s_.daily;
  if (comparing_ || pouring_) { comparing_ = false; show(Page::Cart); return; }
  switch (d.stage) {
    case Stage::Mix: cartPage(Stage::Gift); break;
    case Stage::Receipt: cartPage(hasRest(d) ? Stage::Line : Stage::Stand); break;
    case Stage::Shop: case Stage::Line: cartPage(Stage::Stand); break;
    case Stage::Taste: d.trial = 0; cartPage(Stage::Sample); break;
    default: exit_ = true; break;
  }
}

void Game::compare() {
  tryPrice_ = s_.daily.last.price;
  trySweet_ = s_.daily.last.sweet;
  comparing_ = true;
  show(Page::Cart);
}

void Game::standAction(int i) {
  Daily& d = s_.daily;
  if (closed(d)) { compare(); return; }
  if (i == 1 && d.lemons) { cartPage(Stage::Line); return; }
  if (!d.cash) {
    d.last = {};
    d.gift = d.lemons = 1;
    cartPage(Stage::Stand);
    return;
  }
  d.sugarShop = i == 2;
  d.qty = maxBuy(d,d.sugarShop);
  cartPage(Stage::Shop);
}

void Game::refreshCart() {
  keys_ = cartKeys();
  frames_.reset();
}

void Game::orderAction(int i) {
  Daily& d = s_.daily;
  if (i == 3) {
    if (lemon::buy(d,d.sugarShop,d.qty)) { urgent_ = true; cartPage(Stage::Stand); }
    return;
  }
  d.qty += i == 1 ? -1 : 1;
  dirty_ = true;
  refreshCart();
}

void Game::priceAction(int i) {
  Daily& d = s_.daily;
  if (i == 4 && comparing_) { cartBack(); return; }
  if (i == 4 && d.changed) {
    if (!sell(d)) return;
    if (teach_) teach_->done();
    urgent_ = true;
    cartPage(Stage::Receipt);
    pouredAt_ = ms_;
    pouring_ = true;
    return;
  }
  oldMask_ = orders().mask;
  movedAt_ = ms_;
  if (i == 3) {
    if (comparing_) trySweet_ = !trySweet_;
    else d.sweet = !d.sweet;
  } else {
    const int p = std::clamp(price() + (i == 1 ? -1 : 1), 1, 6);
    if (comparing_) tryPrice_ = p;
    else d.price = p;
  }
  if (!comparing_) { d.changed = 1; dirty_ = true; }
  refreshCart();
}

void Game::cartAction(int i) {
  Daily& d = s_.daily;
  if (comparing_ || d.stage == Stage::Line) { priceAction(i); return; }
  if (((d.stage == Stage::Gift || d.stage == Stage::Stand) && i == 3) || (d.stage == Stage::Stand && closed(d) && i == 2)) {
    showTown();
    return;
  }
  switch (d.stage) {
    case Stage::Stand: standAction(i); break;
    case Stage::Shop: orderAction(i); break;
    case Stage::Receipt: if (i == 1) compare(); else cartBack(); break;
    default: lesson(i); break;
  }
}

void Game::lesson(int i) {
  Daily& d = s_.daily;
  switch (d.stage) {
    case Stage::Gift: cartPage(Stage::Mix); break;
    case Stage::Mix: d.lemons = 4; cartPage(Stage::Mouse); break;
    case Stage::Mouse: d.cash = 2; urgent_ = true; cartPage(Stage::Thanks); break;
    case Stage::Thanks: beginLive(); break;
    case Stage::Sample: cartPage(Stage::Taste); break;
    case Stage::Taste:
      if (i == 2) { cartPage(Stage::Sweet); break; }
      oldMask_ = orders().mask;
      movedAt_ = ms_;
      d.trial ^= 1;
      gate_.shown(ms_);
      dirty_ = true;
      refreshCart();
      break;
    case Stage::Sweet: d.sampled = 1; cartPage(Stage::Stand); break;
    default: break;
  }
}

uint32_t Game::cartFrame() const {
  return pouring_ ? 11 + pourMs() : std::min<uint32_t>(10, (ms_ - movedAt_)/40);
}
}  // namespace lemon
