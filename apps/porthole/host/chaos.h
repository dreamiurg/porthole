// Bad air for games played together, seeded and replayable: one fault layer under any lan::Radio (os/lan.h), so the
// unit tests' in-memory bus and the sim's UDP link (SimLan) run the same profiles. A Link wraps the radio a board
// uses and does to its incoming frames what a room does: loss, fades that take a run of frames (Gilbert-Elliott),
// links that are worse one way than the other, late frames and frames out of order, duplicates, a small receive
// ring that overflows while the loop is stalled, a board going deaf and mute for a while (walked out of range), and
// corruption (hostile profile only: on a board the radio's FCS drops a corrupted frame). Every draw comes from the
// seed, so a failing seed replays the same run exactly. Test-only, host-only.
#pragma once
#include <signal.h>
#include <sys/wait.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <algorithm>
#include <deque>
#include <vector>
#include "lan.h"

namespace chaos {

// splitmix64: a good stream from any seed, and the same on every compiler.
struct Rng {
  uint64_t s;
  explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
  uint32_t next() {
    uint64_t z = (s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return (uint32_t)((z ^ (z >> 31)) >> 32);
  }
  uint32_t below(uint32_t n) { return n ? next() % n : 0; }
  uint32_t range(uint32_t lo, uint32_t hi) { return lo + below(hi - lo + 1); }
  bool pct(int p) { return (int)below(100) < p; }
  bool permille(int p) { return (int)below(1000) < p; }
};
// Rng(n + 1)'s stream is Rng(n)'s one draw on, so neighbouring seeds share nearly every draw. A new harness seeds with
// this instead (Rng itself stays: changing it would move every party and Rally seed already filed).
inline Rng stream(uint32_t seed) { return Rng(Rng(seed).next() | (uint64_t)seed << 32); }

// One room's faults. Rates are per frame on each one-way link unless said otherwise.
struct Faults {
  const char* name;
  int loss;                   // % lost
  int asym;                   // each one-way link loses up to this many % more, drawn per link
  int fadeIn, fadeOut;        // a link falls into a fade with fadeIn per mille per frame, climbs out with fadeOut %
  int fadeLoss;               // % lost while faded
  int delay, jitter;          // ms late: delay + 0..jitter (jitter reorders)
  int dup;                    // % delivered twice
  int corrupt;                // per mille with a bit flipped or cut short
  int ring;                   // frames held between two reads (the board's RX ring is 12); 0: unlimited
  int outage;                 // per mille per second a board goes deaf and mute...
  int outMin, outMax;         // ...for this many ms
  int stall;                  // per mille per second the board's loop stalls (a flash write, a slow frame)...
  int stallMin, stallMax;     // ...for this many ms, while its radio still receives into the ring
  int noise;                  // strangers' frames a second (old firmware, another game, junk)
  bool agree;                 // the boards must still end up agreeing (false: no crash and no nonsense, that's all)
};

// The rooms. `clean` is the control; the rest are what a living room, a school bus or a meetup table can do. Outages
// stay under the party's 3 s DROP_MS, so a board that comes back must still be in.
constexpr Faults PROFILES[] = {
    // name      loss asym fadeIn/Out/Loss delay jit dup corrupt ring outage min  max  stall min max noise agree
    {"clean",       0,  0,   0,  0,  0,    2,   0,  0,  0,  0,     0,    0,    0,   0,  0,   0,  0,   true},
    {"home",        3,  3,   2, 30, 80,    3,  10,  1,  0, 12,     0,    0,    0,  20, 50, 150,  0,   true},
    {"lossy",      30,  0,   0,  0,  0,   10,  40,  0,  0, 12,     0,    0,    0,   0,  0,   0,  0,   true},
    {"bursty",      5,  0,  10, 15, 95,    5,  30,  2,  0, 12,     0,    0,    0,  50, 100, 300, 0,   true},
    {"asym",        5, 45,   0,  0,  0,    5,  20,  0,  0, 12,     0,    0,    0,   0,  0,   0,  0,   true},
    {"laggy",       2,  0,   0,  0,  0,   80, 250,  5,  0, 12,     0,    0,    0,   0,  0,   0,  0,   true},
    {"outages",     3,  0,   0,  0,  0,    5,  20,  0,  0, 12,   150,  800, 2500,  0,  0,   0,  0,   true},
    {"venue",      15, 15,   5, 20, 90,   10,  60,  3,  0, 12,    30,  300, 1500, 80, 100, 400, 40,  true},
    {"hostile",    25, 30,  10, 20, 95,   30, 300, 20, 50,  6,   100,  500, 6000, 100, 100, 600, 80, false},
};
constexpr int PROFILE_COUNT = (int)(sizeof PROFILES / sizeof PROFILES[0]);
inline const Faults* profile(const char* name) {
  for (const Faults& f : PROFILES) if (!strcmp(f.name, name)) return &f;
  return nullptr;
}

// What the air did, for the closing line.
struct Stats {   // all uint64_t: --keep-going adds a child's to the total word by word
  uint64_t sent = 0, heard = 0, lost = 0, late = 0, dups = 0, bad = 0, overflow = 0, outages = 0, stalls = 0, noise = 0;
  uint64_t strays = 0, splits = 0, jumps = 0, nowins = 0;   // the outcomes a test counts rather than fails (see strict())
};
// --strict: the outcomes a test counts (a kid stranded, a party split) fail too.
inline bool& strict() { static bool s = false; return s; }
// Whether a counted outcome fails this room: always in clean air, where nothing excuses it, and with --strict.
inline bool hard(const Faults& f) { return strict() || !strcmp(f.name, "clean"); }

// A perfect room: every radio on hears every frame at once. The Links on top make it bad.
struct Bus;
struct Port final : lan::Radio {
  struct Pkt { uint32_t from; std::vector<uint8_t> data; };
  Bus* bus; uint32_t addr; bool on = false;
  std::deque<Pkt> inbox;
  Port(Bus* b, uint32_t a) : bus(b), addr(a) {}
  void start() override { on = true; }
  void stop() override { on = false; inbox.clear(); }
  lan::State state() override { return on ? lan::S_READY : lan::S_OFF; }
  uint32_t self() override { return on ? addr : 0; }
  void send(const void* d, size_t len, uint32_t to) override;
  size_t recv(void* buf, size_t cap, uint32_t* from) override {
    if (inbox.empty()) return 0;
    Pkt p = std::move(inbox.front()); inbox.pop_front();
    if (p.data.size() > cap) return 0;
    memcpy(buf, p.data.data(), p.data.size());
    *from = p.from;
    return p.data.size();
  }
};
struct Bus {
  std::vector<Port*> ports;
  Stats* stats = nullptr;
  void broadcast(uint32_t from, const void* d, size_t len) {
    const uint8_t* b = (const uint8_t*)d;
    for (Port* p : ports)
      if (p->on && p->addr != from) p->inbox.push_back({from, std::vector<uint8_t>(b, b + len)});
  }
};
inline void Port::send(const void* d, size_t len, uint32_t to) {
  if (!on || len > lan::MAX_PACKET) return;
  (void)to;   // the board only broadcasts; the receiver checks who it is for
  if (bus->stats) bus->stats->sent++;
  bus->broadcast(addr, d, len);
}

// What the room's links share: one board out of range at a time, and a breath between, so no two boards are cut
// off from each other longer than one outage (a longer silence drops a member, which is right, and another test).
struct Weather { uint32_t clearAt = 0; };

// A board's radio as the room treats it. Call pump(now) every millisecond step the room runs, stalled or not: it is
// the radio's interrupt, moving frames that arrived into the ring. The board's loop calls recv() only when not
// stalled(). `now` is the room's clock (ms), not the board's own uptime.
class Link final : public lan::Radio {
 public:
  Link(lan::Radio* inner, const Faults& f, uint64_t seed, Stats* stats, Weather* w = nullptr)
      : in_(inner), f_(f), rng_(seed), st_(stats), w_(w) {}
  void start() override { in_->start(); }
  void stop() override { in_->stop(); ring_.clear(); line_.clear(); }
  lan::State state() override { return in_->state(); }
  uint32_t self() override { return in_->self(); }
  void send(const void* d, size_t len, uint32_t to) override {
    if (deaf()) return;   // out of range: nobody hears it (counted by the receivers' links as nothing at all)
    in_->send(d, len, to);
  }
  size_t recv(void* buf, size_t cap, uint32_t* from) override {
    if (ring_.empty()) return 0;
    Held h = std::move(ring_.front()); ring_.pop_front();
    if (h.data.size() > cap) return 0;
    memcpy(buf, h.data.data(), h.data.size());
    *from = h.from;
    return h.data.size();
  }

