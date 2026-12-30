#include "game.h"
#include <cmath>
#include <stdio.h>
#include "art.h"
#include "howto.h"
#include "uk_fonts.h"

namespace goldwake {
namespace {
constexpr auto rgb = rgb888_to_565;
constexpr auto INK = rgb(0x10112c), CREAM = rgb(0xfff5d3), GOLD = rgb(0xffcd39), FOAM = rgb(0x77f3ed);
constexpr auto RED = rgb(0xff3552), PLUM = rgb(0xd468ff);
constexpr const char* GEAR[] = {"Sails", "Cannon", "Hold", "Turtle", "Spark"};
using ukfont::FONT24;
using ukfont::FONT36;

struct Label {
  char value[64];
  template<class... Args> explicit Label(const char* pattern, Args... args) {
    snprintf(value,sizeof value,pattern,args...);
  }
  operator const char*() const { return value; }
};
void text(const char* s, int x, int y, uint16_t color, const font::Font& f = FONT24) {
  font::text(f,s,x-font::textWidth(f,s)/2,y-f.lineHeight/2,color);
}
void panel(int x, int y, int w, int h, uint16_t color = INK) {
  gfx565::roundRect({x-w/2,y-h/2,w,h},16,color);
}
void tag(const char* s, int y, uint16_t color = CREAM, const font::Font& f = FONT24) {
  panel(240,y,font::textWidth(f,s)+34,f.lineHeight+12);
  text(s,240,y,color,f);
}
void note(const char* top, const char* bottom) {
  panel(240,288,366,82);
  text(top,240,272,CREAM);
  text(bottom,240,304,GOLD);
}
void teach() {
  constexpr howto::Look look = {CREAM,GOLD,FOAM,GOLD,INK,rgb(0xf4bc88),INK,
    [](const char* s, int cx, int y, uint16_t color, bool big) {
      const auto& f = big ? FONT36 : FONT24;
      text(s,cx,y+f.lineHeight/2,color,f);
    }};
  howto::Card card;
  card.begin(howto::TAP,true);
  howto::draw(card,{"Hold to sail.", "Tap islands and ships.",howto::TAP},look);
}
}  // namespace

void Game::button(int i, const char* label, bool gold, int pic) {
  ui::Box b = keys()[i];
  canvas::Box box{3*b.x,3*b.y,3*(b.x+b.w),3*(b.y+b.h)};
  int sink = canvas::raised(box,19,{INK,CREAM,gold ? GOLD : FOAM},down_ == i+1);
  int x = (box.x0 + box.x1)/2, y = (box.y0+box.y1-canvas::LEDGE)/2+sink;
  if (pic >= 0) { art::sprite(pic,box.x0+37,y,54); x += 26; }
  const auto& f = font::textWidth(FONT36,label) <= b.w*3-(pic >= 0 ? 82 : 22) ? FONT36 : FONT24;
  text(label,x,y,INK,f);
}
void Game::render() {
  uint32_t phase = page_ == Page::Sail || page_ == Page::Aim || effect_ ? ms_/32 : 0;
  frames_.render(nullptr,0,phase*8+down_+1,[this]{ draw(); });
}
void Game::draw() {
  if (page_ >= Page::Port && page_ <= Page::Inspect) drawPort();
  else if (page_ == Page::Sail || page_ == Page::Chart) drawSea();
  else if (home()) {
    art::scene(-1);
    if (page_ == Page::How) teach();
    else {
      tag("GOLDWAKE",110,GOLD,ukfont::FONT48);
      button(0,v_.started ? "Set sail" : "Sail");
    }
  } else {
    art::scene(6);
    switch (page_) {
      case Page::Log: drawLog(); break;
      case Page::Clue: drawClue(); break;
      case Page::Aim: drawDuel(); break;
      case Page::Battle: drawBattle(); break;
      default: drawPrize(); break;
    }
  }
  ui::sign565(!home(),down_ == -1);
}
void Game::drawSea() {
  if (page_ == Page::Chart) {
    sea_.drawMap(v_);
    button(0,"Clues");
    button(1,"Jobs",false);
    return;
  }
  sea_.draw(v_,ms_);
  int miles = sea_.miles(v_);
  if (sea_.onReef(v_)) tag("Reef! Steer around",99);
  else if (!v_.started) tag("Tap a ship or island",97);
  if (miles >= 0) button(0,Label("Map  %d mi",miles));
  else button(0,"Map");
}

void Game::drawPort() {
  if (page_ != Page::Inspect) art::scene(place_);
  if (page_ == Page::Port) {
    tag(Label("%s   %u gold",NAMES[place_],v_.coins),105);
    button(0,v_.story(place_) ? "Jobs" : "Trade");
    button(1,"Shipyard",false);
    button(2,"Fleet",false);
  } else if (page_ == Page::Job) {
    if (place_ == Bay) {
      note("Pie to Beacon for 5 gold","Find the lighthouse.");
      button(0,"Take pie");
    } else if (place_ == Beacon) {
      note("Bring water from Falls","for 7 gold!");
      button(0,"Take jug");
    } else {
      note("Win 3 flags at sea",Label("You have %u flags",v_.flags));
      button(0,v_.flags >= 3 ? "Claim  +6" : "Hunt flags");
    }
  } else if (page_ == Page::Trade) {
    if (trading_) {
      tag(Label("Take %s to...",GOODS[place_]),239);
      for (int i = 0; i < 2; ++i) {
        const auto& j = offers_[i];
        button(i,Label("%s +%d",NAMES[j.to],j.pay),!i,PICS[j.to]);
      }
    } else {
      note("Cargo on board","Deliver it first.");
      button(0,"My jobs");
    }
  } else drawShop();
}
void Game::drawShop() {
  if (page_ == Page::Inspect) {
    static const char* const perk[] = {"Sail faster", "Hit two flags in duels", "Carry two crates",
                                      "4 hull points", "2 hull, stronger charge"};
    art::scene(6);
    tag(GEAR[gear_],98,GOLD,FONT36);
    art::sprite(gear_ >= Turtle ? 12+gear_-Turtle : 4,240,204,136);
    note(perk[gear_],Label("You have %u gold",v_.coins));
    int need = COST[gear_] - v_.coins;
    if (v_.owns(gear_)) button(0,"On board",false);
    else if (need > 0) button(0,Label("Need %d more",need),false);
    else button(0,Label("Buy  %d gold",COST[gear_]));
    return;
  }
  bool fleet = page_ == Page::Fleet;
  tag(Label("%s   %u gold",fleet ? "Fleet" : "Shipyard",v_.coins),100);
  for (int i = 0; i < (fleet ? 2 : 3); ++i) {
    int item = (fleet ? Turtle : Sails) + i;
    Label label("%s  %d gold",GEAR[item],COST[item]);
    Label owned("%s  OK",GEAR[item]);
    button(i,v_.owns(item) ? owned : label,!v_.owns(item),fleet ? 12+i : -1);
  }
  if (fleet) button(2,"Find rivals",false);
}
void Game::drawLog() {
  if (!count_) {
    tag("No jobs yet",108);
    art::sprite(0,240,194,122);
    note("Try Sun Bay","Look for the red roofs.");
    button(0,"Mark bay");
    return;
  }
  const Job& j = jobs_[index_];
  bool chest = j.to == Nothing;
  tag(Label("Job %d of %d",index_+1,count_),103);
  art::sprite(chest ? 7 : PICS[j.to],240,193,118);
  if (count_ > 1) { button(1,"<",false); button(2,">",false); }
  if (chest) note("Treasure","Follow the gold buoys.");
  else if (j.pay) note(Label("%s to %s",j.kind,NAMES[j.to]),Label("+%d gold",j.pay));
  else note(j.to == Falls ? "Fill the jug" : j.to == Skull ? "Claim the prize" : "Win flags",NAMES[j.to]);
  button(0,chest ? "Clue" : "Mark");
}
// The pictures follow the compass so a child can read the clue before the caption.
static void trail(int start, int finish, const char* direction) {
  int x = *direction == 'l' ? -1 : *direction == 'r' ? 1 : 0;
  int y = *direction == 'u' ? -1 : *direction == 'd' ? 1 : 0;
  int size = x ? 86 : 62;
  art::sprite(start,240-64*x,185-36*y,size);
  art::sprite(finish,240+64*x,185+36*y,size);
  for (int pass : {0,1}) for (int i = -9; i <= 9; ++i) {
    int d = 6-std::abs(i);
    canvas::disc(240+x*d-y*i,185+y*d+x*i,pass ? 3 : 5,pass ? GOLD : INK);
  }
}
void Game::drawClue() {
  static const char* const first[] = {"left", "right", "up", "down", "left"};
  static const char* const turn[] = {"down", "down", "right", "left"};
  int start = clueStart(), site = Wreck+index_;
  bool bottle = index_ == 0 && !v_.clue;
  bool done = start == Nothing && (index_ == 0 ? v_.chest : index_ == 4 || v_.pearls & (1 << (index_-1)));
  if (index_ == 0) tag("Treasure",100,GOLD);
  else if (index_ == 4) tag("Lost temple",100,GOLD);
  else tag(Label("Pearl %d of 3",index_),100,GOLD);
  button(1,"<",false);
  button(2,">",false);
  if (start != Nothing) {
    const char* direction = bottle ? "right" : first[index_];
    trail(PICS[start],bottle ? 6 : PICS[site],direction);
    note(Label("Sail %s from %s",direction,NAMES[start]),
         bottle ? "Find a bottle." : "Follow the gold buoys.");
  } else {
    art::sprite(PICS[site],240,187,110);
    if (done) note(NAMES[site],Label("Islands found  %d / 5",__builtin_popcount(v_.discoveries)));
    else note(Label("Go %s from %s",turn[index_],NAMES[site]),index_ ? "Look for a pearl!" : "Find the chest!");
  }
  int from = guide();
  if (from == Nothing) button(0,"Sail");
  else button(0,Label("Mark %s",NAMES[from]));
}
void Game::drawPrize() {
  if (page_ == Page::Rival) {
    tag(Label("%s   Win %d flags",NAMES[place_],place_-Plum+2),108);
    art::sprite(5,240,204,156);
    if (escorted()) button(0,"Fleet battle");
    button(escorted() ? 1 : 0,"Duel",!escorted());
  } else if (page_ == Page::Retreat) {
    art::sprite(3,240,174,140);
    note("We sailed to safety!","All ships are ready.");
    button(0,"Try again");
  } else if (page_ == Page::Water) {
    art::sprite(8,240,171,158);
    if (v_.spring == 2) note("Fresh water!","Take it to Beacon.");
    else note("Sweetwater Falls","Fill a jug here.");
    button(0,"Map");
  } else if (page_ == Page::Treasure) {
    art::sprite(7,240,225,172);
    button(0,"Open chest");
  } else drawLoot();
}
static void treasure() {
  // Eight doubloons replace the closed chest.
  for (int i = 0; i < 8; ++i) {
    int x = 182+38*(i%4)+18*(i/4), y = 153+42*(i/4);
    canvas::disc(x,y+4,26,INK);
    canvas::disc(x,y+3,22,rgb(0xc26a24));
    canvas::disc(x,y,22,GOLD);
    canvas::disc(x,y,16,CREAM);
    canvas::disc(x,y,13,GOLD);
    gfx565::rect(x-3,y-8,6,16,rgb(0x994421));
  }
}
void Game::drawLoot() {
  int pic = place_ >= Shell1 ? PICS[Peak+place_-Shell1] : PICS[place_];
  if (place_ == Chest) treasure();
  else art::sprite(pic,240,176,158);
  if (place_ >= Shell1)
    note(Label("Pearl %d of 3",__builtin_popcount(v_.pearls)),v_.pearls == 7 ? "Faster sailing!" : "Find 3 to sail faster.");
  else if (place_ >= Plum && place_ <= Shadow)
    note(Label("%d flags won!",place_-Plum+2),Label("+%d gold",pay_));
  else note(place_ == Chest ? "Treasure found!" : place_ == Temple ? "Sun Temple!" :
            place_ == Skull && v_.club ? "Skull Key!" : "Delivered!",Label("+%d gold",pay_));
  button(0,place_ <= Dock ? "Port" : "Sail");
}

namespace {
int slotX(const Boat* row, int i) { return (row[2].pic ? 120 : 180)+i*120; }
void lineUp(const Boat* row, int y, int selected) {
  for (int i = 0; i < 3; ++i) {
    const Boat& b = row[i];
    if (!b.hull) continue;
    int x = slotX(row,i);
    if (selected == i) canvas::disc(x,y,48,GOLD);
    art::sprite(b.pic,x,y,100,y < 200);
    int left = x-9*b.hull;
    panel(x,y+43,18*b.hull+6,18);
    for (int k = 0; k < b.hull; ++k) gfx565::rect(left+k*18+2,y+38,14,10,y < 200 ? PLUM : FOAM);
  }
}
void threat(const Battle& c) {
  int x = slotX(c.foes,c.gunner), to = slotX(c.ours,c.mark);
  for (int t = 0; t <= 40; ++t) canvas::disc(x+(to-x)*t/40,218+t,6,INK);
  for (int t = 0; t <= 40; ++t) canvas::disc(x+(to-x)*t/40,218+t,4,RED);
  int arrow[] = {to-14,251,to,269,to+14,251};
  canvas::poly(arrow,3,RED);
  int mid = (x+to)/2;
  panel(mid,237,44,30);
  text(Label("-%d",c.incoming),mid,237,CREAM);
}
void ball(int x, int y) {
  canvas::disc(x,y,15,INK);
  canvas::disc(x,y,11,GOLD);
  canvas::disc(x-3,y-3,5,CREAM);
}
}  // namespace

void Game::drawBattle() {
  const Battle& c = effect_ ? before_ : battle_;
  lineUp(c.foes,168,down_-2);
  lineUp(c.ours,305,-1);
  if (!effect_) {
    tag(Label("Tap a rival   Hit %d",c.power),95);
    threat(c);
    if (c.charged) tag("Charged!",394,GOLD,FONT36);
    else button(0,"Guard",false);
    return;
  }
  if (shot_ < 0) {
    tag("Blocked!",98,GOLD);
    tag("Power up!",394,FOAM,FONT36);
    return;
  }
  int dt = int(ms_-fired_);
  int to = slotX(c.foes,shot_), x = slotX(c.ours,c.mark);
  if (dt < 300) {
    ball(x+(to-x)*dt/300,305-137*dt/300);
    tag(Label("Hit %d",c.power),98,GOLD);
  } else if (!battle_.foes[c.gunner].hull) tag("Shot stopped!",98,GOLD);
  else {
    int from = slotX(c.foes,c.gunner);
    ball(from+(x-from)*(dt-300)/300,168+137*(dt-300)/300);
    tag("Return fire!",98);
  }
}
void Game::drawDuel() {
  int x = effect_ ? shot_ : rivalX();
  bool lit = effect_ ? hit_ : ready();
  tag(effect_ ? (hit_ ? "Hit!" : "Splash! Try again") : "Fire when it turns gold",101);
  art::sprite(5,x,212,150,true);
  for (int i = 0; i < 64; ++i) {
    float a = .09817477f*i;
    int px = 240+int(44*cosf(a)), py = 212+int(44*sinf(a));
    canvas::disc(px,py,6,INK);
    canvas::disc(px,py,4,lit ? GOLD : CREAM);
  }
  for (int j = 0; j < duel_.left; ++j) {
    int px = 240+34*j-17*(duel_.left-1);
    gfx565::rect(px-14,290,5,34,INK);
    gfx565::rect(px-12,290,28,22,INK);
    gfx565::rect(px-8,294,21,14,PLUM);
  }
  if (effect_) ball(240,365-int(ms_-fired_)*160/600);
  button(0,lit ? "Fire!" : "Fire",lit);
}
}  // namespace goldwake
