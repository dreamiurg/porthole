// Self-check for the battery gauge (os/battery.h): the percent curve, charging seen only on clear evidence (a jump, or
// a trend over minutes, never a backlight-size step or a sleep gap), and a time left only after a steady fall.
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include "battery.h"
#include <initializer_list>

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

// The percent shown: plugging in lifts the voltage ~70 mV at once, which is the charger's and not charge; the shown
// charge climbs with the voltage under it, a step a minute at most. Load noise never makes a charge, and the shown
// percent stays within the load's swing.
static void steady() {
  Gauge g;
  uint32_t t = run(g, 1000000, 300, 4055, 0);
  const int before = g.now().pct;
  t = run(g, t, 60, 4125, 0);   // plugged in: a jump
  CHECK(g.now().charging && g.now().pct <= before + 1 && g.lift() == 70);
  t = run(g, t, 5 * 60, 4125, 0);
  CHECK(g.now().pct == before);   // the lift alone: no charge yet
  t = run(g, t, 10 * 60, 4125, 2);   // charging up 20 mV
  CHECK(g.now().pct > before + 1 && g.now().pct <= battery::percent(4075, battery::FULL_DEFAULT_MV));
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
  Gauge usb;   // on a computer's USB, a cell that does not move: power is known, so the bolt shows
  t = run(usb, 1000000, 600, 4088, 0);
  CHECK(!usb.now().charging);
  usb.powered(true);
  CHECK(usb.now().charging && usb.now().minutesLeft == -1);
  Gauge pc;   // booted under load, then on a computer's USB with the cell flat: it follows the voltage, no lift off
  t = run(pc, 1000000, 240, 3900, 0);
  pc.powered(true);
  run(pc, t, 20 * 60, 3950, 0);
  CHECK(pc.now().charging && pc.now().pct == battery::percent(3950, battery::FULL_DEFAULT_MV));
  usb.powered(false);
  CHECK(!usb.now().charging);
}

// Light sleeps, read dark each side: the percent goes on from where it was (2026-12-05 and 12-01 on the main board).
static void sleeps() {
  using battery::percent;
  const uint16_t F = battery::FULL_DEFAULT_MV;
  Gauge g;   // asleep at 9 %, woken on the charger 19 s later at 3767 mV: it read 33 % at once
  uint32_t t = run(g, 1000000, 600, 3661, 0);
  const int low = g.now().pct;
  g.sample(t, 3660); t += 19;
  g.sample(t, 3767);
  CHECK(g.now().charging && g.now().pct <= low + 1 && g.lift() == 107);
  t = run(g, t + 10, 17 * 60, 3767, 6);   // 17 min on the charger, to 3871
  const int charged = g.now().pct;
  CHECK(charged > low + 5 && charged <= percent(3871 - 107, F) + 1);
  t = run(g, t, 60, 3757, 0);   // unplugged: it read 30 % at once
  CHECK(!g.now().charging && g.now().pct >= charged - 1 && g.now().pct <= charged);
}

// Sleeps that ended a charge or began one, and sleeps between games.
static void overSleeps() {
  using battery::percent;
  const uint16_t F = battery::FULL_DEFAULT_MV;
  uint32_t t;
  Gauge night;   // a charge left on overnight, asleep: woke at 4047 mV and read 93 %, then 90 %
  t = run(night, 1000000, 600, 3800, 0);
  t = run(night, t, 60, 3903, 0);   // plugged in
  CHECK(night.now().charging);
  night.sample(t + 37119, 4047);
  CHECK(!night.now().charging && night.now().pct == 100);
  CHECK(night.full() == 4047 && !night.learned());   // 100 % until the next charge; the learned full stays
  t = run(night, t + 37129, 30 * 60, 4047, 0);
  CHECK(night.now().pct == 100 && !night.now().charging);
  t = run(night, t, 60, 4110, 0);   // plugged in again: the learned full is back
  CHECK(night.now().charging && night.full() == F);
  night.sample(t + 37119, 4120);   // and this night the cell rests over it: learned, for good
  CHECK(!night.now().charging && night.now().pct == 100 && night.full() == 4120 && night.learned() == 4120);
  Gauge plugged;   // plugged in while asleep, two hours: woken on the charger, the lift taken off
  t = run(plugged, 1000000, 600, 3700, 0);
  const int p0 = plugged.now().pct;
  plugged.sample(t, 3700);
  plugged.sample(t + 7200, 3950);
  CHECK(plugged.now().charging && plugged.now().pct > p0 && plugged.now().pct <= percent(3950 - Gauge::LIFT_MV, F));
  Gauge early;   // the same, the charger long done and the cable out before the wake: a full charge, learned
  t = run(early, 1000000, 600, 3700, 0);
  early.sample(t + 10 * 3600, 4070);
  CHECK(!early.now().charging && early.now().pct == 100 && early.full() == 4070 && !early.learned());
}

