// The parsers' fuzz targets (host/fuzz.h) without libFuzzer: every file of the committed corpus (host/fuzz/<target>/,
// the seeds and every crash found and fixed) replayed, then a seeded mutator over it. Each seed picks its target
// (seed % targets, or the one --target names), a corpus entry, and a handful of mutations, all from chaos::Rng, so a
// failing seed fails the same way on any computer. Each input runs in its own process: a crash, a sanitizer report or
// a hang (20 s) is listed with its replay and the run goes on. `make test` runs the fast set; `make fuzz` is libFuzzer.
//   test_fuzz                        the corpus, then the fast set of seeds
//   test_fuzz --seeds A-B            more seeds (the nightly job's plain sweep)
//   test_fuzz --seed N [--dump DIR]  replay one, in this process; --dump writes its input, to commit as a regression
//   test_fuzz --target NAME FILE...  run these inputs (a libFuzzer crash file) in this process
//   test_fuzz --corpus               rewrite the seed files (seed-*) from real blobs; crash files stay
#include "host/check.h"
#include <dirent.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <algorithm>
#include <string>
#include <vector>
#include "host/fuzz.h"

namespace {
using Bytes = std::vector<uint8_t>;
constexpr const char* DIR_ROOT = "host/fuzz";
constexpr uint32_t FAST = 220;   // seeds in `make test`: about a second

Bytes readFile(const std::string& path) {
  Bytes b;
  FILE* f = fopen(path.c_str(), "rb");
  if (!f) { fprintf(stderr, "fuzz: cannot read %s\n", path.c_str()); exit(2); }
  for (int c; (c = fgetc(f)) != EOF;) b.push_back((uint8_t)c);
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
    _exit(0);
  }
  int status = 0;
  if (pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status)) return true;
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
Bytes mutated(uint32_t seed, const fuzz::Target& t) {
  std::vector<Bytes> corpus{Bytes{}};
  for (const std::string& f : files(t.name)) corpus.push_back(readFile(f));
  chaos::Rng r(seed);
  Bytes b = corpus[r.below((uint32_t)corpus.size())];
  for (int k = (int)r.range(1, 8); k; k--) mutateOnce(b, r, corpus);
  if (b.size() > 16384) b.resize(16384);
  return b;
}

struct Run {
  uint32_t lo = 0, hi = FAST;
  bool one = false, corpus = false;
  const fuzz::Target* only = nullptr;
  const char* dump = nullptr;
  std::vector<const char*> inputs;
};
const fuzz::Target& pick(const Run& r, uint32_t seed) { return r.only ? *r.only : fuzz::TARGETS[seed % fuzz::N_TARGETS]; }
std::string replayOf(const char* self, uint32_t seed, const fuzz::Target& t) {
  return std::string(self) + " --seed " + std::to_string(seed) + " --target " + t.name;
}

bool parse(Run& r, int argc, char** argv) {
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    const char* v = i + 1 < argc ? argv[i + 1] : nullptr;
    chaos::Sweep s;
    if (!strcmp(a, "--corpus")) r.corpus = true;
    else if (!strcmp(a, "--keep-going") || !strcmp(a, "--strict")) {}   // make chaos's: every input runs apart anyway
    else if (a[0] != '-') r.inputs.push_back(a);
    else if (!v) return false;
    else if (!strcmp(a, "--seed") || !strcmp(a, "--seeds")) {
      if (!chaos::seedRange(argv[++i], s, a[6] == 's')) return false;
      r.lo = s.lo; r.hi = s.hi; r.one = a[6] != 's';
    } else if (!strcmp(a, "--target")) { if (!(r.only = fuzz::target(argv[++i]))) return false; }
    else if (!strcmp(a, "--dump")) r.dump = argv[++i];
    else return false;
  }
  return !(r.inputs.size() && !r.only);
}

// Every committed file of every target (or the one named), each in its own process.
int replayCorpus(const Run& r) {
  int failed = 0, n = 0;
  for (const fuzz::Target& t : fuzz::TARGETS) {
    if (r.only && r.only != &t) continue;
    for (const std::string& f : files(t.name)) {
      n++;
      if (!isolated(t, readFile(f), std::string("test_fuzz --target ") + t.name + " " + f)) failed++;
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

#include "host/fuzz_corpus.h"

int main(int argc, char** argv) {
  Run r;
  if (!parse(r, argc, argv)) {
    fprintf(stderr, "usage: %s [--seed N | --seeds A-B] [--target NAME] [--dump DIR] [--corpus] [FILE...]\n", argv[0]);
    return 2;
  }
  if (r.corpus) { writeCorpus(DIR_ROOT); return 0; }
  if (!r.inputs.empty()) return runFiles(r);
  if (r.one) return replayOne(r);
  const bool fast = r.lo == 0 && r.hi == FAST;
  const int failed = (fast ? replayCorpus(r) : 0) + sweep(r, argv[0]);
  return failed ? 1 : 0;
}
