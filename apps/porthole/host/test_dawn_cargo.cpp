#include "host/check.h"
#include "games/dawn/river.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <vector>

using namespace dawn;

// Every turn must leave a path to the goal, even when both players keep sliding into corners.
static void recoverable(River start) {
  using State = std::array<uint8_t, 15>;
  auto state = [](const River& r) {
    State s;
    memcpy(s.data(), r.data, s.size());
    return s;
  };
  std::vector<River> queue{start};
  std::map<State, std::vector<State>> from;
  from[state(start)] = {};
  std::set<State> safe;
  for (size_t i = 0; i < queue.size(); ++i) {
    for (int seat : {0, 1}) {
      for (int x : {40, 120}) {
        River r = queue[i];
        const bool done = moveCargo(r, {seat, x, 117});
        assert(validCargo(r));
        const State next = state(r);
        if (done) safe.insert(next);
        else if (!from.count(next)) queue.push_back(r);
        from[next].push_back(state(queue[i]));
      }
    }
  }
  std::vector<State> reachable(safe.begin(), safe.end());
  for (size_t i = 0; i < reachable.size(); ++i)
    for (const auto& prior : from.at(reachable[i]))
      if (safe.insert(prior).second) reachable.push_back(prior);
  assert(safe.size() == from.size());
}

static void solve(uint8_t stage, Route route, int across, const char* moves) {
  River r{stage, route};
  loadCargo(r);
  assert(validCargo(r));
  recoverable(r);
  for (int i = 0; moves[i]; ++i) {
    const char c = moves[i];
    const int seat = c == 'L' || c == 'R' ? across : 1 - across;
    assert(strlen(drawCargo(r, seat, i * 200)) <= 15);
    const int x = c == 'L' || c == 'U' ? 40 : 120;
    if (!moves[i + 1]) {
      assert(moveCargo(r, {seat, x, 117}));
      break;
    }
    const River before = r;
    assert(!moveCargo(r, {seat, x, 117}));
    assert(!moveCargo(r, {1 - seat, 80, 117}));
    assert(!memcmp(before.data, r.data, 15));
    assert(!moveCargo(r, {seat, x, 117}));
  }
}

int main() {
  solve(4, FORK, 0, "LLDLUURRDDU");
  solve(6, FORK, 1, "RRDRULLLDLULLRR");
  solve(9, FORK, 0, "ULURDLURDR");
  solve(13, FERRY, 1, "RLDLDRDRUULURD");
  solve(13, MILL, 0, "LUURULURDRDLDU");
  solve(15, MILL, 1, "RURDRURDRULDLU");

  River wheel{9, FORK};
  loadCargo(wheel);
  const auto start = wheel;
  for (int i = 0; i < 2; ++i) assert(!moveCargo(wheel, {0, 40, 117}));
  assert(validCargo(wheel));
  drawCargo(wheel, 1, 650);
  assert(!memcmp(start.data, wheel.data, 15));

  River r{4, FORK};
  loadCargo(r);
  const River before = r;
  assert(!moveCargo(r, {0, 80, 117}));
  assert(!memcmp(before.data, r.data, sizeof r.data));
  r.data[8] = 0;
  assert(!validCargo(r));
  r.data[1] = 1;
  assert(!validCargo(r));
  puts("Dawn cargo OK");
}
