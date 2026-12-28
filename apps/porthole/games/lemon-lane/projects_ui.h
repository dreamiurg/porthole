#pragma once
// Included beside the Cart painters in render.cpp.
namespace yard {
constexpr Key OPEN{80,131,76,22};
constexpr Keys PAIR = {Key{50,102,56,24}, {110,102,56,24}};
constexpr Keys ROW = {Key{37,102,40,24}, {80,102,40,24}, {123,102,40,24}};

inline Stop visit(Live& l, int item) {
  if (!(l.projects & item)) {
    l.pick = item;
    return Stop::BuyProject;
  }
  switch (item) {
    case SIGN: return Stop::PaintSign;
    case PIER: return Stop::Spot;
    case BENCH: return Stop::Yard;
    case BOOKS: return Stop::Read;
    default: return Stop::Kick;
  }
}
inline Stop back(Live& l) {
  const bool yard = l.step == Stop::Read || l.step == Stop::Kick || l.step == Stop::Score ||
                    (l.step == Stop::BuyProject && l.pick >= BOOKS);
  l.pick = 0;
  return yard ? Stop::Yard : Stop::Projects;
}
inline int keeper(const Live& l) { return 1 + (l.seed & 1); }

inline Stop play(Live& l, int i) {
  switch (l.step) {
    case Stop::Read:
      if (l.pick < 2) { ++l.pick; return Stop::Read; }
      return back(l);
    case Stop::Kick:
      l.pick = i;
      if (l.pick != keeper(l)) l.event = Rush::Match;
      return Stop::Score;
    case Stop::Score: {
      const bool saved = l.pick == keeper(l);
      l.pick = 0;
      return saved ? Stop::Kick : Stop::Projects;
    }
    default: return visit(l,i == 1 ? BOOKS : GOAL);
  }
}

inline Stop choose(Live& l, int i) {
  switch (l.step) {
    case Stop::Projects: return visit(l,1 << (i-1));
    case Stop::BuyProject: {
      if (i == 1 || !buy(l)) return back(l);
      const int item = l.pick;
      l.pick = 0;
      return visit(l,item);
    }
    case Stop::PaintSign: l.sign = i == 4 ? 0 : i; break;
    case Stop::Spot:
      if (i == 2) l.event = Rush::Boat;
      else if (l.event == Rush::Boat) l.event = outing(l.day,l.seed);
      break;
    default: return play(l,i);
  }
  return Stop::Projects;
}
}  // namespace yard

const char* Game::projectScreen() const {
  static constexpr const char* names[] = {
    "lemon_plans", "lemon_build_cart", "lemon_draw_sign", "lemon_place",
    "lemon_yard", "lemon_read", "lemon_kick", "lemon_score"
  };
  return names[int(s_.live.step)-int(Stop::Projects)];
}

art::Scene Game::projectScene() const {
  switch (s_.live.step) {
    case Stop::Read: return art::Scene::Readers;
    case Stop::Projects: return art::Scene::Cart;
    default: return art::Scene::Map;
  }
}

Keys Game::projectKeys() const {
  const Live& l = s_.live;
  switch (l.step) {
    case Stop::Projects: {
      Keys k = l.day >= 15 ? yard::ROW : l.day >= 10 ? yard::PAIR : Keys{Key{80,102,72}};
      k[3] = yard::OPEN;
      if (l.sign) k[4] = {43,62,26,26};
      return k;
    }
    case Stop::BuyProject:
      if (yard::shortfall(l) > 0) return {Key{80,124,72}};
      return {Key{55,124,46}, {105,124,46}};
    case Stop::PaintSign:
      return {Key{37,81,40,36},{80,81,40,36},{123,81,40,36},{80,123,66}};
    case Stop::Spot: return yard::PAIR;
    case Stop::Yard: return {yard::PAIR[0],yard::PAIR[1],yard::OPEN};
    case Stop::Kick: return {Key{55,76,48,44}, {105,76,48,44}};
    default: return {yard::OPEN};
  }
}

void Game::projectAction(int i) {
  Live& l = s_.live;
  if (l.step == Stop::Projects && i == 5) { livePage(Stop::PaintSign); return; }
  if (l.step == Stop::Projects && i == 4) { openMarket(); return; }
  if (l.step == Stop::Yard && i == 3) { projectBack(); return; }
  livePage(yard::choose(l,i));
}
void Game::projectBack() {
  livePage(yard::back(s_.live));
}

