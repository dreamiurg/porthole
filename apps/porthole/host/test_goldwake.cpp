#include "host/check.h"
#include "games/goldwake/save.h"
#include <limits>
using namespace goldwake;

static Voyage reload(Voyage v) {
  seal(v);
  Voyage out;
  assert(load(out, &v, sizeof v));
  return out;
}

static void cargo() {
  Voyage v;
  assert(!v.buy(Sails) && !v.book(Bay, Beacon));
  v.accept(Bay);
  v.accept(Beacon);
  v.accept(Skull);
  v.visit(Bottle);
  v.visit(Falls);
  assert(v.book(Mill, Beacon));
  assert(!v.book(Pearl, Skull));  // One hold.
  v.visit(Temple);
  assert(v.buy(Hold) && !v.buy(Hold) && v.coins == 1);
  assert(!v.book(Mill, Dock));  // Already carrying bananas.
  Job choices[2];
  assert(v.offers(Bay, choices) && choices[0].to != Beacon && choices[1].to != Beacon);
  assert(v.book(Pearl, Skull));
  Job jobs[6];
  assert(v.jobs(jobs) == 6 && jobs[2].to == Nothing && jobs[3].to == Plum);
  v = reload(v);
  assert(v.visit(Beacon) == 5 + 7 + 5);  // Pie, water and bananas arrive together.
  assert(v.jobs(jobs) == 3 && jobs[2].to == Skull);
  assert(v.visit(Beacon) == 0 && !v.story(Beacon));
  assert(reload(v).visit(Skull) == 5);
}

static void treasure() {
  Voyage v;
  assert(v.visit(Chest) == 0 && !v.visible(Chest));
  v.visit(Bottle);
  assert(!v.visible(Bottle) && !v.visible(Chest));
  v.visit(Wreck);
  assert(v.visible(Chest) && v.visit(Chest) == 8);
  assert(v.visit(Temple) == 10);
  assert(v.buy(Turtle) && v.buy(Spark) && v.coins == 2);
  v = reload(v);
  assert(v.visit(Temple) == 0 && v.visit(Chest) == 0 && v.coins == 2);
  for (int i = 0; i < 3; ++i) {
    assert(!v.visible(Shell1 + i));
    v.visit(Peak + i);
    assert(v.visible(Shell1 + i));
    v.visit(Shell1 + i);
    assert(!v.visible(Shell1 + i));
  }
  assert(reload(v).pearls == 7 && v.discoveries == 31);
}

static void duel() {
  Voyage v;
  v.accept(Skull);
  Duel first(Plum);
  assert(!first.hit(v) && first.left == 1);
  assert(first.hit(v) == 5 && !first.hit(v));
  v = reload(v);
  v.visit(Bay);
  assert(!v.visible(Plum) && !Duel(Plum).hit(v));
  Job jobs[6];
  assert(v.jobs(jobs) == 1 && jobs[0].to == Storm);
  assert(v.buy(Cannon) && v.coins == 0);
  Duel next(Storm);
  assert(!next.hit(v) && next.left == 1 && next.hit(v) == 6);
  assert(v.visible(Plum) && !v.visible(Storm) && v.flags == 5);
  assert(v.jobs(jobs) == 1 && jobs[0].to == Skull);
  assert(v.accept(Skull) == 6 && !v.accept(Skull) && !v.visible(Storm));
  v.accept(Bay);
  assert(v.visit(Beacon) == 5 && v.visible(Storm));
}

static void battle() {
  Voyage v;
  v.turtle = 1;
  Battle c(v, Plum);
  assert(c.foes[0].hull == 1 && c.ours[1].hull == 4);
  assert(!c.move(v, 0) && c.ours[0].hull == 3);  // Removing the gunner stops its shot.
  assert(!c.move(v, -1) && c.power == 2);
  assert(!c.move(v, -1) && c.turn == 2);
  assert(!c.move(v, 1) && c.foes[1].hull == 1 && c.ours[0].hull == 2);
  assert(c.move(v, 1) == 8 && !c.move(v, 1));
  assert(v.flags == 2 && reload(v).coins == 8 && !v.visible(Plum));
  assert(v.buy(Spark));
  Battle hard(v, Shadow);
  assert(!hard.move(v, -1) && hard.power == 3);
  assert(!hard.move(v, 1) && hard.ours[1].hull == 4);
  assert(hard.incoming == 2 && hard.mark == 2);
}

static void retreat() {
  Voyage v;
  v.spark = 1;
  Battle c(v, Shadow);
  assert(!c.move(v, 1) && !c.move(v, 1) && !c.move(v, 1));
  assert(c.move(v, 0) == -1);
  assert(!v.coins && !v.flags && v.visible(Shadow));
  Battle again(v, Shadow);
  assert(again.ours[0].hull == 3 && again.ours[1].hull == 2);
}

static void corrupt() {
  Voyage v, current;
  current.coins = 7;
  auto reject = [&](Voyage bad) {
    seal(bad);
    assert(!load(current, &bad, sizeof bad) && current.coins == 7);
  };
  v.hauls[0] = 36;
  reject(v);
  v = {};
  v.x = std::numeric_limits<float>::quiet_NaN();
  reject(v);
  v = {};
  v.hold = 2;
  reject(v);
  v = {};
  v.pearls = 1;
  reject(v);
  v = {};
  seal(v);
  v.coins++;
  assert(!load(current, &v, sizeof v) && current.coins == 7);
}

int main() {
  cargo();
  treasure();
  duel();
  battle();
  retreat();
  corrupt();
}
