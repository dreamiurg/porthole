// The parsers' fuzz targets (host/fuzz.h) without libFuzzer: every file of the committed corpus (host/fuzz/<target>/,
// the seeds and every crash found and fixed) replayed, then a seeded mutator over it. Each seed picks its target
// (seed % targets, or the one --target names), a corpus entry, and a handful of mutations, all from chaos::Rng, so a
// failing seed fails the same way on any computer. Each input runs in its own process: a crash, a sanitizer report or
// a hang (20 s) is listed with its replay and the run goes on. `make test` runs the fast set; `make fuzz` is libFuzzer.
//   test_fuzz                        the corpus, then the fast set of seeds
//   test_fuzz --seeds A-B            more seeds (the Chaos workflow's plain sweep)
//   test_fuzz --seed N [--dump DIR]  replay one, in this process; --dump writes its input, to commit as a regression
//   test_fuzz --target NAME FILE...  run these inputs (a libFuzzer crash file) in this process
//   test_fuzz --corpus               rewrite the seed files (seed-*) from real blobs; crash files stay
#include "host/check.h"
#include <dirent.h>
#include <sys/stat.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <algorithm>
#include <string>
#include <vector>
#include "host/fixtures/kingdom_save_v1.h"
#include "host/fixtures/times_cards_save_v3.h"
#include "host/fuzz.h"

namespace {
using Bytes = std::vector<uint8_t>;
constexpr const char* DIR_ROOT = "host/fuzz";
constexpr uint32_t FAST = 220;   // seeds in `make test`: about a second

Bytes readFile(const std::string& path) {
  FILE* f = fopen(path.c_str(), "rb");
  long n = -1;
  if (f && !fseek(f, 0, SEEK_END)) n = ftell(f);
  Bytes b(n > 0 ? (size_t)n : 0);
  if (n < 0 || fseek(f, 0, SEEK_SET) || fread(b.data(), 1, b.size(), f) != b.size()) {
    fprintf(stderr, "fuzz: cannot read %s\n", path.c_str());
    exit(2);
  }
  fclose(f);
  return b;
}
void writeFile(const std::string& path, const Bytes& b) {
  FILE* f = fopen(path.c_str(), "wb");
  if (!f || fwrite(b.data(), 1, b.size(), f) != b.size()) { fprintf(stderr, "fuzz: cannot write %s\n", path.c_str()); exit(2); }
  fclose(f);
}
// A target's corpus files, sorted (readdir's order is the filesystem's).
std::vector<std::string> files(const char* target) {
  std::vector<std::string> out;
  const std::string dir = std::string(DIR_ROOT) + "/" + target;
  if (DIR* d = opendir(dir.c_str())) {
    while (const dirent* e = readdir(d)) if (e->d_name[0] != '.') out.push_back(dir + "/" + e->d_name);
    closedir(d);
  }
  std::sort(out.begin(), out.end());
  return out;
}

// One input in a child process; false (and the replay printed) when it crashed, failed a check or hung.
bool isolated(const fuzz::Target& t, const Bytes& in, const std::string& replay) {
  fflush(stdout); fflush(stderr);
  const pid_t pid = fork();
  if (pid == 0) {
    alarm(20);
    t.run(in.data(), in.size());
    exit(0);   // not _exit: LeakSanitizer and the coverage counters run at exit
  }
  if (pid < 0) { perror("fuzz: fork"); return false; }
  int status = 0;
  if (waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status)) return true;
  fprintf(stderr, "\nfuzz: FAILED %s (%s %d)\n  replay: %s\n", t.name, WIFSIGNALED(status) ? "signal" : "exit",
          WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status), replay.c_str());
  return false;
}

