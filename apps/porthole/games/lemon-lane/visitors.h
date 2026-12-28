#pragma once
#include "daily.h"

namespace lemon {
enum class Rush : uint8_t { None, Match, School, Beach, Picnic, Boat };
struct Guest {
  int face = 0, budget = 0, bonus = 0, order = 0;
  Rush crowd = Rush::None;
  bool packed = false, plainOnly = false, afterMatch = false;
};

inline Rush outing(int day, uint32_t seed) {
  static constexpr Rush events[] = {Rush::School, Rush::Beach, Rush::Picnic};
  if (day < 5) return Rush::None;
  return day == 5 ? Rush::Match : events[seed % 3];
}

inline int willingToPay(const Guest& v, int mix) {
  if (!mix) return v.budget;
  if (v.plainOnly) return 0;
  if (v.order && v.order != mix) return v.budget;
  return std::min(6, v.budget + v.bonus + (mix == 3));
}

namespace line {
struct Roll {
  uint32_t seed;
  int operator()(int n) {
    seed = nextSeed(seed);
    return int((uint64_t(seed) * n) >> 32);
  }
};
}  // namespace line

inline int visitors(int day, uint32_t seed, Rush event) {
  static constexpr int size[] = {0, 10, 8, 10, 12};
  if (day < 1) return 0;
  if (day < 5) return size[day];
  const int extra = line::Roll{seed}(3);
  switch (event) {
    case Rush::School: return 12 + extra;
    case Rush::Beach: return 10 + extra;
    case Rush::Boat: return 6 + extra;
    default: return 9 + extra;
  }
}

namespace line {
inline Guest opening(Roll random, int index) {
  static constexpr int faces[] = {0, 1, 0, 2, 3}, coins[] = {2, 3, 3, 4};
  Guest v;
  v.budget = 2;
  for (int i = 1; i <= index; ++i) {
    v.face = i < 5 ? faces[i] : (v.face + 1 + random(3)) % 4;
    v.budget = coins[v.face];
    const int bonus[] = {2, random(2), 2, 0};
    v.bonus = bonus[v.face];
  }
  return v;
}

inline Guest boat(Roll random, int index) {
  Guest v;
  v.crowd = Rush::Boat;
  for (int i = 0; i <= index; ++i) {
    v.face = (v.face + 1 + random(3)) % 4;
    v.budget = (i < 3 ? 4 : 3) + random(2);
    v.order = (i == 0 || (i > 1 && random(2))) ? 1 + random(3) : 0;
  }
  v.plainOnly = !v.order;
  v.bonus = !v.plainOnly;
  return v;
}

inline void atEvent(Guest& v, Rush event, int i, Roll& random) {
  v.crowd = event;
  if (event == Rush::Match) {
    static constexpr int budgets[] = {4, 5, 5, 6};
    v.budget = i == 3 ? 5 : budgets[random(4)];
    v.bonus = std::min(1, v.bonus);
  } else if (event == Rush::School) {
    v.budget = 1 + random(2);
    v.bonus = v.face == 3 ? 0 : 1;
  } else if (event == Rush::Beach) {
    v.budget = 2 + random(2);
    v.bonus = random(5) ? 3 : 1;
  } else if (event == Rush::Picnic && (i == 4 || (i > 4 && !random(3)))) {
    v.packed = true;
    v.budget = 0;
    v.bonus = 2 + random(2);
  }
}

// Neighbours arrive together and usually carry similar amounts.
inline int groupBudget(Roll& random, bool quiet, int day) {
  static constexpr int first[] = {2, 3, 3, 4};
  if (quiet) return 2;
  return day == 2 ? first[random(4)] : 2 + random(3);
}

inline bool asksForFruit(const Guest& v) {
  return v.packed || v.crowd == Rush::Beach || v.bonus >= 2;
}

struct Demand {
  int day;
  Roll prices;
  bool quiet = !prices(day == 2 ? 10 : 4);
  bool fruity = quiet && (day >= 6 || (day == 4 && !prices(2)));
  int typical = 0;

  void budget(Guest& v, int i, int n) {
    if (fruity && !v.packed && v.crowd != Rush::School) {
      v.budget = prices(10) ? 1 : 2;
      v.bonus = 2 + prices(2);
      return;
    }
    if (v.crowd != Rush::None) return;
    if (day == 5) {
      v.afterMatch = i >= 3;
      v.budget = v.afterMatch ? 2 + (prices(6) == 0) : 2 + (prices(3) != 0);
      return;
    }
    if (i % 4 == 0 || (day >= 6 && i == n - 3)) typical = groupBudget(prices, quiet, day);
    v.budget = typical - !prices(day == 2 ? 7 : 5);
  }

  // Recipe draws follow every budget. Skip only earlier guests who asked for fruit.
  void order(Guest& v, int i, int earlier) {
    if (day < 4) return;
    if (day >= 6 && i == 0) {
      v.order = 3;
      v.bonus = 2;
    } else if (asksForFruit(v)) {
      for (int j = 0; j < earlier; ++j) prices(1);
      v.order = day == 4 ? 1 : 1 + prices(day >= 6 ? 3 : 2);
    }
    if (v.afterMatch) v.bonus = std::min(1, v.bonus);
    v.plainOnly = day >= 6 && !v.order;
  }
};
}  // namespace line

// Draws are in the same order as the six-day simulator, including the rolls
// replaced by group prices. Rebuild one guest without storing the whole line.
inline Guest guest(int day, uint32_t seed, Rush event, int index) {
  const int n = visitors(day, seed, event);
  if (index < 0 || index >= n) return {};
  if (day == 1) return line::opening({seed}, index);
  if (event == Rush::Boat) return line::boat({seed}, index);
  line::Roll people{nextSeed(seed)};
  line::Demand demand{event == Rush::Match ? 5 : day, {seed ^ 0xada2749du}};
  Guest v, chosen;
  int orders = 0;
  for (int i = 0; i < n; ++i) {
    const int face = (v.face + 1 + people(3)) % 4;
    v = {face, 2 + people(3)};
    const int bonus[] = {2, people(2), 2, 0};
    v.bonus = bonus[face];
    if (i >= 3 && i < n - 3) line::atEvent(v, event, i, people);
    demand.budget(v, i, n);
    if (i == index) chosen = v;
    if (i < index && line::asksForFruit(v)) ++orders;
  }
  demand.order(chosen, index, orders);
  return chosen;
}
}  // namespace lemon
