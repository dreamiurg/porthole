// The radio and the aircraft feed behind the services table (services.cpp): the firmware, the sim or a test installs one
// of each before the shell starts; nullptr is a device without it. A game never sees these, only AppEnter::svc.
#pragma once
#include "air.h"
#include "lan.h"

namespace lan {
inline Radio*& radioSlot() { static Radio* r = nullptr; return r; }
inline void setRadio(Radio* r) { radioSlot() = r; }
// Games played together are always on (a user decision of 2026-12-17: no switch). A game starts the radio only when it
// may play together (Rally: off through a solo race; Tangle: only in its lobby and a match together). A board's saved
// "sys"/"together" from the old Device 3/3 switch is left in place and read by nothing.
inline Radio* radio() { return radioSlot(); }
}  // namespace lan

namespace air {
class Feed {
 public:
  // Starts (or keeps) fetching planes within radiusKm of the spot; a second call only changes the radius.
  virtual void start(float radiusKm) = 0;
  virtual void stop() = 0;                // the radio goes back to the updater
  virtual void read(Snapshot& out) = 0;   // a consistent copy, any time
  virtual bool spot(double* lat, double* lon) = 0;   // false when none is set

 protected:
  ~Feed() = default;
};

inline Feed*& feedSlot() { static Feed* f = nullptr; return f; }
inline void setFeed(Feed* f) { feedSlot() = f; }
inline Feed* feed() { return feedSlot(); }
}  // namespace air
