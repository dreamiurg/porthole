// Self-check for the battery gauge (os/battery.h): the percent curve, charging seen only on clear evidence (a jump, or
// a trend over minutes, never a backlight-size step or a sleep gap), and a time left only after a steady fall.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include "battery.h"

static int checks = 0;
using battery::Gauge;

// Samples every 10 s from t for secs, the voltage moving mvPerMin.
static uint32_t run(Gauge& g, uint32_t t, int secs, int mv, double mvPerMin) {
  for (int s = 0; s <= secs; s += 10) g.sample(t + s, (uint16_t)(mv + mvPerMin * s / 60));
  return t + secs + 10;
}

static void curve() {
  CHECK(battery::percent(3000) == 0 && battery::percent(3270) == 0);
  CHECK(battery::percent(4200) == 100 && battery::percent(4300) == 100);
  CHECK(battery::percent(3730) == 20 && battery::percent(3840) == 50);
  for (int mv = 3000; mv < 4300; mv++) CHECK(battery::percent(mv + 1) >= battery::percent(mv));
  CHECK(!battery::Reading{}.present() && battery::Reading{4000}.present());
}

static void plugAndUnplug() {
  Gauge g;
  CHECK(!g.now().present());
  uint32_t t = run(g, 1000000, 300, 3900, 0);
  CHECK(!g.now().charging && g.now().pct == 63);
  g.sample(t, 3920); g.sample(t + 10, 3900);   // the backlight's load: not a plug
  CHECK(!g.now().charging);
  g.sample(t + 20, 4040);   // plugged in
  CHECK(g.now().charging && g.now().minutesLeft == -1);
  t = run(g, t + 30, 600, 4040, 3);   // charging up
  CHECK(g.now().charging);
  g.sample(t, 3960);   // unplugged
  CHECK(!g.now().charging);
}

static void slowTrends() {
  Gauge g;   // plugged in while asleep: it wakes higher, then keeps rising
  uint32_t t = run(g, 1000000, 120, 3800, 0);
  g.sample(t + 3600, 3815);   // an hour asleep, resting a little higher: neither a jump nor a trend
  CHECK(!g.now().charging);
  t = run(g, t + 3610, 900, 3815, 2.5);
  CHECK(g.now().charging);
  t = run(g, t, 900, 4100, -1.5);   // unplugged gently: the fall turns it off
  CHECK(!g.now().charging);
  Gauge full;   // on the charger and full: flat at the float voltage
  run(full, 1000000, 240, 4190, 0);
  CHECK(full.now().charging);
  Gauge boot;   // the board on 2026-11-28: 4012 mV at boot, 4079 two minutes later, the charger idle
  t = run(boot, 1000000, 60, 4012, 0);
  t = run(boot, t, 120, 4079, 0);
  run(boot, t, 600, 4079, 0);
  CHECK(!boot.now().charging && boot.now().mv == 4079);
}

static void timeLeft() {
  Gauge g;
  uint32_t t = run(g, 1000000, 19 * 60, 4000, -1);
  CHECK(g.now().minutesLeft == -1);   // under 20 minutes of fall
  run(g, t, 15 * 60, 3980 - 1 * 19, -1);
  int16_t left = g.now().minutesLeft;
  CHECK(left > 60 && left < 1000);   // about 1 mV, roughly 0.2 %, a minute from ~70 %
  Gauge flat;
  run(flat, 1000000, 40 * 60, 3900, 0);
  CHECK(flat.now().minutesLeft == -1);   // no fall, no guess
}

static void clockMoves() {
  Gauge g;   // a fall measured, then the clock set back an hour: the window starts over, no garbage
  uint32_t t = run(g, 1000000, 30 * 60, 4000, -1);
  CHECK(g.now().minutesLeft > 0);
  run(g, t - 3600, 60, 3970, 0);
  CHECK(g.now().minutesLeft == -1 && !g.now().charging);
  Gauge h;   // synced weeks ahead
  t = run(h, 1000000, 30 * 60, 4000, -1);
  run(h, t + 30 * 86400, 60, 3970, 0);
  CHECK(h.now().minutesLeft == -1);
  Gauge s;   // the board that slept 13 h on 2026-11-28 woke to "~500 h left": a sleep starts the window over
  t = run(s, 1000000, 30 * 60, 4084, -0.1);
  run(s, t + 47897, 60, 4051, 0);
  CHECK(s.now().minutesLeft == -1);
  Gauge u;   // charging when it slept, unplugged meanwhile: no bolt on waking
  t = run(u, 1000000, 300, 4000, 0);
  u.sample(t, 4100);
  CHECK(u.now().charging);
  u.sample(t + 8 * 3600, 4020);
  CHECK(!u.now().charging);
}

