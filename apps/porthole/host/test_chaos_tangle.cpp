// Tangle together in bad air (host/chaos.h), one seeded room a seed: two to four boards with unrelated clocks and frame
// periods tap TOGETHER at different moments, lock and play a match to its end, steered by tilting (host/tangle_room.h).
// The air loses, fades, delays, reorders, doubles and (hostile) corrupts frames, boards drop out for a while, loops
// stall, strangers talk; in some rooms the host or a guest loses power mid-match. Checked: nobody waits for good (every
// board still on reaches the Win page), every board ends with the same scores and winner, and no round outlasts the
// wall's end plus the time a silent trail is waited for. Outcomes bad air can excuse (a board left out of the party,
// two parties, a long round) are counted and fail in clean air or with --strict. Scores that disagree fail in every room
// when the boards locked into one party (os/party.h heals a split); boards that locked into two are counted.
// `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N --profile ROOM` replays (CHAOS_TRACE=1 says why).
#include "host/check.h"
#include "host/tangle_room.h"

using namespace tangle_room;
namespace {
constexpr uint32_t ROUND_LIMIT = COUNT_MS + WALL_END_MS + 10000 + OVER_MS + together::QUIET_MS + 1000;
constexpr uint32_t CALM_MS = 120000, END_MS = 600000;
constexpr int PULL_PCT = 25;

void excuse(const chaos::Faults& f, uint64_t& count, const char* what, const Board& b) {
  count++;
  if (chaos::trace()) fprintf(stderr, "%s: %s (screen %s, rounds %u)%s", b.who.name, what, b.g->screenName(), b.rounds, chaos::replayLine());
  assert(!chaos::hard(f));
}

// Every board still on is on the Win page, with the same scores and winner, and no round ran long.
void agree(Room& r, const chaos::Faults& f, chaos::Stats& st) {
  const Board* first = nullptr;
  for (auto& p : r.b) {
    if (p->off) continue;
    if (p->longest > ROUND_LIMIT) excuse(f, st.jumps, "a long round", *p);
    if (p->screen() != Screen::Win) { excuse(f, st.strays, "never reached the Win page", *p); continue; }
    if (!first) { first = p.get(); continue; }
    if (memcmp(p->winScore, first->winScore, sizeof first->winScore) || p->winner != first->winner) {
      assert(p->g->party().session() != first->g->party().session());   // one party ends one way
      excuse(f, st.splits, "a different end", *p);
    }
  }
}

void room(uint32_t seed, const chaos::Faults& f, chaos::Stats& st) {
  chaos::Rng pick = chaos::stream(seed ^ 0x7A6E);
  const int n = (int)pick.range(2, 4);
  Room r(n, seed, f, st);
  // Some rooms: a board loses power mid-match (the host, board 0, half the time).
  const int pull = pick.pct(PULL_PCT) ? (pick.pct(50) ? 0 : (int)pick.range(1, (uint32_t)n - 1)) : -1;
  const uint32_t pullAt = 15000 + pick.below(40000);
  bool done = false;
  for (uint32_t t = 0; t < END_MS && !done; t += 1000) {
    if (t == CALM_MS) for (auto& p : r.b) p->link.calm();
    if (pull >= 0 && t >= pullAt && !r[pull].off) { r[pull].off = true; r[pull].link.stop(); }
    r.run(t, 1000);
    done = r.allOn(Screen::Win);
  }
  if (f.agree) agree(r, f, st);   // hostile air: surviving it sanely is the test
}
// The air's figures, then this harness's own outcomes (Stats' fields: strays, splits, jumps).
void print(const chaos::Stats& st) {
  const double heard = st.heard ? (double)st.heard : 1;
  printf("; %llu frames sent, %.1f%% of deliveries lost, %.1f%% late, %llu outages, %llu stalls, %llu strangers; "
         "outcomes: %llu boards short of the Win page, %llu different ends, %llu long rounds\n",
         (unsigned long long)st.sent, 100.0 * (double)st.lost / heard, 100.0 * (double)st.late / heard,
         (unsigned long long)st.outages, (unsigned long long)st.stalls, (unsigned long long)st.noise,
         (unsigned long long)st.strays, (unsigned long long)st.splits, (unsigned long long)st.jumps);
}
}  // namespace

int main(int argc, char** argv) {
  for (int a = 0; a < 4; a++) memset(AVATAR_PX[a], 3 + a, sizeof AVATAR_PX[a]);
  lan::setEnabled(true);   // Race together on (Device 3/3), as a fresh board boots: no shell here sets it
  return chaos::sweep(argc, argv, 18, chaos::PROFILES, chaos::Job<chaos::Faults, chaos::Stats>{room, print});
}
