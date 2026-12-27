#include "explore.h"
#include "gfx565.h"
#include "ground.h"
#include "uk_fonts.h"
#include "ui.h"
#include <cstdio>
#include <cstdlib>

namespace island {
namespace {
// The first three are visual matches. The last two have words first, with the same picture available as a hint.
struct Detail { int x, y; const char* line; const char* riddle = nullptr; };
struct Stop { Card card; const char *name, *code; Detail details[5]; };
constexpr Stop stops[] = {
  {Card::Cafe, "Lisbon", "terrace", {
    {315,168,"A ferry on the Tagus!"},
    {176,308,"Two tarts. Both mine."},
    {354,125,"A bridge over the river."},
    {124,197,"A tall green window.","I let the light in."},
    {311,304,"One coffee for the road.","I have a handle and a saucer."}}},
  {Card::Tram, "Alfama", "alfama", {
    {254,168,"A whale points the way."},
    {147,237,"Alfama is in Lisbon."},
    {368,211,"Sunlight fills the shop."},
    {179,88,"Hold tight on the hills!","I hang above the tram seats."},
    {251,278,"Blue blooms by blue tiles.","I grow beside the door."}}},
  {Card::Horta, "Horta", "horta", {
    {393,308,"Horta is on Faial Island."},
    {176,186,"A shady spot for lunch."},
    {286,236,"Red roofs by the sea."},
    {85,277,"Steps down to the boats.","I take you downhill on foot."},
    {60,172,"Flowers on the hotel wall.","I climb the wall in pink."}}},
  {Card::N_cap, "Akureyri", "akureyri", {
    {165,116,"A heart means stop here!"},
    {359,135,"Two towers on the hill."},
    {261,240,"A home by the fjord."},
    {201,301,"A very bright coat.","Who wore yellow today?"},
    {55,236,"Stripes above the shop.","I shade a shop with stripes."}}},
  {Card::N_stop, "Godafoss", "falls", {
    {342,208,"Sun and spray make a bow."},
    {161,153,"A rock splits the falls."},
    {302,309,"Rapids rush past the rock."},
    {251,68,"Snow above the falls.","I wear a cold white cap."},
    {67,262,"Gold on the riverbank.","I grow on the left bank."}}},
  {Card::N_harbour, "Husavik", "husavik", {
    {117,245,"A ring to keep you afloat."},
    {370,169,"A red roof up the hill."},
    {181,154,"A light on the cabin."},
    {278,52,"A duck above the deck!","I fly but never flap."},
    {78,173,"A sunny yellow house.","Left of the boat, I glow yellow."}}}
};
constexpr uint16_t INK = 0x0907, SEA = 0x11ca, PAPER = 0xff99, GOLD = 0xfe48, MINT = 0x7f36;
constexpr int BACK = 6, LEFT = 7, RIGHT = 8, PHOTO = 9;
constexpr int bx = 100, by = 94;
struct Box {
  int x, y, w, h = 68;
  bool has(int px, int py) const { return abs(px-x) < w/2 && abs(py-y) < h/2; }
};
constexpr Box bottom{240,401,178};
constexpr Box choice[2] = {{166,386,138},{314,386,138}};
Box row(int i) { return {240,177+i*94,304,82}; }
Box stamp(int i) { return {148+i/3*184,175+i%3*88,174,78}; }
int px(int v) { return v*3+1; }
void text(int x, int y, const char* s, uint16_t c = PAPER) {
  const auto& f = ukfont::FONT24;
  font::text(f, s, x - font::textWidth(f,s)/2, y-15, c);
}
void panel(Box b, uint16_t fill, uint16_t rim = PAPER) {
  int x = b.x-b.w/2, y = b.y-b.h/2;
  ground::mark(x-3,y-3,b.w+6,b.h+9);
  gfx565::roundRect({x-3,y-3,b.w+6,b.h+9},19,INK);
  gfx565::roundRect({x,y,b.w,b.h},16,rim);
  gfx565::roundRect({x+4,y+4,b.w-8,b.h-8},13,fill);
}
void key(Box b, const char* name, bool held, uint16_t fill = SEA) {
  panel(b,held ? PAPER : fill);
  text(b.x,b.y,name,held || fill != SEA ? INK : PAPER);
}
void arrow(bool down, int bx, int by) {
  ground::mark(bx-37,by-37,75,75);
  gfx565::circle(bx,by,37,INK);
  gfx565::circle(bx,by,33,PAPER);
  gfx565::circle(bx,by,29,down ? GOLD : SEA);
  gfx565::rect(bx-7,by-5,25,10,PAPER);
  for (int i=0; i<6; ++i) gfx565::rect(bx-19+i*3,by-2-i*3,3,4+i*6,PAPER);
}
void frame(int x, int y, int r) {
  ground::mark(x-r-2,y-r-2,2*r+8,2*r+8);
  for (int dx : {-1,1}) for (int dy : {-1,1}) {
    const int l=x+dx*r, t=y+dy*r;
    for (int i=0;i<2;++i) {
      gfx565::rect(l-(dx>0?15:0)-2+i*2,t-2+i*2,23-i*4,8-i*4,i?GOLD:INK);
      gfx565::rect(l-2+i*2,t-(dy>0?15:0)-2+i*2,8-i*4,23-i*4,i?GOLD:INK);
    }
  }
}
}  // namespace

void Passport::repair() {
  for (auto& s : stops) if (!s.puzzle.valid()) s.puzzle = {};
}
int Explore::entry(Card c) {
  if (c == Card::Cover || c == Card::N_end) return 205;
  if (c == Card::Menu || c == Card::MenuEarly || c == Card::ReplayMenu ||
      (c >= Card::N_menu0 && c <= Card::N_menu2)) return 81;
  return 0;
}
void Explore::button(int y, bool down, bool fresh) {
  key({240,y,178}, "Explore", down, MINT);
  if (fresh) ui::newDot565({51,(y-32)/3,57,22});
}
Card Explore::art() const { return stops[stop].card; }
View Explore::view(const Passport& p) const {
  constexpr const char* names[] = {"","world.0","places.0","passport.0","hunt.0","found.0","repair.0","peek.0","fixed.0"};
  if (scenic()) {
    const auto& s = p.stops[stop];
    return {names[page],stops[stop].code,"explore",s.photos < 5 ? s.photos : 5u};
  }
  if (page == PLACES) return {stop < 3 ? "places.0" : "places.1", "explore","explore",0};
  return {names[page],"explore","explore",0};
}
void Explore::world(Globe::Result result, TripStats& stats) {
  switch (result) {
    case Globe::BACK: page = OFF; break;
    case Globe::PASSPORT: page = BOOK; break;
    case Globe::PORTUGAL: case Globe::ICELAND:
      page = PLACES;
      stop = result == Globe::PORTUGAL ? 0 : 3;
      break;
    case Globe::SPIN: stats.note(Action::Spin); break;
    case Globe::INSPECT: stats.note(Action::Inspect); break;
    case Globe::MISS: stats.note(Action::Miss); break;
    default: break;
  }
}

namespace {
Detail target(int stop, unsigned n) {
  if (n < 5) return stops[stop].details[n];
  // Bonus close-ups travel around the middle of the picture, clear of the back arrow and buttons.
  // The next count after 255 is 6. Its reward uses detail 5, so show that clue before the tap too.
  const int i = (n - 5) % 250 + stop * 17;
  Detail d{119 + (i*97)%245, 160 + (i*61)%145, "Bonus photo!"};
  for (const auto& prior : stops[stop].details)
    if (abs(d.x-prior.x)<32 && abs(d.y-prior.y)<32) d.x += d.x < 240 ? 65 : -65;
  return d;
}
void progress(int x, int y, const Stamp& s) {
  for (int j=0;j<5;++j)
    gfx565::circle(x-36+j*14,y,5,s.photos>j ? GOLD : 0x4b4e);
  gfx565::rect(x+32,y-6,13,13,s.cards ? MINT : 0x4b4e);
}
}  // namespace

int Explore::hit(int x,int y) const {
  int dx = x-bx, dy = y-by;
  if (dx*dx+dy*dy <= 37*37) return BACK;
  if (!scenic()) {
    for (int i=0;i<6;++i) {
      if (page == BOOK ? stamp(i).has(x,y) : i/3 == stop/3 && row(i%3).has(x,y)) return i;
    }
  } else if (page == PUZZLE || page == PEEK) {
    if (bottom.has(x,y)) return LEFT;
    if (page == PUZZLE) return Postcard::cell(x,y);
  } else {
    if (choice[0].has(x,y)) return LEFT;
    if (choice[1].has(x,y)) return RIGHT;
    if (page == HUNT && y < 352) return PHOTO;
  }
  return -1;
}

bool Explore::find(int x, int y, Stamp& s, TripStats& stats) {
  auto d = target(stop,s.photos);
  if (abs(x-d.x) > 43 || abs(y-d.y) > 43) {
    stats.note(Action::Miss);
    if (++misses == 2) { hint = true; stats.note(Action::Hint); }
    return false;
  }
  earned = s.photos == 4 && s.cards;
  s.photos = s.photos == 255 ? 6 : s.photos+1;
  page = FOUND;
  return true;
}
bool Explore::swap(const Input& in, Stamp& s, TripStats& stats) {
  const int a = Postcard::cell(px(in.downX),px(in.downY));
  const int b = Postcard::cell(px(in.px),px(in.py));
  if (a < 0 || b < 0) return false;
  if (a != b) selected = a;
  if (selected < 0 || selected == b) {
    selected = selected == b ? -1 : b;
    return false;
  }
  stats.note(Action::Swap);
  if (s.puzzle.swap(selected,b)) {
    earned = !s.cards && s.photos >= 5;
    s.cards = s.cards == 255 ? 1 : s.cards+1;
    page = FIXED;
  }
  selected = -1;
  return true;
}

bool Explore::quiet(const Input& in,uint32_t ms) const {
  return (!in.down && !in.released) || ((page == FOUND || page == FIXED) && ms-touched < 450);
}
Explore::Move Explore::input(const Input& in, Passport& p, TripStats& stats, uint32_t ms) {
  if (quiet(in,ms)) return CHOOSE;
  const int key = hit(px(in.x),px(in.y)), start = hit(px(in.downX),px(in.downY));
  held = in.down && start == key ? key : -1;
  if (!in.released) return CHOOSE;
  Stamp& s = p.stops[stop];
  if (page == PUZZLE && start >= 0 && start < BACK) {
    touched = ms;
    return swap(in,s,stats) ? WRITE : CHOOSE;
  }
  if (start != key || key < 0) { stats.note(Action::Miss); return CHOOSE; }
  touched = ms;
  if (key == PHOTO) return find(px(in.x),px(in.y),s,stats) ? WRITE : CHOOSE;
  bool back = key == BACK || page == PEEK;
  choose(key,s,stats);
  return back ? RETURN : CHOOSE;
}
void Explore::choose(int key, Stamp& s, TripStats& stats) {
  if (key == BACK) {
    if (!scenic()) page = WORLD;
    else if (page == PEEK) page = PUZZLE;
    else if (page == PUZZLE) page = HUNT;
    else page = list;
  } else if (!scenic()) {
    list = page;
    stop = key;
    page = HUNT;
  } else if (page == PUZZLE || page == PEEK) {
    if (page == PUZZLE) stats.note(Action::Reveal);
    page = page == PEEK ? PUZZLE : PEEK;
    return;
  } else if (key == RIGHT && earned) page = BOOK;
  else if (key == RIGHT) {
    page = PUZZLE;
    s.puzzle.deal(stop+s.cards);
  } else if (page == HUNT) {
    hint = true;
    misses = 2;
    stats.note(Action::Hint);
    return;
  } else page = HUNT;
  earned = false;
  selected = -1;
  hint = false;
  misses = 0;
}

// Each stop leaves its own little postmark in the book.
static void emblem(int x,int y,int i,uint16_t color) {
  static constexpr uint16_t icons[][11] = {
    {0x120,0x090,0x120,0,0x7fe,0x405,0x405,0x406,0x204,0x1f8,0x7fe},
    {0x070,0x0a8,0x070,0x3fe,0x202,0x2aa,0x202,0x3fe,0x252,0x3fe,0x104},
    {0x020,0x038,0x02c,0x026,0x022,0x03e,0x020,0x7ff,0x202,0x1fc,0x222},
    {0,0x18c,0x3de,0x7ff,0x7ff,0x7ff,0x3fe,0x1fc,0x0f8,0x070,0x020},
    {0x3fe,0x7ff,0x249,0x249,0x241,0x249,0x209,0x249,0x249,0x555,0x2aa},
    {0,0x070,0x0f8,0x0a8,0x0ff,0x07c,0x720,0x7f8,0x3fc,0x1f8,0x555}
  };
  for (int j=0;j<11;++j) for (int k=0;k<11;++k)
    if (icons[i][j] & (1024>>k)) gfx565::rect(x+k*4-22,y+j*4-22,4,4,color);
}
void Explore::drawList(const Passport& p) const {
  ground::show(nullptr);
  gfx565::clear(INK);
  const bool book = page == BOOK;
  const auto color = stop<3 ? GOLD : MINT;
  text(240,48,book ? "Passport" : stop<3 ? "Portugal" : "Iceland",book ? PAPER : color);
  if (book) {
    text(204,94,"Portugal",GOLD);
    text(334,94,"Iceland",MINT);
  } else text(254,91,"Pick a place");
  arrow(held == BACK,bx,by);
  for (int i=0;i<6;++i) {
    if (!book && i/3 != stop/3) continue;
    drawStamp(p.stops[i],i);
  }
  text(240,428,"5 photos + 1 puzzle",PAPER);
}
void Explore::drawStamp(const Stamp& s, int i) const {
  const bool book = page == BOOK;
  const auto ink = i<3 ? GOLD : MINT;
  Box b = book ? stamp(i) : row(i%3);
  panel(b,held == i ? 0x344f : SEA,s.complete() ? ink : 0x4472);
  if (!book) emblem(141,b.y,i,ink);
  if (book && s.complete()) {
    emblem(b.x-53,b.y,i,ink);
    text(b.x+25,b.y,stops[i].name,ink);
    return;
  }
  text(book ? b.x : 264,b.y-13,stops[i].name,ink);
  progress(book ? b.x : 264,b.y+18,s);
}
static void sample(const Detail& d, const uint16_t* picture) {
  const bool aside = d.y < 141 && d.x < 322;
  int cx = aside ? 361 : 240, cy = aside ? 106 : 61;
  panel({cx,cy,94,92},INK,GOLD);
  for (int y=-20;y<20;y++) for (int x=-20;x<20;x++)
    gfx565::rect(cx+x*2,cy+y*2,2,2,picture[(d.y+y)*480+d.x+x]);
}

void Explore::drawHunt(const Stamp& s,const uint16_t* picture,uint32_t ms) const {
  bool won = page == FOUND;
  auto d = target(stop,s.photos - int(won));
  if (won || (page == HUNT && misses >= 2 && ms-touched < 2100))
    // The heart light sits 65 px from Back. Keep even the outer stroke clear of its 37 px radius.
    frame(d.x,d.y,won ? 21 : 23+int(ms/220%2)*3);
  else if (page == HUNT && (!d.riddle || hint)) sample(d,picture);
  if (page != HUNT && ms-touched < 450) return;
  caption(s,ms);
}
void Explore::caption(const Stamp& s, uint32_t ms) const {
  bool won = page == FOUND;
  auto d = target(stop,s.photos - int(won));
  char label[36];
  snprintf(label,sizeof label,"Find the match  %u/5",unsigned(s.photos)+1);
  const char* prompt = s.photos>=5 ? "Find the bonus shot" : label;
  if (d.riddle && !hint) prompt = d.riddle;
  if (won) prompt = d.line;
  if (page == FIXED) prompt = "Postcard fixed!";
  if (page == HUNT && misses == 1 && ms-touched < 1600) prompt = "Try another spot";
  if (earned) {
    panel({259,74,224,68},INK,MINT);
    emblem(182,74,stop,MINT);
    text(284,74,"Stamp won!",GOLD);
  }
  buttons(prompt,d.y);
}
void Explore::buttons(const char* prompt,int ty) const {
  int w = font::textWidth(ukfont::FONT24,prompt)+28;
  int y = ty > 260 && page != FIXED ? 163 : 320;
  panel({240,y,w,44},INK,INK);
  text(240,y,prompt,page == HUNT ? PAPER : GOLD);
  key(choice[0],page == HUNT ? "Hint" : earned ? "Bonus" : "Next clue",held == LEFT,page == HUNT ? SEA : GOLD);
  key(choice[1],earned ? "Passport" : page == FIXED ? "Mix again" : "Puzzle",held == RIGHT, MINT);
}
void Explore::draw(const Passport& p,const uint16_t* picture,uint32_t ms) const {
  if (!scenic()) return drawList(p);
  const auto& s = p.stops[stop];
  if (page == PUZZLE) {
    ground::show(nullptr);
    gfx565::clear(INK);
    text(240,42,stops[stop].name,GOLD);
    text(267,89,"Swap two tiles");
    s.puzzle.draw(picture,selected);
    key(bottom,"Peek",held == LEFT,MINT);
  } else {
    ground::show(picture);
    if (page == PEEK) key(bottom,"Back to tiles",held == LEFT);
    else drawHunt(s,picture,ms);
  }
  arrow(held == BACK,bx,by);
}
}  // namespace island
