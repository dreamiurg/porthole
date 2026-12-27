#include "game.h"
#include <stdio.h>
#include "art.h"
#include "generated/fonts.h"
#include "howto.h"
#include "stamps.h"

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
void wallet(int n) {
  Number count("%d", n);
  int w = 56 + font::textWidth(FONT28, count);
  int x = n < 1000 ? 338 : 288;
  pill(x, 100, w, 48, INK);
  coin(x-w/2+21, 99, 15);
  text(count, x+15, 100, CREAM);
}
void awning() {
  gfx565::clear(SEA);
  for (int i = 0; i < 8; ++i) {
    auto c = i % 2 ? CREAM : SUN;
    gfx565::rect(i*60, 0, 60, 48, c);
    canvas::disc(i*60+30, 48, 30, c);
  }
}
void panel(const char* title) {
  awning();
  pill(240, 249, 358, 304, INK);
  pill(240, 245, 352, 300, CREAM);
  for (int i = -8; i <= 8; ++i) canvas::disc(240+i*19, 395, 6, SEA);
  tag(title, 104);
}
void how() {
  gfx565::clear(rgb(0x1e8796));
  constexpr howto::Look look = {CREAM, SUN, SEA, SUN, INK, rgb(0xf4bc88), INK,
    [](const char* s, int x, int top, uint16_t c, bool) { text(s,x,top+13,c,FONT28); }};
  howto::Card card;
  card.begin(howto::TAP, true);
  howto::draw(card, {"Tap Open. Pick a spot.", "Choose a price. Pour!", howto::TAP}, look);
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
  wallet(s_.cash);
  const int x = 228, y = 309 + (down_ == 3 ? 4 : 0);
  canvas::disc(x,y+2,32,INK);
  canvas::disc(x,y,29,PAPER[s_.tint]);
  stamp(s_.stamp,x,y,44);
  button(1,shop() ? "Menu" : "Build",!shop() && s_.cash >= SHOP);
  button(2,"Open",true);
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
  const Bill b = sale(stand(s_),false);
  const bool extra = page_ == Page::Extra, pricing = page_ == Page::Price;
  const int n = extra ? 2 : c.n, num = extra ? b.more : b.count - b.more;
  picture_.draw();
  if (pricing) tag("Price? Cup costs 1",101,FONT22);
  else if (extra) tag(s_.place == Place::Park ? "Table for 2" : "Ferry stop",99);
  else if (b.used) tag(Number("Plain %d   Berry 4",s_.price),99,FONT22);
  else tag(Number("%d per cup",s_.price),99);
  drawOrders(n, extra ? c.extra : c.front, num);
  if (pricing) {
    if (c.more) tag(Number(s_.place == Place::Park ? "Table guests have %d and %d" : "Ferry guests have %d and %d",
                           c.extra[0], c.extra[1]),320,FONT22);
    priceButton(keys_[0],down_ == 1,2);
    priceButton(keys_[1],down_ == 2,3);
  } else if (pouring_) {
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
    if (page_ == Page::Price || value < s_.price || served >= num) continue;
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
  small("One friend wants one.",242);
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
void Game::draw() {
  switch (page_) {
    case Page::How: how(); break;
    case Page::Home: drawHome(); break;
    case Page::Map: drawMap(); break;
    case Page::Price: case Page::Pour: case Page::Extra: drawCrowd(); break;
    case Page::Sign: drawSign(); break;
    case Page::Till: drawTill(); break;
    case Page::Why: drawWhy(); break;
    default: drawShop(); break;
  }
  ui::sign565(page_ != Page::Home && page_ != Page::How,down_ == -1);
}
void Game::render() {
  const uint32_t phase = pouring_ ? pourMs() + 1 : 0;
  frames_.render(nullptr,0,(phase << 10) | (counts_ << 4) | (down_+1),[this]{ draw(); });
}
}  // namespace lemon
