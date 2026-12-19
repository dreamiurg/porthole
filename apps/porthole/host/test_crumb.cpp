// The crash breadcrumb (firmware/crumb.h): what a watchdog reset leaves for the next boot, and nothing from a power-on.
#include "host/check.h"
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

int main() {
  powerOn(); watchdog(); panic(); garbled();
  puts("crumb: a crash's stage, screen, job and cores reach the next boot once; a power-on reads nothing");
}
