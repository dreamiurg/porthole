// A sale, its receipt and a purchase must never run twice on wake.
#include "host/check.h"
#include "games/lemon-lane/save.h"
using namespace lemon;

static Save reload(Save s) {
  seal(s);
  Save out;
  assert(load(out, &s, sizeof s));
  return out;
}

static void trading() {
  Save s;
  s.step = Step::Pour;
  for (int i = 0; i < 3; ++i) {
    assert(settle(s, false));
    s = reload(s);
    assert(s.cash == (i + 1) * 4 && s.step == Step::Till);
    assert(!settle(s, true));
    assert(receipt(s).cash == i * 4);
    assert(fit(s, Gear::Table) == false);
    s.step = Step::Pour;
  }
  s.step = Step::Home;
  assert(fit(s, Gear::Table) && s.cash == 0);
  assert(!restock(s) && !fit(s, Gear::Both));
  assert(fit(s, Gear::Press) && s.cash == 0);
  s.cash = 20;
  assert(fit(s, Gear::Both) && s.cash == 4);
  assert(!fit(s, Gear::Press) && s.gear == Gear::Both);
  assert(restock(s) && s.cash == 2);
  s.step = Step::Sign;
  s = reload(s);
  assert(settle(s, true));
  s = reload(s);
  assert(s.cash == 8 && s.berries == 1);
  const auto before = receipt(s);
  assert(before.berries == 2 && before.cash == 2 && sale(before, true).profit == 5);
}

static void signAndLimit() {
  Save s;
  s.gear = Gear::Table;
  s.step = Step::Sign;
  s.turn = 3;
  s.price = 3;
  assert(settle(s, true));
  s = reload(s);
  assert(s.posted && s.cash == 0 && s.gain == 0);  // One buyer covers the cup and the sign.
  s.step = Step::Pour;
  s.price = 2;
  s.cash = MAX_CASH - 1;
  s.turn = 5;
  assert(settle(s, false));
  s = reload(s);
  assert(s.turn == 0 && s.cash == MAX_CASH && s.gain == 1);
  assert(receipt(s).cash == MAX_CASH - 1 && receipt(s).turn == 5);
  s.step = Step::Pour;
  assert(settle(s, false));
  assert(reload(s).gain == 0 && receipt(s).cash == MAX_CASH);
  s.gain = 5;  // Four sales could not supply five coins.
  seal(s);
  Save out;
  assert(!load(out, &s, sizeof s));
}

static void story() {
  Save s, out;
  s.gear = Gear::Table;
  s.step = Step::Story;
  s.dogs = 1;
  s.branch = 6;
  seal(s);
  assert(!load(out, &s, sizeof s));
  s.stamps |= 1 << 10;
  assert(award(reload(s)) == 10);
  s.branch = 255;
  seal(s);
  assert(!load(out, &s, sizeof s));
}

static void corrupt() {
  Save s, out;
  s.stamp = 11;
  seal(s);
  assert(!load(out, &s, sizeof s));
  s.stamp = 7;
  seal(s);
  assert(!load(out, &s, sizeof s));
  s.stamp = 0;
  s.step = Step::Sign;
  seal(s);
  assert(!load(out, &s, sizeof s));
  s.step = Step::Home;
  seal(s);
  s.cash = 12;
  assert(!load(out, &s, sizeof s));
  s.gear = Gear(255);
  seal(s);
  assert(!load(out, &s, sizeof s));
  s.gear = Gear::None;
  assert(!fit(s, Gear(255)) && s.cash == 12);
  s.cash = MAX_CASH + 1;
  seal(s);
  assert(!load(out, &s, sizeof s));
}

static void migrate() {
  // Shipped v1 bytes. A press and table, a complete stamp book, and the last dog story.
  uint8_t bytes[32] = {0,0,0,0,0,0,0,0, 64,0,0,0, 255,7,3,5, 4,1,1,10, 2,1,3,0, 6,0,0,0};
  Save s;
  os::save::seal(bytes, sizeof bytes, 0x4C454D4E, 1);
  assert(load(s, bytes, sizeof bytes));
  assert(s.cash == 64 && s.gear == Gear::Both && s.stamps == 2047 && s.stamp == 10 && s.tint == 2);
  assert(s.daily.active && s.daily.town && s.daily.stage == Stage::Gift);
  bytes[23] = 6;  // Closing the app during a story must reopen the story.
  os::save::seal(bytes, sizeof bytes, 0x4C454D4E, 1);
  assert(load(s, bytes, sizeof bytes));
  s = reload(s);
  assert(s.head.version == 5 && !s.daily.active && s.daily.town && s.step == Step::Story && award(s) == 10);
  os::save::seal(bytes, sizeof bytes, MAGIC, 2);
  assert(!load(s, bytes, sizeof bytes));
}

static Daily resume(const Daily& d) { return reload(Save{.daily = d}).daily; }

static void firstDay() {
  Daily d;
  assert(d.active && !d.town && d.lemons == 5 && !maxBuy(d, false));
  assert(dawn(d, 50) && !dawn(d, 50));
  d.stage = Stage::Mouse;
  d.lemons = 4;
  assert(dawn(d, 200) && resume(d).stage == Stage::Mouse);
  d.stage = Stage::Line;
  d.cash = 2;
  assert(!sell(d));
  d.changed = 1;
  d.price = 6;
  assert(!sell(d));
  assert(quote(d, 3, false).mask == 14 && quote(d, 4, false).mask == 8);
  d.price = 2;
  assert(sell(d));
  d = resume(d);
  assert(d.stage == Stage::Receipt && !sell(d) && d.cash == 10 && closed(d));
  assert(!dawn(d, 49) && quote(d, 3, false, true).net == 9);
  d.stage = Stage::Stand;
  assert(dawn(d, 49) && d.day == 2 && d.cash == 10 && !d.lemons && !hasBill(d));
}

