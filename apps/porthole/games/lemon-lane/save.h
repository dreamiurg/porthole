#pragma once
#include <algorithm>
#include <save.h>
#include "projects.h"
#include "market.h"

namespace lemon {
constexpr const char* STORE = "lemon";
constexpr uint32_t MAGIC = 0x4C454D4E;
constexpr int SHOP = 12, BOTH = 16, STAMPS = 11;
constexpr size_t SAVE_V1_SIZE = 32, SAVE_V2_SIZE = 80;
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
  Daily daily{};
  Live live{};
  uint32_t crc = 0;
};
static_assert(offsetof(Save, daily) == SAVE_V1_SIZE - 4);
static_assert(offsetof(Save, live) == SAVE_V2_SIZE - 4 && sizeof(Save) == 120);
inline void seal(Save& s) { os::save::seal(&s, sizeof s, MAGIC, 3); }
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
inline bool validOrder(const Order& o, int day) {
  if (o.cash < 0 || o.cash > MAX_CASH || o.lemons > 5 || o.cubes > 4 || o.price < 1 || o.price > 6) return false;
  if (std::max({o.sweet, o.gift, o.demo, o.rest, o.lossSeen}) > 1) return false;
  if (day != 4 && (o.cubes || o.lossSeen || o.rest)) return false;
  return !o.sweet || o.cubes;
}
inline bool validBill(const Daily& d) {
  if (!hasBill(d)) return d.stage != Stage::Receipt && !d.rest && !closed(d);
  const Order& o = d.last;
  if (o.lemons > 4 || !validOrder(o, d.day)) return false;
  const Quote q = quote(d, o.price, o.sweet, true);
  return q.sold && d.cash == std::min<int>(MAX_CASH, o.cash + q.got) &&
         d.lemons == o.lemons - q.sold && d.cubes == o.cubes - (o.sweet ? q.sold : 0) &&
         d.rest == (q.stop && d.lemons) && d.seed == (d.rest ? o.seed : nextSeed(o.seed));
}
inline bool validStage(const Daily& d) {
  if (d.stage > Stage::Sweet) return false;
  if (d.stage <= Stage::Thanks)
    return d.day == 1 && d.lemons == (d.stage <= Stage::Mix ? 5 : 4) && d.cash == (d.stage == Stage::Thanks ? 2 : 0);
  if (d.lemons > 4) return false;
  if ((d.stage >= Stage::Sample) != (d.day == 3 && !d.sampled)) return false;
  if (d.stage == Stage::Shop) return d.qty > 0 && d.qty <= maxBuy(d, d.sugarShop);
  if (d.stage == Stage::Line) return d.lemons && !closed(d);
  if (d.stage == Stage::Receipt) return d.price == d.last.price;
  return true;
}
inline bool validDaily(const Daily& d) {
  if (d.day < 1 || d.day > 4 || d.turns > 4 || d.won > 2 || d.qty > 4) return false;
  if (std::max({d.active, d.town, d.changed, d.sampled, d.trial, d.sugarShop}) > 1) return false;
  if (d.rest && (closed(d) || d.demo != d.last.demo)) return false;
  return validOrder(order(d), d.day) && validStage(d) && validBill(d);
}
inline bool validStock(const Live& l) {
  if (l.mixed > l.lemons || l.free > l.lemons || std::max({l.lemons,l.red,l.blue,l.waste}) > 6) return false;
  if ((l.day < 4 && l.red) || (l.day < 5 && l.blue) || lemonsForSale(l) < 0) return false;
  return l.price && l.price <= 6 && canMix(l,l.mix);
}
inline bool validReply(const Live& l) {
  if (!l.index || l.sold > 1 || l.lastMix > 3 || l.lastCost > 3) return false;
  return l.sold == (l.price <= willingToPay(customer(l,l.index-1),l.lastMix));
}
inline bool validLiveStop(const Live& l) {
  switch (l.step) {
    case Stop::Offer: return l.mixed && !finished(l);
    case Stop::Reply: return validReply(l);
    case Stop::Buy: return l.qty && l.qty <= capacity(l,l.fruit);
    case Stop::Make: return !l.mixed && l.qty && l.qty <= mixLimit(l);
    case Stop::Waste: return l.waste && finished(l);
    case Stop::Book: return finished(l);
    case Stop::Sample: case Stop::Taste: return l.day == 3;
    case Stop::Poster: return l.day >= 5;
    default: return l.step <= Stop::Score;
  }
}
inline bool validLive(const Live& l) {
  if (!l.day) return l.step == Stop::Stand;
  if (l.cash < 0 || l.cash > MAX_CASH || l.opening < 0 || l.opening > MAX_CASH) return false;
  if (l.opening + l.income - l.invested - l.bought - l.berries != l.cash) return false;
  if (l.event > Rush::Boat || !validProject(l) || remaining(l) < 0) return false;
  if (l.day <= 6 && l.event != outing(l.day,l.seed)) return false;
  if (l.step == Stop::Closed && !finished(l)) return false;
  return validStock(l) && validLiveStop(l);
}
inline bool load(Save& out, const void* data, size_t n) {
  os::save::Head head;
  if (!os::save::mine(data, n, MAGIC, 3, &head)) return false;
  constexpr size_t sizes[] = {0,SAVE_V1_SIZE,SAVE_V2_SIZE,sizeof(Save)};
  if (n != sizes[head.version]) return false;
  Save s;
  memcpy(&s, data, head.version < 3 ? n - sizeof s.crc : n);
  if (head.version == 1) {
    s.daily.active = s.step == Step::Home;
    s.daily.town = 1;
  }
  if (s.stamp >= STAMPS || !(s.stamps & (1 << s.stamp)) || s.stamps >= (1 << STAMPS) ||
      (s.stamps & 7) != 7 || s.tint > 2 || s.dogs > 1) return false;
  if (!validStand(s) || !validStep(s) || !validDaily(s.daily) || !validLive(s.live)) return false;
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