// The mutator: a corpus entry (or nothing) changed one to eight times.
void mutateOnce(Bytes& b, chaos::Rng& r, const std::vector<Bytes>& corpus) {
  static const uint8_t EDGE[] = {0, 1, 0x7F, 0x80, 0xFF, 0xFE, 0x10, 0x40};
  const size_t at = b.empty() ? 0 : r.below((uint32_t)b.size());
  switch (r.below(7)) {
    case 0: if (!b.empty()) b[at] ^= (uint8_t)(1u << r.below(8)); break;
    case 1: if (!b.empty()) b[at] = (uint8_t)r.next(); break;
    case 2: if (!b.empty()) b[at] = EDGE[r.below(sizeof EDGE)]; break;
    case 3: b.insert(b.begin() + (long)at, r.range(1, 16), (uint8_t)r.next()); break;
    case 4: if (!b.empty()) b.erase(b.begin() + (long)at, b.begin() + (long)std::min(b.size(), at + r.range(1, 32))); break;
    case 5: b.resize(r.below((uint32_t)b.size() + 1)); break;   // cut short
    default: {                                                  // a piece of another entry spliced in
      const Bytes& o = corpus[r.below((uint32_t)corpus.size())];
      if (o.empty()) break;
      const size_t from = r.below((uint32_t)o.size()), n = std::min<size_t>(o.size() - from, r.range(1, 64));
      b.insert(b.begin() + (long)at, o.begin() + (long)from, o.begin() + (long)(from + n));
    }
  }
}
// A target's corpus with an empty input first, read once.
const std::vector<Bytes>& corpusOf(const fuzz::Target& t) {
  static std::vector<Bytes> cache[fuzz::N_TARGETS];
  std::vector<Bytes>& c = cache[&t - fuzz::TARGETS];
  if (c.empty()) {
    c.push_back({});
    for (const std::string& f : files(t.name)) c.push_back(readFile(f));
    // Run from elsewhere it would find no corpus, mutate nothing real and pass: a replay that does not reproduce.
    if (c.size() == 1) { fprintf(stderr, "fuzz: no corpus in %s/%s: run from apps/porthole\n", DIR_ROOT, t.name); exit(2); }
  }
  return c;
}
Bytes mutated(uint32_t seed, const fuzz::Target& t) {
  const std::vector<Bytes>& corpus = corpusOf(t);
  chaos::Rng r(seed);
  Bytes b = corpus[r.below((uint32_t)corpus.size())];
  for (int k = (int)r.range(1, 8); k; k--) mutateOnce(b, r, corpus);
  if (b.size() > 16384) b.resize(16384);
  return b;
}

struct Run {
  uint32_t lo = 0, hi = FAST;
  bool one = false, given = false, corpus = false;   // given: --seed or --seeds (no corpus replay)
  const fuzz::Target* only = nullptr;
  const char* dump = nullptr;
  std::vector<const char*> inputs;
};
const fuzz::Target& pick(const Run& r, uint32_t seed) { return r.only ? *r.only : fuzz::TARGETS[seed % fuzz::N_TARGETS]; }
std::string replayOf(const char* self, uint32_t seed, const fuzz::Target& t) {
  return std::string(self) + " --seed " + std::to_string(seed) + " --target " + t.name;
}

// A flag with a value; false for one this does not know, or a bad value.
bool option(Run& r, const char* a, const char* v) {
  chaos::Sweep s;
  if (!strcmp(a, "--profile")) return true;   // make chaos's room: no air here
  if (!strcmp(a, "--target")) return (r.only = fuzz::target(v)) != nullptr;
  if (!strcmp(a, "--dump")) { r.dump = v; return true; }
  const bool many = !strcmp(a, "--seeds");
  if ((!many && strcmp(a, "--seed")) || !chaos::seedRange(v, s, many)) return false;
  r.lo = s.lo; r.hi = s.hi; r.one = !many; r.given = true;
  return true;
}
bool parse(Run& r, int argc, char** argv) {
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    if (!strcmp(a, "--corpus")) r.corpus = true;
    else if (!strcmp(a, "--keep-going") || !strcmp(a, "--strict")) {}   // make chaos's: every input runs apart anyway
    else if (a[0] != '-') r.inputs.push_back(a);
    else if (i + 1 >= argc || !option(r, a, argv[++i])) return false;
  }
  return r.inputs.empty() || r.only;
}

// Every committed file of every target (or the one named), each in its own process.
int replayCorpus(const Run& r, const char* self) {
  int failed = 0, n = 0;
  for (const fuzz::Target& t : fuzz::TARGETS) {
    if (r.only && r.only != &t) continue;
    (void)corpusOf(t);   // fails when there is none
    for (const std::string& f : files(t.name)) {
      n++;
      if (!isolated(t, readFile(f), std::string(self) + " --target " + t.name + " " + f)) failed++;
    }
  }
  printf("test_fuzz: %d corpus files replayed, %d failed\n", n, failed);
  return failed;
}
int sweep(const Run& r, const char* self) {
  int failed = 0;
  for (uint32_t seed = r.lo; seed <= r.hi; seed++) {
    const fuzz::Target& t = pick(r, seed);
    if (!isolated(t, mutated(seed, t), replayOf(self, seed, t))) failed++;
  }
  printf("test_fuzz: seeds %u-%u, %d failed\n", r.lo, r.hi, failed);
  return failed;
}
// One seed in this process (a debugger, a sanitizer's whole report), its input written first when --dump says where.
int replayOne(const Run& r) {
  const fuzz::Target& t = pick(r, r.lo);
  const Bytes in = mutated(r.lo, t);
  if (r.dump) writeFile(std::string(r.dump) + "/" + t.name + "-" + std::to_string(r.lo), in);
  t.run(in.data(), in.size());
  printf("test_fuzz: seed %u (%s, %zu bytes) passed\n", r.lo, t.name, in.size());
  return 0;
}
int runFiles(const Run& r) {
  for (const char* f : r.inputs) { const Bytes in = readFile(f); r.only->run(in.data(), in.size()); }
  printf("test_fuzz: %zu inputs for %s passed\n", r.inputs.size(), r.only->name);
  return 0;
}
}  // namespace

