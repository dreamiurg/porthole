#pragma once
#include <algorithm>
#include <stdint.h>
#include "day.h"

namespace lemon {
constexpr int MAX_CASH = 999999;
enum class Stage : uint8_t { Gift, Mix, Mouse, Thanks, Stand, Shop, Line, Receipt, Sample, Taste, Sweet };

// A receipt quotes the same guests against stock and costs from before the sale.
struct Order {
  uint32_t seed;
  int32_t cash;
  uint8_t lemons, cubes, price, sweet, gift, demo, rest, lossSeen;
};
struct Daily {
  uint32_t today = UINT32_MAX, seed = 0;
  int32_t cash = 0;
  Order last{};
  Stage stage = Stage::Gift;
  uint8_t active = 1, town = 0, day = 1, turns = 0, price = 2, lemons = 5, cubes = 0;
  uint8_t sweet = 0, changed = 0, sampled = 0, trial = 0, gift = 0, won = 0;
  uint8_t qty = 0, sugarShop = 0, demo = 1, rest = 0, lossSeen = 0;
};
struct Quote {
  int mask, sold, cost, got, net;
  bool stop;
};

inline bool closed(const Daily& d) { return d.turns >= 4 || (d.day == 1 && !d.lemons); }
inline bool hasBill(const Daily& d) { return d.last.price != 0; }
inline bool hasRest(const Daily& d) { return d.rest; }
inline uint32_t nextSeed(uint32_t seed) { return seed * 1664525u + 1013904223u; }
inline Order order(const Daily& d) {
  return {d.seed, d.cash, d.lemons, d.cubes, d.price, d.sweet, d.gift, d.demo, d.rest, d.lossSeen};
}

inline int willing(const Order& o, int price, bool sweet) {
  static constexpr int first[] = {2, 3, 3, 4};
  uint32_t seed = o.seed ^ 0xa5219917u;
  auto roll = [&] { seed = nextSeed(seed); return int((uint64_t(seed) * 3) >> 32); };
  const int mood = roll() - 1;
  int mask = 0;
  for (int i = 0; i < 4; ++i) {
    const int limit = o.demo ? first[i] : 2 + roll() + mood;
    const int bonus = o.demo ? 1 : i == 0 ? 2 : i == 3 ? 0 : roll();
    // The only below-cost price is one. Everyone wants it, so Mouse is always served first.
    if (i == 0 && o.rest) continue;
    if (limit + (sweet ? bonus : 0) >= price) mask |= 1 << i;
  }
  return mask;
}
inline Quote sampleQuote(bool sweet) {
  Order sample{};
  sample.demo = 1;
  return {willing(sample, 3, sweet), 0, 0, 0, 0, false};
}
inline Quote quote(const Daily& d, int price, bool sweet, bool replay = false) {
  const Order o = replay ? d.last : order(d);
  const int mask = willing(o, price, sweet);
  const int stock = sweet ? std::min(o.lemons, o.cubes) : o.lemons;
  const int cost = (d.day == 1 || o.gift ? 0 : 1) + sweet;
  const bool stop = price < cost && !o.lossSeen && !o.rest;
  const int sold = std::min({stock, __builtin_popcount(mask), stop ? 1 : 4});
  return {mask, sold, cost, sold * price, sold * (price - cost), stop};
}

inline int maxBuy(const Daily& d, bool sugar) {
  if (d.day == 1 || closed(d) || hasRest(d)) return 0;
  if (!sugar) return std::min<int>(d.cash, 4 - d.lemons);
  // Keep enough to make one plain cup.
  return d.day == 4 ? std::max(0, std::min<int>(4 - d.cubes, d.cash - !d.lemons)) : 0;
}
inline bool buy(Daily& d, bool sugar, int qty) {
  if (d.stage != Stage::Shop || qty < 1 || qty > maxBuy(d, sugar)) return false;
  d.cash -= qty;
  (sugar ? d.cubes : d.lemons) += qty;
  if (sugar) d.sweet = 1;
  d.stage = Stage::Stand;
  d.last = {};
  return true;
}

inline bool sell(Daily& d) {
  if (d.stage != Stage::Line || closed(d) || !d.changed || d.price < 1 || d.price > 6) return false;
  if (d.sweet && d.day != 4) return false;
  const Quote q = quote(d, d.price, d.sweet);
  if (!q.sold) return false;
  d.last = order(d);
  d.cash = std::min<int>(MAX_CASH, d.cash + q.got);
  d.lemons -= q.sold;
  if (d.sweet) d.cubes -= q.sold;
  d.sweet &= d.cubes != 0;
  if (d.day == 2 && !d.gift && q.net > 0) d.won = std::min(2, d.won + 1);
  d.gift = 0;
  d.rest = q.stop && d.lemons;
  d.lossSeen |= q.stop;
  d.changed = !d.rest;
  if (!d.rest) {
    ++d.turns;
    d.seed = nextSeed(d.seed);
    d.demo = 0;
  }
  d.stage = Stage::Receipt;
  return true;
}

inline bool dawn(Daily& d, uint32_t today) {
  if (!d.active || !os::newDay(today, d.today)) return false;
  const bool ready = d.day == 1 ? !d.lemons : d.day == 2 ? d.won >= 2 : d.day == 3 && d.sampled;
  // Let a suspended order or receipt reach the stand before changing lessons.
  if (ready && d.stage != Stage::Stand) return false;
  d.today = today;
  d.turns = 0;
  d.lossSeen = 0;  // An interrupted group already paused. The next new group gets today's warning.
  if (ready) {
    ++d.day;
    d.stage = d.day == 3 ? Stage::Sample : Stage::Stand;
    d.price = 3;
    d.changed = 1;
    d.demo = d.day != 2;
    d.won = d.sampled = d.trial = 0;
    d.last = {};
  }
  return true;
}
}  // namespace lemon