static Daily practice() {
  Daily d{.today = 1, .seed = 601, .cash = 10, .stage = Stage::Shop, .day = 2, .lemons = 0,
          .changed = 1, .qty = 1, .demo = 0};
  assert(!maxBuy(d, true) && !buy(d, false, 5));
  assert(dawn(d, 2));
  d = resume(d);
  assert(d.stage == Stage::Shop && d.qty == 1 && d.cash == 10);
  for (int i = 0; i < 4; ++i) {
    d.stage = Stage::Shop;
    assert(buy(d, false, 1) && !buy(d, false, 1));
    d.stage = Stage::Line;
    d.price = i == 0 ? 2 : 1;
    assert(sell(d));
    d.stage = Stage::Stand;
  }
  assert(closed(d) && !maxBuy(d, false) && d.won == 1);
  return resume(d);
}

static void sugarLesson() {
  Daily d = practice();
  assert(dawn(d, 3) && d.day == 2 && !d.turns && d.won == 1);
  d.stage = Stage::Shop;
  assert(buy(d, false, 4));
  d.price = 3;
  d.stage = Stage::Line;
  assert(sell(d) && d.won == 2);
  assert(!dawn(d, 3));
  d.stage = Stage::Stand;
  const int cash = d.cash, lemons = d.lemons;
  assert(lemons && dawn(d, 30) && d.stage == Stage::Sample && d.day == 3);
  d.stage = Stage::Taste;
  d.trial = 1;
  assert(dawn(d, 31) && resume(d).trial && !maxBuy(d, true));
  assert(sampleQuote(false).mask == 14 && sampleQuote(true).mask == 15);
  d.sampled = 1;
  d.stage = Stage::Stand;
  assert(!dawn(d, 31) && dawn(d, 32) && d.day == 4);
  assert(d.cash == cash && d.lemons == lemons && d.cubes == 0);
}

static Daily sugarShop() {
  Daily d{.cash = 2, .stage = Stage::Shop, .day = 4, .lemons = 0, .changed = 1};
  assert(maxBuy(d, true) == 1);  // Save one coin for fruit.
  d.cash = 18;
  assert(buy(d, false, 4));
  d.stage = Stage::Shop;
  assert(buy(d, true, 4) && d.sweet && d.cash == 10);
  assert(quote(d, 3, false).net == 6 && quote(d, 3, true).net == 4);
  assert(quote(d, 4, false).net == 3 && quote(d, 4, true).net == 6);
  return d;
}

static void sweetCups() {
  Daily d = sugarShop();
  d.stage = Stage::Line;
  d.price = 1;
  assert(sell(d));
  d = resume(d);
  assert(hasRest(d) && d.cash == 11 && d.lemons == 3 && d.cubes == 3 && !d.turns);
  assert(quote(d, 1, true, true).net == -1 && quote(d, 1, true).mask == 14);
  d.stage = Stage::Line;
  assert(!sell(d) && !maxBuy(d, false));
  d.price = 3;
  d.changed = 1;
  assert(sell(d));
  d = resume(d);
  assert(d.cash == 20 && !d.lemons && !d.cubes && d.turns == 1 && !d.sweet);
  assert(quote(d, 3, true, true).sold == 3 && !sell(d));
  assert(dawn(d, 500) && !d.turns && d.day == 4 && d.cash == 20);
}

static void overnight() {
  Daily d = sugarShop();
  assert(dawn(d, 79) && quote(d, 3, false).mask == 14);
  d.stage = Stage::Line;
  d.price = 1;
  assert(sell(d) && hasRest(d));
  d.stage = Stage::Stand;
  assert(dawn(d, 80));
  d = resume(d);
  assert(quote(d, 1, true).mask == 14 && quote(d, 1, true, true).sold == 1);
  d.stage = Stage::Line;
  assert(!sell(d));
  d.changed = 1;  // Deliberately return to the low price. Do not serve Mouse twice.
  assert(sell(d) && d.turns == 1 && !hasRest(d) && d.cash == 14);
  d = resume(d);
  assert(quote(d, 1, true, true).sold == 3);
  d.stage = Stage::Shop;
  assert(buy(d, false, 4));
  d.stage = Stage::Shop;
  assert(buy(d, true, 4));
  assert(quote(d, 1, true).stop);
  const int mask = quote(d, 3, false).mask;
  assert(dawn(d, 81) && quote(d, 3, false).mask == mask);
}

static void badCart() {
  Save s, out;
  Daily& d = s.daily;
  d.price = 0;
  seal(s);
  assert(!load(out, &s, sizeof s));
  d = {.cash = 2, .stage = Stage::Shop, .day = 2, .lemons = 0, .qty = 3};
  seal(s);
  assert(!load(out, &s, sizeof s));
  d = {.cash = 2, .stage = Stage::Line, .lemons = 4, .changed = 1};
  assert(sell(d));
  ++d.last.cash;
  seal(s);
  assert(!load(out, &s, sizeof s));
  d.last = {};
  seal(s);
  assert(!load(out, &s, sizeof s));
  d.stage = Stage::Stand;
  seal(s);
  assert(!load(out, &s, sizeof s));  // A closed stand also offers a replay.
}

int main() {
  trading();
  signAndLimit();
  story();
  corrupt();
  migrate();
  firstDay();
  sugarLesson();
  sweetCups();
  overnight();
  badCart();
}
