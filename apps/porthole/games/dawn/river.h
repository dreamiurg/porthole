#pragma once
#include <stdint.h>

namespace dawn {
enum Route : uint8_t { FORK, FERRY, MILL };

struct Logbook {
  uint8_t clear[3];  // Finished boards on the approach, ferry and mill, including individual bends.
  Route ending;
  bool valid() const;
  void merge(const Logbook& other);
};

struct River {
  uint8_t stage;
  Route route;
  uint8_t data[32];
  uint8_t bend;
};

struct Touch { int seat, x, y; };

inline int riverCell(Touch t) {
  if (t.x < 32 || t.x >= 128 || t.y < 36 || t.y >= 128) return -1;
  return (t.x - 32) / 24 + (t.y - 36) / 23 * 4;
}

int bends(const River& r);
void castOff(River& r);
bool steerHouse(River& r, Touch tap);
bool validRapids(const River& r);
const char* drawRapids(const River& r, int me, int beat);

void openLocks(River& r);
bool turnLock(River& r, Touch tap);
bool validLocks(const River& r);
const char* drawLocks(const River& r, int me, int beat);

void loadCargo(River& r);
bool moveCargo(River& r, Touch tap);
bool validCargo(const River& r);
const char* drawCargo(const River& r, int me, int beat);
}  // namespace dawn
