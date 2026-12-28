#include "host/check.h"
#include "games/lemon-lane/visitors.h"
#include <stdio.h>

using namespace lemon;
namespace {
int checks;

void firstSales() {
  CHECK(outing(1, 0) == Rush::None);
  CHECK(guest(1, 0, Rush::None, 0).budget == 2);
  for (int day = 1; day <= 4; ++day) {
    const int n = visitors(day, 7, Rush::None);
    for (int i = 0; i < n; ++i) {
      const Guest v = guest(day, 7, Rush::None, i);
      CHECK(v.budget >= (day == 1 ? 2 : 1));
      CHECK(v.order <= (day == 4 ? 1 : 0));
    }
    CHECK(guest(day, 7, Rush::None, n).budget == 0);
  }
}

// Buy up to four lemons per batch. A missed sale can leave a paid cup at closing.
int gain(uint32_t seed, int morning, int team, int evening) {
  const int n = visitors(5, seed, Rush::Match);
  int coins = 0, cups = 0;
  for (int i = 0; i < n; ++i) {
    if (!cups) {
      cups = std::min(4, n - i);
      coins -= cups;
    }
    const Guest v = guest(5, seed, Rush::Match, i);
    const int price = v.crowd == Rush::Match ? team : v.afterMatch ? evening : morning;
    if (willingToPay(v, 0) >= price) { coins += price; --cups; }
  }
  return coins;
}

void match() {
  CHECK(outing(5, 0) == Rush::Match);
  int wins = 0, fixed = 0, adjusted = 0;
  for (unsigned i = 1; i <= 500; ++i) {
    const uint32_t seed = i * 2654435761u;
    int best = 0;
    for (int p = 1; p <= 6; ++p) best = std::max(best, gain(seed, p, p, p));
    const int net = gain(seed, 3, 5, 2);
    wins += net > best;
    fixed += gain(seed, 3, 3, 3);
    adjusted += net;
  }
  CHECK(wins >= 450);
  CHECK(2 * adjusted > 3 * fixed);
  CHECK(guest(15, 1, Rush::Match, 3).budget == 5);
}

void town() {
  CHECK(outing(6, 0) == Rush::School && outing(6, 1) == Rush::Beach && outing(6, 2) == Rush::Picnic);
  for (uint32_t seed = 0; seed < 3; ++seed) {
    const Rush event = outing(6, seed);
    CHECK(guest(6, seed, event, 0).order == 3);
    const Guest v = guest(6, seed, event, 4);
    CHECK(v.crowd == event);
    if (event == Rush::School) CHECK(v.plainOnly && !willingToPay(v, 1));
    if (event == Rush::Beach) CHECK(willingToPay(v, v.order) > v.budget);
    if (event == Rush::Picnic) {
      CHECK(v.packed && !willingToPay(v, 0));
      CHECK(willingToPay(v, v.order) >= 2 && !willingToPay(v, v.order == 1 ? 2 : 1));
    }
  }
  CHECK(guest(10, 0, Rush::Boat, 0).order != 0);
  CHECK(guest(10, 0, Rush::Boat, 1).plainOnly);
}
}  // namespace

int main() {
  firstSales();
  match();
  town();
  printf("test_lemon_visitors: %d checks passed\n", checks);
}