// Sleeps around the end of a charge that are not a finished charge, and a load step that stops one.
static void notFull() {
  using battery::percent;
  const uint16_t F = battery::FULL_DEFAULT_MV;
  uint32_t t;
  Gauge pulled;   // unplugged at 91 % just before the sleep: the drop says so, and it is not a full
  t = run(pulled, 1000000, 600, 3950, 0);
  t = run(pulled, t, 30 * 60, 4060, 1.5);   // plugged in, climbing to ~4105
  pulled.sample(t, 4110);
  pulled.sample(t + 10 * 3600, 4050);
  CHECK(!pulled.now().charging && pulled.now().pct < 100 && pulled.full() == F && !pulled.learned());
  Gauge gone;   // charged an hour asleep, unplugged before the wake: the bolt goes once no rise shows
  t = run(gone, 1000000, 600, 3700, 0);
  gone.sample(t, 3700);
  t += 3600;
  gone.sample(t, 3800);
  CHECK(gone.now().charging);
  t = run(gone, t + 10, 20 * 60, 3795, -0.3);
  CHECK(!gone.now().charging && gone.now().pct >= percent(3700, F));
  Gauge stepped;   // a charge going flat, then a load step stops it: no 100 % until the cell rests flat at a full
  t = run(stepped, 1000000, 600, 3950, 0);
  t = run(stepped, t, 60, 4030, 0);
  t = run(stepped, t, 25 * 60, 4075, 0.1);
  const int mid = stepped.now().pct;
  t = run(stepped, t, 10 * 60, 4038, 0);
  CHECK(!stepped.now().charging && stepped.now().pct <= mid);
  Gauge play;   // sessions and sleeps, discharging: a wake rests a little higher than the game, never shows more
  t = run(play, 1000000, 600, 3800, 0);
  int shown = play.now().pct;
  for (int s = 0; s < 6; s++) {
    t = run(play, t, 15 * 60, 3790 - s * 12, -0.4);   // a game
    play.sample(t, 3796 - s * 12);   // dark, asleep
    t += 3600;
    play.sample(t, 3799 - s * 12);   // dark, awake: 3 mV over the sleep reading
    CHECK(!play.now().charging && play.now().pct <= shown && play.now().pct + 2 >= percent(3799 - s * 12, F));
    shown = play.now().pct;
    t += 10;
  }
  CHECK(shown < percent(3800, F) - 5);
  Gauge lit;   // woken off the charger, plugged in while lighting up: seen when the quiet ends
  t = run(lit, 1000000, 600, 3800, 0);
  lit.sample(t, 3800);
  t = run(lit, t + 600, 50, 3800, 0);
  t = run(lit, t, 90, 3900, 0);
  CHECK(lit.now().charging && lit.lift() == Gauge::LIFT_MV);
}

// The cable pulled in the 2 minutes after a wake, which compare no jumps (chaos-sleep finding 1, 2026-12-09): the bolt
// went on through sleeps, and a long one then read the resting cell as a charge done asleep, 100 %.
// Plugged in awake, asleep on the charger, woken and lit, and the cable out inside the quiet: returns the time after.
static uint32_t pulledInTheQuiet(Gauge& g) {
  uint32_t t = run(g, 1000000, 600, 4000, 0);
  t = run(g, t, 60, 4100, 0);   // plugged in: a jump
  g.sample(t, 4105);   // asleep on the charger
  t += 1200;
  g.sample(t, 4110);   // woken, still dark
  g.load(t, 100);
  t = run(g, t + 1, 20, 4050, 0);   // lit, on the charger
  return run(g, t, 150, 3990, 0);   // the cable out while it lit up
}
static void unplugInTheQuiet() {
  Gauge played;   // played on: no rise in TREND_MIN, no bolt
  run(played, pulledInTheQuiet(played), 12 * 60, 3990, -0.2);
  CHECK(!played.now().charging);
  Gauge slept;   // dark, then asleep 8 h: not a charge done asleep
  uint32_t t = pulledInTheQuiet(slept);
  slept.load(t, 0);
  t = run(slept, t, 30, 4040, 0);
  slept.sample(t + 8 * 3600, 4035);
  CHECK(!slept.now().charging && slept.now().pct < 100 && slept.now().pct <= battery::percent(4040, battery::FULL_DEFAULT_MV));
}

