#pragma once
#include "visitors.h"

namespace lemon {
// Persist the result, not an action to replay on the next boot.
enum class Stop : uint8_t {
  Stand, Buy, Make, Offer, Reply, Waste, Book, Closed, Sample, Taste, Poster,
  Projects, BuyProject, PaintSign, Spot, Yard, Read, Kick, Score
};
struct Live {
  uint32_t seed = 0;
  int32_t cash = 0, opening = 0;
  uint16_t day = 0;  // zero until the gift or a saved group order finishes
  Rush event = Rush::None;
  Stop step = Stop::Stand;
  uint8_t projects = 0, sign = 0, pick = 0, invested = 0;
  uint8_t lemons = 0, free = 0, red = 0, blue = 0, mixed = 0, mix = 0;
  uint8_t price = 2, index = 0, sold = 0, lastMix = 0, lastCost = 0;
  uint8_t fruit = 0, qty = 0, bought = 0, berries = 0, income = 0, waste = 0;
};

inline int remaining(const Live& l) {
  return visitors(l.day,l.seed,l.event) + (l.sign ? 2 : 0) - l.index;
}

inline Guest customer(const Live& l, int i) {
  if (!l.sign) return guest(l.day,l.seed,l.event,i);
  if (i >= 2) return guest(l.day,l.seed,l.event,i-2);
  // A picture attracts two early orders, not two guaranteed sales.
  Guest g;
  g.face = i ? 2 : 0;
  g.order = l.sign;
  g.budget = 1;
  g.bonus = 2 + ((l.seed >> i) & 1);
  return g;
}
inline int lemonsForSale(const Live& l) {
  return l.day == 6 ? 6-l.bought : 6;
}
inline bool finished(const Live& l) {
  return remaining(l) == 0 || (!l.lemons && (l.day == 1 || !lemonsForSale(l)));
}
inline int capacity(const Live& l, int fruit) {
  if (l.day < 2 || finished(l)) return 0;
  if (!fruit) return std::min<int>({l.cash,6-l.lemons,lemonsForSale(l)});
  if (fruit > 2 || l.day < 3+fruit) return 0;
  return std::max(0,std::min<int>(6-(fruit == 1 ? l.red : l.blue),l.cash-!l.lemons));
}
inline bool canMix(const Live& l, int mix) {
  return mix >= 0 && mix <= 3 && (!(mix & 1) || l.red) && (!(mix & 2) || l.blue);
}
inline int mixLimit(const Live& l) { return std::min<int>(l.lemons,remaining(l)); }

inline bool pay(Live& l) {
  if (l.step != Stop::Buy || !l.qty || l.qty > capacity(l,l.fruit)) return false;
  l.cash -= l.qty;
  if (l.fruit) {
    (l.fruit == 1 ? l.red : l.blue) += l.qty;
    l.berries += l.qty;
    l.mix |= l.fruit;
  } else {
    l.lemons += l.qty;
    l.bought += l.qty;
  }
  l.step = l.mixed ? Stop::Offer : Stop::Stand;
  return true;
}

inline void giveCup(Live& l) {
  const int paid = std::min<int>(l.price,MAX_CASH-l.cash);
  l.cash += paid;
  l.income += paid;
  --l.lemons;
  --l.mixed;
  if (l.free) --l.free;
  if ((l.mix & 1) && !--l.red) l.mix &= ~1;
  if ((l.mix & 2) && !--l.blue) l.mix &= ~2;
}
inline bool offerCup(Live& l) {
  if (l.step != Stop::Offer || !l.mixed || finished(l) || !canMix(l,l.mix)) return false;
  if (!l.price || l.price > 6) return false;
  l.sold = l.price <= willingToPay(customer(l,l.index),l.mix);
  l.lastMix = l.mix;
  l.lastCost = !l.free + (l.mix & 1) + (l.mix >> 1);
  ++l.index;
  if (l.sold) giveCup(l);
  if (finished(l)) {
    l.waste = l.mixed;
    l.lemons -= l.waste;
    l.free -= std::min(l.free,l.waste);
    l.mixed = 0;
  }
  l.step = Stop::Reply;
  return true;
}

inline void startMorning(Live& l) {
  const Live prev = l;
  l = {};
  l.day = std::min<int>(65535,prev.day+1);
  l.seed = nextSeed(prev.seed);
  l.cash = l.opening = prev.cash;
  l.projects = prev.projects;
  l.lemons = prev.lemons;
  l.free = prev.free;
  l.red = prev.red;
  l.blue = prev.blue;
  l.event = outing(l.day,l.seed);
  l.step = l.day >= 7 ? Stop::Projects : l.day >= 5 ? Stop::Poster : l.day == 3 ? Stop::Sample : Stop::Stand;
}
}  // namespace lemon
