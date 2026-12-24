// Where the board was when it crashed. A watchdog reset or a panic keeps memory that no boot clears, so the main loop
// writes the phase it is in, the screen on the glass and the radio job running into a Record, and the task watchdog's
// ISR adds the task each core was running. There are two of it (board.cpp), one in RTC memory and one in internal RAM:
// one crash seen as `wdt` came back without the RTC one. The likely cause, not confirmed on a board: the RTC watchdog's
// system reset resets the RTC side too. The next boot takes whichever is left, once (crumb::take), and `crashed`
// carries it (docs/telemetry-events.md). A power-off loses both: the magic is wrong then, and nothing is read.
// Plain names only, nothing about the kid. Host-tested in host/test_crumb.cpp.
#pragma once
#include <stdint.h>
#include <string.h>

namespace crumb {
// The main loop's phases, in loop() order (firmware/main.cpp). Append only: names are what PostHog shows.
enum Stage : uint8_t { ST_NONE, ST_SETUP, ST_INPUT, ST_UPDATE_SCREEN, ST_SHELL, ST_RENDER, ST_PRESENT, ST_LIGHT, ST_RADIO,
                       ST_SERIAL, ST_BATTERY, ST_SLEEP, ST_END, STAGE_COUNT };
inline const char* stageName(uint8_t s) {
  static const char* const N[] = {"none", "setup", "input", "update_screen", "shell", "render", "present", "light",
                                  "radio", "serial", "battery", "sleep", "end"};
  static_assert(sizeof N / sizeof N[0] == STAGE_COUNT, "one name per stage");
  return s < STAGE_COUNT ? N[s] : "?";
}
// net.cpp's radio jobs, in its Job order (a static_assert there holds them in step).
constexpr uint8_t NO_JOB = 0xFF;
constexpr int JOB_COUNT = 11;
inline const char* jobName(uint8_t j) {
  static const char* const N[JOB_COUNT] = {"check", "scan", "test", "lookup", "radar", "clock", "zone", "nearby",
                                           "telemetry", "spools", "island"};
  return j == NO_JOB ? "none" : j < JOB_COUNT ? N[j] : "?";
}

constexpr uint32_t MAGIC = 0x50434231;   // "PCB1": a new one with any change to Record, so an update never misreads it
constexpr int NAME = 16;
struct Record {
  uint32_t magic;
  uint8_t stage, job, fired, pad;   // fired: the task watchdog's ISR filled core[]
  uint32_t stageMs;                  // millis() when the stage began
  uint32_t firedMs;                  // millis() in the ISR
  char screen[NAME];                 // Shell::screenName(), copied when it changes
  char core[2][NAME];                // the task running on core 0 and core 1 when the watchdog fired
};

inline void copyName(char (&to)[NAME], const char* from) {
  size_t i = 0;
  for (; from && from[i] && i < NAME - 1; i++) to[i] = from[i];
  to[i] = 0;
}
// A fresh record: at boot, after take().
inline void start(Record& r) { memset(&r, 0, sizeof r); r.magic = MAGIC; r.job = NO_JOB; }

// What the last run left, as telemetry sends it.
struct Seen {
  const char* stage;
  const char* job;
  char screen[NAME];
  char core0[NAME], core1[NAME];   // empty unless the task watchdog fired
  long ms;                         // in the stage when the watchdog fired; -1 without it
};
// False when the record is not one (a power-on: the memory is noise). Either way the record starts over.
inline bool take(Record& r, Seen& out) {
  const bool ok = r.magic == MAGIC;
  if (ok) {
    out.stage = stageName(r.stage);
    out.job = jobName(r.job);
    r.screen[NAME - 1] = r.core[0][NAME - 1] = r.core[1][NAME - 1] = 0;   // noise never runs past its field
    copyName(out.screen, r.screen);
    copyName(out.core0, r.fired ? r.core[0] : "");
    copyName(out.core1, r.fired ? r.core[1] : "");
    out.ms = r.fired ? (long)(r.firedMs - r.stageMs) : -1;
  }
  start(r);
  return ok;
}
// The two copies: the RTC one if it is a record, else the RAM one. Both start over.
inline bool take(Record& rtc, Record& ram, Seen& out) {
  const bool fromRam = take(ram, out);
  return take(rtc, out) || fromRam;   // a false take leaves out as it was
}
}  // namespace crumb
