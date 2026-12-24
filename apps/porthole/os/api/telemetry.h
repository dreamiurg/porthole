// What a game tells telemetry: an event with its props, and the end of a round. Every call is a no-op on a board whose
// "Usage stats" are off. Which events there are, and what they carry: docs/telemetry-events.md. The rest of telemetry
// (the settings, the queue, the backends) is not a game's: os/telemetry_queue.h.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <initializer_list>
#include "services.h"

namespace telemetry {
// One property: a key that is a string literal, and a short text or a number.
using Prop = pt_prop;
inline Prop P(const char* k, const char* s) { return {k, s ? s : "", 0}; }
inline Prop P(const char* k, long n) { return {k, nullptr, (int32_t)n}; }

constexpr int MAX_PROPS = 12, TEXT = 24;   // an event's props at most, and a text's bytes with its NUL; both are cut to fit

void record(const char* name, const Prop* p, int n);
inline void emit(const char* name, std::initializer_list<Prop> p = {}) { record(name, p.begin(), (int)p.size()); }
// The same through the services a game was handed (AppEnter::svc): what a game calls. Nothing before its first enter().
inline void emit(const pt_services* svc, const char* name, std::initializer_list<Prop> p = {}) { if (svc) svc->emit(name, p.begin(), (int32_t)p.size()); }
// Which stretch of personal-level telemetry this is, 0 when there is none: a summary a game adds up over many frames
// belongs to the stretch it began in, and is dropped when that has ended.
uint32_t personalPeriod();

// The one event every game sends when a round, race, match or level ends, in one shape so the weekly review can
// compare games (docs/telemetry-events.md). result: "won", "lost" or "done" (no winner); level: how hard it was;
// score: the game's own (a place, points, a stage reached); extra: one more of the game's own, or none.
// pause: a break may follow (the shell's warm-up, shell/warmup.cpp); false where nothing may wait, a race together.
struct Round {
  const char* game; long level; const char* result; long secs; long score; Prop extra = {nullptr, nullptr, 0}; bool pause = true;
  const Prop* more = nullptr; int nMore = 0;   // a game's further fields (Rally's race together: 4)
  bool teach = false;   // a teaching round (AppEnter::teach): sent as teach=1, absent otherwise, so it stays out of balance numbers
};
void roundFinished(const Round& r);
inline void roundFinished(const pt_services* svc, const Round& r) {   // what a game calls: the table has no extra, so it goes first in more
  if (!svc) return;
  Prop more[MAX_PROPS];
  int n = 0;
  if (r.extra.key) more[n++] = r.extra;
  for (int i = 0; i < r.nMore && n < MAX_PROPS; i++) more[n++] = r.more[i];
  const pt_round out = {r.game, r.result, (int32_t)r.level, (int32_t)r.secs, (int32_t)r.score, more, n, !r.pause, r.teach};
  svc->round_finished(&out);
}
}  // namespace telemetry
