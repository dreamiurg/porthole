#pragma once
// The same paints and type as Town, on Cart's smaller, one-choice screens.
void Game::drawBatch() {
  const Live& l = s_.cart();
  const bool buy = l.step == Stop::Buy;
  const int guests = remaining(l);
  const char* shop[] = {"Buy lemons","Buy strawberries","Buy blueberries"};
  panel(buy ? shop[l.fruit] : "Make lemonade");
  if (buy) {
    fruitIcon(193,158,l.fruit);
    text("=",237,158);
    text("1",274,158);
    coin(302,157,14);
  } else small("How many cups?",158);
  stepper(222);
  const int x = buy ? 217 : 176;
  text(Number("%d",l.qty),x,222,INK,FONT36);
  fruitIcon(x+40,221,buy ? l.fruit : 0);
  if (buy) {
    char cash[40];
    snprintf(cash,sizeof cash,"%d - %d = %d",int(l.cash),l.qty,int(l.cash)-l.qty);
    pill(240,287,314,50,PAPER[0]);
    text(cash,221,287,INK,FONT22);
    coin(363,286,15);
    small(guests == 1 ? "1 guest. Save extra fruit." : Number("%d guests. Save extra fruit.",guests).str,333,GREEN);
    button(3,Number("Buy for %d",l.qty),true);
    return;
  }
  text("=",254,222);
  text(Number("%d",l.qty),286,222,INK,FONT36);
  cup(320,222,false,36);
  small(guests == 1 ? "1 person may stop by." : Number("%d people may stop by.",guests).str,281,GREEN);
  small("Leftover drinks go to waste.",319,RED);
  button(3,Number(l.qty == 1 ? "Make %d cup" : "Make %d cups",l.qty),true);
}

void Game::drawRestock() {
  const Live& l = s_.cart();
  picture_.draw();
  if (keys_[2].w) button(3,"Town");
  tag(Number(s_.replaying ? "Day %d/5" : "Day %d",l.day),102,l.day < 100 ? FONT28 : FONT22);
  const int y = keys_[1].w ? 244 : 275;
  tray(y,302,54);
  lemonIcon(133,y);
  text(Number("%d",l.lemons),171,y);
  coin(237,y,17);
  text(Number("%d",int(l.cash)),308,y);
  const char* tip = "One lemon per cup";
  if (!l.lemons) tip = l.cash ? "We need lemons!" : "Dad has a lemon!";
  if (keys_[1].w) button(2,"Buy more");
  else if (l.day == 6) tag(Number("%d lemons in the shop",lemonsForSale(l)),330,FONT22);
  else if (l.day == 4 && !l.index && l.cash) tag("Try berries today!",330,FONT22);
  else tag(tip,330,FONT22);
  button(1,l.lemons ? "Make drinks" : l.cash ? "Buy lemons" : "Ask Dad",true);
}

namespace {
void amount(const char* label, const char* value, int y, uint16_t color) {
  text(label,158,y,color,FONT22);
  text(value,301,y,color,FONT22);
  coin(370,y,12);
}
void earnings(int net, int y) {
  const Number earned(net < 0 ? "You lost %d" : "You earned %d",net < 0 ? -net : net);
  small(earned,y,net < 0 ? RED : GREEN);
  coin(260+font::textWidth(FONT22,earned)/2,y,12);
}
const char* comingUp(int day) {
  switch (day) {
    case 1: return "Next up, buy lemons!";
    case 2: return "A free berry is next!";
    case 3: return "The berry shop is next!";
    case 4: return "A soccer game is next!";
    case 6: return "Next up, paint a sign!";
    case 9: return "The pier opens next!";
    case 14: return "Next up, build a yard!";
    default: return "More guests are coming!";
  }
}
}  // namespace

