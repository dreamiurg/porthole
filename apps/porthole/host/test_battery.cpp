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
  using battery::percent;   // with a 4.20 V full, the curve as it is
  CHECK(percent(3000, 4200) == 0 && percent(3270, 4200) == 0);
  CHECK(percent(4200, 4200) == 100 && percent(4300, 4200) == 100);
  CHECK(percent(3730, 4200) == 20 && percent(3840, 4200) == 50);
  for (int mv = 3000; mv < 4300; mv++) CHECK(percent(mv + 1, 4100) >= percent(mv, 4100));
  CHECK(!battery::Reading{}.present() && battery::Reading{4000}.present());
}

static void plugAndUnplug() {
  Gauge g;
  CHECK(!g.now().present());
  uint32_t t = run(g, 1000000, 300, 3900, 0);
  CHECK(!g.now().charging && g.now().pct == battery::percent(3900, battery::FULL_DEFAULT_MV));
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
  Gauge full;   // on the charger, held over the resting full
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

// The charge of 2026-11-28 on the new board, a reading a minute (calibrated by a meter): the climb, 20 min of the
// charger's taper drifting down from 4153 mV, its stop at minute 37 (the CHG light off), then the cell resting.
static const uint16_t CHARGE[] = {
    4020, 4031, 4051, 4054, 4060, 4068, 4071, 4081, 4090, 4099, 4095, 4110, 4116, 4130, 4132, 4136, 4144, 4147, 4153, 4143,
    4144, 4146, 4138, 4138, 4140, 4137, 4134, 4133, 4133, 4139, 4137, 4137, 4135, 4133, 4137, 4135, 4132, 4105, 4100, 4101,
    4098, 4098, 4099, 4098, 4096, 4097, 4095, 4098, 4095, 4096, 4097, 4096, 4096, 4097, 4096, 4100, 4095, 4093, 4099, 4096,
    4095, 4097, 4093, 4095};
static uint16_t got = 0;   // the last full play() saw learned
// Six samples a minute of mv[from..to), from t.
static uint32_t play(Gauge& g, uint32_t t, const uint16_t* mv, int from, int to) {
  for (int m = from; m < to; m++)
    for (int s = 0; s < 6; s++, t += 10) {
      g.sample(t, mv[m]);
      if (uint16_t v = g.learned()) got = v;
    }
  return t;
}

// The resting full: learned when the charger finishes, and 100 % from then on. The bolt holds through the taper.
static void learnFull() {
  const int n = sizeof CHARGE / sizeof CHARGE[0];
  CHECK(battery::percent(4100, 4100) == 100 && battery::percent(4200, 4100) == 100 && battery::percent(3000, 4100) == 0);
  CHECK(battery::percent(3840, 4200) == 50 && battery::percent(3840, 4100) == 56);   // mid-range barely moves
  Gauge g; got = 0;
  uint32_t t = run(g, 1000000, 600, 3960, 0);   // resting, then plugged in: the jump to 4020
  t = play(g, t, CHARGE, 0, 37);
  CHECK(g.now().charging && g.now().pct <= 99 && !got);   // the taper is a charge, and 99 % until the charger is done
  play(g, t, CHARGE, 37, n);
  CHECK(!g.now().charging && got >= 4093 && got <= 4103 && g.full() == got && g.now().pct == 100);
}

// What is not the charger finishing teaches nothing; one that rests high still finishes.
static void learnFullEdges() {
  Gauge off; got = 0;   // unplugged mid-climb: the step comes after a rise, so the cell resting then is not full
  uint16_t climb[60];
  for (int m = 0; m < 60; m++) climb[m] = m < 30 ? (uint16_t)(3990 + m * 3) : (uint16_t)(m == 30 ? 4050 : 4040);
  play(off, 1000000, climb, 0, 60);
  CHECK(!off.now().charging && !got && off.full() == battery::FULL_DEFAULT_MV);
  Gauge high; got = 0;   // a charger that leaves the cell over the default + 25 mV: its stop still ends the charge
  uint16_t top[60];
  for (int m = 0; m < 60; m++) top[m] = m < 35 ? (uint16_t)(4190 - m / 4) : (uint16_t)4150;
  play(high, 1000000, top, 0, 60);
  CHECK(!high.now().charging && got >= 4145 && got <= 4155);
  Gauge night;   // a night on the charger asleep: it wakes resting at the full, and reads 100 % with no learning
  run(night, 1000000, 600, 4100, 0);
  CHECK(night.now().pct == 100 && !night.now().charging);
  night.full(3900);   // out of range: the default
  CHECK(night.full() == battery::FULL_DEFAULT_MV);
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
  CHECK(!d.now().charging && d.now().pct >= p0 && d.now().pct <= battery::percent(3990, battery::FULL_DEFAULT_MV));   // the lighter load's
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
  Gauge on;   // the power switch: 85 % before, and the boot's load sags the voltage 60 mV through the settle
  on.full(4100);
  on.seed(85);
  t = run(on, 1000000, 170, 3922, 0);
  CHECK(on.now().pct == 85);
  run(on, t, 1800, 3922, 0);   // the sag that outlasts the settle is real: the percent steps down to it
  CHECK(on.now().pct == battery::percent(3922, 4100));
  Gauge charged;   // charged while off: the voltage's percent is higher, and it shows at once
  charged.seed(40);
  run(charged, 1000000, 30, 4050, 0);
  CHECK(charged.now().pct > 80);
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
  learnFull();
  learnFullEdges();
  steady();
  printf("test_battery: all %d checks passed\n", checks);
  return 0;
}