// The backlight's load steps the reading ~60 mV (100 % to 30 % or dark): not a plug-in, and with the ADC's few mV of
// noise not half of a charge's trend either (chaos-sleep finding 3). A plug-in with it still shows.
static void backlightSteps() {
  uint32_t t;
  Gauge g;
  t = run(g, 1000000, 600, 3800, 0);
  g.load(t, 100);
  t = run(g, t, 600, 3800, -0.1);
  g.load(t, 30);
  t = run(g, t, 60, 3860, 0);   // dimmed: 60 mV up
  CHECK(!g.now().charging);
  g.load(t, 0);
  t = run(g, t, 10, 3890, 0);   // dark: 30 more
  for (int s = 0; s < 20 * 60; s += 10) g.sample(t + s, (uint16_t)(3890 + (s / 10 % 3 - 1) * 5));   // awake, dark, noisy
  t += 20 * 60;
  CHECK(!g.now().charging);
  g.load(t, 100);
  t = run(g, t, 10, 3830, 0);   // lit again: 60 down, a step not an unplug
  CHECK(!g.now().charging);
  g.load(t, 30);
  g.sample(t, 4010);   // dimmed and plugged in at once
  CHECK(g.now().charging);
  g.load(t + 30, 0);
  t = run(g, t + 30, 20, 4070, 0);   // dark, on the charger
  g.load(t, 100);
  t = run(g, t, 20, 4010, 0);   // lit: under the dark reading by the glass's load
  g.sample(t + 300, 4012);   // the clock put right while lit: a wake(), but no unplug
  CHECK(g.now().charging);
  t = run(g, t + 310, 200, 4015, 0);
  g.load(t, 0); g.sample(t, 4075);   // dark, read in the same second
  g.load(t, 100); g.sample(t, 4015);   // lit, read in that second too: the step is spent
  g.sample(t + 10, 3937);   // unplugged: 78 mV, one jump
  CHECK(!g.now().charging);
}

// A board that stays lit: an unplug under JUMP_MV, and a charge that stopped rising.
static void litUnplugs() {
  uint32_t t;
  Gauge small;   // a 66 mV lift, a 59 mV drop: 3/4 of the lift is an unplug
  t = run(small, 1000000, 600, 3800, 0);
  small.load(t, 100);
  t = run(small, t, 600, 3800, 0);
  t = run(small, t, 60, 3866, 0);
  CHECK(small.now().charging);
  t = run(small, t, 60, 3866, 0);
  t = run(small, t, 0, 3807, 0);   // 59 mV down, before any window could see it
  CHECK(!small.now().charging);
  Gauge flat;   // a missed unplug: lit, no rise for a whole window, ends the charge
  t = run(flat, 1000000, 600, 3800, 0);
  flat.load(t, 100);
  t = run(flat, t, 600, 3800, 0);
  t = run(flat, t, 60, 3870, 0);
  CHECK(flat.now().charging);
  t = run(flat, t, 1500, 3870, -0.25);
  CHECK(!flat.now().charging);
}

// Kept awake, the backlight stepping every 5 min: no window is ever step-free, so the charge's own clock decides.
static void steppedFlat() {
  uint32_t t;
  Gauge g;
  t = run(g, 1000000, 600, 3800, 0);
  g.load(t, 100);
  t = run(g, t, 600, 3800, 0);
  t = run(g, t, 60, 3870, 0);
  CHECK(g.now().charging);
  for (int k = 0; k < 6; k++) {   // unplugged unseen: flat, a step each 5 min, each 30 mV
    g.load(t, k % 2 ? 100 : 30);
    t = run(g, t, 290, k % 2 ? 3840 : 3870, 0);
  }
  CHECK(!g.now().charging);
  Gauge rising;   // the same steps on a charge that rises: the bolt stays
  t = run(rising, 1000000, 600, 3800, 0);
  rising.load(t, 100);
  t = run(rising, t, 600, 3800, 0);
  t = run(rising, t, 60, 3870, 0);
  for (int k = 0; k < 6; k++) {
    rising.load(t, k % 2 ? 100 : 30);
    t = run(rising, t, 290, (k % 2 ? 3840 : 3870) + 12 * k, 2.5);
  }
  CHECK(rising.now().charging);
}

// The percent kept over a power-off (Gauge::seed).
static void powerSwitch() {
  uint32_t t;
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
}

// A board seeded at 99 % that powered on with its cell at 9 % (battery events of 2026-12-17): the boot's guessed clock,
// put right by wifi 21 minutes forward while lit, read as a sleep with a rise across it, so a plug-in, and 99 % held
// for half an hour. A correction is not a sleep, and a seed far over the cell goes when the settle ends.
static void seededHigh() {
  Gauge g;
  g.full(4100); g.seed(99); g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 60, 3669, 30);   // the boot's sag letting go
  g.clockMoved(1220);
  t = run(g, t + 1220, 600, 3700, 3);
  CHECK(!g.now().charging);
  CHECK(g.now().pct <= battery::percent(3730, 4100) + 2);
  Gauge off;   // no clock to put right: the settle ends at the cell's own percent, not a step a minute from 99
  off.full(4100); off.seed(99);
  run(off, 1000000, battery::SETTLE_S + 10, 3669, 0);
  CHECK(off.now().pct == battery::percent(3669, 4100));
  Gauge back;   // set back by hand: still no sleep, and the points go on
  t = run(back, 1000000, 30 * 60, 4000, -1);
  back.clockMoved(-3600);
  run(back, t - 3600, 60, 3970, -1);
  CHECK(back.now().minutesLeft > 0 && !back.now().charging);
}

