#include "host/check.h"
#include "games/dawn/river.h"
#include <cstdio>
#include <cstring>

using namespace dawn;

static void solve(uint8_t stage, Route route, const char* taps) {
  River r{stage, route};
  openLocks(r);
  assert(validLocks(r));
  bool done = false;
  int seats = 0;
  for (int i = 0; i < 16; ++i) {
    const int x = 44 + 24 * (i % 4), y = 47 + 23 * (i / 4), seat = (i % 4 + i / 4) % 2;
    const River before = r;
    assert(!turnLock(r, {1 - seat, x, y}));
    assert(!memcmp(r.data, before.data, sizeof r.data));
    for (int k = 0; k < taps[i] - '0'; ++k) {
      assert(!done);
      done = turnLock(r, {seat, x, y});
      assert(validLocks(r));
      seats |= 1 << seat;
      drawLocks(r, seat, k * 200);
    }
  }
  assert(done && seats == 3);
}

int main() {
  solve(3, FORK, "2200023000130022");
  solve(8, FORK, "0001311112120200");
  solve(11, MILL, "0111023301101331");
  solve(12, MILL, "0331112213112233");
  solve(14, MILL, "0211031311333131");
  solve(12, FERRY, "2123321101111332");

  River r{3, FORK};
  openLocks(r);
  const auto start = r;
  for (int i = 0; i < 4; ++i) assert(!turnLock(r, {0, 32, 36}));
  assert(!turnLock(r, {0, 31, 36}));
  assert(!memcmp(r.data, start.data, sizeof r.data));
  r.data[0] = 5;  // A straight channel cannot replace a bend, even with two open ends.
  assert(!validLocks(r));
  r = start;
  r.data[31] = 1;
  assert(!validLocks(r));
  r = start;
  r.route = FERRY;
  assert(!validLocks(r));
  puts("Dawn locks OK");
}
