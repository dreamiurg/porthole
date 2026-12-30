#pragma once
#include <algorithm>
#include <stdint.h>

namespace lemon {
enum class Place : uint8_t { School, Pier, Park };
enum class Gear : uint8_t { None, Table, Press, Both };

struct Stand {
  int cash = 0, turn = 0, berries = 0, price = 2;
  Place place = Place::School;
  Gear gear = Gear::None;
  bool special = false;
};

struct Crowd {
  int front[4], n, extra[2], more, capacity, signGuests[2];
};

struct Bill {
  int count, used, more, room, fee, added, sales, profit, end;
  bool offer;
};

inline Crowd crowd(const Stand& s) {
  static constexpr int groups[][3][4] = {
    {{2,2,2,3}, {2,3,2,3}, {3,2,3,3}},  // School
    {{2,3,3,3}, {3,2,2,2}, {3,3,2,2}},  // Pier
    {{2,3},     {3,3},     {3,2}},      // Park
  };
  Crowd c{};
  c.capacity = s.gear == Gear::Press || s.gear == Gear::Both ? 6 : 4;
  c.n = s.place == Place::Park ? 2 : 4;
  const auto& group = groups[static_cast<int>(s.place)][s.turn % 3];
  std::copy_n(group, c.n, c.front);
  if (s.gear != Gear::None && s.special && s.berries > 0) {
    int* first = std::find(c.front, c.front + c.n, 2);
    if (first == c.front + c.n) first = c.front;
    *first = 4;
  }
  const bool seats = s.gear == Gear::Table || s.gear == Gear::Both;
  if ((s.place == Place::Pier && s.gear != Gear::None) || (s.place == Place::Park && seats)) {
    c.more = 2;
    c.extra[0] = 2;
    c.extra[1] = s.place == Place::Pier ? 3 : 2;
  }
  c.signGuests[0] = c.signGuests[1] = s.turn % 2 ? 2 : 3;
  return c;
}

inline Bill sale(const Stand& s, bool post) {
  const Crowd c = crowd(s);
  Bill b{};
  for (int i = 0; i < c.n; ++i) {
    if (c.front[i] < s.price) continue;
    ++b.count;
    if (c.front[i] == 4) ++b.used;
  }
  for (int i = 0; i < c.more && b.count < c.capacity; ++i) {
    if (c.extra[i] < s.price) continue;
    ++b.count;
    ++b.more;
  }
  b.room = c.capacity - b.count;
  b.sales = (b.count - b.used) * s.price + b.used * 4;
  b.offer = s.gear != Gear::None && b.room > 0 && s.cash + b.sales - b.count >= 2;
  if (post && b.offer) {
    b.fee = 2;
    for (int budget : c.signGuests)
      if (budget >= s.price && b.added < b.room) ++b.added;
    b.count += b.added;
    b.sales += b.added * s.price;
  }
  b.profit = b.sales - b.count - b.used - b.fee;
  b.end = s.cash + b.profit + b.used;  // Fruit already came out of the till at purchase.
  return b;
}
}  // namespace lemon
