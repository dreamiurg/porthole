#include "game.h"
#include <stdio.h>
#include "art.h"
#include "generated/fonts.h"
#include "howto.h"
#include "stamps.h"
#include "uk_fonts.h"

namespace lemon {
namespace {
constexpr auto rgb = rgb888_to_565;
constexpr auto INK = rgb(0x0b3845), CREAM = rgb(0xfff8df), SUN = rgb(0xffd445), SEA = rgb(0x118997);
constexpr auto GREEN = rgb(0x006953), RED = rgb(0xaa3620), ORANGE = rgb(0xcd6e16), PINK = rgb(0xf54566);
constexpr uint16_t PAPER[] = {rgb(0xffefbd), rgb(0xa6dfd2), rgb(0xffc4aa)};
constexpr const char* GEAR[] = {"", "Table", "Press", "Both"};
constexpr const char* SPOTS[] = {"School", "Pier", "Park"};

struct Number {
  char str[48];
  Number(const char* pattern, int a, int b = 0) { snprintf(str, sizeof str, pattern, a, b); }
  operator const char*() const { return str; }
};
void text(const char* words, int x, int y, uint16_t color = INK, const font::Font& f = FONT28) {
  font::text(f, words, x - font::textWidth(f, words) / 2, y - f.lineHeight / 2, color);
}
void small(const char* words, int y, uint16_t color = INK) { text(words, 240, y, color, FONT22); }
void pill(int x, int y, int w, int h, uint16_t color) {
  gfx565::roundRect({x - w / 2, y - h / 2, w, h}, std::min(26, h / 2), color);
}
void tag(const char* words, int y, const font::Font& f = FONT28) {
  pill(240, y, font::textWidth(f, words) + 40, f.lineHeight + 14, INK);
  text(words, 240, y, CREAM, f);
}
void coin(int x, int y, int r) {
  canvas::disc(x, y + 2, r, ORANGE);
  canvas::disc(x, y, r, SUN);
  canvas::disc(x, y, r - 2, CREAM);
  canvas::disc(x, y, r - 4, SUN);
  int d = r / 2;
  const int star[] = {x-d,y, x,y-d, x+d,y, x,y+d};
  canvas::poly(star, 4, rgb(0xa25710));
}
void berry(int x, int y) {
  canvas::disc(x, y + 2, 13, PINK);
  canvas::disc(x - 5, y - 9, 6, GREEN);
  canvas::disc(x + 4, y - 11, 5, GREEN);
  for (int i : {-5, 4}) canvas::disc(x + i, y + 3, 2, CREAM);
}
void cup(int x, int y, bool pink, int size, int level = 100) {
  const int h = size / 2, w = size * 2 / 5;
  auto fill = [&](int d, int top, uint16_t c) {
    const int p[] = {x-w+d,y+top, x+w-d,y+top, x+w-4-d,y+h-d, x-w+4+d,y+h-d};
    canvas::poly(p, 4, c);
  };
  fill(0, -h+6, INK);
  fill(3, -h+9, CREAM);
  if (level) fill(5, h-5-(size-20)*level/100, pink ? PINK : SUN);
  gfx565::rect(x+2, y-h-5, 4, 18, RED);
  gfx565::rect(x+2, y-h-6, 11, 4, RED);
  if (pink) berry(x-w+1,y-h+6);
  else canvas::disc(x-w+1, y-h+6, size/5, SUN);
}
void purse(int x, int y, int cash) {
  pill(x,y-5,36,26,INK);
  coin(x,y-12,13);
  pill(x,y+4,42,28,INK);
  pill(x,y+4,36,22,ORANGE);
  canvas::disc(x+11,y+4,4,CREAM);
  text(Number("%d",cash),x+66,y,GREEN,FONT22);
}
void wallets(const Save& s) {
  pill(240,106,322,54,INK);
  gfx565::rect(239,88,2,36,CREAM);
  text(Number("Cart %d",int(s.live.day ? s.live.cash : s.daily.cash)),160,106,CREAM,FONT22);
  text(Number("Town %d",int(s.cash)),320,106,SUN,FONT22);
}
void awning() {
  gfx565::clear(SEA);
  for (int i = 0; i < 8; ++i) {
    auto c = i % 2 ? CREAM : SUN;
    gfx565::rect(i*60, 0, 60, 48, c);
    canvas::disc(i*60+30, 48, 30, c);
  }
}
void panel(const char* title, const font::Font& f = FONT28) {
  awning();
  pill(240, 249, 358, 304, INK);
  pill(240, 245, 352, 300, CREAM);
  for (int i = -8; i <= 8; ++i) canvas::disc(240+i*19, 395, 6, SEA);
  tag(title, 104, f);
}
void how(bool cart) {
  gfx565::clear(rgb(0x1e8796));
  constexpr howto::Look look = {CREAM, SUN, SEA, SUN, INK, rgb(0xf4bc88), INK,
    [](const char* s, int x, int top, uint16_t c, bool) { text(s,x,top+13,c,FONT28); }};
  howto::Card card;
  card.begin(howto::TAP, true);
  if (cart) howto::draw(card, {"Make lemonade.", "Pick a price. Will they buy?", howto::TAP}, look);
  else howto::draw(card, {"Tap Open. Pick a spot.", "Choose a price. Pour!", howto::TAP}, look);
}
}  // namespace

void Game::button(int i, const char* label, bool gold, const char* detail) {
  const auto& k = keys_[i-1];
  int w = k.w*3, h = k.h*3, x = k.x*3, y = k.y*3;
  const canvas::Box b{x-w/2,y-h/2,x+w/2,y+h/2};
  y += canvas::raised(b, 23, {INK, rgb(0xfffdfa), gold ? SUN : CREAM}, down_ == i) - 3;
  const auto& f = font::textWidth(FONT28,label) <= w-14 ? FONT28 : FONT22;
  text(label,x,y-(detail ? 14 : 0),INK,f);
  if (detail) text(detail,x,y+16,GREEN,FONT22);
}
void Game::drawHome() {
  picture_.draw();
  wallets(s_);
  const int x = 228, y = 309 + (down_ == 3 ? 4 : 0);
  canvas::disc(x,y+2,32,INK);
  canvas::disc(x,y,29,PAPER[s_.tint]);
  stamp(s_.stamp,x,y,44);
  button(1,shop() ? "Menu" : "Build",!shop() && s_.cash >= SHOP);
  button(2,"Open",true);
  button(4,"Cart");
}
void Game::drawMap() {
  picture_.draw();
  tag("Sell where?", 103);
  for (int i = 0; i < 3; ++i) {
    Stand st = stand(s_);
    st.place = Place(i);
    const Crowd c = crowd(st);
    const int x = keys_[i].x * 3, y = (i == 2 ? 396 : 265) + (down_ == i+1 ? 4 : 0);
    pill(x,y+3,136,62,INK);
    pill(x,y,132,60,down_ == i+1 ? SUN : CREAM);
    text(SPOTS[i],x,y-13);
    text(Number("%d guests",c.n+c.more),x,y+14,GREEN,FONT22);
  }
}

namespace {
void budget(int x, int y, int value, bool count) {
  pill(x,y+2,78,50,INK);
  pill(x,y,74,46,CREAM);
  if (count) {
    for (int i = 0; i < value; ++i) coin(x + (2*i+1-value)*8,y,9);
  } else {
    if (value == 4) berry(x-13,y);
    else coin(x-13,y,14);
    text(Number("%d",value),x+14,y);
  }
}
void priceButton(const Key& k, bool down, int price) {
  int x = k.x*3, y = k.y*3;
  y += canvas::raised({x-63,y-36,x+63,y+36},24,{INK,CREAM,SUN},down)-3;
  coin(x-19,y,20);
  text(Number("%d",price),x+21,y,INK,FONT36);
}
}  // namespace

void Game::drawCrowd() {
  const Crowd c = crowd(stand(s_));
  picture_.draw();
  if (page_ == Page::Price) {
    tag("Price? Cup costs 1",101,FONT22);
    drawOrders(c.n,c.front,0);
    if (c.more) tag(Number(s_.place == Place::Park ? "Table guests have %d and %d" : "Ferry guests have %d and %d",
                           c.extra[0], c.extra[1]),320,FONT22);
    priceButton(keys_[0],down_ == 1,2);
    priceButton(keys_[1],down_ == 2,3);
    return;
  }
  const Bill b = sale(stand(s_),false);
  const bool extra = page_ == Page::Extra;
  const int num = extra ? b.more : b.count - b.more;
  if (extra) tag(s_.place == Place::Park ? "Table for 2" : "Ferry stop",99);
  else if (b.used) tag(Number("Plain %d   Berry 4",s_.price),99,FONT22);
  else tag(Number("%d per cup",s_.price),99);
  drawOrders(extra ? 2 : c.n, extra ? c.extra : c.front, num);
  if (pouring_) {
    const int fruit = extra ? 0 : b.used;
    tag(Number("Costs %d   Keep %d",num+fruit,(num-fruit)*(s_.price-1)+2*fruit),394,FONT22);
  } else {
    if (!num) tag(b.room ? "Too much for us!" : "Sold out! Try a press.",319,FONT22);
    button(1,num ? Number("Pour %d",num).str : "Next",true);
  }
}

void Game::drawOrders(int n, const int* budgets, int num) {
  int served = 0;
  const int progress = std::min(100, pourMs()/4);
  for (int i = 0; i < n; ++i) {
    const int value = budgets[i];
    const int x = 3 * guestX(i,n);
    budget(x,163,value,counts_ & (1 << i));
    if (served >= num || value < s_.price) continue;
    ++served;
    cup(readers() ? 182+i*111 : x,readers() ? 292 : 324,value == 4,50,progress);
    if (progress == 100) coin(x,290-(pourMs()-400)/6,17);
  }
}

void Game::drawSign() {
  panel("Post a sign?");
  pill(148,219,105,136,SEA);
  cup(148,212,false,73);
  text("+2 guests",308,161);
  int budget = crowd(stand(s_)).visitors[0];
  text(Number("Have %d and %d",budget,budget),308,200,INK,FONT22);
  const int room = sale(stand(s_),false).room;
  text(Number(room == 1 ? "%d cup left" : "%d cups left",room),308,237,RED,FONT22);
  text("Costs 2",308,278);
  small(Number("Keep %d per cup",s_.price-1),323,GREEN);
  button(1,"Skip");
  button(2,"Post",true);
}
void Game::drawTill() {
  const Stand before = receipt(s_);
  Bill b = sale(before,s_.posted);
  if (b.fee) panel(Number("Sign sold %d",b.added));
  else panel("My till");
  for (int i = 0; i < b.count; ++i) cup(240 + (2*i+1-b.count)*21,159,i<b.used,34);
  const int amounts[] = {b.sales, b.profit-b.sales, b.profit};
  const char* labels[] = {"Sales","Costs","Profit"};
  const uint16_t colors[] = {INK,RED,GREEN};
  for (int i = 0; i < 3; ++i) {
    int y = 201+i*43;
    text(labels[i],159,y,colors[i]);
    text(Number("%+d",amounts[i]),309,y,colors[i]);
    coin(355,y,13);
  }
  for (int i = 91; i < 385; i += 19) gfx565::rect(i,263,11,2,SEA);
  pill(240,329,307,48,PAPER[0]);
  small(Number("Cash %d to %d",before.cash,s_.cash),317);
  if (b.used) small("Berry paid earlier",340);
  else if (!shop() && s_.cash < SHOP) small(Number("%d more for a shop",SHOP-s_.cash),340,GREEN);
  else if (!shop()) small("You can build a shop!",340,GREEN);
  else if (s_.stamps == 7) small("Menu > Square for stories",340,GREEN);
  else small(s_.gear == Gear::Both ? "Try a new price!" : "16 for both tools",340,GREEN);
  button(1,"Why?");
  button(2,!shop() && s_.cash >= SHOP ? "Build" : "Done",true);
}
void Game::drawWhy() {
  Stand old = receipt(s_);
  Bill b = sale(old,s_.posted);
  panel("My sales");
  if (!s_.posted) old.price = 5 - old.price;
  Bill alt = sale(old,false);
  small(Number(b.count == 1 ? "%d cup costs 1" : "%d cups cost %d",b.count,b.count),162);
  if (b.used) small("1 berry paid earlier",192);
  if (s_.posted) {
    small(Number("Sign cost 2, sold %d more",b.added),231);
    text(Number("No sign? Keep %d",alt.profit),240,269,GREEN);
  } else {
    text(Number(b.used ? "What if plain %d, berry 4?" : "At %d each instead",old.price),240,230);
    small(Number(alt.count == 1 ? "%d cup, %d profit" : "%d cups, %d profit",alt.count,alt.profit),268,GREEN);
  }
  if (shop()) small("Menu > Square for stories",317);
  else for (int i = 0; i < alt.count; ++i) cup(240+(2*i+1-alt.count)*22,318,false,34);
  button(1,"Done",true);
}

void Game::drawMenu() {
  awning();
  tag("My shop",99);
  button(1,"Gear",false,GEAR[(int)s_.gear]);
  button(2,"Berries",false,Number("%d left",s_.berries));
  int count = 0;
  for (int i = s_.stamps; i; i >>= 1) count += i & 1;
  button(3,"My sign",false,Number("%d stamps",count));
  button(4,"Square",true,s_.dogs ? "Pets" : "Books");
  tag(Number("Cash %d",s_.cash),408,FONT22);
}
namespace {
void fixture(int x, bool press, int offset) {
  const int y = offset + 17;
  if (press) {
    pill(x,227+y,83,10,INK);
    gfx565::rect(x-36,177+y,10,52,INK);
    gfx565::rect(x+2,174+y,9,23,INK);
    const int handle[] = {x-34,176+y,x+28,165+y,x+32,175+y,x-33,188+y};
    canvas::poly(handle,4,INK);
    pill(x+28,170+y,30,13,RED);
    pill(x+6,198+y,50,14,ORANGE);
    pill(x+6,208+y,45,11,SUN);
  } else {
    for (int dx : {-42,42}) {
      gfx565::rect(x+dx-4,208+y,8,23,INK);
      pill(x+dx,207+y,33,12,SEA);
    }
    gfx565::rect(x-4,185+y,9,42,INK);
    pill(x,228+y,40,9,INK);
    pill(x,187+y,80,14,RED);
    cup(x,177+y,false,24);
  }
}
}  // namespace
void Game::drawGear() {
  awning();
  tag(shop() ? "My gear" : "New shop",98);
  if (shop()) tag(Number("Cash %d",s_.cash),142,FONT22);
  else tag(Number(s_.cash >= SHOP ? "Cost %d" : "%d of 12 coins",std::min((int)s_.cash,SHOP)),142,FONT22);
  for (int i = 1; i <= 2; ++i) {
    const int x = keys_[i-1].x*3;
    const int offset = canvas::raised({x-84,171,x+84,315},22,{INK,CREAM,s_.gear == Gear(i) ? SUN : CREAM},down_ == i);
    fixture(x,i == 2,offset);
    text(GEAR[i],x,264+offset);
    text(i == 1 ? "2 park seats" : "2 more cups",x,291+offset,GREEN,FONT22);
  }
  if (s_.gear == Gear::Both) button(3,"Both fitted",true);
  else if (shop()) button(3,"Fit both for 16",true);
  else button(3,s_.cash < SHOP ? "Go sell" : "Later",true);
}
void Game::drawPreview() {
  picture_.draw();
  const int costNow = cost(s_,pick_);
  const bool ready = s_.cash >= costNow;
  tag(pick_ == Gear::Table ? "2 park seats" : pick_ == Gear::Press ? "2 more cups at pier" : "Table and press",98,FONT22);
  if (!ready) tag(Number("Save %d more",costNow-s_.cash),152,FONT22);
  else if (costNow) tag(Number("Pay %d   Keep %d",costNow,s_.cash-costNow),152,FONT22);
  else tag("Free swap",152,FONT22);
  button(1,!ready ? "Go sell" : !costNow ? "Swap" : Number("Buy %d",costNow).str,true);
}
void Game::drawBerries() {
  if (page_ == Page::Crate) {
    panel("Buy berries?");
    for (int i : {-20,20}) berry(240+i,172);
    small(Number("Pay 2   Keep %d",s_.cash-2),227);
    small("Add to menu now?",266);
    button(1,"Cancel");
    button(2,"Buy",true);
    return;
  }
  panel("Berry bar");
  berry(121,165);
  text(Number("%d left   Cash %d",s_.berries,s_.cash),250,166,INK,FONT22);
  small("A berry drink sells for 4.",213);
  small("One guest wants one.",242);
  if (s_.berries) button(2,s_.special ? "On menu. Take off?" : "Add to menu",!s_.special);
  else small("2 berries cost 2 coins.",294,GREEN);
  button(1,canStock() ? "Buy 2 for 2" : s_.cash < 2 ? "Go sell" : "Done",true);
}
void Game::drawPaint() {
  awning();
  tag("My sign",104);
  canvas::disc(240,237,86,INK);
  canvas::disc(240,234,82,PAPER[tint_]);
  stamp(stamp_,240,234,96);
  button(1,"<");
  button(2,">");
  button(3,"Tint");
  button(4,"Stamp it",true);
}
void Game::drawSquare() {
  const bool pick = page_ == Page::Move, pets = pick ? pets_ : s_.dogs;
  picture_.draw();
  if (pick) {
    tag("Left shop",99);
    tag(pets ? "Pet shop" : "Bookshop",318);
    button(1,"<");
    button(2,">");
    button(3,pets == s_.dogs ? "Keep" : "Move in",true);
  } else {
    button(1,"Swap");
    button(2,pets ? "Walk" : "Read",true);
  }
}
void Game::drawStory() {
  struct Leaf { const char *first, *second, *left = nullptr, *right = nullptr; };
  static constexpr Leaf pages[][7] = {
    {
      {"A page is gone!", "Where is it?", "Lift loaf", "Peek in bag"},
      {"A page of crumbs!", "It says MEOW!", "Meow back", "Read on"},
      {"The page is a cat!", "Its tail is blank.", "Draw fish", "Draw moon"},
      {"The book purrs.", "So do we!"},
      {"The lost page hops", "like a kitten!"},
      {"The cat eats it!", "Draw one more."},
      {"The cat curls up", "on the moon."}
    },{
      {"Three wet noses.", "Which way now?", "Find tracks", "Call pups"},
      {"Tracks lead to", "a big puddle!", "Jump in", "Tiptoe"},
      {"Three sticks!", "What can we make?", "A star", "A tent"},
      {"SPLASH! Look at", "your muddy paws!"},
      {"The pups copy", "your tiny steps."},
      {"The sticks cross.", "A star is born!"},
      {"Three noses peek", "out of one tent."}
    }
  };
  picture_.draw();
  const Leaf& leaf = pages[s_.dogs][s_.branch];
  pill(240,115,285,72,CREAM);
  small(leaf.first,102);
  small(leaf.second,129);
  if (!leaf.left) {
    pill(240,181,242,52,INK);
    pill(156,181,44,44,CREAM);
    stamp(award(s_),156,181,38);
    text(newStamp_ ? "New stamp!" : "Saved stamp",265,181,CREAM,FONT22);
  }
  button(1,leaf.left ? leaf.left : "Square");
  button(2,leaf.right ? leaf.right : "Stamp it",true);
}
void Game::drawShop() {
  switch (page_) {
    case Page::Menu: drawMenu(); break;
    case Page::Gear: case Page::Build: drawGear(); break;
    case Page::Preview: drawPreview(); break;
    case Page::Berries: case Page::Crate: drawBerries(); break;
    case Page::Paint: drawPaint(); break;
    case Page::Square: case Page::Move: drawSquare(); break;
    case Page::Story: drawStory(); break;
    default: break;
  }
}
namespace {
void lemonIcon(int x, int y) {
  canvas::disc(x+11,y-12,7,GREEN);
  canvas::disc(x+18,y-14,5,GREEN);
  pill(x,y+3,36,26,ORANGE);
  pill(x,y,36,26,SUN);
  canvas::disc(x-7,y-5,3,CREAM);
}
void cube(int x, int y) {
  const int edge[] = {x-18,y-10, x,y-20, x+18,y-10, x+18,y+10, x,y+20, x-18,y+10};
  const int top[] = {x-14,y-9, x,y-17, x+14,y-9, x,y-2};
  const int left[] = {x-15,y-6, x-1,y+1, x-1,y+16, x-15,y+8};
  const int right[] = {x+15,y-6, x+2,y+1, x+2,y+16, x+15,y+8};
  canvas::poly(edge,6,INK);
  canvas::poly(top,4,rgb(0xffffff));
  canvas::poly(left,4,rgb(0xe0f4ff));
  canvas::poly(right,4,rgb(0x90d3ef));
}
void glass(int x, int y) {
  const int edge[] = {x-17,y-18, x+17,y-18, x+13,y+18, x-13,y+18};
  const int fill[] = {x-14,y-15, x+14,y-15, x+10,y+15, x-10,y+15};
  canvas::poly(edge,4,INK);
  canvas::poly(fill,4,rgb(0xe0f4ff));
  gfx565::rect(x-7,y-12,6,22,rgb(0xffffff));
}
void drink(int x, int y, bool sweet, int size = 42, int level = 100) {
  cup(x,y,false,size,level);
  if (!sweet) return;
  canvas::disc(x,y+5,10,ORANGE);
  const int star[] = {x-9,y+5, x,y+1, x+9,y+5, x,y+9};
  canvas::poly(star,4,CREAM);
  const int shine[] = {x,y-4, x+4,y+5, x,y+14, x-4,y+5};
  canvas::poly(shine,4,CREAM);
}
void recipe(int y, bool sweet) {
  int x = sweet ? 122 : 158;
  glass(x,y);
  text("+",x+40,y);
  lemonIcon(x+80,y);
  if (sweet) { text("+",x+120,y); cube(x+160,y); x += 80; }
  text("=",x+120,y);
  drink(x+165,y,sweet,48);
}
void tray(int y, int w, int h) {
  pill(240,y+2,w+6,h+6,INK);
  pill(240,y,w,h,CREAM);
}
void stock(int fruit, int sugar) {
  pill(240,97,sugar < 0 ? 136 : 190,46,INK);
  int x = sugar < 0 ? 222 : 175;
  lemonIcon(x,97);
  text(Number("%d",fruit),x+37,97,CREAM);
  if (sugar < 0) return;
  gfx565::rect(239,83,2,28,CREAM);
  cube(269,97);
  text(Number("%d",sugar),307,97,CREAM);
}
void times(int x, int y) {
  for (int a = -6; a <= 6; ++a)
    for (int s : {-1,1}) canvas::disc(x+a,y+s*a,2,INK);
}
void sum(int y, int n, int value, bool sweet, bool cost = false) {
  const int x = cost && sweet ? 110 : 132;
  text(Number("%d",n),x,y);
  if (cost) {
    lemonIcon(x+31,y);
    if (sweet) cube(x+60,y);
  } else drink(x+32,y,sweet);
  times(202,y);
  text(Number("%d",value),231,y);
  coin(258,y,14);
  text("=",289,y);
  text(Number("%d",n*value),325,y);
  coin(362,y,15);
}
int place(int mask, int i) {
  if (!(mask & (1 << i))) return i < 2 ? -64 : 544;
  const int before = __builtin_popcount(mask & ((1 << i)-1));
  return 240 + 48*(2*before+1-__builtin_popcount(mask));
}
}  // namespace

void Game::drawMouse() {
  const Daily& d = s_.daily;
  picture_.mouse();
  const bool first = d.stage == Stage::Mouse, sugar = d.stage == Stage::Sweet;
  tray(103,first ? 280 : 224,46);
  small(first ? "Lemonade, please!" : sugar ? "I like it sweet!" : "Thank you!",103);
  if (first) { coin(214,278,21); coin(266,278,21); }
  else { drink(240,275,sugar,70); tag(sugar ? "Buy sugar on Day 4!" : "You got 2 coins!",337,FONT22); }
  button(1,first ? "Serve" : sugar ? "My stand" : "Set a price",true);
  if (first) drink(167,369,false,58);
}
void Game::drawIntro() {
  const Daily& d = s_.daily;
  if (d.stage == Stage::Mouse || d.stage == Stage::Thanks || d.stage == Stage::Sweet) { drawMouse(); return; }
  picture_.draw();
  const bool mix = d.stage == Stage::Mix;
  if (keys_[2].w) {
    pill(278,102,205,48,INK);
    text("A gift from Dad",278,102,CREAM,FONT22);
    button(3,"Town");
  } else tag(mix ? "One cup" : "A gift from Dad",103);
  if (d.stage == Stage::Sample) {
    tray(286,288,54);
    cube(144,286);
    text("One sugar cube!",266,286,INK,FONT22);
    tag("Try it for free.",337,FONT22);
    button(1,"Try it",true);
    return;
  }
  const int y = 308 + (down_ == 2 ? 4 : 0);
  tray(y,282,94);
  if (mix) recipe(y,false);
  else for (int x = 144; x <= 336; x += 48) lemonIcon(x,y);
  button(1,mix ? "Mix!" : "Take lemons",true);
}

void Game::drawDay() {
  const Daily& d = s_.daily;
  picture_.draw();
  if (closed(d)) tag("Closed for today",103);
  else {
    const int x = d.town ? 280 : 240;
    if (d.town) button(3,"Town");
    pill(x,102,208,48,INK);
    text(Number("Day %d",d.day),x-50,102,CREAM);
    for (int i = 0; i < 4; ++i) {
      canvas::disc(x+12+i*23,102,8,CREAM);
      canvas::disc(x+12+i*23,102,6,i < d.turns ? SUN : INK);
    }
  }
  tray(285,308,50);
  if (!d.lemons) {
    pill(143,254,102,104,INK);
    pill(143,255,96,98,CREAM);
    lemonIcon(143,237);
    text("0",143,282,RED,FONT36);
  } else {
    lemonIcon(125,285);
    text(Number("%d",d.lemons),164,285);
  }
  if (d.day == 4) { cube(219,285); text(Number("%d",d.cubes),251,285); }
  purse(285,285,d.cash);
}
namespace {
const char* tomorrow(const Daily& d) {
  if (d.day == 1) return "Lemon shop tomorrow!";
  if (d.day == 2 && d.won >= 2) return "Sugar tomorrow!";
  return d.day == 3 ? "Sugar shop tomorrow!" : "More tomorrow!";
}
}  // namespace
void Game::drawStand() {
  const Daily& d = s_.daily;
  drawDay();
  if (closed(d)) {
    tag(tomorrow(d),334,FONT22);
    button(1,"What if?",true);
    button(2,"Town",false,Number(s_.cash == 1 ? "%d coin" : "%d coins",int(s_.cash)));
    return;
  }
  tag(d.gift ? "A lemon from Dad" : keys_[1].w && !d.cubes ? "Sugar for sale!" : !d.lemons ? "Out of lemons!" :
      hasRest(d) ? "Still in line!" : d.sweet ? "Sweet lemonade!" : "Lemonade!",334,FONT22);
  button(1,d.lemons ? "Set price" : d.cash ? "Buy lemons" : "Ask Dad",true);
  if (keys_[1].w) button(2,"Buy sugar",!d.cubes);
}

void Game::stepper(int y) {
  if (keys_[0].w) button(1,"-");
  else { pill(105,y,76,64,rgb(0xdde1ca)); text("-",105,y); }
  if (keys_[1].w) button(2,"+");
  else { pill(375,y,76,64,rgb(0xdde1ca)); text("+",375,y); }
}

void Game::drawMarket() {
  const Daily& d = s_.daily;
  auto ingredient = d.sugarShop ? cube : lemonIcon;
  panel(d.sugarShop ? "Sugar" : "Lemons");
  ingredient(195,155);
  text("=",240,155);
  coin(280,153,20);
  stepper(219);
  text(Number("%d",d.qty),185,219);
  times(214,219);
  text(Number("1 = %d",d.qty),263,219);
  for (int i = 0; i < d.qty; ++i) ingredient(240 + (2*i+1-d.qty)*23,269);
  button(3,Number("Buy %d",d.qty),true);
  ingredient(309,324);
  pill(240,403,276,48,INK);
  coin(131,403,15);
  char cash[36];
  snprintf(cash,sizeof cash,"%d - %d = %d",int(d.cash),d.qty,int(d.cash)-d.qty);
  text(cash,259,403,CREAM,FONT22);
}

void Game::drawVisitors(const Quote& q) {
  int xs[4];
  const int t = pouring_ ? 10 : int(cartFrame());
  for (int i = 0; i < 4; ++i)
    xs[i] = (place(oldMask_,i)*(10-t) + place(q.mask,i)*t)/10;
  picture_.counter(xs,q.mask & ~oldMask_,2*std::min(t,10-t));
  if (!pouring_ && s_.daily.stage == Stage::Taste) return;
  const bool sugar = pouring_ ? s_.daily.last.sweet : sweet();
  int n = 0;
  for (int i = 0; i < 4 && n < q.sold; ++i) {
    if (!(q.mask & (1 << i))) continue;
    int dt = pourMs() - n++ * 450;
    drink(xs[i],212,sugar,34,pouring_ ? std::clamp(dt/3,0,100) : 100);
    if (pouring_ && dt >= 270 && dt < 760)
      coin(xs[i]+18,199-(dt-270)/6,16);
  }
}
void Game::drawServing(const Quote& q) {
  const Order& o = s_.daily.last;
  const int n = std::min((pourMs()+150)/450,q.sold);
  stock(o.lemons-n,s_.daily.day == 4 ? o.cubes - n*o.sweet : -1);
  tray(309,306,68);
  sum(309,n,o.price,o.sweet);
  tag(Number("+%d",n*o.price),387,FONT36);
}
void Game::sugarKey(int i, bool added) {
  button(i,"",true);
  const Key& k = keys_[i-1];
  int y = 3*k.y + (down_ == i ? 3 : -3);
  text(added ? "-" : "+",3*k.x-23,y);
  cube(3*k.x+15,y);
}
void Game::drawTaste(const Quote& q) {
  const bool added = s_.daily.trial;
  tag("Try sugar",98);
  pill(240,263,323,53,PAPER[0]);
  drink(120,263,added);
  text("= 3",165,263);
  coin(206,262,14);
  gfx565::rect(235,246,2,34,INK);
  text(Number("%d want a cup",__builtin_popcount(q.mask)),316,263,INK,FONT22);
  recipe(323,added);
  sugarKey(1,added);
  if (added) button(2,"Taste",true);
}
namespace {
void offer(const Quote& q, int price, bool sweet, bool compare) {
  pill(240,335,324,51,PAPER[0]);
  if ((compare && q.cost) || q.net < 0) {
    char net[28];
    snprintf(net,sizeof net,"%d - %d = %d",q.got,q.sold*q.cost,q.net);
    if (q.net < 0) {
      lemonIcon(110,334);
      cube(143,334);
      text(Number("= %d",q.cost),188,335,INK,FONT22);
      coin(220,334,13);
      gfx565::rect(244,318,2,34,INK);
      text(net,316,335,RED,FONT22);
      coin(380,334,13);
    } else {
      text(net,222,335,GREEN);
      coin(335,334,16);
    }
  } else sum(335,q.sold,price,sweet);
}
}  // namespace
void Game::drawChoices(const Quote& q) {
  const Daily& d = s_.daily;
  if (comparing_) tag("What if?",98);
  else stock(d.lemons,d.day == 4 ? d.cubes : -1);
  stepper(267);
  pill(240,266,176,66,INK);
  drink(193,266,sweet());
  text(Number("= %d",price()),245,266,CREAM,FONT36);
  coin(297,265,16);
  if (keys_[2].w) sugarKey(3,sweet());
  if (!comparing_ && !d.changed) { button(4,"Try +",true); return; }
  offer(q,price(),sweet(),comparing_);
  if (comparing_) button(4,d.stage == Stage::Stand ? "Back" : "Receipt",true);
  else if (q.stop && d.lemons > 1) button(4,"Sell 1",true,"3 wait");
  else if (keys_[3].w) button(4,"Sell",true);
  else {
    int x = keys_[2].w ? 306 : 240;
    pill(x,393,136,58,rgb(0xdde1ca));
    text("Too high",x,393,INK,FONT22);
  }
}
void Game::drawLine() {
  Quote q = orders();
  drawVisitors(q);
  if (pouring_) drawServing(q);
  else if (s_.daily.stage == Stage::Taste) drawTaste(q);
  else drawChoices(q);
}

void Game::drawCartBill() {
  const Daily& d = s_.daily;
  const Order& o = d.last;
  Quote q = orders();
  panel(Number(q.sold == 1 ? "%d cup sold" : "%d cups sold",q.sold));
  for (int i = 0; i < q.sold; ++i) drink(170+(2*i+1-q.sold)*23,160,o.sweet);
  purse(281,161,d.cash);
  sum(213,q.sold,o.price,o.sweet);
  pill(240,324,306,54,PAPER[0]);
  char total[40];
  if (q.cost) {
    sum(266,q.sold,q.cost,o.sweet,true);
    snprintf(total,sizeof total,"%s %d - %d = %d",q.net < 0 ? "Lost" : "Kept",q.got,q.sold*q.cost,q.net);
  } else {
    lemonIcon(154,266);
    snprintf(total,sizeof total,"%d - %d = %d",o.lemons,q.sold,d.lemons);
    text(total,265,266);
    snprintf(total,sizeof total,"Now %d + %d = %d",int(o.cash),q.got,int(d.cash));
  }
  text(total,223,324,q.net < 0 ? RED : GREEN,FONT22);
  coin(358,323,15);
  button(1,"What if?");
  button(2,hasRest(d) ? "Set price" : closed(d) ? "Finish" : "Next",true,hasRest(d) ? "3 waiting" : nullptr);
}
void Game::drawCart() {
  const Stage stage = s_.daily.stage;
  if (comparing_ || pouring_ || stage == Stage::Line || stage == Stage::Taste) drawLine();
  else if (stage == Stage::Receipt) drawCartBill();
  else if (stage == Stage::Shop) drawMarket();
  else if (stage == Stage::Stand) drawStand();
  else drawIntro();
  const bool back = comparing_ || stage == Stage::Mix || stage == Stage::Shop ||
                    stage == Stage::Line || stage == Stage::Taste || stage == Stage::Receipt;
  ui::sign565(back,down_ == -1);
}

#include "offer.h"
#include "projects_ui.h"
#include "counter.h"
#include "scores_ui.h"

void Game::drawTrophy() {
  const Key& k = keys_[3];
  button(4,"");
  trophy(k.x*3,k.y*3+(down_ == 4 ? 3 : -3));
  if (!s_.replaying && s_.replay.day) {
    const int x = k.x*3+23, y = k.y*3+17;
    canvas::disc(x,y,15,GREEN);
    const int play[] = {x-5,y-8,x+8,y,x-5,y+8};
    canvas::poly(play,3,CREAM);
  } else if ((news_ && news_->isNew("scores")) || newReplay())
    ui::newDot565({k.x-k.w/2,k.y-k.h/2,k.w,k.h});
}

void Game::draw() {
  switch (page_) {
    case Page::Replay: drawReplay(); break;
    case Page::Live: drawLive(); return;
    case Page::Cart: drawCart(); return;
    case Page::How: how(startCart()); break;
    case Page::Home: drawHome(); break;
    case Page::Map: drawMap(); break;
    case Page::Price: case Page::Pour: case Page::Extra: drawCrowd(); break;
    case Page::Sign: drawSign(); break;
    case Page::Till: drawTill(); break;
    case Page::Why: drawWhy(); break;
    default: if (onBoard()) drawScores(); else drawShop(); break;
  }
  ui::sign565(page_ != Page::Home && page_ != Page::How,down_ == -1);
}
void Game::render() {
  const bool serving = page_ == Page::Live && (s_.cart().step == Stop::Offer || s_.cart().step == Stop::Reply);
  const uint32_t phase = serving ? std::min<uint32_t>(12,(ms_-movedAt_)/40) : page_ == Page::Cart ? cartFrame() : pouring_ ? pourMs() + 1 :
                         (page_ == Page::How && startCart());
  frames_.render(nullptr,0,(phase << 10) | (counts_ << 4) | (down_+1),[this]{ draw(); });
}
}  // namespace lemon
