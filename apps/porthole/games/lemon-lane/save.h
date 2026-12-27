#pragma once
#include <algorithm>
#include <save.h>
#include "market.h"

namespace lemon {
constexpr const char* STORE = "lemon";
constexpr uint32_t MAGIC = 0x4C454D4E;
constexpr int SHOP = 12, BOTH = 16, STAMPS = 11;
constexpr int MAX_CASH = 999999;
enum class Step : uint8_t { Home, Price, Pour, Extra, Sign, Till, Story };

// Append only. A receipt keeps the small deltas needed to replay the comparison, never a pending payout.
struct Save {
  os::save::Head head{};
  int32_t cash = 0;
  uint16_t stamps = 7;
  Gear gear = Gear::None;
  uint8_t turn = 0, berries = 0, special = 0, dogs = 0, stamp = 0, tint = 0;
  Place place = Place::School;
  uint8_t price = 2;
  Step step = Step::Home;
  uint8_t branch = 0, posted = 0, used = 0, gain = 0;
  uint32_t crc = 0;
};
static_assert(sizeof(Save) == 32);
inline void seal(Save& s) { os::save::seal(&s, sizeof s, MAGIC, 1); }
inline Stand stand(const Save& s) {
  return {s.cash, s.turn, s.berries, s.price, s.place, s.gear, s.special != 0};
}
inline Stand receipt(const Save& s) {
  return {s.cash - s.gain, (s.turn + 5) % 6, s.berries + s.used, s.price, s.place, s.gear, s.special != 0};
}
inline int award(const Save& s) { return (s.dogs ? 7 : 3) + s.branch - 3; }
inline bool validStand(const Save& s) {
  if (s.place > Place::Park || s.gear > Gear::Both || s.turn >= 6 || s.price < 2 || s.price > 3) return false;
  if (s.special > 1 || s.berries > 6 || (s.gear == Gear::None && (s.berries || s.special))) return false;
  return s.cash >= 0 && s.cash <= MAX_CASH;
}
inline bool validStep(const Save& s) {
  if (s.posted > 1 || s.used > 1) return false;
  switch (s.step) {
    case Step::Extra: return crowd(stand(s)).more != 0;
    case Step::Sign: return sale(stand(s), false).offer;
    case Step::Till: {
      if (s.cash < s.gain || s.berries + s.used > 6) return false;
      const Bill b = sale(receipt(s), s.posted);
      return b.used == s.used && std::min(b.end, MAX_CASH) == s.cash && (b.fee != 0) == (s.posted != 0);
    }
    case Step::Story:
      return s.gear != Gear::None && s.branch < 7 && (s.branch < 3 || (s.stamps & (1 << award(s))));
    default: return s.step <= Step::Pour;
  }
}
inline bool load(Save& out, const void* data, size_t n) {
  if (n != sizeof(Save) || !os::save::mine(data, n, MAGIC, 1)) return false;
  Save s;
  memcpy(&s, data, n);
  if (s.stamp >= STAMPS || !(s.stamps & (1 << s.stamp)) || s.stamps >= (1 << STAMPS) ||
      (s.stamps & 7) != 7 || s.tint > 2 || s.dogs > 1) return false;
  if (!validStand(s) || !validStep(s)) return false;
  out = s;
  return true;
}

inline bool settle(Save& s, bool post) {
  if (s.step != Step::Pour && s.step != Step::Extra && s.step != Step::Sign) return false;
  const Bill b = sale(stand(s), post);
  if (post && (s.step != Step::Sign || !b.offer)) return false;
  s.posted = post;
  s.used = b.used;
  s.berries -= b.used;
  s.gain = std::min(b.end, MAX_CASH) - s.cash;
  s.cash += s.gain;
  s.turn = (s.turn + 1) % 6;
  s.step = Step::Till;
  return true;
}
inline int cost(const Save& s, Gear gear) {
  return s.gear == Gear::None ? SHOP : gear == Gear::Both ? BOTH : 0;
}
inline bool fit(Save& s, Gear gear) {
  if (s.step != Step::Home || s.gear == Gear::Both || gear == Gear::None || gear > Gear::Both) return false;
  const int price = cost(s, gear);
  if (s.cash < price || (gear == Gear::Both && s.gear == Gear::None)) return false;
  s.cash -= price;
  s.gear = gear;
  return true;
}
inline bool restock(Save& s) {
  if (s.step != Step::Home || s.gear == Gear::None || s.cash < 2 || s.berries > 4) return false;
  s.cash -= 2;
  s.berries += 2;
  s.special = 1;
  return true;
}
}  // namespace lemon