// A charge finished, then a night asleep (battery events of 2026-12-20): the cell floated 100 mV down on the charger
// and the board woke at 90 %. A full cell that only slept stays 100 %, and then falls with use.
static void fullAfterNight() {
  using battery::percent;
  Gauge g;
  g.full(4100);
  uint32_t t = run(g, 1000000, 600, 3811, 0);
  g.sample(t + 130, 4003);   // plugged in while asleep
  t = run(g, t + 140, 180, 4003, 0.6);
  CHECK(g.now().charging);
  g.sample(t + 5376, 4086);   // the charge done asleep: 100 %
  CHECK(!g.now().charging && g.now().pct == 100 && g.full() == 4086);
  t = run(g, t + 5386, 300, 4086, 3.6);   // awake five minutes, to 4104
  g.sample(t + 40482, 4000);   // 11 h asleep
  CHECK(!g.now().charging && g.now().pct == 100 && g.full() == 4000 && !g.learned());
  t = run(g, t + 40492, 60 * 60, 4000, -1);   // an hour of play
  const int used = g.now().pct;
  CHECK(used < 100 && used >= percent(3940, 4000) - 1);
  g.sample(t + 40000, 3925);   // a second night from under 100 %: the voltage's own
  CHECK(!g.now().charging && g.now().pct == percent(3925, 4000) && g.full() == 4000);
  Gauge far;   // a full cell that lost more than the float in its sleep: the voltage's percent
  far.full(4100);
  t = run(far, 1000000, 600, 4100, 0);
  CHECK(far.now().pct == 100);
  far.sample(t + 3 * 86400, 3960);
  CHECK(far.now().pct == percent(3960, 4100) && far.full() == 4100);
}

// Plugged in while asleep and left on the charger until long done: the full cell floated under NEAR_MV of the learned
// full, and the board woke showing 75 %, then 90 % at rest. A charger only just plugged in reads the same at the wake,
// so its drop when the cable comes out puts the percent right.
static void chargedAsleep() {
  using battery::percent;
  const uint16_t F = battery::FULL_DEFAULT_MV;
  Gauge g;
  uint32_t t = run(g, 1000000, 600, 3770, 0);
  g.sample(t + 49500, 4026);
  CHECK(!g.now().charging && g.now().pct == 100 && !g.learned());
  g.load(t + 49501, 100);
  t = run(g, t + 49510, 30 * 60, 4040, 0);   // off the charger, at rest
  CHECK(g.now().pct == 100 && !g.now().charging);
  run(g, t, 60 * 60, 4030, -1.5);
  CHECK(g.now().pct < 95 && g.now().pct >= percent(3940, 4030) - 1);
  Gauge deep;   // floated further, and resting there: still full
  t = run(deep, 1000000, 600, 3770, 0);
  deep.sample(t + 49500, 3990);
  t = run(deep, t + 49510, 30 * 60, 3990, 0);
  CHECK(deep.now().pct == 100 && !deep.now().charging);
  run(deep, t, 60, 4090, 0);   // plugged in again, and out: still nearly full
  run(deep, t + 70, 60, 3990, 0);
  CHECK(!deep.now().charging && deep.now().pct >= 98);
  Gauge soon;   // three hours asleep is too short to charge and float down: the lift comes off
  t = run(soon, 1000000, 600, 3770, 0);
  soon.sample(t + 3 * 3600, 4026);
  CHECK(soon.now().charging && soon.now().pct <= percent(4026 - Gauge::LIFT_MV, F));
  Gauge late;   // plugged in for the last hour of a long sleep, unplugged while played
  t = run(late, 1000000, 600, 3770, 0);
  late.sample(t + 40000, 4010);
  t = run(late, t + 40010, 15 * 60, 4010, 3);
  CHECK(late.now().charging);
  run(late, t, 20, 3950, 0);
  CHECK(!late.now().charging && late.now().pct <= percent(3950, F));
  Gauge quiet;   // the same, the cable out while it lit up
  t = run(quiet, 1000000, 600, 3770, 0);
  quiet.sample(t + 40000, 4010);
  quiet.load(t + 40001, 100);
  run(quiet, t + 40010, 180, 3850, 0);
  CHECK(!quiet.now().charging && quiet.now().pct <= percent(3850, F));
}

static bool near(const Gauge& g, uint16_t mv) {   // the percent shown, within 2 points of the voltage's
  const int want = battery::percent(mv, battery::FULL_DEFAULT_MV), got = g.now().pct;
  return got <= want + 2 && got + 2 >= want;
}

