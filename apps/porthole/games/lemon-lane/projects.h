#pragma once
#include "live.h"

namespace lemon {
namespace yard {
// Each bit is a permanent addition to the cart or the yard.
constexpr int SIGN = 1, PIER = 2, BENCH = 4, BOOKS = 8, GOAL = 16;
constexpr int priceOf(int item) { return item == SIGN ? 24 : item == PIER ? 48 : 30; }

inline int unlocked(const Live& l) {
  int items = l.day >= 7 ? SIGN : 0;
  if (l.day >= 10) items |= PIER;
  if (l.day >= 15) items |= BENCH;
  if (l.projects & BENCH) items |= BOOKS | GOAL;
  return items;
}

inline bool offered(const Live& l) {
  const int item = l.pick;
  return item && !(item & (item - 1)) && (item & unlocked(l)) && !(l.projects & item);
}
inline int shortfall(const Live& l) {
  return priceOf(l.pick) + !l.lemons - l.cash;
}
inline bool buy(Live& l) {
  if (l.step != Stop::BuyProject || !offered(l) || shortfall(l) > 0) return false;
  l.cash -= priceOf(l.pick);
  l.invested += priceOf(l.pick);
  l.projects |= l.pick;
  return true;
}

// A receipt can include several different purchases made on the same morning.
inline bool validSpending(const Live& l) {
  if (!l.invested) return true;
  for (int set = l.projects; set; set = (set - 1) & l.projects) {
    int cost = 0;
    for (int bit = SIGN; bit <= GOAL; bit <<= 1)
      if (set & bit) cost += priceOf(bit);
    if (cost == l.invested) return true;
  }
  return false;
}

inline bool validMorning(const Live& l) {
  if (l.pick && l.step != Stop::BuyProject && l.step != Stop::Read && l.step != Stop::Score) return false;
  return l.day >= 7 && !l.index && !l.bought && !l.berries && !l.mixed;
}

inline bool validPage(const Live& l) {
  switch (l.step) {
    case Stop::BuyProject: return offered(l);
    case Stop::PaintSign: return l.projects & SIGN;
    case Stop::Spot: return l.projects & PIER;
    case Stop::Yard: return l.projects & BENCH;
    case Stop::Read: return (l.projects & BOOKS) && l.pick < 3;
    case Stop::Kick: return l.projects & GOAL;
    case Stop::Score: return (l.projects & GOAL) && (l.pick == 1 || l.pick == 2);
    default: return true;
  }
}
}  // namespace yard

inline bool validProject(const Live& l) {
  if ((l.projects & ~yard::unlocked(l)) || !yard::validSpending(l)) return false;
  if (l.sign > 3 || (l.sign && !(l.projects & yard::SIGN))) return false;
  if (l.event == Rush::Boat && !(l.projects & yard::PIER)) return false;
  if (l.event == Rush::Match && l.day != 5 && !(l.projects & yard::GOAL)) return false;
  if (l.step < Stop::Projects) return !l.pick;
  return yard::validMorning(l) && yard::validPage(l);
}
}  // namespace lemon