// The learner, on a charge that reads 2.4 % low (the board of 2026-11-28 read ~4.1 V full): a rise, then the charger's
// constant voltage, flat. A full cell resting, a boot's sag, and a plateau out of range teach nothing.
static void learn() {
  using battery::FullLearner;
  const uint16_t low = 4100;   // what a 4200 mV plateau reads here
  FullLearner l; uint16_t got = 0; uint32_t t = 1000000;
  for (int s = 0; s < 3600 && !got; s += 10, t += 10) got = l.sample(t, s < 1800 ? (uint16_t)(low - 60 + s / 30) : low);
  CHECK(got > 10230 && got < 10250 && battery::calibrated(low, got) >= 4195 && battery::calibrated(low, got) <= 4205);
  FullLearner rest; got = 0;   // flat from the start: no rise
  for (int s = 0; s < 7200; s += 10) got |= rest.sample(1000000 + s, 4150);
  CHECK(!got);
  FullLearner boot; got = 0;   // the boot sag climbs back within the settle, then a cell resting
  for (int s = 0; s < 7200; s += 10) got |= boot.sample(1000000 + s, s < 120 ? 4012 : 4079);
  CHECK(!got);
  FullLearner far; got = 0;   // a plateau 10 % low is a broken reading, not an offset
  for (int s = 0; s < 7200; s += 10) got |= far.sample(1000000 + s, (uint16_t)(s < 3600 ? 3700 + s / 60 : 3760));
  CHECK(!got);
  FullLearner slept; got = 0;   // the rise and the flat split by a sleep: nothing
  for (int s = 0; s < 1800; s += 10) got |= slept.sample(1000000 + s, (uint16_t)(4040 + s / 30));
  for (int s = 0; s < 1800; s += 10) got |= slept.sample(1010000 + s, 4100);
  CHECK(!got);
  CHECK(battery::calibrated(4000, 10000) == 4000 && battery::calibrated(4000, 10250) == 4100);
}

// The percent shown: plugging in lifts the voltage ~70 mV at once, the shown charge climbs a step a minute; load
// noise never makes a charge, and the shown percent stays within the load's swing.
static void steady() {
  Gauge g;
  uint32_t t = run(g, 1000000, 300, 4055, 0);
  const int before = g.now().pct;
  t = run(g, t, 60, 4125, 0);   // plugged in: a jump
  CHECK(g.now().charging && g.now().pct <= before + 1);
  t = run(g, t, 5 * 60, 4125, 0);
  CHECK(g.now().pct > before + 3 && g.now().pct <= before + 7);
  Gauge d;
  t = run(d, 1000000, 300, 3950, 0);
  const int p0 = d.now().pct;
  for (int i = 0; i < 60; i++, t += 10) d.sample(t, (uint16_t)(i % 2 ? 3990 : 3950));   // the backlight's load coming and going
  CHECK(!d.now().charging && d.now().pct >= p0 && d.now().pct <= battery::percent(3990));   // the lighter load's
  Gauge step;   // the screen dimmed for good: the voltage steps up 40 mV and stays, no charge
  t = run(step, 1000000, 600, 3950, 0);
  run(step, t, 1200, 3990, 0);
  CHECK(!step.now().charging);
  Gauge done;   // charging, then the charger finishes: one drop of ~80 mV over a couple of minutes, then a slow drift
  t = run(done, 1000000, 300, 4050, 0);
  done.sample(t, 4130); t += 10;
  t = run(done, t, 1200, 4130, 3);
  CHECK(done.now().charging);
  t = run(done, t, 120, 4190, -40);
  t = run(done, t, 1200, 4110, -0.05);
  CHECK(!done.now().charging);
  Gauge sag;   // a 15 min game sags the voltage 40 mV, then the screen rests: the shown percent comes back where it was
  t = run(sag, 1000000, 600, 3950, -0.1);
  const int rest = sag.now().pct;
  t = run(sag, t, 900, 3910, 0);
  t = run(sag, t, 300, 3948, 0);
  CHECK(sag.now().pct >= rest - 1);
  Gauge boot;   // a sag that outlasts the settle: no charge evidence yet, so the shown percent still climbs back
  t = run(boot, 1000000, 240, 3900, 0);
  const int low = boot.now().pct;
  run(boot, t, 300, 3950, 0);
  CHECK(boot.now().pct > low);
  Gauge usb;   // on a computer's USB, a cell that does not move: power is known, so the bolt shows
  t = run(usb, 1000000, 600, 4088, 0);
  CHECK(!usb.now().charging);
  usb.powered(true);
  CHECK(usb.now().charging && usb.now().minutesLeft == -1);
  usb.powered(false);
  CHECK(!usb.now().charging);
}

int main() {
  curve();
  plugAndUnplug();
  slowTrends();
  timeLeft();
  clockMoves();
  learn();
  steady();
  printf("test_battery: all %d checks passed\n", checks);
  return 0;
}