// Started on the charger, the cable out once the settle was over (battery events of 2026-12-24): the boot took the
// charger's lifted voltage as the cell's, and after the unplug the percent came down a point a minute, 96 % on a cell
// at 75. The unplug's drop says the boot's reading was the charger's: the percent goes to the cell's own at once.
static void bootOnCharger() {
  Gauge g;   // 56 % before the restart, 3995 mV as it starts, 4080 with the screen dimmed
  g.seed(56); g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 60, 3995, 5);
  g.load(t, 30);
  t = run(g, t, 130, 4080, 0);
  g.load(t, 100);   // picked up: lit, and the cable out
  t = run(g, t, 100, 3918, 0);
  CHECK(!g.now().charging && near(g, 3918));
  g.load(t, 0);
  g.sample(t, 3927);
  CHECK(near(g, 3927));
  g.sample(t + 580, 3900);
  CHECK(near(g, 3900));
  Gauge again;   // restarted on the charger: the first boot's percent was not kept, so this one is seen as lifted too
  again.seed(56);
  t = run(again, 1000000, 240, 4060, 0);
  CHECK(again.lifted(56) && !again.lifted(100));
  run(again, t, 20, 3918, 0);
  CHECK(near(again, 3918) && !again.lifted(56));
  uint8_t kept = 65;   // boot after boot on the charger, the voltage climbing in each: none is kept on the way
  for (int boot = 0; boot < 3; boot++) {
    Gauge b;
    b.seed(kept); b.load(1000000, 100);
    for (int s = 0; s <= 200; s += 10) {
      b.sample(1000000 + s, (uint16_t)(s < 120 ? 3920 + s / 4 : 3950));
      if (!b.lifted(kept)) kept = b.now().pct;
    }
    CHECK(kept == 65 && b.lifted(kept));
  }
  Gauge longer;   // left on until its rise shows the bolt, then unplugged
  t = run(longer, 1000000, 20 * 60, 4000, 3);
  CHECK(longer.now().charging);
  run(longer, t, 20, 3950, 0);
  CHECK(!longer.now().charging && near(longer, 3950));
  Gauge slept;   // a nap on the charger first, and the cable out as it lit up
  t = run(slept, 1000000, 240, 4060, 0);
  slept.sample(t + 600, 4062);
  slept.load(t + 601, 100);
  run(slept, t + 610, 180, 3900, 0);
  CHECK(!slept.now().charging && near(slept, 3900));
}

// The same boot, with something between it and the unplug that could pass for a plug-in or a discharge.
static void bootOnChargerThen() {
  uint32_t t;
  Gauge rose;   // the nap's own rise shows the bolt: still the boot's percent, still too high
  rose.load(1000000, 100);
  t = run(rose, 1000000, 240, 3870, 0);
  rose.load(t, 0);
  t = run(rose, t, 50, 3930, 0);
  rose.sample(t + 600, 3965);
  CHECK(rose.now().charging);
  rose.load(t + 601, 100);
  t = run(rose, t + 610, 180, 3905, 0);
  run(rose, t, 20, 3780, 0);
  CHECK(!rose.now().charging && near(rose, 3780));
  Gauge game;   // a game's load on the charger, then the cable out
  t = run(game, 1000000, 7 * 60, 3995, 0);
  t = run(game, t, 12 * 60, 3960, 0);
  run(game, t, 20, 3865, 0);
  CHECK(near(game, 3865));
  Gauge high;   // unplugged just charged, resting over the full: dimmed, no bolt
  high.load(1000000, 100);
  t = run(high, 1000000, 300, 4150, 0);
  t = run(high, t, 60, 4066, 0);
  high.load(t, 30);
  run(high, t, 20 * 60, 4126, 0);
  CHECK(!high.now().charging && high.now().pct == 100);
}

