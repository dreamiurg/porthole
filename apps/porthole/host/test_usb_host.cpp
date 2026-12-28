// Self-check for os/usb_host.h: a computer that goes quiet for moments stays, a cable pulled out is noticed in seconds.
// Run: make test
#include "host/check.h"
#include <initializer_list>
#include <stdio.h>
#include "battery.h"
#include "usb_host.h"

static int checks = 0;
static const uint32_t PASS_MS = 20;   // the dark loop's pace

static void quietMoments() {
  UsbHost h; uint32_t ms = 0xFFFFF000u;   // millis() wraps on the way
  h.step(false, ms); CHECK(!h.here() && !h.unsure());   // no computer yet
  h.step(true, ms); CHECK(h.here() && !h.unsure());     // believed at once
  for (uint32_t gap : {PASS_MS, 200u, 1000u, UsbHost::HOLD_MS - PASS_MS}) {
    for (int again = 0; again < 100; again++) {
      for (uint32_t t = 0; t < gap; t += PASS_MS) { h.step(false, ms += PASS_MS); CHECK(h.here() && h.unsure()); }
      h.step(true, ms += PASS_MS); CHECK(h.here() && !h.unsure());   // the quiet moments never add up
    }
  }
  h.step(false, ms += 60000); CHECK(h.here());   // after a pass that took a minute, two are still a moment
  h.step(false, ms += PASS_MS); CHECK(h.here());
}
static void cableOut() {
  UsbHost h; uint32_t ms = 1000, t = 0;
  h.step(true, ms);
  while (h.here() && t < 60000) h.step(false, ms += PASS_MS), t += PASS_MS;
  CHECK(!h.here() && !h.unsure() && t >= UsbHost::HOLD_MS && t <= UsbHost::HOLD_MS + 2 * PASS_MS);
}
// Booted on a computer, the percent is the charger's lifted voltage; the cable out must cut it to the cell's own. The
// firmware's order (batteryTick): a step, then a reading every 10 s unless unsure. The cable comes out at any moment.
static void gaugeSeesUnplug() {
  using namespace battery;
  for (uint32_t out = 600000; out < 610000; out += 500) {
    UsbHost h; Gauge g; uint32_t next = 0;
    for (uint32_t ms = 0; ms < 660000; ms += PASS_MS) {
      const bool in = ms < out;
      h.step(in && (!ms || ms % 10000), ms);   // a quiet moment right at each reading
      if (ms < next || h.unsure()) continue;
      next = ms + 10000;
      g.powered(h.here());
      g.sample(1000000 + ms / 1000, in ? 3950 : 3860);
      CHECK(g.now().charging == in);
    }
    CHECK(g.now().pct == percent(3860, g.full()));
  }
}

int main() {
  quietMoments(); cableOut(); gaugeSeesUnplug();
  printf("usb_host: %d checks passed\n", checks);
  return 0;
}