  bool deaf() const { return (int32_t)(now_ - deafUntil_) < 0; }
  bool stalled() const { return (int32_t)(now_ - stallUntil_) < 0; }
  void calm() { calm_ = true; deafUntil_ = stallUntil_ = now_; }   // the room settles: no new outages or stalls

  void pump(uint32_t now) {
    const uint32_t step = std::min(now - now_, 100u);   // a board back on after a while is one step, not its time off
    now_ = now;
    schedule(step);
    uint8_t buf[lan::MAX_PACKET];
    uint32_t from = 0;
    for (size_t len; (len = in_->recv(buf, sizeof buf, &from)) != 0;) arrive(buf, len, from);
    for (size_t i = 0; i < line_.size();) {   // the delay line: anything due goes into the ring, in arrival order
      if ((int32_t)(now_ - line_[i].due) < 0) { i++; continue; }
      if (f_.ring && (int)ring_.size() >= f_.ring) { if (st_) st_->overflow++; }
      else ring_.push_back(line_[i]);
      line_.erase(line_.begin() + (long)i);
    }
  }

 private:
  struct Held { uint32_t due, from; std::vector<uint8_t> data; };
  struct Way { uint32_t from; int extra; bool faded; };
  lan::Radio* in_;
  Faults f_;
  Rng rng_;
  Stats* st_;
  Weather* w_;
  uint32_t now_ = 0, deafUntil_ = 0, stallUntil_ = 0;
  bool calm_ = false;
  std::vector<Way> ways_;
  std::deque<Held> line_, ring_;

