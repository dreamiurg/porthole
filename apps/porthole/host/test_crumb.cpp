// The crash breadcrumb (firmware/crumb.h): what a crash leaves for the next boot, whichever copy the reset kept, and
// nothing from a power-on.
#include "host/check.h"
#include <initializer_list>
#include <stdio.h>
#include <string.h>
#include "firmware/crumb.h"
static crumb::Record r;
static crumb::Seen s;

static void powerOn() {
  memset(&r, 0xA5, sizeof r);                       // a power-on: RTC memory is noise
  assert(!crumb::take(r, s));
  assert(r.magic == crumb::MAGIC && r.job == crumb::NO_JOB && !r.fired);   // and starts over
}

static void watchdog() {

  // The loop in the radio phase on the launcher, a telemetry send on core 0, the watchdog firing 5 s in.
  r.stage = crumb::ST_RADIO; r.stageMs = 1000; r.job = 8;
  crumb::copyName(r.screen, "launcher");
  crumb::copyName(r.core[0], "porthole-net"); crumb::copyName(r.core[1], "loopTask");
  r.firedMs = 6000; r.fired = 1;
  assert(crumb::take(r, s));
  assert(!strcmp(s.stage, "radio") && !strcmp(s.job, "telemetry") && !strcmp(s.screen, "launcher"));
  assert(!strcmp(s.core0, "porthole-net") && !strcmp(s.core1, "loopTask") && s.ms == 5000);
  assert(r.stage == crumb::ST_NONE && r.screen[0] == 0 && !r.fired);   // taken once: the record is fresh again

}

static void panic() {
  // A panic: no ISR, so no cores and no time; a name too long is cut, never overrun.
  crumb::start(r);
  r.stage = crumb::ST_SHELL;
  crumb::copyName(r.screen, "a_very_long_screen_name_indeed");
  assert(crumb::take(r, s));
  assert(!strcmp(s.stage, "shell") && !strcmp(s.job, "none") && s.ms == -1 && !s.core0[0] && !s.core1[0]);
  assert(strlen(s.screen) == crumb::NAME - 1);

}

static void garbled() {
  // Garbled fields under a good magic read as "?", and an unterminated name stays inside its field.
  crumb::start(r);
  r.stage = 200; r.job = 77; memset(r.screen, 'x', sizeof r.screen);
  assert(crumb::take(r, s));
  assert(!strcmp(s.stage, "?") && !strcmp(s.job, "?") && strlen(s.screen) == crumb::NAME - 1);
  for (int i = 0; i < crumb::STAGE_COUNT; i++) assert(strcmp(crumb::stageName((uint8_t)i), "?"));
  for (int i = 0; i < crumb::JOB_COUNT; i++) assert(strcmp(crumb::jobName((uint8_t)i), "?"));
}

// Two copies, and each kind of reset may take one: what the next boot reads.
static void resetKinds() {
  static const struct { const char* kind; bool rtc, ram, seen; } K[] = {
    {"core reset: a panic, a task or interrupt watchdog", true, true, true},
    {"system reset that took the RTC side: the RTC watchdog", false, true, true},
    {"internal RAM reused before the app started", true, false, true},
    {"chip reset: a power-on", false, false, false}};
  static crumb::Record rtc, ram;
  for (const auto& k : K) {
    for (auto* c : {&rtc, &ram}) {
      crumb::start(*c);
      c->stage = crumb::ST_SLEEP; c->job = 5; crumb::copyName(c->screen, "launcher");
    }
    if (!k.rtc) memset(&rtc, 0xA5, sizeof rtc);
    if (!k.ram) memset(&ram, 0x5A, sizeof ram);
    s = {};
    const bool seen = crumb::take(rtc, ram, s);
    if (seen != k.seen) puts(k.kind);
    assert(seen == k.seen);
    if (seen) assert(!strcmp(s.stage, "sleep") && !strcmp(s.job, "clock") && !strcmp(s.screen, "launcher"));
    assert(crumb::take(rtc, ram, s) && !strcmp(s.stage, "none"));   // both fresh: the next crash reads its own run only
  }
}

int main() {
  powerOn(); watchdog(); panic(); garbled(); resetKinds();
  puts("crumb: a crash's stage, screen, job and cores reach the next boot once; a power-on reads nothing");
}