namespace yard {
void bench(int x, int y) {
  for (int dx : {-33,33}) {
    gfx565::rect(x+dx-4,y-23,8,54,INK);
    canvas::disc(x+dx,y-23,4,INK);
  }
  for (int dy : {-13,8}) {
    pill(x,y+dy,102,20,INK);
    pill(x,y+dy,96,14,dy < 0 ? SUN : ORANGE);
    for (int dx : {-33,33}) canvas::disc(x+dx,y+dy,2,INK);
  }
}

void ball(int x, int y) {
  canvas::disc(x,y,24,INK);
  canvas::disc(x,y,21,CREAM);
  const int patch[] = {x,y-10,x+10,y-3,x+6,y+8,x-6,y+8,x-10,y-3};
  canvas::poly(patch,5,INK);
  for (int dx : {-14,14})
    for (int dy : {-14,14}) canvas::disc(x+dx,y+dy,5,INK);
}

void plan(const Live& l) {
  switch (l.pick) {
    case SIGN:
      panel("A sign");
      drinkIcon(240,174,1);
      small("2 more guests will ask",225);
      small("for the drink you show.",252);
      break;
    case PIER:
      panel("A spot at the pier");
      stamp(1,240,173,65);
      small("Sell at the park or pier.",225);
      small("Boat trips bring a rush!",252);
      break;
    case BENCH:
      panel("A bench");
      bench(240,174);
      small("Start a yard. Add books",225);
      small("or a goal there later.",252);
      break;
    case BOOKS:
      panel("A bookshelf");
      stamp(4,240,172,64);
      small("Sit on your bench.",225);
      small("Read a little story.",252);
      break;
    default:
      panel("A goal");
      ball(240,173);
      small("Play soccer. Score to",225);
      small("bring the team to the park!",252);
  }
  const int cost = priceOf(l.pick);
  if (shortfall(l) <= 0) {
    char line[32];
    snprintf(line,sizeof line,"%d - %d = %d",int(l.cash),cost,int(l.cash)-cost);
    pill(240,298,312,46,PAPER[0]);
    text(line,221,298,GREEN,FONT22);
    coin(362,297,14);
  } else {
    small(Number(l.lemons ? "Price %d" : "%d + 1 for a lemon",cost),286);
    small(Number("Have %d    Need %d more",l.cash,shortfall(l)),312,RED);
  }
}

void morning(const Live& l, bool pressed) {
  pill(240,101,290,46,INK);
  text(Number("Day %d",l.day),174,101,CREAM,FONT22);
  coin(249,100,14);
  text(Number("%d",l.cash),314,101,SUN,FONT22);
  if (l.sign) {
    pill(130,188,80,76,INK);
    pill(130,186,74,70,pressed ? SUN : CREAM);
    drinkIcon(130,187,l.sign);
  }
  if (l.day < 10 && !l.sign) {
    pill(240,239,280,42,INK);
    text("Pier on day 10",193,239,CREAM,FONT22);
    text(Number("%d",priceOf(PIER)),303,239,SUN,FONT22);
    coin(342,239,13);
    return;
  }
  const char* tip = l.event == Rush::Match ? "Team at the park!" :
                    l.event == Rush::Boat ? "Boat rush!" :
                    l.sign ? "2 more guests!" : "Plan your day";
  tag(tip,239,FONT22);
}

void reading(int page) {
  static constexpr const char* lines[][2] = {
    {"A boat sailed by.", "Who was on it?"},
    {"A tail! A paw!", "Was it a cat?"},
    {"A catfish!", "Meow, blub, blub!"}
  };
  tag("The little boat",103);
  pill(240,303,330,100,CREAM);
  stamp(page == 0 ? 1 : page == 1 ? 7 : 5,126,304,70);
  if (page == 2) {
    const int ears[] = {111,301,111,279,125,290,126,290,138,279,138,297};
    for (int i : {0,6}) canvas::poly(ears+i,3,rgb(0x087d94));
  }
  for (int i : {0,1}) text(lines[page][i],278,287+31*i,INK,FONT22);
}

void net(int side, int down) {
  gfx565::clear(rgb(0x81ce5d));
  for (int x : {0,160,320}) gfx565::rect(x,0,80,480,rgb(0x72c354));
  gfx565::rect(0,295,480,6,CREAM);
  gfx565::rect(83,155,314,140,CREAM);
  gfx565::rect(90,162,300,132,GREEN);
  if (down > 0) gfx565::rect(down == 1 ? 90 : 240,162,150,132,SEA);
  for (int x=110; x<390; x+=20) gfx565::rect(x,162,2,132,rgb(0x7fceba));
  for (int y=181; y<294; y+=20) gfx565::rect(90,y,300,2,rgb(0x7fceba));
  gfx565::rect(237,162,6,132,CREAM);
  const int x = side == 1 ? 165 : 315;
  canvas::disc(x,241,48,SUN);
  canvas::disc(x,241,44,CREAM);
  stamp(3,x,241,80);
}

void match(const Live& l, int down) {
  net(keeper(l),l.step == Stop::Kick ? down : 0);
  if (l.step == Stop::Kick) {
    tag("Kick past Cat!",104);
    ball(240,347);
    tag("Tap the net",407,FONT22);
    return;
  }
  const bool saved = l.pick == keeper(l);
  const int side = l.pick == 1 ? -1 : 1;
  ball(240+side*(saved ? 37 : 75),saved ? 266 : 240);
  tag(saved ? "Cat caught it!" : "Goal!",104);
  tag(saved ? "Aim away from Cat." : "Team coming to the park!",335,FONT22);
}
}  // namespace yard

