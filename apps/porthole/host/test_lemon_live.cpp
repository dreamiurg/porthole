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
void oldScores() {
  // Real v3 day-five receipt from the host simulator.
  uint8_t data[] = {
    78,77,69,76,3,0,120,0,0,0,0,0,7,0,0,0,0,0,0,0,
    0,0,2,0,0,0,0,0,237,80,0,0,43,75,194,64,2,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,1,0,1,
    0,2,4,0,0,0,0,0,0,0,0,0,1,0,0,0,143,179,44,181,
    33,0,0,0,22,0,0,0,5,0,1,6,0,0,0,0,0,0,0,0,
    0,0,2,11,1,0,1,0,3,11,0,22,0,0,0,0,135,239,161,132,
  };
  Save s;
  assert(load(s,data,sizeof data));
  assert(s.records.day == 5 && s.records.best == 11 && s.records.firstFive == 33);
  startMorning(s.live);
  seal(s);
  assert(load(s,&s,sizeof s) && s.records.firstFive == 33);
  // A v3 player already on day six still has the opening balance. Day seven has lost it.
  for (int day : {6,7}) {
    data[84] = 33;  // Opening cash
    data[88] = day;
    data[90] = uint8_t(outing(day,0xb52cb38f));
    data[91] = uint8_t(Stop::Poster);
    memset(data+103,0,13);  // No customers or purchases yet
    os::save::seal(data,sizeof data,MAGIC,3);
    assert(load(s,data,sizeof data));
    assert(!s.records.day && s.records.firstFive == (day == 6 ? 33 : -1));
  }
}

void replay() {
  // A v4 simulator receipt with a best day of 12 and 34 coins after five days.
  const uint8_t data[] = {
    78,77,69,76,4,0,128,0,0,0,0,0,7,0,0,0,
    0,0,0,0,0,0,2,0,0,0,0,0,237,80,0,0,
    43,75,194,64,2,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,3,1,0,1,0,2,4,0,
    0,0,0,0,0,0,0,0,1,0,0,141,143,179,44,181,
    34,0,0,0,22,0,0,0,5,0,1,6,0,0,0,0,
    0,0,0,0,0,0,4,11,0,0,1,0,4,8,0,20,
    3,38,183,4,12,0,5,0,34,0,0,0,129,159,161,227,
  };
  Save s;
  assert(load(s,data,sizeof data));
  assert(!s.replaying && s.records.firstFive == 34 && s.records.best == 12);
  for (int net : {9,16,16,8}) {
    startReplay(s);
    assert(s.replaying && s.cart().day == 1 && !s.cart().cash && s.cart().free == 5);
    seal(s);
    assert(load(s,&s,sizeof s) && s.records.day == 5);
    Live& l = s.cart();
    l = morning(5,42);
    l.opening = 22;
    l.income = net;
    l.cash = l.opening+net;
    l.index = remaining(l);
    l.step = Stop::Book;
    const int previous = s.records.firstFive;
    recordDay(s);
    assert(s.previousBest == previous);
    assert(s.records.firstFive == std::max(previous,int(l.cash)));
    assert(s.live.cash == 34 && s.live.step == Stop::Book);
    l.step = Stop::Closed;
    leaveReplay(s);
    seal(s);
    assert(load(s,&s,sizeof s) && !s.replaying && !s.replay.day);
  }
  assert(s.records.best == 16 && s.records.firstFive == 38);
  startReplay(s);
  s.replay = morning(6,42);
  seal(s);
  assert(!load(s,&s,sizeof s));
}

void dayLimit() {
  Save s;
  Live& l = s.live;
  l = morning(UINT16_MAX,42);
  l.step = Stop::Book;
  l.index = remaining(l);
  recordDay(s);
  startMorning(l);
  seal(s);
  assert(load(s,&s,sizeof s) && s.records.day == UINT16_MAX && s.records.best == 0);
}

void scores() {
  Save s;
  Live& l = s.live;
  l = morning(5,42);
  l.income = 25;
  l.bought = 8;
  l.berries = 6;
  l.cash = l.opening + 11;
  l.step = Stop::Offer;
  l.lemons = l.mixed = 1;
  l.index = remaining(l)-1;
  recordDay(s);
  assert(!s.records.day && s.records.firstFive == -1);
  l.price = 6;
  assert(offerCup(l) && !l.sold);
  recordDay(s);
  recordDay(s);
  assert(s.records.day == 5 && s.records.best == 11 && s.records.firstFive == 29);
  startMorning(l);
  l.index = remaining(l);
  l.step = Stop::Book;
  l.cash -= 2;
  l.bought = 2;
  recordDay(s);
  assert(s.records.day == 5 && s.records.best == 11 && s.records.firstFive == 29);
  startMorning(l);
  l.index = remaining(l);
  l.step = Stop::Book;
  l.income = 40;
  l.invested = 24;
  l.projects = yard::SIGN;
  l.cash += 16;
  recordDay(s);
  seal(s);
  assert(load(s,&s,sizeof s));
  assert(s.records.day == 7 && s.records.best == 16 && s.records.firstFive == 29);
  ++s.records.day;
  seal(s);
  assert(!load(s,&s,sizeof s));
}
}  // namespace
int main() {
  oldScores();
  replay();
  dayLimit();
  scores();
  mixes();
  closing();
  rejectDamage();
}