// A drop as big as an unplug's that is not one, and the percent climbing back after one that is.
static void bootThenSag() {
  using battery::percent;
  const uint16_t F = battery::FULL_DEFAULT_MV;
  uint32_t t;
  Gauge empty;   // never charging, near empty: the glass and the steep end add up to an unplug's drop after a wake
  empty.seed(2); empty.load(1000000, 100);
  t = run(empty, 1000000, 300, 3400, 0);
  empty.load(t, 0);
  empty.sample(t, 3454);
  empty.sample(t + 11840, 3431);
  empty.load(t + 11841, 100);
  run(empty, t + 11850, 130, 3329, 0);
  CHECK(!empty.lifted(0) && empty.now().pct >= 1);   // a step a minute at most
  Gauge known;   // the percent before says the boot's reading is the cell's: a load's drop is a sag
  known.seed(77);
  t = run(known, 1000000, 300, 3950, 0);
  known.sample(t, 3885);
  CHECK(known.now().pct + 1 >= percent(3950, F));
  Gauge dimmed;   // the screen dimming in the settle reads higher: not a charger's lift
  dimmed.seed(40); dimmed.load(1000000, 100);
  t = run(dimmed, 1000000, 60, 3791, 0);
  dimmed.load(t, 30);
  t = run(dimmed, t, 60, 3851, 0);
  dimmed.load(t, 100);
  t = run(dimmed, t, 120, 3791, 0);
  const int lit40 = dimmed.now().pct;
  dimmed.sample(t, 3729);
  CHECK(dimmed.now().pct + 1 >= lit40);
  Gauge off;   // started off the charger and seen falling: a later load's drop is a sag, not an unplug's
  t = run(off, 1000000, 20 * 60, 4000, -1.5);
  const int before = off.now().pct;
  run(off, t, 50, 3900, 0);
  CHECK(off.now().pct + 1 >= before);
  Gauge sag;   // started off the charger, and a load as heavy as an unplug: when it lets go, so does the percent
  t = run(sag, 1000000, 300, 3950, 0);
  t = run(sag, t, 60, 3885, 0);
  t = run(sag, t, 60, 3920, 0);   // over a few readings: at once it reads as a plug-in, as anywhere
  run(sag, t, 20 * 60, 3950, 0);
  CHECK(sag.now().pct == percent(3950, F));
  Gauge lit;   // the cable out under the glass's load: dimmed, the percent climbs to the resting cell's, no higher
  lit.load(1000000, 100);
  t = run(lit, 1000000, 600, 4090, 0);
  t = run(lit, t, 60, 3900, 0);
  lit.load(t, 0);
  run(lit, t, 30 * 60, 3950, 0);
  CHECK(!lit.now().charging && lit.now().pct == percent(3950, F));
  Gauge usb;   // on a computer's USB: known to be powered, so a load's drop is no unplug
  usb.powered(true);
  t = run(usb, 1000000, 300, 4000, 0);
  usb.sample(t, 3935);
  CHECK(usb.now().charging && usb.now().pct == percent(4000, F));
}

// The full learned with the glass lit (4065 mV): a full cell in the dark reads 4100, over it with no charger. It kept the
// bolt through 9 h asleep (sleep sweep, seed 16242114), short naps, and hours awake in the dark.
static uint32_t chargedAsleepTo(Gauge& g, uint16_t full, uint16_t mv, int secs = 7500) {   // woken dark
  g.full(full);
  g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 600, 3930, 0);
  t = run(g, t, 300, 3990, 3);
  CHECK(g.now().charging);
  g.load(t, 0);
  t = run(g, t, 10, 4042, 0);
  g.sample(t + secs, mv);
  return t + secs;
}
static void fullLearnedLit() {
  Gauge night;
  uint32_t t = chargedAsleepTo(night, 4065, 4102);
  night.load(t, 100);
  t = run(night, t + 10, 380, 4065, 0);
  night.load(t, 0);
  night.sample(t, 4090);
  night.sample(t + 9 * 3600, 4100);   // 10 mV of noise is no rise
  CHECK(!night.now().charging && night.now().pct == 100 && night.full() == 4065 && !night.learned());
  Gauge naps;   // two minutes lit, twenty asleep, over and over: no nap long enough for a charge
  t = chargedAsleepTo(naps, 4065, 4102);
  for (int i = 0; i < 6; i++) {
    naps.load(t, 100);
    t = run(naps, t + 10, 120, 4060, 0);
    naps.load(t, 0);
    naps.sample(t, 4100);
    t += 1200;
    naps.sample(t, 4100);
  }
  CHECK(!naps.now().charging);
  Gauge dark;   // kept awake in the dark
  t = chargedAsleepTo(dark, 4065, 4102);
  run(dark, t + 10, 1800, 4101, -0.05);
  CHECK(!dark.now().charging);
}
// Still held by the charger, over any resting cell: a nap in a long taper keeps the bolt, whatever the full learned.
static void napInTheTaper() {
  const uint16_t fulls[] = {4065, 4100, 4120};
  for (uint16_t full : fulls) {
    Gauge g;
    g.full(full);
    g.load(1000000, 100);
    uint32_t t = run(g, 1000000, 600, 4030, 0);
    t = run(g, t, 1800, 4110, 1.2);
    t = run(g, t, 1200, 4147, 0);
    g.load(t, 0);
    t = run(g, t, 10, 4149, 0);
    g.sample(t + 2700, 4148);
    CHECK(g.now().charging && g.now().pct == 99);
  }
}

