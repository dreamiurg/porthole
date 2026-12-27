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

int main() {
  trading();
  signAndLimit();
  story();
  corrupt();
}
