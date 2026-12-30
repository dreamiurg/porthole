#include "voyage.h"
#include <algorithm>

namespace goldwake {
namespace {
// Prices are fixed per route, even if the islands move on a later chart.
constexpr uint8_t PAY[6][6] = {
  {0, 7, 8, 8, 9, 7}, {7, 0, 9, 5, 8, 10}, {8, 9, 0, 8, 5, 7},
  {8, 5, 8, 0, 7, 10}, {9, 8, 5, 7, 0, 9}, {7, 10, 7, 10, 9, 0}
};

constexpr uint8_t Voyage::* ITEMS[] = {
  &Voyage::sails, &Voyage::cannon, &Voyage::hold, &Voyage::turtle, &Voyage::spark
};

int credit(Voyage& ship, int pay) {
  ship.coins = std::min(65535, ship.coins + pay);
  return pay;
}

bool validDiscoveries(const Voyage& ship) {
  if (ship.discoveries > 31 || ship.pearls > 7 || (ship.pearls & ~(ship.discoveries >> 1))) return false;
  return !ship.chest || (ship.clue && (ship.discoveries & 1));
}

bool validCargo(const Voyage& ship) {
  int a = ship.hauls[0], b = ship.hauls[1];
  for (int id : ship.hauls)
    if (id != -1 && (id < 0 || id >= 36 || id / 6 == id % 6 || ship.story(id / 6))) return false;
  return b == -1 || (ship.hold && a != -1 && a / 6 != b / 6 && a % 6 != b % 6);
}

int deliver(Voyage& ship, int port) {
  int pay = 0;
  if (port == Beacon && ship.pie == 1) { ship.pie = 2; pay += 5; }
  if (port == Beacon && ship.spring == 2) { ship.spring = 3; pay += 7; }
  for (auto& id : ship.hauls) {
    if (id < 0 || id % 6 != port) continue;
    pay += PAY[id / 6][port];
    id = -1;
  }
  if (ship.hauls[0] == -1) std::swap(ship.hauls[0], ship.hauls[1]);
  if (pay) ship.resting = -1;
  return credit(ship, pay);
}
}  // namespace

bool Voyage::valid() const {
  if (!(x >= -2480 && x <= 3600 && y >= -1760 && y <= 2912)) return false;
  if ((sails | cannon | hold | turtle | spark | clue | chest | club | hunt | started) > 1) return false;
  if (resting < -1 || resting > 2 || pie > 2 || spring > 3) return false;
  return (!club || flags >= 3) && validDiscoveries(*this) && validCargo(*this);
}

bool Voyage::visible(int place) const {
  if (place >= Plum && place <= Shadow) return place - Plum != resting;
  if (place == Bottle) return !clue;
  if (place == Chest) return clue && (discoveries & 1) && !chest;
  if (place >= Shell1 && place <= Shell3) {
    int bit = 1 << (place - Shell1);
    return (discoveries & (bit << 1)) && !(pearls & bit);
  }
  return place >= Bay && place <= Temple;
}

int Voyage::visit(int place) {
  if (!visible(place)) return 0;
  if (place <= Dock) return deliver(*this, place);
  if (place == Falls && spring == 1) spring = 2;
  if (place == Bottle) clue = 1;
  if (place == Chest) { chest = 1; return credit(*this, 8); }
  if (place >= Shell1) pearls |= 1 << (place - Shell1);
  if (place >= Wreck && place <= Temple) {
    int bit = 1 << (place - Wreck);
    bool first = !(discoveries & bit);
    discoveries |= bit;
    if (first && place == Temple) return credit(*this, 10);
  }
  return 0;
}

bool Voyage::story(int port) const {
  return (port == Bay && !pie) || (port == Beacon && !spring) || (port == Skull && !club);
}

int Voyage::accept(int port) {
  if (!story(port)) return 0;
  if (port == Bay) pie = 1;
  else if (port == Beacon) spring = 1;
  else if (flags < 3) hunt = 1;
  else { club = 1; return credit(*this, 6); }
  return 0;
}

int Voyage::jobs(Job out[6]) const {
  int n = 0;
  if (pie == 1) out[n++] = {"Pie", Beacon, 5};
  if (spring == 1) out[n++] = {"Jug", Falls, 0};
  if (spring == 2) out[n++] = {"Water", Beacon, 7};
  if (clue && !chest) out[n++] = {"Chest", Nothing, 0};
  if (hunt && !club) out[n++] = {"Flag", flags >= 3 ? Skull : (visible(Plum) ? Plum : Storm), 0};
  for (int id : hauls)
    if (id >= 0) out[n++] = {GOODS[id / 6], id % 6, PAY[id / 6][id % 6]};
  return n;
}

bool Voyage::offers(int port, Job out[2]) const {
  if (port < Bay || port > Dock || story(port) || hauls[hold] >= 0) return false;
  int id = hauls[0];
  if (id >= 0 && id / 6 == port) return false;
  out[0].pay = 100;
  out[1].pay = 0;
  for (int to = Bay; to <= Dock; ++to) {
    if (to == port || to == id % 6) continue;
    Job job{GOODS[port], to, PAY[port][to]};
    if (job.pay < out[0].pay) out[0] = job;
    if (job.pay >= out[1].pay) out[1] = job;
  }
  return true;
}

bool Voyage::book(int port, int to) {
  Job choices[2];
  if (!offers(port, choices) || (choices[0].to != to && choices[1].to != to)) return false;
  hauls[hauls[0] >= 0 ? 1 : 0] = port * 6 + to;
  return true;
}

bool Voyage::owns(int gear) const {
  return gear >= Sails && gear <= Spark && this->*ITEMS[gear];
}

bool Voyage::buy(int gear) {
  if (gear < Sails || gear > Spark || owns(gear) || coins < COST[gear]) return false;
  this->*ITEMS[gear] = 1;
  coins -= COST[gear];
  return true;
}

int Voyage::win(int rival, bool fleet) {
  if (rival < Plum || rival > Shadow || !visible(rival)) return 0;
  resting = rival - Plum;
  int count = resting + 2;
  flags = std::min(65535, flags + count);
  return credit(*this, fleet ? 4 + 2 * count : count + 3);
}

int Duel::hit(Voyage& ship) {
  if (!left || !ship.visible(rival)) return 0;
  left = std::max(0, left - (ship.cannon ? 2 : 1));
  return left ? 0 : ship.win(rival, false);
}

Battle::Battle(const Voyage& ship, int place) : rival(place) {
  ours[0] = {ship.sails ? 4 : 3, 3};
  if (ship.turtle) ours[1] = {12, 4};
  if (ship.spark) ours[ship.turtle ? 2 : 1] = {13, 2};
  foes[0] = place == Shadow ? Boat{15, 4} : Boat{14, place == Storm ? 2 : 1};
  foes[1] = {5, 3};
  if (place != Plum) foes[2] = {15, place == Shadow ? 4 : 3};
  incoming = place == Shadow ? 2 : 1;
}

static int nextBoat(const Boat boats[3], int turn) {
  int live[3], n = 0;
  for (int i = 0; i < 3; ++i)
    if (boats[i].hull) live[n++] = i;
  return n ? live[turn % n] : -1;
}

int Battle::move(Voyage& ship, int aim) {
  if (gunner < 0 || mark < 0 || !ship.visible(rival)) return 0;
  if (aim == -1) {
    if (charged) return 0;
    charged = true;
  } else {
    if (aim < 0 || aim > 2 || !foes[aim].hull) return 0;
    foes[aim].hull = std::max(0, foes[aim].hull - power);
    if (foes[gunner].hull) ours[mark].hull = std::max(0, ours[mark].hull - incoming);
    charged = false;
  }
  ++turn;
  gunner = nextBoat(foes, turn);
  mark = nextBoat(ours, turn);
  if (gunner < 0) return ship.win(rival, true);
  if (mark < 0) return -1;
  incoming = foes[gunner].pic == 15 ? 2 : 1;
  power = charged ? (ship.spark ? 3 : 2) : 1;
  return 0;
}
}  // namespace goldwake