// The recorded charge at a softer brightness in use, 25 mV under it as its full is: the bolt holds through the taper.
static void chargeOnSoft() {
  const int n = sizeof CHARGE / sizeof CHARGE[0];
  uint16_t soft[n];
  for (int m = 0; m < n; m++) soft[m] = (uint16_t)(CHARGE[m] - 25);
  Gauge g; got = 0;
  g.full(4072);
  g.load(1000000, 40);
  uint32_t t = run(g, 1000000, 600, 3935, 0);
  t = play(g, t, soft, 0, 37);
  CHECK(g.now().charging && !got);
  play(g, t, soft, 37, n);
  CHECK(!g.now().charging && g.now().pct == 100);
}

// The cable out as the glass lights near full, so its drop is the glass's: 10 mV of noise across the next sleep is no
// charge (sleep sweep, seeds 126524 and 128012), and a real charge's rise is.
static void unplugUnderTheStep() {
  for (int rise = 10; rise <= 40; rise += 30) {
    Gauge g;
    uint32_t t = chargedAsleepTo(g, 4100, 4100, 2400);
    g.load(t, 100);
    t = run(g, t + 10, 360, 4035, 0);
    CHECK(g.now().charging);
    g.load(t, 0);
    t = run(g, t, 10, 4090, 0);
    g.sample(t + 1500, (uint16_t)(4090 + rise));
    CHECK(g.now().charging == (rise == 40));
  }
  Gauge slow;   // a slow charge on the flat of the curve, ten minutes asleep: 14 mV is all it gains
  slow.load(1000000, 100);
  uint32_t t = run(slow, 1000000, 600, 3790, 0);
  t = run(slow, t, 600, 3860, 1.4);
  slow.load(t, 0);
  t = run(slow, t, 10, 3915, 0);
  slow.sample(t + 600, 3929);
  CHECK(slow.now().charging);
}
// A charger found after "no charger" was decided, with no jump to see: over any resting cell for ten minutes brings the
// bolt back (sleep sweep, seed 355), and it stays through the taper's drift.
static void boltComesBack() {
  Gauge g;
  g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 600, 4000, 0);
  g.load(t, 0);
  g.sample(t, 4040);
  g.sample(t + 3600, 4040);
  t = run(g, t + 3610, 600, 4040, 0);   // decided: no charger
  g.load(t, 100);
  t = run(g, t, 300, 4095, 0);   // plugged in with the glass's step: too small to tell
  CHECK(!g.now().charging);
  t = run(g, t, 300, 4145, 0);
  t = run(g, t, 660, 4185, 0);
  CHECK(g.now().charging);
  t = run(g, t, 1200, 4185, -1.5);
  CHECK(g.now().charging);
  Gauge high;   // a cell that rests at 4150 off the charger (battery events, 2026-11-30), its full never learned: no bolt
  high.load(1000000, 100);
  t = run(high, 1000000, 600, 4110, 0);
  t = run(high, t, 900, 4185, 0);
  t = run(high, t, 60, 4125, 0);   // unplugged
  CHECK(!high.now().charging);
  high.load(t, 0);
  run(high, t, 3600, 4150, 0);
  CHECK(!high.now().charging);
}

// A cell that rests at 4150 mV, over the usual full (battery events, 2026-12-17): asleep on the charger at 4183, awake ten
// hours later at 4148 with the bolt still on. The charge is done. A second long sleep shows the cell rests there.
static void restsHigh() {
  Gauge g;
  g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 600, 4118, 0);
  t = run(g, t, 1800, 4187, 0);
  CHECK(g.now().charging);
  g.load(t, 0);
  t = run(g, t, 10, 4183, 0) + 37305;
  g.sample(t, 4148);
  CHECK(!g.now().charging && g.now().pct == 100 && !g.learned());   // a charger topping it up would read so too
  Gauge other = g;
  g.sample(t + 36000, 4146);
  CHECK(!g.now().charging && g.now().pct == 100 && g.full() == 4146 && g.learned() == 4146);
  other.sample(t + 36000, 4100);   // that was the charger: an ordinary cell
  CHECK(!other.now().charging && other.now().pct == 100 && !other.learned() && other.full() == 4100);
}

// One night: charged awake up to `dark`, asleep on the charger for 11 h, awake at `wake`.
static uint32_t night(Gauge& g, uint32_t t, uint16_t dark, uint16_t wake) {
  g.load(t, 100);
  t = run(g, t, 1800, 4000, 0);
  t = run(g, t, 1200, (uint16_t)(dark - 65), 1);
  g.load(t, 0);
  t = run(g, t, 20, dark, 0) + 11 * 3600;
  g.sample(t, wake);
  return t;
}
// A battery swapped, both ways: two nights that agree move the full, one never does.
static void swapped() {
  Gauge g;
  g.full(4150);
  uint32_t t = night(g, 1000000, 4185, 4098);   // now an ordinary cell
  CHECK(!g.now().charging && !g.learned());
  t = night(g, t, 4185, 4149);                  // one odd night starts it over
  t = night(g, t, 4185, 4097);
  CHECK(!g.learned());
  t = night(g, t, 4185, 4099);
  CHECK(!g.now().charging && g.now().pct >= 99 && g.learned() == 4100);
  t = night(g, t, 4185, 4150);                  // and back to one that rests high
  CHECK(!g.now().charging && !g.learned());
  t = night(g, t, 4185, 4148);
  CHECK(!g.now().charging && g.now().pct == 100 && g.learned() == 4148);
  t = night(g, t, 4185, 3900);                  // unplugged early and drained: not where a full cell rests
  night(g, t, 4185, 3900);
  CHECK(!g.learned());
  Gauge off;                                    // off the charger a lower reading is only use
  off.full(4150);
  off.load(1000000, 0);
  t = run(off, 1000000, 600, 4120, 0);
  for (int i = 0; i < 3; i++) { t += 11 * 3600; off.sample(t, 4110); }
  CHECK(!off.learned() && off.full() == 4150);
}