void Game::drawLedger() {
  const Live& l = s_.cart();
  if (l.step == Stop::Waste) {
    panel("Closing time");
    for (int i = 0; i < l.waste; ++i) cup(240+(2*i+1-l.waste)*22,176,false,40);
    text(Number(l.waste == 1 ? "%d cup left!" : "%d cups left!",l.waste),240,231,RED);
    small(l.waste == 1 ? "We poured it out." : "We poured them out.",272);
    small("Try a lower price next time.",316,GREEN);
    button(1,"My coins",true);
    return;
  }
  const bool partial = partialDay(s_);
  if (partial) panel(closed(s_.daily) ? "Last sale" : "Since update",FONT22);
  else panel(Number(s_.replaying ? "Day %d/5" : "Day %d",l.day),l.day >= 100 ? FONT22 : FONT28);
  const int lines = 1 + (l.invested != 0) + (l.bought != 0) + (l.berries != 0);
  const int gap = std::min(41,116/lines);
  int y = 146;
  amount("Start",Number("%d",l.opening),y,INK);
  if (l.invested) amount("Building",Number("- %d",l.invested),y+=gap,RED);
  if (l.bought) amount("Lemons",Number("- %d",l.bought),y+=gap,RED);
  if (l.berries) amount("Berries",Number("- %d",l.berries),y+=gap,RED);
  amount("Sales",Number("+ %d",l.income),y+=gap,GREEN);
  const int end = std::min(y+52,300);
  pill(240,end,314,38,PAPER[0]);
  amount("End",Number("= %d",l.cash),end,INK);
  if (!partial) earnings(l.cash-l.opening,end+36);
  if (keys_[1].w) {
    button(1,s_.replaying ? "Pause" : "My cart");
    button(2,"Next day",true);
  } else button(1,"See results",true);
}

void Game::drawClosing() {
  if (s_.replaying) { drawResult(); return; }
  const Live& l = s_.cart();
  picture_.draw();
  button(3,"Town");
  pill(240,102,144,46,INK);
  text(Number(l.day < 100 ? "Day %d done!" : "Day %d",l.day),240,102,CREAM,FONT22);
  tray(275,248,52);
  coin(164,274,17);
  text(Number("%d",l.cash),254,275);
  tag(comingUp(l.day),331,FONT22);
  button(1,"My coins");
  button(2,"Next day",true);
}

void Game::drawSpecial() {
  const Live& l = s_.cart();
  if (l.step == Stop::Poster) {
    static const char* const names[] = {"","Soccer game","School trip","Beach party","Picnic","Boat rush"};
    static const char* const clues[] = {"","Players get very thirsty!","Kids have just a few coins.",
      "They love berry drinks!","Some bring their own juice.","Sell before the boat leaves!"};
    picture_.draw();
    tag(names[int(l.event)],105);
    tray(292,352,96);
    small(clues[int(l.event)],274);
    small(l.day == 6 ? "Only 6 lemons for sale." : l.day == 5 ? "Try blueberries today!" :
          l.event == Rush::Boat ? "The first guests pay more." : "Watch for the crowd.",312,GREEN);
    button(1,"My cart",true);
    return;
  }
  const bool taste = l.step == Stop::Taste;
  picture_.mouse();
  tag(taste ? "Yum! So fruity!" : "A free strawberry!",103);
  tray(291,252,75);
  drinkIcon(151,293,0);
  text("+",198,291);
  fruitIcon(240,291,1);
  text("=",281,291);
  drinkIcon(328,292,1);
  button(1,taste ? "My cart" : "Let Mouse try",true);
}

void Game::drawLive() {
  switch (s_.cart().step) {
    case Stop::Stand: drawRestock(); drawTrophy(); break;
    case Stop::Buy: case Stop::Make: drawBatch(); break;
    case Stop::Offer: case Stop::Reply: drawOffer(); break;
    case Stop::Book: drawLedger(); drawTrophy(); break;
    case Stop::Waste: drawLedger(); break;
    case Stop::Closed: drawClosing(); drawTrophy(); break;
    case Stop::Poster: case Stop::Sample: case Stop::Taste: drawSpecial(); break;
    default: drawProject(); break;
  }
  ui::sign565(s_.replaying || !liveHome(),down_ == -1);
}
