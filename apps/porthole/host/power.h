// Power cuts for the saves, seeded and replayable (host/test_chaos_power.cpp): the board's two NVS stores behind one
// shell::Store (nvs and nvs2, by namespace as os/nvs_stores.h routes them) and a telemetry flash (telemetry::Flash)
// that lose power after write N, refuse writes while full (one store, or both), and fail a read once. What lives
// in them survives a reboot; everything in RAM does not. Test-only, host-only.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "host/chaos.h"
#include "nvs_stores.h"
#include "teach.h"
#include "profiles.h"
#include "telemetry_queue.h"

namespace power {
using Bytes = std::vector<uint8_t>;

// One room: what goes wrong in this seed's lives.
struct Room {
  const char* name;
  bool cut;        // the power goes at a write (and the board with it, until the next boot)
  bool torn;       // ...and that write leaves a prefix of the new bytes over the old (else it is lost whole)
  bool full;       // a while when every write to a store is refused (storage full), the board running on
  bool readFail;   // one read at a boot fails once
  bool hard;       // nothing excuses an outcome here (see chaos::strict())
};
constexpr Room ROOMS[] = {
    // name       cut    torn   full   readFail hard
    {"clean",     false, false, false, false,   true},
    {"cut",       true,  false, false, false,   true},
    {"torn",      true,  true,  false, false,   false},
    {"full",      false, false, true,  false,   false},
    {"readfail",  false, false, false, true,    false},
    {"mixed",     true,  false, true,  true,    false},
};
inline bool hard(const Room& r) { return chaos::strict() || r.hard; }

struct Stats {   // all uint64_t: --keep-going adds a child's to the total word by word
  uint64_t boots = 0, frames = 0, writes = 0, cuts = 0, torn = 0, refused = 0, readFails = 0, gameSaves = 0;
  uint64_t flashWrites = 0, flashCuts = 0, events = 0, sysCuts = 0;
  // outcomes counted, not failed, where the room excuses them (a hard room fails on any)
  uint64_t profilesTorn = 0, profilesHidden = 0, overwroteUnread = 0, starsAhead = 0, sysMixed = 0, eventsLost = 0;
  uint64_t eventsResent = 0;
  uint64_t starSaves = 0, newerKept = 0;   // records that moved stars with their game open; newer saves held off
  uint64_t writes2 = 0, cuts2 = 0, torn2 = 0, refused2 = 0, readFails2 = 0;   // of the above, in nvs2
};

// A prefix of `now` over `was` (NVS writing the new blob where the old one was when the power went): never all of
// `now`, at least a byte of it. Past the old blob's end the flash is erased (0xFF).
inline Bytes tear(const Bytes& was, const uint8_t* now, size_t n, chaos::Rng& rng) {
  Bytes out(n, 0xFF);
  for (size_t i = 0; i < n && i < was.size(); i++) out[i] = was[i];
  const size_t keep = n > 1 ? 1 + rng.below((uint32_t)n - 1) : 0;
  memcpy(out.data(), now, keep);
  return out;
}

// The board's NVS: (namespace, key) -> bytes, each namespace in one of two stores (NVS, NVS2: a bit each), as
// stores::second says, or as this world puts it there (`second`: a seed's games in nvs2, as a new game's will be).
// A power cut is the board's, whichever store it writes; a full store refuses only its own writes. A key of a newer
// firmware's save is pinned: any write to it fails the test at once. A key whose read failed is unread until it is
// read again: a write over it is an outcome.
struct Disk final : shell::Store {
  std::map<std::string, Bytes> kv;
  std::set<std::string> pinned, unread, second;
  static constexpr int NVS = 1, NVS2 = 2;
  chaos::Rng* rng = nullptr;
  Stats* st = nullptr;
  const Room* room = nullptr;
  long writes = 0, reads = 0, cutAt = -1, failRead = -1;
  bool down = false, faulted = false;   // faulted: a fault hit since the caller last cleared it
  int refusing = 0;                     // the stores that are full (NVS, NVS2)
  bool lastGameOk = true;               // the last save of a game's s<id> landed
  bool lastFailed = false;              // the last load could not read
  void (*landed)(void* who, const std::string& k, const Bytes& v) = nullptr;
  void* who = nullptr;

