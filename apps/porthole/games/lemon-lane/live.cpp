#include "game.h"

namespace lemon {
namespace {
constexpr Key NEXT = {80,130,68,22};
constexpr Key TROPHY = {118,32,24,24};
constexpr Key TOWN = {41,34,28,22};

Keys batchKeys(const Live& l) {
  const int limit = l.step == Stop::Buy ? capacity(l,l.fruit) : mixLimit(l);
  return {l.qty > 1 ? Key{35,74,26} : Key{},l.qty < limit ? Key{125,74,26} : Key{},NEXT};
}

void bringCart(Live& l, const Daily& d) {
  l.day = d.day;
  l.seed = d.seed;
  l.price = d.price;
  l.opening = l.cash = d.cash;
  l.lemons = d.lemons;
  l.red = d.cubes;
  l.mix = d.sweet;
  l.free = d.day == 1 ? l.lemons : d.gift;
  if (closed(d)) {
    // V2 kept the final sale, not a whole day of receipts.
    l.opening = d.last.cash;
    l.income = d.cash - d.last.cash;
    l.index = visitors(l.day,l.seed,l.event);
    l.step = Stop::Closed;
  } else if (d.day == 1) {
    l.index = 5 - d.lemons;
    l.income = std::min<int>(d.cash,6*l.index);
    l.opening -= l.income;
    l.mixed = d.lemons;
    l.step = Stop::Offer;
  } else if (d.day == 3 && !d.sampled) l.step = Stop::Sample;
}
}  // namespace

void Game::checkMorning() {
  if (page_ == Page::Cart && s_.daily.stage <= Stage::Thanks && dawn(s_.daily,today_))
    cartPage(s_.daily.stage);
}
void Game::beginLive() {
  if (!s_.cart().day) {
    bringCart(s_.cart(),s_.daily);
    dirty_ = urgent_ = true;
  }
  show(Page::Live);
}
void Game::livePage(Stop step) {
  s_.cart().step = step;
  dirty_ = urgent_ = true;
  show(Page::Live);
}
void Game::openMarket() { livePage(Stop::Poster); }
void Game::showTown() {
  s_.daily.active = 0;
  s_.daily.town = 1;
  s_.daily.today = today_;  // Remember Town on reentry, even if the cart closed on another date.
  dirty_ = urgent_ = true;
  show(Page::Home);
}
void Game::prepareLive() {
  using art::Scene;
  const Stop step = s_.cart().step;
  movedAt_ = ms_;
  if (step >= Stop::Projects) picture_.prepare(projectScene());
  else if (step == Stop::Offer || step == Stop::Reply) picture_.prepare(Scene::Buyers);
  else if (step == Stop::Sample || step == Stop::Taste) picture_.prepare(Scene::Pair);
  else if (step == Stop::Poster) picture_.prepare(Scene::Map);
  else if (step == Stop::Stand || step == Stop::Closed) picture_.prepare(Scene::Cart);
}
const char* Game::liveScreen() const {
  static const char* const names[] = {
    "lemon_counter","lemon_fruit","lemon_make","lemon_offer","lemon_reply","lemon_waste",
    "lemon_ledger","lemon_closed","lemon_berry","lemon_try","lemon_event"
  };
  const Stop step = s_.cart().step;
  if (s_.replaying && step == Stop::Closed) return "lemon_replay_result";
  return step >= Stop::Projects ? projectScreen() : names[int(step)];
}
static Keys receiptKeys(const Live& l, bool replaying) {
  if (replaying && l.day == 5 && l.step == Stop::Book) return {NEXT,Key{},Key{},TROPHY};
  const bool town = !replaying && l.step == Stop::Closed;
  return {Key{55,129,46,22},{105,129,46,22},town ? TOWN : Key{},TROPHY};
}
Keys Game::liveKeys() const {
  const Live& l = s_.cart();
  if (l.step >= Stop::Projects) return projectKeys();
  if (l.step == Stop::Offer || l.step == Stop::Reply) return offerKeys();
  if (l.step == Stop::Stand) {
    Keys keys = {NEXT,Key{},Key{},TROPHY};
    // Keep Make under the same finger after a refill. Restocking is a separate tap.
    if (l.lemons && l.lemons < remaining(l) && capacity(l,0)) keys[1] = {80,104,56,22};
    if (!s_.replaying && s_.daily.town) keys[2] = TOWN;
    return keys;
  }
  if (l.step == Stop::Make || l.step == Stop::Buy) return batchKeys(l);
  if (l.step == Stop::Book || l.step == Stop::Closed) return receiptKeys(l,s_.replaying);
  return {NEXT};
}

void Game::buyFruit(int fruit) {
  Live& l = s_.cart();
  const int cap = capacity(l,fruit);
  if (!cap) return;
  l.fruit = fruit;
  l.qty = std::min({cap,remaining(l),l.day >= 5 && fruit ? 2 : 4});
  livePage(Stop::Buy);
}
void Game::standChoice(int i) {
  Live& l = s_.cart();
  if (!l.lemons && !l.cash) {
    l.lemons = l.free = 1;
    livePage(Stop::Stand);
  } else if (!l.lemons || i == 2) buyFruit(0);
  else {
    l.qty = mixLimit(l);
    livePage(Stop::Make);
  }
}
void Game::setQuantity(int i) {
  Live& l = s_.cart();
  if (i != 3) {
    l.qty += i == 1 ? -1 : 1;
    dirty_ = true;
    keys_ = liveKeys();
    frames_.reset();
  } else if (l.step == Stop::Make) {
    l.mixed = l.qty;
    livePage(Stop::Offer);
  } else if (pay(l)) livePage(l.step);
}

void Game::offerAction(int i) {
  Live& l = s_.cart();
  if (i == 5) {
    if (!offerCup(l)) return;
    recordDay(s_);
    if (!s_.replaying && teach_ && l.sold) teach_->done();
    livePage(Stop::Reply);
    return;
  }
  if (i <= 2) l.price = std::clamp(l.price + (i == 1 ? -1 : 1),1,6);
  else if (canMix(l,l.mix ^ (i-2))) l.mix ^= i-2;
  else { buyFruit(i-2); return; }
  dirty_ = true;
  keys_ = liveKeys();
  frames_.reset();
}

namespace {
Stop afterReply(const Live& l) {
  if (finished(l)) return l.waste ? Stop::Waste : Stop::Book;
  return l.mixed ? Stop::Offer : Stop::Stand;
}
}  // namespace

bool Game::newReplay() const {
  return news_ && news_->isNew("replay") && canReplay(s_);
}

void Game::openScores(bool five) {
  five = five || newReplay();
  if (news_) {
    news_->seen("scores");
    if (five && canReplay(s_)) news_->seen("replay");
  }
  show(five ? Page::FirstFive : Page::BestDay);
}

void Game::boardAction(int i) {
  if (page_ == Page::BestDay) openScores(true);
  else if (page_ == Page::FirstFive && i == 1) show(Page::BestDay);
  else if (page_ == Page::FirstFive && !s_.replay.day) show(Page::Replay);
  else {
    startReplay(s_);
    livePage(s_.cart().step);
  }
}

void Game::returnToCart(Page page) {
  leaveReplay(s_);
  // My cart goes to the stall. My coins there still opens the original receipt.
  if (page == Page::Live && s_.live.step == Stop::Book) s_.live.step = Stop::Closed;
  dirty_ = urgent_ = true;
  show(page);
}

void Game::counterAction(int i) {
  Live& l = s_.cart();
  if (i == 4) openScores(s_.replay.day || (l.day == 5 && completed(l)));
  else if (i == 3) showTown();
  else if (l.step == Stop::Stand) standChoice(i);
  else if (s_.replaying && l.step == Stop::Closed) returnToCart(i == 1 ? Page::Live : Page::Replay);
  else if (s_.replaying && l.day == 5) livePage(Stop::Closed);
  else if (s_.replaying && i == 1) returnToCart(Page::FirstFive);
  else if (i == 1) livePage(l.step == Stop::Book ? Stop::Closed : Stop::Book);
  else {
    startMorning(l);
    livePage(l.step);
  }
}

void Game::liveAction(int i) {
  Live& l = s_.cart();
  switch (l.step) {
    case Stop::Make: case Stop::Buy: setQuantity(i); break;
    case Stop::Offer: offerAction(i); break;
    case Stop::Reply: livePage(afterReply(l)); break;
    case Stop::Waste: livePage(Stop::Book); break;
    case Stop::Stand: case Stop::Book: case Stop::Closed: counterAction(i); break;
    case Stop::Sample: livePage(Stop::Taste); break;
    case Stop::Taste: case Stop::Poster: livePage(Stop::Stand); break;
    default: projectAction(i); break;
  }
}

bool Game::liveHome() const {
  const Stop step = s_.cart().step;
  return step == Stop::Stand || step == Stop::Closed || step == Stop::Book ||
         step == Stop::Reply || step == Stop::Offer ||
         step == Stop::Waste || step == Stop::Sample || step == Stop::Poster || step == Stop::Projects;
}
void Game::liveBack() {
  const Live& l = s_.cart();
  if (s_.replaying && liveHome()) returnToCart(Page::FirstFive);
  else if (liveHome()) exit_ = true;
  else if (l.step >= Stop::Projects) projectBack();
  else if (l.step == Stop::Taste) livePage(Stop::Sample);
  else livePage(l.mixed ? Stop::Offer : Stop::Stand);
}
}  // namespace lemon
