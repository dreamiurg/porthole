#pragma once
// Included with the profile, taps and suspend helpers in test_lemon_ui.cpp.
void planDay(Visit& v, int day, int cash) {
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live.day = day;
  s.live.step = Stop::Projects;
  s.live.event = outing(day,s.live.seed);
  s.live.cash = s.live.opening = cash;
  seal(s);
  v.enter(0);
  v.at("lemon_plans");
}

void morningSign() {
  Visit v;
  planDay(v,7,50);
  v.tap(80,102);
  v.at("lemon_build_cart");
  v.tap(55,124);  // Save for later.
  v.tap(80,102);
  v.tap(105,124);
  v.at("lemon_draw_sign");
  v.store(0);
  Live& l = v.slots[0].live;
  assert(l.cash == 26 && l.invested == 24);
  Live duplicate = l;
  duplicate.step = Stop::BuyProject;
  duplicate.pick = yard::SIGN;
  assert(!validLive(duplicate) && !yard::buy(duplicate));
  v.enter(0);
  v.tap(123,81);
  v.tap(42,61);  // Change the picture directly on the cart.
  v.at("lemon_draw_sign");
  v.tap(37,81);
  v.tap(80,131);
  v.at("lemon_event");
  v.store(0);
  assert(l.cash == 26 && l.sign == 1);
  assert(remaining(l) == visitors(l.day,l.seed,l.event) + 2);
  assert(customer(l,0).order == 1 && customer(l,1).order == 1);
  startMorning(l);
  assert(l.projects == yard::SIGN && !l.sign && !l.invested && l.cash == 26);
}

void morningPier() {
  Visit v;
  planDay(v,10,48);  // Keep enough for the first lemon.
  v.tap(110,102);
  v.tap(105,124);
  v.tap(80,131);
  v.store(0);
  Live& l = v.slots[0].live;
  assert(!l.projects && l.cash == 48);
  planDay(v,10,49);
  v.tap(110,102);
  v.tap(105,124);
  v.at("lemon_place");
  v.tap(110,102);
  v.store(0);
  assert(l.cash == 1 && l.event == Rush::Boat);
  v.enter(0);
  v.tap(110,102);
  v.tap(50,102);
  v.tap(80,131);
  v.store(0);
  assert(l.event == outing(10,l.seed) && l.cash == 1);
}

void morningYard() {
  Visit v;
  planDay(v,15,96);
  v.tap(123,102);
  v.tap(105,124);
  v.at("lemon_yard");
  v.tap(50,102);
  v.tap(80,12);
  v.at("lemon_yard");
  v.tap(50,102);
  v.tap(105,124);
  v.tap(80,131);
  v.store(0);
  Live& l = v.slots[0].live;
  assert(l.cash == 36 && l.pick == 1);
  Live bad = l;
  bad.pick = 3;  // No fourth page in the book.
  assert(!validLive(bad));
  bad = l;
  bad.projects &= ~yard::BENCH;
  assert(!validLive(bad));
  v.enter(0);
  v.at("lemon_read");
  v.tap(80,131);
  v.tap(80,131);
  v.tap(110,102);
  v.tap(105,124);
  v.at("lemon_kick");
  v.tap(55,76);  // Cat is on the left.
  v.tap(80,131);
  v.at("lemon_kick");
  v.tap(105,76);
  v.at("lemon_score");
  v.tap(80,131);
  v.at("lemon_plans");
  v.store(0);
  assert(l.cash == 6 && l.invested == 90 && l.event == Rush::Match);
  assert(l.projects == (yard::BENCH | yard::BOOKS | yard::GOAL));
}

void projects() {
  morningSign();
  morningPier();
  morningYard();
}