// An ordinary cell charged every night: two wakes land in a top-up at the same voltage, days apart. Never its full.
static void topUpsNotLearned() {
  Gauge g;
  g.load(1000000, 100);
  uint32_t t = 1000000;
  for (const uint16_t wake : {4146, 4099, 4099, 4099, 4099, 4099, 4143, 4141}) {
    t = night(g, t, 4150, wake);
    CHECK(!g.now().charging && g.now().pct >= 99 && !g.learned());
  }
}

// Asleep in a taper: the bolt stays, and the charger's voltage is never learned as where the cell rests. A nap may read
// flat or down 30 mV, high (4185) or as low as some chargers hold (4140).
static void napKeeps(uint16_t dark, uint32_t secs, uint16_t wake, uint16_t full) {
  Gauge g;
  if (full) g.full(full);
  g.load(1000000, 100);
  uint32_t t = run(g, 1000000, 600, (uint16_t)(dark - 110), 0);
  t = run(g, t, 1800, (uint16_t)(dark - 40), 0);
  g.load(t, 0);
  t = run(g, t, 20, dark, 0);
  const bool bolt = g.now().charging;
  CHECK(bolt == (dark > 4150));   // 4150 was never seen to rise here: no bolt to keep
  g.sample(t + secs, wake);
  CHECK(g.now().charging == bolt);
  CHECK(!g.learned() && g.full() == (full ? full : 4100));
}
static void taperNotLearned() {
  napKeeps(4189, 7200, 4185, 0);
  napKeeps(4189, 5700, 4185, 0);
  napKeeps(4185, 2400, 4150, 0);
  napKeeps(4185, 2400, 4150, 4065);
  napKeeps(4185, 2400, 4150, 4090);
  napKeeps(4150, 5700, 4140, 4090);
}

// Charged overnight by a computer, dark but awake (the firmware does not sleep on one), full by the morning, then the
// cable out and the glass lit. No long sleep ends the charge here: the bolt still goes, and the percent is a full cell's.
static void awakeOnComputer() {
  struct Cell { uint16_t held, rest, full; };
  for (const Cell c : {Cell{4180, 4100, 4100}, Cell{4180, 4100, 4065}, Cell{4185, 4150, 4150}, Cell{4185, 4150, 4100}}) {
    Gauge g; g.full(c.full); g.load(1000000, 100);
    uint32_t t = run(g, 1000000, 900, 3860, 0);
    g.powered(true);
    t = run(g, t, 120, 3950, 0);
    g.load(t, 0);
    t = run(g, t, 3 * 3600, 4015, (c.held - 4015) / 180.0);   // climbing
    t = run(g, t, 1800, c.held, -0.7);                        // the taper
    t = run(g, t, 6 * 3600, c.rest, -0.05);                   // done, attached
    CHECK(g.now().charging && g.now().pct >= 99);
    g.powered(false);
    t = run(g, t, 20, c.rest - 18, 0);
    g.load(t, 100);
    run(g, t, 20 * 60, c.rest - 78, 0);
    CHECK(!g.now().charging && g.now().pct >= 94);
  }
}

int main() {
  taperNotLearned();
  awakeOnComputer();
  restsHigh();
  swapped();
  topUpsNotLearned();
  unplugUnderTheStep();
  boltComesBack();
  chargeOnSoft();
  fullLearnedLit();
  napInTheTaper();
  bootOnCharger();
  bootOnChargerThen();
  bootThenSag();
  chargedAsleep();
  fullAfterNight();
  seededHigh();
  curve();
  plugAndUnplug();
  slowTrends();
  timeLeft();
  clockMoves();
  learnFull();
  learnFullEdges();
  steady();
  powerSwitch();
  sleeps();
  overSleeps();
  notFull();
  unplugInTheQuiet();
  backlightSteps();
  litUnplugs();
  steppedFlat();
  printf("test_battery: all %d checks passed\n", checks);
  return 0;
}