void Game::drawProjectMenu() {
  using namespace yard;
  const Live& l = s_.live;
  picture_.draw();
  if (l.step == Stop::Projects) {
    morning(l,down_ == 5);
    static constexpr const char* item[] = {"Sign","Pier","Bench"};
    static constexpr const char* action[] = {"Sign","Move","Yard"};
    static constexpr const char* hint[] = {"Pick mix","Pick spot","Play"};
    for (int i = 0; i < 3 && keys_[i].w; ++i) {
      if (l.projects & (1 << i)) button(i+1,action[i],false,hint[i]);
      else button(i+1,item[i],false,Number("%d coins",priceOf(1 << i)));
    }
    button(4,l.event == Rush::Boat ? "Sell at pier" : "Sell at park",true);
    return;
  }
  tag("My yard",103);
  bench(240,231);
  if (l.projects & BOOKS) stamp(4,180,211,52);
  if (l.projects & GOAL) ball(311,218);
  if (l.projects & BOOKS) button(1,"Read");
  else button(1,"Books",false,Number("%d coins",priceOf(BOOKS)));
  if (l.projects & GOAL) button(2,"Play");
  else button(2,"Goal",false,Number("%d coins",priceOf(GOAL)));
  button(3,"My cart",true);
}

void Game::drawProject() {
  const Live& l = s_.live;
  using namespace yard;
  switch (l.step) {
    case Stop::Projects: case Stop::Yard: drawProjectMenu(); break;
    case Stop::BuyProject:
      plan(l);
      button(1,"Later");
      if (keys_[1].w) button(2,Number("Buy for %d",priceOf(l.pick)),true);
      break;
    case Stop::PaintSign:
      panel("Pick your sign");
      small("2 guests will ask for it.",155);
      for (int i : {1,2,3}) {
        button(i,"",l.sign == i);
        drinkIcon(keys_[i-1].x*3,240+(down_ == i ? 6 : 0),i);
      }
      button(4,"Hide today");
      break;
    case Stop::Spot:
      picture_.draw();
      tag("Where to sell?",104);
      if (l.event == Rush::Match) tag("Pier skips today's game.",240,FONT22);
      button(1,"Park",l.event != Rush::Boat,"All day");
      button(2,"Pier",l.event == Rush::Boat,"Boat rush");
      break;
    case Stop::Read:
      picture_.draw();
      reading(l.pick);
      button(1,l.pick == 2 ? "My yard" : "Next",true);
      break;
    default:
      match(l,down_);
      if (l.step == Stop::Score) button(1,l.pick == keeper(l) ? "Retry" : "My cart",true);
  }
}
