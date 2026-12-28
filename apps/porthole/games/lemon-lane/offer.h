#pragma once
// Included with the cart's native type, buttons and ingredients in render.cpp.
namespace yard { void ball(int x, int y); }
namespace {
constexpr auto BLUE = rgb(0x4054cc), DEAL = rgb(0xffeda0), LOST = rgb(0xffdfc4), GAIN = rgb(0xbff8dc);

void fruitIcon(int x, int y, int mix) {
  if (!mix) { lemonIcon(x,y); return; }
  if (mix == 1) {
    berry(x,y);
    const int tip[] = {x-12,y+6,x+12,y+6,x,y+16};
    canvas::poly(tip,3,PINK);
  } else {
    canvas::disc(x,y,15,INK);
    canvas::disc(x,y,13,BLUE);
    canvas::disc(x-6,y-4,4,rgb(0x9facff));
    const int star[] = {x,y-6,x+8,y-4,x+7,y+4,x,y+3};
    canvas::poly(star,4,INK);
  }
}

void drinkIcon(int x, int y, int mix) {
  cup(x,y,false,40);
  if (!mix) return;
  const int juice[] = {x-10,y+1, x+10,y+1, x+8,y+15, x-8,y+15};
  canvas::poly(juice,4,mix == 1 ? PINK : mix == 2 ? BLUE : rgb(0xa144b0));
  if (mix & 1) berry(x-12,y-9);
  if (mix & 2) {
    canvas::disc(x+11,y-12,12,INK);
    canvas::disc(x+11,y-12,10,BLUE);
    canvas::disc(x+7,y-15,3,rgb(0x9facff));
  }
}

// A single cup uses the ingredients from the offer, even after the last berry is gone.
void margin(const Live& l) {
  const int items = 1+(l.lastMix & 1)+(l.lastMix >> 1);
  const int cost = l.lastCost, profit = l.price-cost;
  const int x = 255, half = 35+(items-1)*25;
  const auto ink = profit < 0 ? RED : GREEN;
  pill(x,319,half*2,70,CREAM);
  if (items > 1) {
    text("(",x-half+8,335);
    text(")",x+half-8,335);
  }
  for (int i = 0; i < items; ++i) {
    const int col = x+(2*i+1-items)*25;
    fruitIcon(col,304,i ? (l.lastMix == 3 ? i : l.lastMix) : 0);
    text(i || cost == items ? "1" : "0",col-11,336,INK,FONT22);
    coin(col+6,335,10);
    if (i) text("+",col-25,335,INK,FONT22);
  }
  text("-",x-half-13,328,INK,FONT36);
  text("=",x+half+13,328);
  const int end = x+half+66;
  pill(end,319,80,70,profit < 0 ? LOST : GAIN);
  text(profit < 0 ? "Loss" : "Profit",end,305,ink,FONT22);
  text(Number("%d",profit),end-15,335,ink);
  coin(end+15,334,12);
}

void yourPrice(const Live& l) {
  const int n = (l.lastMix & 1)+(l.lastMix >> 1);
  const int x = l.sold ? 141-n*25 : 240;
  const int w = l.sold ? 106 : 174;
  pill(x,319,w,70,INK);
  pill(x,319,w-6,64,rgb(0xd5f9e9));
  pill(x,296,62,25,GREEN);
  text("You",x,296,CREAM,FONT22);
  drinkIcon(x-w/2+29,331,l.lastMix);
  if (!l.sold) text("for",x-11,331);
  text(Number("%d",l.price),x+w/2-43,331);
  coin(x+w/2-18,330,12);
  if (l.sold) margin(l);
}

void supplies(const Live& l) {
  const int count = std::min<int>(2,std::max(0,l.day-3));
  const int x = 240-40*count;
  text(Number("%d",l.mixed),x-20,265);
  cup(x+9,265,false,32);
  for (int i = 1; i <= count; ++i) {
    text(Number("%d",i == 1 ? l.red : l.blue),x+i*80-20,265);
    fruitIcon(x+i*80+10,265,i);
  }
}

void marketDay(const Live& l, const Guest& g, int i) {
  const bool paid = l.step == Stop::Reply && l.sold;
  pill(137,78,123,40,INK);
  coin(92,77,13);
  text(Number("%d",int(l.cash)),151,78,CREAM,FONT22);
  if (paid) {
    pill(153,44,55,29,GAIN);
    text(l.cash == MAX_CASH ? "Full" : Number("+%d",l.price).str,153,44,GREEN,FONT22);
  }
  pill(329,68,122,38,INK);
  for (int dx : {0,13}) {
    canvas::disc(286+dx,62,5,CREAM);
    pill(286+dx,74,12,8,CREAM);
  }
  text(Number("%d left",remaining(l)),345,68,CREAM,FONT22);
  if (l.day < 5) return;
  static const char* const events[] = {"", "Team here!", "School trip", "Beach", "Picnic", "Boat here!"};
  const char* label = g.crowd != Rush::None ? events[int(g.crowd)] :
                      remaining(l)+(l.step == Stop::Reply) <= 3 ? "Evening" : "Morning";
  if (l.sign && i < 2) label = "Your sign!";
  pill(349,106,146,34,g.crowd != Rush::None ? SUN : CREAM);
  text(label,349,106,INK,FONT22);
}

void pitch() {
  gfx565::rect(0,176,480,66,rgb(0x7eba51));
  gfx565::rect(0,214,480,11,rgb(0xb0db60));
  gfx565::rect(0,231,480,3,CREAM);
  for (int x = 32; x <= 132; x+=20) gfx565::rect(x,190,3,52,CREAM);
  for (int y : {204,220}) gfx565::rect(32,y,100,2,CREAM);
  yard::ball(108,228);
}

void background(Rush rush) {
  if (rush == Rush::None) return;
  for (int i = 0; i < 15; ++i) {
    const int x = i*32+16, y = 115-(x-240)*(x-240)/640;
    const int flag[] = {x-16,y,x+16,y,x,y+20};
    canvas::poly(flag,3,i%3 == 0 ? SUN : i%3 == 1 ? PINK : CREAM);
  }
  if (rush == Rush::Match) pitch();
  if (rush == Rush::Beach) gfx565::rect(0,208,480,34,rgb(0xffdb8e));
  if (rush == Rush::Picnic)
    for (int i = 0; i < 24; ++i)
      gfx565::rect(i*20,208,20,34,i%2 ? rgb(0xf17e67) : CREAM);
}

void askFor(int x, int mix) {
  if (mix & 1) fruitIcon(x-(mix == 3 ? 17 : 0),150,1);
  if (mix & 2) fruitIcon(x+(mix == 3 ? 17 : 0),150,2);
  text(mix == 3 ? "Both!" : "This one!",x,184,INK,FONT22);
}

void request(const Guest& g) {
  constexpr int x = 91;
  if (g.crowd == Rush::Match || g.afterMatch) {
    const int n = g.afterMatch ? 2 : 4;
    for (int i = 0; i < n; ++i) coin(x+10*(2*i+1-n)+(g.order ? 8 : -8),151,12);
    if (g.order) fruitIcon(x-34,150,g.order);
    text("+",g.order ? x+42 : x+n*10+4,151,INK,FONT22);
    static const char* const calls[] = {"So thirsty!", "I'm hot!", "What a run!", "Phew!"};
    text(g.afterMatch ? "Just a few!" : calls[g.face],x,182,INK,FONT22);
  } else if (g.order) askFor(x,g.order);
  else {
    text(g.plainOnly ? "Just lemon," : "Lemonade,",x,153,INK,FONT22);
    text("please!",x,180,INK,FONT22);
  }
}

enum class Mood { Ask, TooMuch, Unsure, Deal, Yum };
Mood reaction(const Live& l, const Guest& g) {
  if (l.step == Stop::Offer) return Mood::Ask;
  if (!l.sold) return Mood::TooMuch;
  const int extra = willingToPay(g,l.lastMix)-l.price;
  if (l.day == 1 || extra == 1) return Mood::Yum;
  return extra > 1 ? Mood::Deal : Mood::Unsure;
}

void answer(const Live& l, const Guest& g, Mood mood) {
  const bool no = mood == Mood::TooMuch;
  const auto color = no ? RED : rgb(0x754318);
  const char* words = l.lastMix ? "So fruity!" : "Yummy!";
  if (no) {
    if (g.order && l.lastMix != g.order && willingToPay(g,g.order) >= l.price) { askFor(91,g.order); return; }
    words = g.packed && !l.lastMix ? "Got juice!" : g.plainOnly && l.lastMix ? "Just lemon!" : "Too much!";
  } else if (mood == Mood::Deal) words = "So cheap!";
  else if (mood == Mood::Unsure) {
    text("Hmm...",91,153,color,FONT22);
    text("okay!",91,180,color,FONT22);
    return;
  }
  text(words,91,166,color,FONT22);
}

void speech(const Live& l, const Guest& g, Mood mood) {
  const auto paper = mood == Mood::TooMuch ? LOST : mood == Mood::Deal ? DEAL : CREAM;
  pill(91,168,137,83,INK);
  pill(91,166,131,75,paper);
  const int tip[] = {157,149,173,167,157,182};
  const int fill[] = {155,151,169,167,155,182};
  canvas::poly(tip,3,INK);
  canvas::poly(fill,3,paper);
  if (mood == Mood::Ask) request(g);
  else answer(l,g,mood);
}

// Landmarks are offsets from the middle of a guest's paws at the front of the line.
struct Face {
  int l, ly, r, ry, mouth, my, width;
  uint16_t muzzle;
};
constexpr Face FACES[] = {
  {-4,74,37,82,21,58,13,rgb(0xffe1bb)}, {-25,94,28,102,4,74,17,rgb(0xffd39a)},
  {-24,89,24,84,-2,68,15,rgb(0xffeac7)}, {-26,92,25,82,-3,65,14,rgb(0xffeac7)}
};

void twinkle(int x, int y) {
  const int a[] = {x-14,y,x,y-5,x+14,y,x,y+5};
  const int b[] = {x,y-14,x+5,y,x,y+14,x-5,y};
  canvas::disc(x,y,10,ORANGE);
  canvas::poly(a,4,SUN);
  canvas::poly(b,4,SUN);
}

void expression(const Face& f, int x, int y, Mood mood) {
  if (mood == Mood::Ask || mood == Mood::Yum) return;
  if (mood == Mood::Deal) {
    twinkle(x+f.l,y-f.ly);
    twinkle(x+f.r,y-f.ry);
    return;
  }
  constexpr auto brown = rgb(0x51271c);
  pill(x+f.mouth,y-f.my,2*f.width+6,23,f.muzzle);
  for (int i = -9; i <= 9; ++i) {
    const int dy = (mood == Mood::TooMuch ? 1 : -1)*(i*i/14-3);
    canvas::disc(x+f.mouth+i,y-f.my+dy,2,brown);
    canvas::disc(x+f.l+i,y-f.ly-18-i/2,2,brown);
    canvas::disc(x+f.r+i,y-f.ry-18+i/2,2,brown);
  }
}

void headband(const Face& f, int x, int y, bool first) {
  const int scale = first ? 3 : 2;
  const int w = (f.r-f.l+38)*scale/6;
  const int mid = x + (f.l+f.r)*scale/6;
  const int top = y - (f.ly+f.ry+58)*scale/6;
  for (int i = -w; i <= w; ++i) {
    int dy = (f.ly-f.ry)*i/(f.r-f.l);
    gfx565::rect(mid+i,top+dy-2*scale,1,scale*4,rgb(0xe54b30));
    gfx565::rect(mid+i,top+dy-1,1,scale,CREAM);
  }
}
}  // namespace