  // Outages and stalls start at random, per mille per second, checked once a step.
  void schedule(uint32_t step) {
    if (calm_ || !step) return;
    const bool clear = !w_ || (int32_t)(now_ - w_->clearAt) >= 0;
    if (!deaf() && clear && f_.outage && rng_.below(1000000) < (uint32_t)f_.outage * step) {
      deafUntil_ = now_ + rng_.range((uint32_t)f_.outMin, (uint32_t)f_.outMax);
      if (w_) w_->clearAt = deafUntil_ + 500;
      if (st_) st_->outages++;
    }
    if (!stalled() && f_.stall && rng_.below(1000000) < (uint32_t)f_.stall * step) {
      stallUntil_ = now_ + rng_.range((uint32_t)f_.stallMin, (uint32_t)f_.stallMax);
      if (st_) st_->stalls++;
    }
  }
  Way& way(uint32_t from) {
    for (Way& w : ways_) if (w.from == from) return w;
    ways_.push_back({from, f_.asym ? (int)rng_.below((uint32_t)f_.asym + 1) : 0, false});
    return ways_.back();
  }
  bool lost(uint32_t from) {   // the fade moves on with every frame on its link, lost or not
    Way& w = way(from);
    if (w.faded) w.faded = !rng_.pct(f_.fadeOut);
    else w.faded = f_.fadeIn && rng_.permille(f_.fadeIn);
    return rng_.pct(f_.loss + w.extra) || (w.faded && rng_.pct(f_.fadeLoss));
  }
  void hold(const uint8_t* d, size_t len, uint32_t from) {
    Held h{now_ + (uint32_t)f_.delay + rng_.below((uint32_t)f_.jitter + 1), from, std::vector<uint8_t>(d, d + len)};
    if (f_.corrupt && rng_.permille(f_.corrupt)) {
      if (st_) st_->bad++;
      if (rng_.pct(50)) h.data[rng_.below((uint32_t)len)] ^= (uint8_t)(1u << rng_.below(8));
      else h.data.resize(rng_.below((uint32_t)len) + 1);
    }
    if (h.due != now_ + (uint32_t)f_.delay && st_) st_->late++;   // jittered past the room's usual delay
    line_.push_back(h);
  }
  void arrive(const uint8_t* d, size_t len, uint32_t from) {
    if (st_) st_->heard++;
    if (deaf() || lost(from)) { if (st_) st_->lost++; return; }
    const bool twice = rng_.pct(f_.dup);
    if (twice && st_) st_->dups++;
    hold(d, len, from);
    if (twice) hold(d, len, from);
  }
};

// Whose frames strangers imitate: the party frame's first word, its version and the game.
struct Kin { uint32_t magic; uint8_t version, game; };

// Strangers on the same channel: old firmware, another game's party, junk.
inline void noise(Bus& bus, Rng& rng, const Kin& kin) {
  const uint32_t magic = kin.magic;
  const uint8_t version = kin.version, game = kin.game;
  uint8_t f[lan::MAX_PACKET];
  for (uint8_t& b : f) b = (uint8_t)rng.next();
  size_t len = rng.range(1, lan::MAX_PACKET);
  switch (rng.below(4)) {
    case 0: memcpy(f, &magic, 4); f[4] = (uint8_t)(version + 1); break;           // a newer firmware's party
    case 1: memcpy(f, &magic, 4); f[4] = version; f[5] = (uint8_t)(game + 1); break;   // another game's party
    case 2: memcpy(f, &magic, 4); f[4] = version; f[5] = game; len = rng.range(1, 43); break;   // ours, cut short
    default: break;                                                                 // junk
  }
  if (bus.stats) bus.stats->noise++;
  bus.broadcast(0xF0000000u + rng.below(16), f, len);
}

// One step of `stepMs` on a channel with `f.noise` strangers a second (draws nothing in a room without them).
inline void strangers(Bus& bus, Rng& rng, const Faults& f, uint32_t stepMs, const Kin& kin) {
  if (f.noise && rng.below(1000) < (uint32_t)f.noise * stepMs) noise(bus, rng, kin);
}

// A failed check aborts; the handler prints the seed and the command that replays it (set before each seed).
inline char* replayLine() { static char line[256]; return line; }
inline void onAbort(int) {
  const char* l = replayLine();
  if (write(2, l, strlen(l)) < 0) _exit(134);
  _exit(134);
}

// The sweep below runs any table of rooms: the air's (PROFILES, Faults, Stats) or another harness's, such as sleep's
// (test_chaos_sleep.cpp). A room has a `name`; a stats struct is all uint64_t (--keep-going adds a child's word by word).
struct Sweep {
  uint32_t lo = 1, hi = 0;
  int only = -1;   // --profile: the room's index
  bool keepGoing = false;
  std::vector<int> per;   // seeds run in each room
  int failed = 0;
};
// "N" or "A-B": digits only, A <= B, B short of UINT32_MAX (the sweep's loop counts past B).
inline bool seedRange(const char* v, Sweep& s, bool range) {
  char* end = nullptr;
  const unsigned long lo = strtoul(v, &end, 10);
  unsigned long hi = lo;
  if (end == v) return false;
  if (range) {
    if (*end != '-') return false;
    const char* b = end + 1;
    hi = strtoul(b, &end, 10);
    if (end == b) return false;
  }
  if (*end || lo > hi || hi >= 0xFFFFFFFFul) return false;
  s.lo = (uint32_t)lo; s.hi = (uint32_t)hi;
  return true;
}
template <class Room> int roomIndex(const Room* rooms, int count, const char* name) {
  for (int k = 0; k < count; k++) if (!strcmp(rooms[k].name, name)) return k;
  return -1;
}
template <class Room> bool parse(Sweep& s, int argc, char** argv, const Room* rooms, int count) {
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    const char* v = i + 1 < argc ? argv[i + 1] : nullptr;
    if (!strcmp(a, "--keep-going")) s.keepGoing = true;
    else if (!strcmp(a, "--strict")) strict() = true;
    else if (!v) return false;
    else if (!strcmp(a, "--seed")) { if (!seedRange(argv[++i], s, false)) return false; }
    else if (!strcmp(a, "--seeds")) { if (!seedRange(argv[++i], s, true)) return false; }
    else if (!strcmp(a, "--profile")) { if ((s.only = roomIndex(rooms, count, argv[++i])) < 0) return false; }
    else return false;
  }
  return true;
}
// One seed in its own process: a failure is listed and the sweep goes on. The child hands its figures back.
template <class Room, class St>
bool forked(St& total, uint32_t seed, const Room& f, void (*run)(uint32_t, const Room&, St&)) {
  static_assert(sizeof(St) % sizeof(uint64_t) == 0, "a stats struct is all uint64_t");
  fflush(stdout);
  int fd[2];
  if (pipe(fd)) { perror("pipe"); return false; }
  const pid_t pid = fork();
  if (pid == 0) {
    close(fd[0]);
    St mine;
    run(seed, f, mine);
    _exit(write(fd[1], &mine, sizeof mine) == (ssize_t)sizeof mine ? 0 : 3);
  }
  close(fd[1]);
  St got;
  const bool told = pid > 0 && read(fd[0], &got, sizeof got) == (ssize_t)sizeof got;
  close(fd[0]);
  int status = 0;
  if (pid < 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) || !told) {
    // A failed check already printed the replay (onAbort, exit 134); a sanitizer, a signal or a lost pipe did not.
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 134)
      fprintf(stderr, "%s  (child %s %d)\n", replayLine(), WIFSIGNALED(status) ? "signal" : "exit",
              WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status));
    return false;
  }
  const uint64_t* a = (const uint64_t*)&got;
  uint64_t* sum = (uint64_t*)&total;
  for (size_t i = 0; i < sizeof got / sizeof *a; i++) sum[i] += a[i];
  return true;
}
template <class Room> void summary(const Sweep& s, const char* name, const Room* rooms, int count) {
  printf("%s: %u seeds run (", name, s.hi - s.lo + 1);
  for (int k = 0, first = 1; k < count; k++)
    if (s.per[k]) { printf("%s%s %d", first ? "" : ", ", rooms[k].name, s.per[k]); first = 0; }
  printf("); ");
}
inline void airFigures(const Stats& st) {
  const double heard = st.heard ? (double)st.heard : 1;   // a frame to each board that could hear it
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("%llu frames sent, %llu deliveries: %.1f%% lost, %.1f%% late, %llu twice, %llu corrupt, %llu ring "
         "overflows, %llu outages, %llu stalls, %llu strangers; outcomes: %llu stranded, %llu split, %llu rival jumps, "
         "%llu \"no winner\" after a finish\n", u(st.sent), u(st.heard), 100.0 * (double)st.lost / heard,
         100.0 * (double)st.late / heard, u(st.dups), u(st.bad), u(st.overflow), u(st.outages), u(st.stalls),
         u(st.noise), u(st.strays), u(st.splits), u(st.jumps), u(st.nowins));
}

