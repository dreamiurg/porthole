#include "host/check.h"
#include "games/lemon-lane/market.h"
#include <algorithm>
#include <initializer_list>
#include <stdio.h>

using namespace lemon;
namespace {
int checks;

void cartAndShop() {
  Stand s{.cash = 8};
  CHECK(sale(s, false).profit == 4);
  s.price = 3;
  CHECK(sale(s, false).profit == 2);
  s.place = Place::Pier;
  CHECK(sale(s, false).profit == 6);
  s.price = 2;
  CHECK(sale(s, false).end == 12);
  s.gear = Gear::Table;
  CHECK(crowd(s).more == 2 && sale(s, false).more == 0);  // Sold out before the ferry.
  s.turn = 1;
  s.price = 3;
  CHECK(sale(s, false).more == 1);  // Only one ferry passenger can pay three.
  s.price = 2;
  s.gear = Gear::Press;
  CHECK(sale(s, false).count == 6);
  s.place = Place::Park;
  CHECK(sale(s, false).count == 2);
  s.gear = Gear::Table;
  CHECK(sale(s, false).count == 4);
}

void prepaidBerries() {
  Stand s{.cash = 6, .berries = 2, .gear = Gear::Table, .special = true};
  const Bill b = sale(s, false);
  CHECK(b.used == 1 && b.sales == 10 && b.profit == 5 && b.end == 12);
  CHECK(s.cash == 6 && s.berries == 2);  // A preview spends nothing.
  s.place = Place::Park;
  s.turn = 2;
  CHECK(crowd(s).front[1] == 4);  // First friend with two coins.
  s.turn = 1;
  CHECK(crowd(s).front[0] == 4);  // Both have three coins.
}

void signs() {
  Stand s{.price = 3, .gear = Gear::Table};
  const Bill good = sale(s, true);
  CHECK(good.offer && good.room == 3 && good.added == 2 && good.profit == 4);
  s.turn = 1;
  const Bill bad = sale(s, true);
  CHECK(bad.offer && bad.fee == 2 && bad.added == 0 && bad.profit == 2);
  s.turn = 2;
  const Bill last = sale(s, true);
  CHECK(last.room == 1 && last.added == 1 && last.profit == sale(s, false).profit);
}

void checkShift(const Stand& s) {
  const Crowd c = crowd(s);
  const Bill plain = sale(s, false), sign = sale(s, true);
  CHECK(plain.count > 0 && plain.count - plain.more <= c.n && plain.more <= c.more);
  CHECK(plain.room == c.capacity - plain.count && plain.room >= 0);
  CHECK(plain.used == (s.gear != Gear::None && s.special && s.berries > 0));
  CHECK(plain.offer == (s.gear != Gear::None && plain.room > 0 && plain.end >= 2));
  CHECK(plain.fee == 0 && plain.added == 0);
  CHECK(sign.fee == (plain.offer ? 2 : 0));
  const int willing = (c.signGuests[0] >= s.price) + (c.signGuests[1] >= s.price);
  CHECK(sign.added == (plain.offer ? std::min(plain.room, willing) : 0));
  CHECK(sign.count == plain.count + sign.added);
  CHECK(sign.count <= c.capacity && sign.used == plain.used && sign.more == plain.more);
  for (const Bill& b : {plain, sign}) {
    CHECK(b.sales == (b.count - b.used) * s.price + 4 * b.used);
    CHECK(b.profit == b.sales - b.count - b.used - b.fee);
    CHECK(b.end == s.cash + b.profit + b.used && b.end >= 0);
  }
}
}  // namespace

int main() {
  cartAndShop();
  prepaidBerries();
  signs();
  for (Place place : {Place::School, Place::Pier, Place::Park})
    for (Gear gear : {Gear::None, Gear::Table, Gear::Press, Gear::Both})
      for (int turn = 0; turn < 6; ++turn)
        for (int price : {2, 3})
          for (int berries : {0, 1, 2, 6})
            for (bool special : {false, true})
              checkShift({0, turn, berries, price, place, gear, special});
  printf("test_lemon_market: %d checks passed\n", checks);
}
