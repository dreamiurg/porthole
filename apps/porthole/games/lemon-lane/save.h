#pragma once
#include <algorithm>
#include <save.h>
#include "projects.h"
#include "market.h"

namespace lemon {
constexpr const char* STORE = "lemon";
constexpr uint32_t MAGIC = 0x4C454D4E;
constexpr int SHOP = 12, BOTH = 16, STAMPS = 11;
constexpr size_t SAVE_V1_SIZE = 32, SAVE_V2_SIZE = 80, SAVE_V3_SIZE = 120, SAVE_V4_SIZE = 128;
enum class Step : uint8_t { Home, Price, Pour, Extra, Sign, Till, Story };

struct Records {
  int16_t best = 0;
  uint16_t day = 0;  // No full day yet. A real result can be zero or negative.
  int32_t firstFive = -1;
};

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
  Records records{};
  Live replay{};
  int32_t previousBest = -1;
  uint8_t replaying = 0;
  uint32_t crc = 0;

  Live& cart() { return replaying ? replay : live; }
  const Live& cart() const { return replaying ? replay : live; }
};
static_assert(offsetof(Save, daily) == SAVE_V1_SIZE - 4);
static_assert(offsetof(Save, live) == SAVE_V2_SIZE - 4);
static_assert(offsetof(Save, records) == SAVE_V3_SIZE - 4);
static_assert(offsetof(Save, replay) == SAVE_V4_SIZE - 4 && sizeof(Save) == 176);
inline void seal(Save& s) { os::save::seal(&s, sizeof s, MAGIC, 5); }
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
inline bool validStamps(const Save& s) {
  return s.stamp < STAMPS && (s.stamps & (1 << s.stamp)) && s.stamps < (1 << STAMPS) &&
         (s.stamps & 7) == 7 && s.tint <= 2 && s.dogs <= 1;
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
inline bool completed(const Live& l) {
  return l.day && finished(l) && (l.step == Stop::Reply || l.step == Stop::Waste ||
                                  l.step == Stop::Book || l.step == Stop::Closed);
}
inline int daysDone(const Live& l) {
  // At the counter limit a previous closing and the next morning share a day number.
  if (!l.day || l.day == UINT16_MAX) return l.day;
  return completed(l) ? l.day : l.day-1;
}
inline bool partialDay(const Save& s) {
  // An imported group receipt may cover only the final sale of that day.
  return !s.replaying && s.daily.day == s.live.day && (s.live.day > 1 || closed(s.daily));
}
inline bool canReplay(const Save& s) {
  return !s.replaying && daysDone(s.live) >= 5;
}
inline void startReplay(Save& s) {
  if (!canReplay(s)) return;
  // Keep the original line of guests. A paused run keeps its exact offer or receipt.
  if (!s.replay.day) {
    s.previousBest = s.records.firstFive;
    s.replay = {.seed=s.daily.seed,.day=1,.step=Stop::Offer,.lemons=5,.free=5,.mixed=5};
  }
  s.replaying = 1;
}
inline void leaveReplay(Save& s) {
  s.replaying = 0;
  if (s.replay.step == Stop::Closed) {
    s.replay = {};
    s.previousBest = -1;
  }
}

inline void recordDay(Save& s) {
  const Live& l = s.cart();
  if (!completed(l) || partialDay(s)) return;
  Records& r = s.records;
  const int net = l.cash - l.opening;
  if (!r.day || net > r.best) {
    r.best = net;
    r.day = l.day;
  }
  // Cart starts at zero. Each closing balance becomes the next opening balance.
  if (l.day == 5 && (s.replaying || s.daily.day == 1)) r.firstFive = std::max(r.firstFive,l.cash);
}

inline void importRecords(Save& s) {
  const Live& l = s.live;
  if (s.daily.day == 1) {
    if (l.day == 2 && l.opening <= UINT8_MAX) {
      s.records.day = 1;
      s.records.best = l.opening;
    }
    if (l.day == 6) s.records.firstFive = l.opening;
  }
  recordDay(s);
}

inline bool validRecords(const Save& s) {
  const Records& r = s.records;
  const int days = daysDone(s.live);
  // A day's receipt has one byte of income and three one-byte expenses.
  if (r.day > days || (!r.day && r.best) || r.best < -3*UINT8_MAX || r.best > UINT8_MAX) return false;
  if (r.firstFive == -1) return true;
  return days >= 5 && r.firstFive >= 0 && r.firstFive <= MAX_CASH;
}

inline bool validReplay(const Save& s) {
  const Live& l = s.replay;
  if (!l.day) return !s.replaying && s.previousBest == -1;
  if (l.day > 5 || daysDone(s.live) < 5 || s.replaying > 1) return false;
  if (s.replaying && !s.daily.active) return false;
  if (l.step == Stop::Closed && (l.day != 5 || !s.replaying)) return false;
  if (s.previousBest < -1 || !validLive(l)) return false;
  const int32_t result = daysDone(l) == 5 ? l.cash : -1;
  return s.records.firstFive == std::max(s.previousBest,result);
}

inline bool load(Save& out, const void* data, size_t n) {
  os::save::Head head;
  if (!os::save::mine(data, n, MAGIC, 5, &head)) return false;
  constexpr size_t sizes[] = {0,SAVE_V1_SIZE,SAVE_V2_SIZE,SAVE_V3_SIZE,SAVE_V4_SIZE,sizeof(Save)};
  if (n != sizes[head.version]) return false;
  Save s;
  memcpy(&s, data, head.version < 5 ? n - sizeof s.crc : n);
  if (head.version == 1) {
    s.daily.active = s.step == Step::Home;
    s.daily.town = 1;
  }
  if (!validStamps(s)) return false;
  if (!validStand(s) || !validStep(s) || !validDaily(s.daily) || !validLive(s.live)) return false;
  if (head.version == 3) importRecords(s);
  if (!validRecords(s) || !validReplay(s)) return false;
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
