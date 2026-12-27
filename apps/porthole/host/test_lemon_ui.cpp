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

  void enter(int who) {
    Profile kids[2] = {{0,"Bo",0,7,0},{1,"Joy",1,9,0}};
    SaveSlot saves[2] = {{slots,sizeof(Save)},{slots+1,sizeof(Save)}};
    AppEnter e{kids+who,kids,saves,2,now,ms,true,nullptr};
    e.teach = &teacher;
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
  v.tap(80,108);
  v.at("lemon_line");
  v.tap(80,132);
  v.at("lemon_serve");
  v.store(0);
  assert(s.daily.cash == 11 && s.daily.lemons == 1);
  v.enter(0);
  v.at("lemon_bill");
  v.tap(56,131);
  v.tap(35,89);
  v.tap(80,12);
  v.at("lemon_bill");
  v.tap(104,131);
  v.store(0);
  assert(s.daily.cash == 11 && s.daily.lemons == 1 && s.daily.price == 3);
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
  wallets();
  interruptions();
  press();
  decorate();
  endings();
}