  static std::string name(const char* ns, const char* key) { return std::string(ns) + "/" + key; }
  int store(const std::string& ns) const { return stores::second(ns.c_str()) || second.count(ns) ? NVS2 : NVS; }
  const Bytes* get(const std::string& k) const { auto i = kv.find(k); return i == kv.end() ? nullptr : &i->second; }
  void boot() { down = faulted = false; refusing = 0; cutAt = failRead = -1; unread.clear(); lastGameOk = true; }

  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    const std::string k = name(ns, key);
    lastFailed = reads++ == failRead;
    if (lastFailed) { st->readFails++; st->readFails2 += store(ns) == NVS2; unread.insert(k); faulted = true; return 0; }
    const auto* v = get(k);
    if (!v || v->size() > max) return 0;
    memcpy(buf, v->data(), v->size()); unread.erase(k);
    return v->size();
  }
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    const std::string k = name(ns, key);
    const uint8_t* d = (const uint8_t*)data;
    assert(!pinned.count(k) || (get(k) && get(k)->size() == len && !memcmp(get(k)->data(), d, len)));   // a newer save, replaced
    const bool game = key[0] == 's' && strcmp(ns, "sys") && strcmp(ns, shell::NS) && strcmp(ns, shell::TEACH_NS) && strcmp(ns, shell::TEACH_MORE);   // the how-to rows are the shell's
    const bool ok = land(k, store(ns), d, len);
    if (game) { lastGameOk = ok; st->gameSaves++; }
    return ok;
  }
  bool failed() const override { return lastFailed; }
  void erase(const char* ns, const char* key) override {
    const std::string k = name(ns, key);
    // A kid's game save erased while that kid's record could not be read: the slot looked free (a new kid in it).
    const bool hidden = key[0] == 's' && unread.count(name(shell::NS, (std::string("p") + key[1]).c_str()));
    assert(!pinned.count(k) || hidden);   // a newer save, erased
    if (!power(store(ns))) return;
    if (hidden && get(k)) { st->overwroteUnread++; note("erased, its kid's record unread:", k); assert(!hard(*room)); }
    kv.erase(k); pinned.erase(k);
  }

 private:
  static void note(const char* what, const std::string& k) { if (getenv("CHAOS_TRACE")) fprintf(stderr, "%s %s\n", what, k.c_str()); }
  // The write counts and the power holds: false once it has gone (or goes now).
  bool power(int in) {
    if (down) { faulted = true; return false; }
    if (writes++ != cutAt) return true;
    down = faulted = true; st->cuts++; st->cuts2 += in == NVS2;
    return false;
  }
  bool land(const std::string& k, int in, const uint8_t* d, size_t len) {
    if (!down && (refusing & in)) { st->refused++; st->refused2 += in == NVS2; faulted = true; return false; }
    const bool wasDown = down;
    if (!power(in)) {
      if (!wasDown && room->torn && len) {
        static const Bytes none;
        const auto* was = get(k);
        kv[k] = tear(was ? *was : none, d, len, *rng); st->torn++; st->torn2 += in == NVS2;
      }
      return false;
    }
    st->writes++; st->writes2 += in == NVS2;
    if (unread.count(k) && get(k) && (get(k)->size() != len || memcmp(get(k)->data(), d, len))) {
      st->overwroteUnread++;   // a save it could not read, written over
      note("written over unread:", k);
      assert(!hard(*room));
    }
    unread.erase(k);
    const Bytes now(d, d + len);
    if (landed) landed(who, k, now);   // before it is stored: the old value is still there to compare
    kv[k] = now;
    return true;
  }
};

// The telemetry log's flash: NOR, so a write only clears bits and an erase sets a sector to 0xFF. The power goes at
// write or erase N: a write keeps a prefix of its bytes, an erase a prefix of its sector (or neither, `torn` off).
// Everything after it fails until the next boot. A read can fail once; `full` makes writes fail (a worn sector).
struct Flash final : telemetry::Flash {
  static constexpr uint32_t SECTORS = 4, SIZE = SECTORS * SECTOR;   // small: the ring wraps within a seed
  uint8_t b[SIZE];
  chaos::Rng* rng = nullptr;
  Stats* st = nullptr;
  bool torn = false, down = false, refusing = false, faulted = false;
  long ops = 0, cutAt = -1, reads = 0, failRead = -1;
  int erases = 0;
  Flash() { memset(b, 0xff, sizeof b); }
  void boot() { down = refusing = faulted = false; cutAt = failRead = -1; }
  uint32_t size() const override { return SIZE; }
  bool read(uint32_t at, void* out, size_t n) override {
    if (reads++ == failRead) { faulted = true; if (getenv("CHAOS_TRACE")) fprintf(stderr, "log read fails at %u (%zu bytes)\n", at, n); return false; }
    if (at + n > SIZE) return false;
    memcpy(out, b + at, n); return true;
  }
  bool write(uint32_t at, const void* in, size_t n) override {
    if (at + n > SIZE) return false;
    size_t keep = n;
    if (!go(n, keep) && !keep) return false;
    const uint8_t* v = (const uint8_t*)in;
    for (size_t i = 0; i < keep; i++) b[at + i] &= v[i];
    st->flashWrites++;
    return keep == n;
  }
  bool erase(uint32_t at) override {
    if (at % SECTOR || at >= SIZE) return false;
    size_t keep = SECTOR;
    const bool ok = go(SECTOR, keep);
    memset(b + at, 0xff, keep);
    erases += ok;
    return ok;
  }

 private:
  // False when this operation does not finish: `keep` is how much of it happened (0 when nothing did).
  bool go(size_t n, size_t& keep) {
    if (down || refusing) { faulted = true; keep = 0; return false; }
    if (ops++ != cutAt) return true;
    down = faulted = true; st->flashCuts++;
    keep = torn && n > 1 ? rng->below((uint32_t)n) : 0;
    return false;
  }
};

}  // namespace power