Keys Game::offerKeys() const {
  const Live& l = s_.cart();
  if (l.step == Stop::Reply) return {Key{80,131,58,22}};
  Keys k = {Key{34,105,30}, {126,105,30}, {}, {}, {80,130,62,22}};
  if (l.price <= 1) k[0] = {};
  if (l.price >= 6) k[1] = {};
  if (l.day >= 4) {
    const bool both = l.day >= 5;
    if (l.red || l.cash) k[2] = both ? Key{46,130,24,22} : Key{56,130,28,22};
    if (both && (l.blue || l.cash)) k[3] = {72,130,24,22};
    k[4] = both ? Key{106,130,40,22} : Key{94,130,44,22};
  }
  return k;
}

void Game::drawOffer() {
  const Live& l = s_.cart();
  const bool reply = l.step == Stop::Reply;
  const int i = l.index-reply, frame = std::min<uint32_t>(12,(ms_-movedAt_)/40);
  const Guest g = customer(l,i);
  const auto mood = reaction(l,g);
  picture_.stall();
  background(g.crowd);
  const int move = reply ? 0 : (12-frame)*(12-frame)/2;
  const int jump = reply && !l.sold ? 0 : std::min(frame,12-frame);
  for (int j = std::min<int>(2,remaining(l)+reply-1); j >= 0; --j) {
    const auto v = j ? customer(l,i+j) : g;
    const int x = (j ? 238+j*94 : 219)+move;
    picture_.visitor(v.face,x,jump,!j);
    if (v.crowd == Rush::Match) headband(FACES[v.face],x,244-jump,!j);
  }
  expression(FACES[g.face],219,244-jump,mood);
  marketDay(l,g,i);
  if (s_.replaying) tag(Number("%d/5",l.day),96,FONT22);
  speech(l,g,mood);
  supplies(l);
  if (reply) {
    if (l.sold) drinkIcon(259,216+(12-frame)*4,l.lastMix);
    yourPrice(l);
    button(1,"Next",true);
    return;
  }
  drawOfferKeys();
}

void Game::drawOfferKeys() {
  const Live& l = s_.cart();
  for (int n = 0; n < 2; ++n) {
    const char* symbol = n ? "+" : "-";
    if (keys_[n].w) button(n+1,symbol);
    else {
      pill(n ? 378 : 102,314,90,70,rgb(0xdde1ca));
      text(symbol,n ? 378 : 102,314);
    }
    const auto& k = keys_[n+2];
    if (!k.w) continue;
    button(n+3,"",l.mix & (n+1));
    const int y = 3*k.y+(down_ == n+3 ? 4 : 0);
    const bool inStock = n ? l.blue : l.red;
    if (inStock) text(l.mix & (n+1) ? "-" : "+",3*k.x-18,y-3,INK,FONT22);
    else text("Buy",3*k.x,y-18,INK,FONT22);
    fruitIcon(3*k.x+(inStock ? 9 : 0),y+(inStock ? -3 : 7),n+1);
  }
  pill(240,314,164,70,INK);
  drinkIcon(193,314,l.mix);
  text(Number("= %d",l.price),251,314,CREAM,FONT36);
  coin(298,313,16);
  button(5,"Say price",true);
}
