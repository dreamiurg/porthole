// Is a computer on the board's own USB port? The chip answers from the computer's 1 ms start-of-frame packets, and now
// and then says no for a moment with the cable in: ESP-IDF 5.4.2's monitor loses a packet each time its tick drifts
// across the frames, and never forgives the losses. Believed at once, each such no put a dark board to sleep, which
// stops its USB, and blinked the bolt. So a yes counts at once and a no only after HOLD_MS of nothing else.
// Header-only; host/test_usb_host.cpp and the sleep sweep's "computer" room check it.
#pragma once
#include <stdint.h>

class UsbHost {
 public:
  static constexpr uint32_t HOLD_MS = 5000;
  // Every pass of the loop, with the chip's answer.
  void step(bool seen, uint32_t ms) {
    if (seen) { here_ = true; unsure_ = false; return; }
    if (!here_) return;
    if (!unsure_) { unsure_ = true; since_ = ms; return; }
    if (ms - since_ >= HOLD_MS) here_ = unsure_ = false;
  }
  bool here() const { return here_; }
  // A no that is not believed yet. No battery reading then: one taken as "powered" just after the cable came out would
  // hide the drop the gauge knows an unplug by.
  bool unsure() const { return unsure_; }

 private:
  uint32_t since_ = 0;   // the first no
  bool here_ = false, unsure_ = false;
};
