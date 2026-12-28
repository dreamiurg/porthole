// Make the same offers after a reboot. A refused drink stays on the counter until closing.
#include "host/check.h"
#include "games/lemon-lane/save.h"

namespace {
using namespace lemon;
Live reload(Live l) {
  Save s{.live=l}, loaded;
  seal(s);
  assert(load(loaded,&s,sizeof s));
  return loaded.live;
}
Live morning(int day, int seed) {
  Live l{.seed=uint32_t(seed),.cash=18,.opening=18,.day=uint16_t(day)};
  l.event = outing(day,seed);
  return l;
}
void order(Live& l, int fruit, int n) {
  l.step = Stop::Buy;
  l.fruit = fruit;
  l.qty = n;
  assert(pay(l));
  assert(!pay(l));
}
void mixes() {
  Live l = morning(6,0);
  order(l,0,6);
  l.mixed = 2;
  order(l,1,1);
  order(l,2,1);
  l.price = 1;
  assert(offerCup(l));
  l = reload(l);
  assert(l.sold && l.lastMix == 3 && l.lastCost == 3 && !l.mix);
  assert(l.cash == 11 && l.lemons == 5 && !l.red && !l.blue && l.mixed == 1);
  assert(!offerCup(l));
  assert(!capacity(l,0));
  startMorning(l);
  assert(l.day == 7 && l.step == Stop::Projects && l.cash == 11 && l.lemons == 5);
}
void closing() {
  Live l = morning(2,92);
  order(l,0,4);
  l.mixed = 3;
  l.price = 6;
  for (int i = 0; i < 8; ++i) {
    l.step = Stop::Offer;
    assert(offerCup(l) && !l.sold);
    l = reload(l);
    assert(l.cash == 14 && l.lemons == (i < 7 ? 4 : 1));
  }
  assert(!l.mixed && l.waste == 3 && finished(l));
  l.step = Stop::Waste;
  l = reload(l);
  startMorning(l);
  assert(l.lemons == 1 && !l.waste && l.opening == 14 && l.step == Stop::Sample);
}

void rejectDamage() {
  Live l = morning(5,42);
  l.step = Stop::Reply;
  assert(!validLive(l));
  l.step = Stop::Offer;
  l.mixed = l.lemons = 2;
  assert(validLive(l));
  l.index = 80;
  assert(!validLive(l));
  l.index = 0;
  l.event = Rush::Boat;
  assert(!validLive(l));
  l = morning(15,3);
  l.step = Stop::Read;
  assert(!validLive(l));
  l.projects = yard::BOOKS | yard::BENCH;
  assert(validLive(l));
  ++l.cash;
  assert(!validLive(l));
}
}  // namespace
int main() {
  mixes();
  closing();
  rejectDamage();
}
