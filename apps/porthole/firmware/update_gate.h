// A worker cannot touch flash until the loop has installed the SRAM-backed progress display.
#pragma once
#include <atomic>
#include <stddef.h>
#include <stdint.h>

namespace net {
// The response must be one complete image that fits the actual inactive slot.
inline bool fitsUpdate(int status, int length, size_t capacity) {
  return status == 200 && length > 0 && size_t(length) <= capacity;
}

class UpdateGate {
 public:
  void request() { state.store(WAITING); }
  bool requested() const { return state.load() != OPEN; }
  bool ready() const { return state.load() == READY; }
  bool failed() const { return state.load() == FAILED; }
  bool cancelled() const { return state.load() == CANCELLED; }
  bool committing() const { return state.load() == COMMITTING; }
  bool cancel() {
    State expected = READY;
    return state.compare_exchange_strong(expected, CANCELLED);
  }
  bool beginCommit() {
    State expected = READY;
    return state.compare_exchange_strong(expected, COMMITTING);
  }
  void acknowledge(bool ok) {
    State expected = WAITING;
    state.compare_exchange_strong(expected, ok ? READY : FAILED);
  }
  void release() { state.store(OPEN); }
 private:
  enum State { OPEN, WAITING, READY, FAILED, CANCELLED, COMMITTING };
  std::atomic<State> state{OPEN};
};

// Restart now waits for the radio. A reset in the middle of a radio job (three field crashes, all during a telemetry
// upload right after an update) hung the chip until the RTC watchdog, seconds later. The jobs look at pending() and
// stop where they can, and none starts while it is pending (net.cpp, takeRadio).
class RestartGate {
 public:
  static constexpr uint32_t WAIT_MS = 60000;   // a request on a stalled network: past this the reset comes anyway
  void ask(uint32_t ms) { if (!asked.load()) { at = ms; asked.store(true); } }
  void cancel() { asked.store(false); }
  bool pending() const { return asked.load(); }
  // Signed: the loop's ms is from the start of the frame, a little before the ask's.
  bool due(std::atomic<bool>& radio, uint32_t ms) {
    return pending() && (!radio.exchange(true) || (int32_t)(ms - at) >= (int32_t)WAIT_MS);
  }
 private:
  std::atomic<bool> asked{false};
  uint32_t at = 0;   // main loop only
};
}
