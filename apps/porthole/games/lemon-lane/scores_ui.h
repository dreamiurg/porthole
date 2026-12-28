#pragma once
// Included beside the receipt in render.cpp.
namespace {
void trophy(int x, int y) {
  for (int side : {-1,1}) {
    canvas::disc(x+side*14,y-7,10,ORANGE);
    canvas::disc(x+side*14,y-7,6,CREAM);
  }
  gfx565::rect(x-4,y,8,16,ORANGE);
  pill(x,y+17,30,7,INK);
  pill(x,y+14,21,5,SUN);
  canvas::disc(x,y-6,15,ORANGE);
  canvas::disc(x,y-9,14,SUN);
  gfx565::rect(x-15,y-17,30,10,SUN);
  pill(x,y-18,35,6,ORANGE);
  const int shine[] = {x,y-14,x+6,y-6,x,y+2,x-6,y-6};
  canvas::poly(shine,4,CREAM);
}

void scoreRow(const Leaderboard::Row& row, int y) {
  pill(240,y,336,41,row.me ? PAPER[1] : PAPER[0]);
  canvas::disc(93,y,16,row.rank == 1 ? SUN : CREAM);
  text(Number("%d",row.rank),93,y,INK,FONT22);
  const Number value("%d",row.coins);
  const int x = 366-font::textWidth(FONT22,value);
  char name[sizeof(Profile::name)];
  utf8::copy(name,sizeof name,row.name);
  int len = strlen(name);
  while (len && font::textWidth(ukfont::FONT24,name) > x-121) utf8::popLetter(name,len);
  font::text(ukfont::FONT24,name,115,y-15,INK);
  font::text(FONT22,value,x,y-12,row.coins < 0 ? RED : GREEN);
  coin(387,y,13);
}

void fiveProgress(const Save& s, int n) {
  const int days = daysDone(s.live);
  if (days >= 5 || s.daily.day > 1) {
    small("No day 5 total saved",n ? 339 : 290);
    return;
  }
  if (!n) {
    for (int i = 1; i <= 5; ++i) {
      const int x = 240+48*(i-3);
      canvas::disc(x,276,20,i <= days ? GREEN : PAPER[1]);
      text(Number("%d",i),x,276,i <= days ? CREAM : INK,FONT22);
    }
  }
  small(Number("You finished %d of 5 days",days),n ? 339 : 329);
}
}  // namespace

void Game::drawScores() {
  const bool five = page_ == Page::FirstFive;
  panel(five ? "First 5 days" : "Best day");
  if (five) small("Coins at the end of day 5",148,GREEN);
  else if (s_.records.day) small(Number("You earned most on day %d",s_.records.day),148,GREEN);
  else small("Coins earned = End - Start",148,GREEN);
  Leaderboard::Row rows[MAX_PROFILES];
  const int n = board_.rows(rows,s_.records,five);
  const int y = n == 4 ? 194 : 205+(3-n)*18;
  for (int i = 0; i < n; ++i) scoreRow(rows[i],y+46*i);
  if (!n) trophy(240,218);
  if (five) {
    if (s_.records.firstFive < 0) fiveProgress(s_,n);
  } else if (!s_.records.day) small("Finish a day to join!",n ? 339 : 288);
  else if (n < 4) small("Coins earned = End - Start",339);
  if (keys_[1].w) {
    button(1,"Best day");
    button(2,s_.replay.day ? "Resume" : "Play again",true);
  } else button(1,five ? "Best day" : "First 5 days",true);
}

void Game::drawReplay() {
  panel("Play 5 days");
  trophy(240,166);
  const int best = s_.records.firstFive;
  if (best >= 0) amount("Your best",Number("%d",best),219,GREEN);
  else small("Set your first score!",219,GREEN);
  pill(240,270,282,54,PAPER[0]);
  text("5",155,270);
  lemonIcon(197,270);
  text("0",282,270);
  coin(324,269,16);
  small("Your cart stays safe.",319);
  button(1,"Start",true);
}

void Game::drawResult() {
  const bool better = s_.replay.cash > s_.previousBest;
  panel(better ? "New best!" : "Well done!",FONT22);
  trophy(240,172);
  if (s_.previousBest >= 0)
    amount(better ? "Old best" : "This time",Number("%d",better ? s_.previousBest : s_.replay.cash),232,INK);
  else small("Your first score!",232);
  pill(240,288,314,46,PAPER[1]);
  amount("Your best",Number("%d",s_.records.firstFive),288,GREEN);
  button(1,"My cart");
  button(2,"Play again",true);
}