// The seed corpus (--corpus): real bytes from the code that writes them, one file each under
// host/fuzz/<target>/seed-*. Rewritten whole on purpose only (a seed's bytes change when a save layout grows);
// crash-* files are regressions and stay.
namespace {
struct Seeds {
  std::string dir;
  int n = 0;
  explicit Seeds(const char* root, const char* target) : dir(std::string(root) + "/" + target) {
    mkdir(root, 0755); mkdir(dir.c_str(), 0755);
    for (const std::string& f : files(target))   // the old seeds go; the crashes stay
      if (f.compare(dir.size() + 1, 5, "seed-") == 0) unlink(f.c_str());
  }
  void add(const Bytes& b) { char name[16]; snprintf(name, sizeof name, "/seed-%02d", n++); writeFile(dir + name, b); }
  void add(const char* s) { add(Bytes(s, s + strlen(s))); }
  template <typename T> void add(const T& v, uint8_t flag) {
    Bytes b((const uint8_t*)&v, (const uint8_t*)&v + sizeof v);
    b.push_back(flag);
    add(b);
  }
};
Bytes random(uint32_t seed, size_t n) {
  chaos::Rng r(seed);
  Bytes b(n);
  for (uint8_t& x : b) x = (uint8_t)r.next();
  return b;
}

template <typename T, typename Seal> Bytes sealed(T s, Seal seal) { seal(s); return Bytes((uint8_t*)&s, (uint8_t*)&s + sizeof s); }
// A save from the game's own header, for a game where random play would not make one; empty for any other.
Bytes fromHeader(const char* ns) {
  if (!strcmp(ns, "crago")) { Save s; pet::adopt(s, 1790000000u - 86400 * 40, "Sam", "Rex"); return sealed(s, pet::seal); }
  if (!strcmp(ns, biscuit::STORE)) return sealed(biscuit::create(1790000000u - 86400), biscuit::seal);
  if (!strcmp(ns, marble::STORE)) return sealed(marble::Save{}, marble::seal);
  if (!strcmp(ns, fc::STORE)) return sealed(fc::Save{}, fc::seal);
  if (!strcmp(ns, "radar")) return sealed(radar::Save{}, radar::seal);
  if (!strcmp(ns, "racing")) return sealed(racing::Save{}, racing::seal);
  if (!strcmp(ns, goldwake::STORE)) return sealed(goldwake::Voyage{}, goldwake::seal);
  if (!strcmp(ns, lemon::STORE)) {   // a settled receipt with berries and a paid sign
    lemon::Save s{.cash = 6, .gear = lemon::Gear::Press, .berries = 2, .special = 1, .step = lemon::Step::Sign};
    s.daily.active = 0;
    s.daily.town = 1;
    assert(lemon::settle(s, true));
    return sealed(s, lemon::seal);
  }
  if (!strcmp(ns, dawn::STORE)) {   // a walk begun, one bell rung
    dawn::Save s;
    s.book.zone = dawn::WOODS; s.book.visited = 1 << dawn::VILLAGE | 1 << dawn::WOODS; s.book.found[dawn::WOODS] = dawn::FOOD | 2;
    return sealed(s, dawn::seal);
  }
  if (!strcmp(ns, island::STORE)) {   // a few pages in, the way back remembered
    island::Save s;
    for (int i = 0; i < 6; i++) s.trip.next();
    s.trip.go(island::Scene::Journal);
    return sealed(s, island::seal);
  }
  if (!strcmp(ns, "toytown")) return sealed(toytown::fresh(), toytown::seal);
  return {};
}
// A save the game wrote: from its header, else from a minute of play.
Bytes made(App* a) {
  if (const Bytes b = fromHeader(a->store()); !b.empty()) return b;
  Profile p{0, "Sam", 0, 8, 0}; SaveSlot slot{nullptr, 0};
  uint32_t stars = 0, ms = 1000;
  a->enter({&p, &p, &slot, 1, 1790000000u, ms, false, &stars});
  InputTracker t; chaos::Rng r(5);
  static std::vector<uint16_t> fb(480 * 480);
  for (int f = 0; f < 1800; f++) {   // a minute of a kid tapping about
    ms += 33;
    a->update(1790000000u + f / 30, ms, t.step(r.pct(40), (int)r.below(160), (int)r.below(160), ms));
    if (f % 30 == 0) { if (a->surface() == SURFACE_RGB565) gfx565::target(fb.data()); a->render(); }
  }
  a->leave();
  const void* d; size_t n;
  return a->takeSave(&d, &n, true) && n ? Bytes((const uint8_t*)d, (const uint8_t*)d + n) : Bytes{};
}
// [game][blob]: each game's own save, and the older layouts that still load (from the fixtures).
Bytes prefixed(int game, const uint8_t* d, size_t n) {
  Bytes b{(uint8_t)game};
  b.insert(b.end(), d, d + n);
  return b;
}
void saveSeeds(Seeds& s) {
  for (int i = 0; i < N_APPS; i++) {
    const Bytes b = made(APPS[i]);
    if (!b.empty()) s.add(prefixed(i, b.data(), b.size()));   // a game that saves nothing has none
    if (!strcmp(APPS[i]->store(), "kingdom")) s.add(prefixed(i, KINGDOM_SAVE_V1, sizeof KINGDOM_SAVE_V1));
    if (!strcmp(APPS[i]->store(), cards::STORE)) s.add(prefixed(i, TIMES_CARDS_SAVE_V3, sizeof TIMES_CARDS_SAVE_V3));
  }
}

// The NVS of a board in use: two kids, a grown-up's settings, a game played; as records of the keys the target knows.
Bytes records(const fuzz::Store& st) {
  Bytes b;
  for (const auto& e : st.e)
    for (int k = 0; k < fuzz::N_ALL; k++) {
      if (e.ns != fuzz::key(k).ns || e.key != fuzz::key(k).key) continue;
      b.push_back((uint8_t)k); b.push_back((uint8_t)e.data.size()); b.push_back((uint8_t)(e.data.size() >> 8));
      b.insert(b.end(), e.data.begin(), e.data.end());
    }
  return b;
}
void shellSeeds(Seeds& s) {
  fuzz::Store st;
  static std::unique_ptr<Shell> keep;   // outlives this: the games it entered keep pointers into it
  keep = std::make_unique<Shell>();
  Shell& sh = *keep;
  sh.begin(st, APPS, N_APPS, nullptr, APP_IDS);
  sh.createProfile("Sam", 6, "1234");
  sh.createProfile("Oki", 9, "");
  shell::saveLimits(st, shell::Limits{20, 45});
  shell::PlayWindow w; w.startMinute = 15 * 60; shell::savePlayWindow(st, w);
  uint8_t on = 1; st.save("sys", "warmup", &on, 1); st.save("sys", "sound", &on, 1);
  sh.openApp("Pets Club");
  InputTracker t; uint32_t ms = 1000;
  for (int f = 0; f < 200; f++) { ms += 33; sh.update(1790000000u + ms / 1000, ms, t.step(false, 0, 0, ms)); }
  s.add(records(st));
  Save old; pet::adopt(old, 1790000000u - 86400 * 3, "Kai", "Max"); pet::seal(old);   // a Pets Club board not yet migrated
  fuzz::Store pets; pets.save("crago", "s1", &old, sizeof old);
  s.add(records(pets));
}

// The flash log as a board leaves it: events saved, some sent, more saved.
void logSeeds(Seeds& s) {
  static fuzz::RamFlash f;
  memset(f.b, 0xff, sizeof f.b);
  telemetry::Queue& q = fuzz::bootQueue(&f);
  q.player("00aa11bb22cc33dd");
  const telemetry::Prop p[] = {telemetry::P("game", "racing"), telemetry::P("secs", 61L), telemetry::P("result", "won")};
  for (int i = 0; i < 6; i++) q.record(i % 2 ? "round_finished" : "game_heartbeat", p, 1 + i % 3);
  q.save();
  const auto image = [&] {
    Bytes b(f.b, f.b + sizeof f.b);
    while (!b.empty() && b.back() == 0xff) b.pop_back();   // the erased tail is what the target fills in
    return b;
  };
  s.add(image());
  static char body[8192]; int taken = 0;
  q.batch(body, sizeof body, &taken); q.drop(taken / 2);
  q.record("game_closed", p, 2); q.save();
  s.add(image());
}

void smallSeeds(const char* root) {
  Seeds txt(root, "telemetry_txt");
  for (const char* t : {"off", "posthog https://us.i.posthog.com phc_abc", "otlp https://otel.example/v1/logs Bearer tok anonymous",
                        "posthog https://h.example phc_k personal\n", ""}) txt.add(t);
  Seeds ver(root, "version");
  for (const char* t : {"0.45.9", "v1.2.3", "dev", "99999.0.1", "1.2"}) ver.add(t);
  Seeds ip(root, "ipapi");
  for (const char* t : {"America/Los_Angeles", "Europe/Kyiv\n", "Asia/Kolkata", "US/Pacific", "Undefined"}) ip.add(t);
  Seeds radar(root, "radar");
  radar.add(R"({"ac":[{"flight":"ASA123  ","lat":48.5,"lon":-122.25,"alt_baro":12000,"gs":431.7,"track":271.5,"category":"A3"},)"
            R"({"lat":47,"lon":-122,"alt_baro":"ground"},{"lat":47.1,"lon":-122,"alt_geom":900,"true_heading":45,"dbFlags":1}],"now":1})");
  radar.add(R"({"response":{"flightroute":{"origin":{"iata_code":"SEA","latitude":0.5,"longitude":-1.25},)"
            R"("destination":{"iata_code":"SFO","latitude":-3,"longitude":2}}}})");
  Seeds place(root, "place");
  place.add(R"([{"lat":"47.4489","lon":"-122.3094","address":{"city":"Zürich","state":"R","country":"X","road":"r"}}])");
  place.add(R"([{"lat":"-90","lon":"180","address":{"hamlet":"東京","state":7}},{"lat":"1"}])");
  Seeds tz(root, "tz");
  tz.add(timezones::settings("America/Los_Angeles", true), 0);
  tz.add(timezones::settings("Europe/Kyiv", false, true), 1);
  Seeds rtc(root, "rtc_clock");
  rtc.add(timezones::journal(1790000000u, 1790003600u, false), 0);
  rtc.add(timezones::journal(1790000000u, 1790000000u, true), 1);
  Seeds bat(root, "batcal");
  Bytes b = {0x10, 0x27, 0, 0, 80};   // the vendor's scale, nothing learned, 80 %
  for (uint16_t mv = 4100; mv > 3600; mv -= 7) { b.push_back((uint8_t)mv); b.push_back((uint8_t)(mv >> 8)); }
  bat.add(b);
  bat.add(Bytes{0xD0, 0x25, 1, 60, 255});
}

void packSeeds(Seeds& s) {
  using C = island::Card;
  const Bytes whole = fuzz::IslandPack::whole(C::Cover, C::Hello);
  s.add(whole);
  s.add(fuzz::IslandPack::whole(C::Compare, C::Paint));
  Bytes cut = whole;
  cut[0] = 3;
  s.add(cut);
  s.add(Bytes{0, 'I', 'S', 'L', '2'});
  Bytes raw = whole;   // the map and the motion raw: every command once, then two frames
  raw[0] = 5;
  const uint16_t motion[fuzz::IslandPack::MOTION / 2] = {2, 100, 1, 0, 0x1111, 1, 7, 0x2222};
  raw.insert(raw.end(), (const uint8_t*)motion, (const uint8_t*)motion + sizeof motion);
  for (size_t i = 0; i < fuzz::IslandPack::TAPS; i++) raw.push_back((uint8_t)(i % (size_t)island::Command::Count));
  s.add(raw);
}

void writeCorpus(const char* root) {
  Seeds party(root, "party"), rally(root, "rally"), tangle(root, "tangle"), dawn(root, "dawn"), pack(root, "island_pack"),
      saves(root, "saves"), shell(root, "shell"), log(root, "telemetry_log");
  for (Seeds* s : {&party, &rally, &tangle, &dawn}) { s->add(Bytes{}); s->add(random(1, 64)); s->add(random(2, 600)); }
  saveSeeds(saves);
  packSeeds(pack);
  shellSeeds(shell);
  logSeeds(log);
  smallSeeds(root);
  printf("test_fuzz: corpus written under %s\n", root);
}
}  // namespace


int main(int argc, char** argv) {
  Run r;
  if (!parse(r, argc, argv)) {
    fprintf(stderr, "usage: %s [--seed N | --seeds A-B] [--target NAME] [--dump DIR] [--corpus] [FILE...]\n", argv[0]);
    return 2;
  }
  if (r.corpus) { writeCorpus(DIR_ROOT); return 0; }
  if (!r.inputs.empty()) return runFiles(r);
  if (r.one) return replayOne(r);
  const int failed = (r.given ? 0 : replayCorpus(r, argv[0])) + sweep(r, argv[0]);
  return failed ? 1 : 0;
}
