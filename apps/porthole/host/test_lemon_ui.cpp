// A sale survives a forced rest, a change of profile and a clock reset without paying twice.
#include "host/check.h"
#include "games/lemon-lane/game.h"
#include "gfx565.h"
#include <string.h>

namespace {
using namespace lemon;
struct Teacher : Teach {
  int finished = 0;
  bool show = false;
  bool due() const override { return show; }
  void done() override { ++finished; }
};

struct Visit {
  Game g;
  Teacher teacher;
  InputTracker touch;
  uint32_t ms = 0xfffffe00u, now = 1790035199u;
  Save slots[2]{};

  Visit() {
    for (Save& s : slots) {
      s.daily.active = 0;
      s.daily.town = 1;
      s.daily.today = os::dayOf(now);
      seal(s);
    }
  }

  void enter(int who, NewSpots* news = nullptr) {
    Profile kids[2] = {{0,"Bo",0,7,0},{1,"Joy",1,9,0}};
    SaveSlot saves[2] = {{slots,sizeof(Save)},{slots+1,sizeof(Save)}};
    AppEnter e{kids+who,kids,saves,2,now,ms,true,nullptr};
    e.teach = &teacher;
    e.news = news;
    g.enter(e);
  }
  void store(int who) {
    const void* d = nullptr;
    size_t n = 0;
    g.leave();
    assert(!g.takeSave(&d,&n,false));
    assert(g.takeSave(&d,&n,true));
    assert(load(slots[who], d, n));
    assert(!g.takeSave(&d,&n,true));
  }
  void frame(int dt, bool down = false, int x = 0, int y = 0) {
    ms += dt;
    g.update(now,ms,touch.step(down,x,y,ms));
    g.render();
  }
  void tap(int x, int y) { frame(500); frame(20,true,x,y); frame(65); }
  void at(const char* page) { assert(!strcmp(g.screenName(),page)); }
};

#include "lemon_projects.h"

void cart() {
  Visit v;
  Save& s = v.slots[0];
  s = {};
  v.enter(0);
  v.at("lemon_gift");
  v.tap(66,109);
  v.frame(230,true,80,132);
  v.frame(40);
  v.at("lemon_mix");
  v.tap(80,132);
  v.tap(80,124);
  v.tap(80,132);
  v.at("lemon_offer");
  v.tap(126,104);
  v.tap(80,130);
  v.at("lemon_reply");
  v.frame(185,true,81,130);
  v.frame(60);
  v.at("lemon_reply");
  v.store(0);
  assert(s.live.cash == 5 && s.live.lemons == 3);
  v.enter(0);
  v.at("lemon_reply");
  v.tap(80,131);
  v.tap(126,104);
  v.tap(80,130);
  v.at("lemon_reply");
  v.store(0);
  assert(s.live.cash == 5 && s.live.index == 3 && !s.live.sold);
  v.enter(0);
  v.tap(80,131);
  v.at("lemon_offer");
  v.tap(34,104);
  v.tap(80,130);
  v.store(0);
  assert(s.live.cash == 8 && s.live.price == 3 && s.live.mixed == 2);
}

// Frozen v2 bytes. An open day with paid fruit.
void fromGroupCart() {
  uint8_t data[80] = {0,0,0,0,0,0,0,0, 23,0,0,0, 7,0,1,0, 0,0,0,0, 0,0,2,0};
  data[36] = 17;  // Cart purse, distinct from Town.
  data[56] = 4;   // Stand
  data[57] = 1;
  data[59] = 4;
  data[61] = 3;
  data[62] = 2;
  data[63] = 3;
  data[64] = 1;
  os::save::seal(data,sizeof data,MAGIC,2);
  Visit v;
  Save& s = v.slots[0];
  assert(load(s,data,sizeof data));
  seal(s);
  v.enter(0);
  v.at("lemon_counter");
  v.tap(55,129);
  v.tap(80,130);
  v.at("lemon_offer");
  v.store(0);
  assert(s.cash == 23 && s.live.cash == 17 && s.live.lemons == 2);
  assert(s.live.red == 3 && s.live.mix == 1 && s.live.day == 4);
}

void suspendedGroup(bool nextDay) {
  Visit v;
  Save& s = v.slots[0];
  s.daily = {.today=os::dayOf(v.now),.cash=8,.stage=Stage::Line,.day=4,.turns=3,
             .lemons=4,.cubes=2,.sweet=1,.changed=1};
  assert(sell(s.daily));
  seal(s);
  if (nextDay) v.now += os::DAY_SEC;
  v.enter(0);
  v.at("lemon_bill");
  v.tap(104,131);
  v.at("lemon_closed");
  v.tap(55,129);
  v.store(0);
  assert(s.live.cash == 12 && s.live.lemons == 2 && s.live.opening == 8 && s.live.income == 4);
  assert(!s.records.day);
  if (nextDay) v.now += 5*os::DAY_SEC;
  v.enter(0);
  v.at("lemon_ledger");
  v.tap(105,129);
  v.at("lemon_event");
  v.store(0);
  assert(s.live.day == 5 && s.live.cash == 12 && s.live.lemons == 2);
}

// A cart closed on an older build can keep playing, even without a clock.
void savedClosing() {
  Visit v;
  v.now = 0;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.daily.today = 0;
  s.live = {.seed=284,.cash=39,.opening=35,.day=7,.step=Stop::Closed,.projects=yard::SIGN,
            .lemons=2,.red=1,.blue=3,.income=4};
  s.live.index = remaining(s.live);
  seal(s);
  v.enter(0);
  v.at("lemon_closed");
  v.now = os::DAY_SEC;
  v.frame(600);
  v.at("lemon_closed");
  v.tap(41,34);
  v.at("lemon_home");
  v.store(0);
  v.enter(0);
  v.at("lemon_home");
  v.tap(110,103);
  v.at("lemon_closed");
  v.now = 0;
  v.tap(105,129);
  v.at("lemon_plans");
  v.frame(180,true,105,129);
  v.frame(60);
  v.at("lemon_plans");
  v.store(0);
  const Live& l = s.live;
  assert(l.day == 8 && l.seed == nextSeed(284) && l.projects == yard::SIGN);
  assert(l.opening == 39 && l.cash == 39 && !l.income && !l.index);
  assert(l.lemons == 2 && l.red == 1 && l.blue == 3);
  v.enter(0);
  v.at("lemon_plans");
}

void leaderboards() {
  Profile kids[] = {{3,"Lu"}, {1,"Jo"}, {0,"Max"}, {2,"May"}};
  Save saved[4];
  SaveSlot slots[4];
  for (int i = 0; i < 4; ++i) {
    Save& s = saved[i];
    s.live.day = 8;
    s.live.event = outing(8,0);
    s.records = {int16_t(i ? 11 : 14),3,i == 1 ? 0 : 32+i};
    seal(s);
    slots[i] = {&s,sizeof s};
  }
  saved[3].crc ^= 1;
  Leaderboard board;
  AppEnter e{kids+2,kids,slots,4};
  Save mine;
  board.enter(e,mine);
  Leaderboard::Row rows[MAX_PROFILES];
  assert(mine.records.firstFive == 34);
  mine.records.best = 14;
  assert(board.rows(rows,mine.records,false) == 3);
  assert(!strcmp(rows[0].name,"Lu") && rows[0].rank == 1);
  assert(rows[1].me && rows[1].rank == 1 && rows[2].rank == 3);
  assert(board.rows(rows,mine.records,true) == 3);
  assert(rows[0].me && rows[0].coins == 34 && rows[2].coins == 0);
  e.n = 1;
  slots[0] = {};
  e.who = kids;
  board.enter(e,mine);
  assert(!board.rows(rows,mine.records,true) && !board.rows(rows,mine.records,false));
}

void lastGuest() {
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live = {.seed=284,.cash=30,.opening=22,.day=5,.event=Rush::Match,.step=Stop::Offer,
            .lemons=1,.mixed=1,.price=1,.bought=6,.income=14};
  s.live.index = remaining(s.live)-1;
  seal(s);
  v.enter(0);
  v.tap(105,130);
  v.at("lemon_reply");
  v.store(0);
  assert(s.records.best == 9 && s.records.day == 5 && s.records.firstFive == 31);
  v.enter(0);
  v.tap(80,130);
  v.at("lemon_ledger");
  v.store(0);
  v.enter(0);
  v.tap(118,32);
  v.at("lemon_first_five");
  v.tap(57,130);
  v.at("lemon_best_day");
  v.tap(80,12);
  v.at("lemon_ledger");
  const void* data;
  size_t size;
  assert(!v.g.takeSave(&data,&size,true));
  v.tap(105,129);
  v.store(0);
  assert(s.live.day == 6 && s.live.cash == 31 && s.records.firstFive == 31);
}

void replayNews() {
  struct Spots : NewSpots {
    bool fresh = true;
    bool isNew(const char* spot) const override { return fresh && !strcmp(spot,"replay"); }
    void seen(const char* spot) override { if (isNew(spot)) fresh = false; }
  } spots;
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live = {.day=7,.step=Stop::Stand};
  seal(s);
  v.enter(0,&spots);
  v.tap(118,32);
  v.at("lemon_first_five");
  assert(!spots.fresh);
  v.tap(80,12);
  v.tap(118,32);
  v.at("lemon_best_day");
}

void replayFromShop() {
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.cash = 17;
  s.live = {.seed=284,.cash=61,.opening=65,.day=10,.step=Stop::Stand,.projects=yard::SIGN,
            .sign=1,.lemons=4,.red=1,.blue=2,.index=2,.bought=4};
  s.records = {19,8,34};
  const Live original = s.live;
  seal(s);
  v.enter(0);
  v.tap(118,32); v.tap(80,132); v.tap(103,130);
  v.at("lemon_replay");
  v.tap(80,12);
  v.at("lemon_first_five");
  v.tap(103,130); v.tap(80,123);
  v.at("lemon_offer");
  v.tap(126,104);
  v.store(0);
  assert(s.replaying && s.replay.price == 3 && s.replay.cash == 0 && !s.replay.projects);
  v.enter(1);
  v.at("lemon_home");
  v.now += os::DAY_SEC;
  v.enter(0);
  v.at("lemon_offer");
  v.tap(80,12); v.tap(80,12);
  v.at("lemon_counter");
  v.store(0);
  assert(!s.replaying && s.replay.price == 3 && !memcmp(&s.live,&original,sizeof original));
  v.enter(0);
  v.tap(118,32); v.at("lemon_first_five"); v.tap(103,130);
  v.at("lemon_offer");
  v.store(0);
  assert(s.replaying && s.replay.price == 3 && s.replay.index == 0);
  s.replay = {.seed=284,.cash=35,.opening=22,.day=5,.event=Rush::Match,.step=Stop::Offer,
              .lemons=1,.mixed=1,.price=1,.bought=6,.income=19};
  s.replay.index = remaining(s.replay)-1;
  seal(s);
  v.enter(0);
  v.tap(105,130);
  v.store(0);
  assert(s.records.firstFive == 36 && s.records.best == 19 && s.records.day == 8);
  v.enter(0);
  v.tap(80,130); v.tap(80,130);
  v.at("lemon_replay_result");
  v.store(0);
  v.enter(0);
  v.at("lemon_replay_result");
  v.tap(118,32);
  v.at("lemon_first_five");
  v.tap(80,12);
  v.tap(55,129);
  v.at("lemon_counter");
  v.store(0);
  assert(s.records.firstFive == 36 && s.cash == 17 && !s.replaying && !s.replay.day);
  assert(!memcmp(&s.live,&original,sizeof original));
}

void pausedGroup() {
  Visit v;
  Save& s = v.slots[0];
  s.daily = {.today=os::dayOf(v.now),.cash=8,.stage=Stage::Line,.day=4,.price=1,
             .lemons=4,.cubes=4,.sweet=1,.changed=1};
  assert(sell(s.daily) && hasRest(s.daily));
  seal(s);
  v.enter(0);
  v.tap(104,131);
  v.at("lemon_line");
  v.tap(80,12);
  v.at("lemon_stand");
  v.store(0);
  v.now += os::DAY_SEC;
  v.enter(0);
  v.at("lemon_stand");
  v.tap(80,132);
  v.at("lemon_line");
  v.tap(125,89);
  v.tap(102,132);
  v.frame(3200);
  v.at("lemon_bill");
  v.tap(104,131);
  v.at("lemon_counter");
  v.store(0);
  assert(s.live.cash == 15 && !s.live.lemons && !s.live.red);
}

void matchRush() {
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live = {.seed=284,.cash=18,.opening=18,.day=5,.event=Rush::Match,.step=Stop::Poster};
  seal(s);
  v.enter(0);
  v.tap(80,130);
  v.tap(80,130);
  v.tap(80,12);
  v.at("lemon_counter");
  v.tap(80,130);
  v.tap(80,130);
  v.tap(55,129);
  v.tap(80,130);
  v.tap(126,105);
  for (int i = 0; i < 3; ++i) { v.tap(106,130); v.tap(80,131); }
  v.tap(126,105);
  v.tap(126,105);
  v.tap(106,130);
  v.at("lemon_reply");
  v.store(0);
  assert(s.live.price == 5 && s.live.sold && s.live.index == 4);
  assert(s.live.cash == 28 && s.live.income == 14 && !s.live.lemons);
  v.enter(0);
  v.tap(80,131);
  v.at("lemon_counter");
}

void lastRefill() {
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live = {.seed=284,.cash=36,.opening=36,.day=5,.event=Rush::Match,.step=Stop::Stand};
  s.live.index = remaining(s.live)-2;
  seal(s);
  v.enter(0);
  v.tap(80,130);
  v.tap(76,128);
  v.tap(82,131);
  v.at("lemon_make");
  v.tap(79,127);
  v.at("lemon_offer");
  v.store(0);
  assert(s.live.mixed == 2 && s.live.bought == 2 && s.live.cash == 34);
}

void berryOrders() {
  Visit v;
  Save& s = v.slots[0];
  s.daily.active = 1;
  s.live = {.cash=11,.opening=11,.day=6,.event=Rush::School,.step=Stop::Offer,.lemons=5,.mixed=4};
  seal(s);
  v.enter(0);
  v.tap(46,130);
  v.tap(80,130);
  v.tap(72,130);
  v.tap(80,130);
  v.tap(126,105);
  v.tap(126,105);
  v.tap(106,130);
  v.store(0);
  assert(s.live.sold && s.live.red == 1 && s.live.blue == 1 && s.live.lastCost == 3);
  v.enter(0);
  v.tap(80,131);
  v.frame(200,true,46,130);
  v.frame(60);
  v.frame(200,true,72,130);
  v.frame(60);
  v.store(0);
  assert(!s.live.mix && s.live.cash == 11);
}

void wallets() {
  Visit v;
  Save& s = v.slots[0];
  s.cash = 43;
  s.gear = Gear::Press;
  seal(s);
  v.enter(0);
  v.tap(110,103);
  v.at("lemon_gift");
  v.tap(41,34);
  v.at("lemon_home");
  v.store(0);
  assert(s.cash == 43 && !s.daily.cash && s.gear == Gear::Press);
  // The next day can begin while the teaching card is open.
  v.teacher.show = true;
  v.enter(0);
  v.frame(500);
  v.at("lemon_how");
  static uint16_t before[480*480];
  memcpy(before,gfx565::fb,sizeof before);
  v.now += os::DAY_SEC;
  v.frame(100);
  assert(memcmp(before,gfx565::fb,sizeof before));
  v.tap(80,132);
  v.at("lemon_gift");
  v.tap(41,34);
  v.at("lemon_home");
}

void interruptions() {
  Visit v;
  v.enter(0);
  v.tap(103,130);
  v.tap(40,74);
  v.tap(57,130);
  v.at("lemon_pour");
  v.frame(120,true,80,130);
  v.frame(65);
  v.frame(1300);
  v.at("lemon_pour");  // the second tap of a double tap
  v.tap(80,130);
  // The board alternates framebuffers. A single animation step must be identical on both.
  static uint16_t other[480*480];
  auto* panel = gfx565::fb;
  v.frame(420);
  gfx565::target(other);
  v.frame(17);
  gfx565::target(panel);
  assert(!memcmp(other,panel,sizeof other));
  v.store(0);
  assert(v.slots[0].cash == 0 && v.teacher.finished == 0);
  v.enter(1);
  v.at("lemon_home");
  v.now += 2;
  v.enter(0);
  v.at("lemon_pour");
  v.tap(80,130);
  v.frame(1000);
  v.at("lemon_till");
  assert(v.teacher.finished == 1 && v.g.saveUrgent());
  v.store(0);
  v.now -= 86400;
  v.enter(0);
  v.at("lemon_till");
  v.tap(57,130);
  v.at("lemon_why");
  v.tap(80,132);
  v.store(0);
  assert(v.slots[0].cash == 4 && v.teacher.finished == 1);
}

void press() {
  Visit v;
  Save& s = v.slots[0];
  s.cash = 28;
  seal(s);
  v.enter(0);
  v.tap(57,130); v.tap(110,81); v.tap(80,132);
  v.at("lemon_home");
  v.tap(103,130); v.tap(120,74); v.tap(57,130); v.tap(80,132);
  v.frame(950);
  v.at("lemon_extra");
  v.store(0);
  assert(s.gear == Gear::Press && s.cash == 16);
  v.enter(0);
  v.tap(80,132);
  v.frame(1000);
  v.at("lemon_till");
  v.tap(103,130); v.tap(57,130); v.tap(51,65); v.tap(80,124); v.tap(80,132);
  v.store(0);
  assert(s.gear == Gear::Both && s.cash == 6);
}

void decorate() {
  Visit v;
  v.enter(0);
  v.tap(76,103);
  v.tap(126,78);
  v.frame(295); v.frame(20,true,53,121); v.frame(65);
  v.tap(107,121);
  v.store(0);
  assert(v.slots[0].stamp == 1 && v.slots[0].tint == 1);
}

void endings() {
  Visit v;
  Save& s = v.slots[0];
  s.gear = Gear::Table;
  for (int i = 0; i < 8; ++i) {
    s.dogs = i / 4;
    seal(s);
    v.enter(0);
    v.tap(57,130); v.tap(109,105); v.tap(112,43);
    v.tap(i & 2 ? 111 : 49,82);
    v.store(0);
    v.enter(0);
    v.at("lemon_story");
    v.tap(i & 1 ? 111 : 49,82);
    v.tap(111,82);
    v.store(0);
    assert(s.stamp == i+3 && s.step == Step::Home);
  }
  assert(s.stamps == (1 << STAMPS)-1);
}
}  // namespace

int main() {
  static uint16_t panel[480*480];
  gfx565::target(panel);
  cart();
  fromGroupCart();
  suspendedGroup(false);
  suspendedGroup(true);
  savedClosing();
  leaderboards();
  lastGuest();
  replayNews();
  replayFromShop();
  pausedGroup();
  matchRush();
  berryOrders();
  lastRefill();
  projects();
  wallets();
  interruptions();
  press();
  decorate();
  endings();
}