// The sweep: each seed picks its room (rooms[seed % count], or the one --profile names) and runs. A failed check
// aborts; the handler then prints the seed and the command that replays it. `figures` prints the stats' totals.
// Arguments:
//   (none)            seeds 1..fast, what `make test` runs on every commit
//   --seeds A-B       a range (CI's nightly sweep)
//   --seed N          one seed, to replay a failure
//   --profile NAME    every seed in this room
//   --strict          the outcomes a test counts (a kid stranded, a party split, ...) fail too
//   --keep-going      each seed in its own process: every failing seed is listed, not just the first
// alwaysFork: every seed in its own process, --keep-going or not (a harness whose state outlives a seed: globals).
template <class Room, class St, size_t N>
int sweepRooms(int argc, char** argv, uint32_t fast, const Room (&rooms)[N], void (*run)(uint32_t seed, const Room& f, St& st),
               void (*figures)(const St&), bool alwaysFork = false) {
  const int count = (int)N;
  Sweep s;
  St total;
  s.hi = fast; s.keepGoing = alwaysFork; s.per.assign(N, 0);
  if (!parse(s, argc, argv, rooms, count)) {
    fprintf(stderr, "usage: %s [--seed N | --seeds A-B] [--profile NAME] [--strict] [--keep-going]\n", argv[0]);
    return 2;
  }
  signal(SIGABRT, onAbort);
  for (uint32_t seed = s.lo; seed <= s.hi; seed++) {
    const int k = s.only >= 0 ? s.only : (int)(seed % (uint32_t)count);
    snprintf(replayLine(), 256, "\nchaos: FAILED seed %u in room \"%s\"\n  replay: %s --seed %u --profile %s%s\n", seed,
             rooms[k].name, argv[0], seed, rooms[k].name, strict() ? " --strict" : "");
    s.per[k]++;
    if (!s.keepGoing) run(seed, rooms[k], total);
    else if (!forked(total, seed, rooms[k], run)) s.failed++;
  }
  summary(s, argv[0], rooms, count);
  figures(total);
  if (s.failed) printf("%s: %d of %u seeds FAILED (each listed above with its replay)\n", argv[0], s.failed, s.hi - s.lo + 1);
  return s.failed ? 1 : 0;
}
// The air's sweep (test_chaos_party, test_chaos_rally): the nine rooms above.
inline int sweep(int argc, char** argv, uint32_t fast, void (*run)(uint32_t seed, const Faults& f, Stats& st)) {
  return sweepRooms(argc, argv, fast, PROFILES, run, airFigures);
}

}  // namespace chaos
