// Telemetry (os/telemetry_queue.h): the owner's settings text, what each level keeps, and the two request bodies.
// The anonymous level is the promise to other families: no player, no details, no id that lasts past a month.
#include "host/check.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "telemetry_queue.h"

static int checks = 0;
static uint32_t g_utc = 1794817800u;   // 2026-11-16T08:30:00Z
static uint32_t nowUtc() { return g_utc; }
static bool has(const char* body, const char* s) { return strstr(body, s) != nullptr; }

static void settings() {
  using namespace telemetry;
  Config c;
  CHECK(parseConfig("posthog\nhttps://us.i.posthog.com\nphc_abc\n", c));
  CHECK(c.level == PERSONAL && c.format == POSTHOG && !strcmp(c.url, "https://us.i.posthog.com") && !strcmp(c.token, "phc_abc"));
  CHECK(parseConfig("posthog https://us.i.posthog.com phc_abc anonymous\r\n", c) && c.level == ANONYMOUS);   // serial: one line
  CHECK(parseConfig("otlp\nhttps://otel.example/v1/logs\n", c) && c.format == OTLP && !c.token[0]);       // no token: no header
  CHECK(parseConfig("otlp https://otel.example/v1/logs personal", c) && c.level == PERSONAL && !c.token[0]);
  CHECK(parseConfig("off\n", c) && c.level == OFF && !c.url[0]);
  Config kept; parseConfig("posthog https://h.example phc_x", kept); c = kept;
  CHECK(!parseConfig("posthog https://us.i.posthog.com", c));        // PostHog needs the project key
  CHECK(!parseConfig("posthog http://us.i.posthog.com phc_x", c));    // never in the clear
  CHECK(!parseConfig("statsd https://x.example t", c));
  CHECK(!parseConfig("posthog https://h.example a b c", c));          // a fifth word
  CHECK(!parseConfig("", c) && !parseConfig(nullptr, c));
  CHECK(sameConfig(c, kept));                                           // a refusal leaves the old settings
  char h[40];
  CHECK(!strcmp(host(kept, h, sizeof h), "h.example"));
}

static void menuSwitches() {
  using namespace telemetry;
  // The menu's two switches: on from off starts the built-in Porthole project; a level change keeps what is set up.
  const Config on = withLevel(Config{}, ANONYMOUS);
  CHECK(on.level == ANONYMOUS && on.format == POSTHOG && !strcmp(on.url, "https://us.i.posthog.com"));
  CHECK(!strncmp(on.token, "phc_", 4) && strlen(on.token) > 20);
  CHECK(withLevel(on, PERSONAL).level == PERSONAL && sameConfig(withLevel(withLevel(on, PERSONAL), ANONYMOUS), on));
  Config otlpOn; CHECK(parseConfig("otlp https://otel.example/v1/logs anonymous", otlpOn));
  const Config kids = withLevel(otlpOn, PERSONAL);
  CHECK(kids.format == OTLP && !strcmp(kids.url, "https://otel.example/v1/logs") && kids.level == PERSONAL);
  CHECK(withLevel(kids, OFF).level == OFF && !withLevel(kids, OFF).url[0] && withLevel(on, 9).level == PERSONAL);
}

static telemetry::Queue& fresh(const char* text) {
  static telemetry::Queue* q = nullptr;
  delete q; q = new telemetry::Queue();   // 250 KB: never on the stack
  q->begin(nowUtc, "1.2.3");
  telemetry::Config c; CHECK(telemetry::parseConfig(text, c));
  for (int i = 0; i < 8; i++) { c.device[i] = (uint8_t)(i + 1); c.salt[i] = (uint8_t)(0x40 + i); }
  q->configure(c);
  return *q;
}

static void personal() {
  using telemetry::P;
  telemetry::Queue& q = fresh("posthog https://us.i.posthog.com/ phc_key");
  telemetry::install(&q);
  telemetry::emit("device_started", {P("reset", "power-on")});
  telemetry::slot()->player("00aa11bb22cc33dd");
  telemetry::emit("times_cards_answer", {P("fact", "7x8"), P("correct", 1L), P("ms", 2400L), P("note", "say \"hi\"\\")});
  CHECK(q.size() == 2);
  static char body[8192]; int taken = 0;
  const size_t n = q.batch(body, sizeof body, &taken);
  CHECK(n == strlen(body) && taken == 2);
  CHECK(has(body, "{\"api_key\":\"phc_key\",\"batch\":[{\"event\":\"device_started\",\"distinct_id\":\"0102030405060708\""));
  CHECK(has(body, "\"timestamp\":\"2026-11-16T08:30:00Z\",\"uuid\":\"01020304-0506-0708-0000-000000000000\""));
  CHECK(has(body, "\"uuid\":\"01020304-0506-0708-0000-000000000001\""));   // the next event: its own uuid
  CHECK(has(body, "\"$process_person_profile\":false,\"reset\":\"power-on\"}}"));   // the device's own event: no person
  CHECK(has(body, "\"distinct_id\":\"00aa11bb22cc33dd\""));                         // the kid's: their random id
  CHECK(has(body, "\"player\":\"00aa11bb22cc33dd\",\"$set\":{\"device\":\"0102030405060708\"},\"fact\":\"7x8\",\"correct\":1,\"ms\":2400,\"note\":\"say \\\"hi\\\"\\\\\"}}]}"));
  CHECK(has(body, "\"app_version\":\"1.2.3\""));
  char url[160], auth[120];
  q.endpoint(url, sizeof url); q.auth(auth, sizeof auth);
  CHECK(!strcmp(url, "https://us.i.posthog.com/batch/") && !auth[0]);
  char dev[telemetry::ID]; q.deviceId(dev);
  CHECK(!strcmp(dev, "0102030405060708"));   // what the menu shows is what the events carry
  // A small buffer takes the oldest that fit; drop() lets the next batch start after them.
  const size_t one = q.batch(body, 420, &taken);
  CHECK(taken == 1 && one < 420 && has(body, "device_started") && !has(body, "times_cards") && !strcmp(body + one - 2, "]}"));
  CHECK(q.batch(body, 60, &taken) == 0 && taken == 0);   // not even one fits
  q.drop(1);
  CHECK(q.batch(body, sizeof body, &taken) && taken == 1 && has(body, "times_cards_answer"));
  q.drop(5);
  CHECK(q.size() == 0 && q.batch(body, sizeof body, &taken) == 0);
  // book_finished's nine props all go out (the last three were cut off when an event held six)
  telemetry::emit("book_finished", {P("a", 1L), P("b", 2L), P("c", 3L), P("d", 4L), P("e", 5L), P("f", 6L), P("g", 7L), P("h", 8L), P("rating", 9L)});
  q.batch(body, sizeof body, &taken);
  CHECK(taken == 1 && has(body, "\"h\":8,\"rating\":9}"));
  q.drop(1);
  // a round in the one shape every game uses, with and without the game's own extra
  telemetry::roundFinished({"Rally", 2, "won", 61, 1, P("track", 3L)});
  telemetry::roundFinished({"Spooky", 0, "lost", 12, 2});
  q.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && has(body, "\"game\":\"Rally\",\"level\":2,\"result\":\"won\",\"secs\":61,\"score\":1,\"track\":3}"));
  CHECK(has(body, "\"game\":\"Spooky\",\"level\":0,\"result\":\"lost\",\"secs\":12,\"score\":2}"));
  q.drop(2);
  telemetry::Round first = {"Spooky", 0, "won", 30, 3};   // a teaching round says so; the others above do not
  first.teach = true;
  telemetry::roundFinished(first);
  q.batch(body, sizeof body, &taken);
  CHECK(taken == 1 && has(body, "\"score\":3,\"teach\":1}"));
  q.drop(1);
  telemetry::install(nullptr);
  telemetry::emit("game_opened");   // nothing installed: a no-op
  CHECK(q.size() == 0);
}

static void anonymous() {
  using telemetry::P;
  telemetry::Queue& q = fresh("posthog https://us.i.posthog.com phc_key anonymous");
  q.player("00aa11bb22cc33dd");
  q.playtest(true);
  const telemetry::Prop answer[] = {P("fact", "7x8")};
  q.record("times_cards_answer", answer, 1);   // details: never at this level
  q.record("player_selected", answer, 1);
  const telemetry::Prop closed[] = {P("game", "racing"), P("seconds", 300L), P("stars", 4L)};
  q.record("game_closed", closed, 3);
  g_utc += 40u * 86400u;   // December
  q.record("game_opened", closed, 1);
  CHECK(q.size() == 2);
  static char body[8192]; int taken = 0;
  q.batch(body, sizeof body, &taken);
  CHECK(!has(body, "playtest"));
  CHECK(taken == 2 && !has(body, "00aa11bb22cc33dd") && !has(body, "player") && !has(body, "stars") && has(body, "\"seconds\":300"));
  CHECK(!has(body, "0102030405060708"));   // never the device's own id
  const char* a = strstr(body, "\"distinct_id\":\"");
  const char* b = strstr(a + 1, "\"distinct_id\":\"");
  CHECK(a && b && strncmp(a, b, 32));      // a new month, a new id
  g_utc -= 40u * 86400u;
}

static void otlp() {
  using telemetry::P;
  telemetry::Queue& q = fresh("otlp https://otel.example/v1/logs tok");
  q.player("00aa11bb22cc33dd");
  const telemetry::Prop p[] = {P("game", "times-cards"), P("ms", 1500L)};
  q.record("game_opened", p, 2);
  static char body[8192]; int taken = 0;
  const size_t n = q.batch(body, sizeof body, &taken);
  CHECK(taken == 1 && n == strlen(body));
  CHECK(has(body, "{\"resourceLogs\":[{\"resource\":{\"attributes\":[{\"key\":\"service.name\",\"value\":{\"stringValue\":\"porthole\"}}"));
  CHECK(has(body, "\"timeUnixNano\":\"1794817800000000000\""));
  CHECK(has(body, "{\"key\":\"player.id\",\"value\":{\"stringValue\":\"00aa11bb22cc33dd\"}}"));
  CHECK(has(body, "{\"key\":\"ms\",\"value\":{\"intValue\":\"1500\"}}]}]}]}]}"));
  char url[160], auth[120];
  q.endpoint(url, sizeof url); q.auth(auth, sizeof auth);
  CHECK(!strcmp(url, "https://otel.example/v1/logs") && !strcmp(auth, "Bearer tok"));
}

static void queue() {
  using telemetry::P;
  telemetry::Queue& q = fresh("posthog https://h.example phc_k");
  const telemetry::Prop p[] = {P("i", 0L)};
  for (int i = 0; i < telemetry::Queue::CAP + 5; i++) { telemetry::Prop k = p[0]; k.num = i; q.record("e", &k, 1); }
  CHECK(q.size() == telemetry::Queue::CAP);   // full: the oldest went
  static char body[1 << 16]; int taken = 0;
  q.batch(body, sizeof body, &taken);
  CHECK(has(body, "\"i\":5}") && !has(body, "\"i\":4}"));
  telemetry::Config off; telemetry::parseConfig("off", off);
  q.configure(off);   // another level: nothing kept goes out under it
  CHECK(q.size() == 0 && !q.on() && q.batch(body, sizeof body, &taken) == 0);
  q.record("e", p, 1);
  CHECK(q.size() == 0);
  g_utc = 951782400u;   // 2000-02-29: the date math over a leap day
  telemetry::Queue& r = fresh("posthog https://h.example phc_k");
  r.record("e", p, 1);
  r.batch(body, sizeof body, &taken);
  CHECK(has(body, "\"timestamp\":\"2000-02-29T00:00:00Z\""));
  char id[telemetry::ID], other[telemetry::ID];
  r.playerId(0, "Sam", id); r.playerId(1, "Sam", other);
  CHECK(strlen(id) == 16 && strcmp(id, other) && !strstr(id, "Sam"));   // another profile slot: another kid
}


// A NOR flash in RAM: erase sets a sector to 0xFF, a write only clears bits (a write that would set one fails).
struct RamFlash final : telemetry::Flash {
  static constexpr uint32_t SIZE = 16 * SECTOR;
  uint8_t b[SIZE];
  int erases = 0;
  RamFlash() { memset(b, 0xff, sizeof b); }
  uint32_t shown = SIZE;   // the size the log is given: less than the flash it sits in (the coredump partition's half)
  uint32_t reach = 0;      // one past the highest byte the log read, wrote or erased
  uint32_t size() const override { return shown; }
  bool flaky = false, tried = false;   // flaky: every read fails once, then works when tried again
  uint32_t deadFrom = SIZE, deadTo = SIZE;   // reads in [deadFrom, deadTo) never work (flash it cannot read this boot)
  bool read(uint32_t at, void* out, size_t n) override {
    reached(at, n);
    if (flaky && (tried = !tried)) return false;
    if (at + n > SIZE || (at >= deadFrom && at < deadTo)) return false;
    memcpy(out, b + at, n); return true;
  }
  bool write(uint32_t at, const void* in, size_t n) override {
    reached(at, n);
    if (at + n > SIZE) return false;
    const uint8_t* v = (const uint8_t*)in;
    for (size_t i = 0; i < n; i++) { if ((b[at + i] & v[i]) != v[i]) return false; b[at + i] = v[i]; }
    return true;
  }
  void reached(uint32_t at, size_t n) { reach = at + (uint32_t)n > reach ? at + (uint32_t)n : reach; }
  bool erase(uint32_t at) override { reached(at, SECTOR); if (at % SECTOR || at >= SIZE) return false; memset(b + at, 0xff, SECTOR); erases++; return true; }
  bool blank() const { for (uint8_t x : b) if (x != 0xff) return false; return true; }
};

// A boot: a new queue (PSRAM starts empty), the same settings and the same flash.
static telemetry::Queue& boot(const char* text, RamFlash* f, uint32_t bootId) {
  static telemetry::Queue* q = nullptr;
  delete q; q = new telemetry::Queue();
  q->begin(nowUtc, "1.2.3", bootId);
  telemetry::Config c; CHECK(telemetry::parseConfig(text, c));
  for (int i = 0; i < 8; i++) { c.device[i] = (uint8_t)(i + 1); c.salt[i] = (uint8_t)(0x40 + i); }
  q->configure(c);
  q->restore(f);
  return *q;
}
static const char* const PH = "posthog https://h.example phc_k";

// A full event must keep both its last property and the source after a delayed send.
static void playtestSource() {
  using telemetry::P;
  static RamFlash f;
  auto& q = boot(PH, &f, 1);
  q.player("00aa11bb22cc33dd");
  const telemetry::Prop p[] = {P("a",1), P("b",2), P("c",3), P("d",4), P("e",5), P("f",6),
                               P("g",7), P("h",8), P("i",9), P("j",10), P("k",11), P("last",12)};
  q.playtest(true);
  q.record("island_visit", p, 12);
  q.playtest(false);
  q.record("game_opened", nullptr, 0);
  q.save();
  auto& r = boot(PH, &f, 2);
  char body[2048]; int taken = 0;
  r.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && has(body, "\"playtest\":1,\"$process_person_profile\":false") && has(body, "\"last\":12"));
  r.drop(1);
  r.batch(body, sizeof body, &taken);
  CHECK(taken == 1 && !has(body, "playtest") && has(body, "\"player\":\"00aa11bb22cc33dd\""));
  auto& otel = boot("otlp https://otel.example/v1/logs personal", &f, 3);
  otel.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && has(body, "\"key\":\"playtest\",\"value\":{\"intValue\":\"1\"}"));
}

// The meetup: played with no wifi, switched off, and sent from home the next day with the table's own times.
static void offline() {
  using telemetry::P;
  static RamFlash f;
  g_utc = 1794817800u;   // 2026-11-16T08:30:00Z
  telemetry::Queue& q = boot(PH, &f, 0x11112222u);
  q.player("00aa11bb22cc33dd");
  const telemetry::Prop p[] = {P("game", "racing"), P("secs", 61L), P("result", "won")};
  q.record("round_finished", p, 3);
  g_utc += 60;
  q.record("game_heartbeat", p, 1);
  q.save();
  static char before[8192], body[8192]; int taken = 0;
  q.batch(before, sizeof before, &taken);
  CHECK(taken == 2);
  g_utc += 86400;   // the next day, at home
  telemetry::Queue& r = boot(PH, &f, 0x33334444u);
  CHECK(r.size() == 2);
  r.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && !strcmp(body, before));   // the same events: times, uuids, kid, properties
  CHECK(has(body, "\"timestamp\":\"2026-11-16T08:30:00Z\"") && has(body, "\"timestamp\":\"2026-11-16T08:31:00Z\""));
  CHECK(has(body, "-1111-2222") && !has(body, "-3333-4444"));   // the uuid of the boot that played them
  // A new event after them: a newer count, never a uuid of the old ones.
  r.record("device_started", p, 0);
  r.batch(body, sizeof body, &taken);
  CHECK(taken == 3 && has(body, "-3333-444400000002\""));
  r.drop(1);   // the first one went out; then a power-off
  r.save();
  telemetry::Queue& s = boot(PH, &f, 5);
  CHECK(s.size() == 2);
  s.batch(body, sizeof body, &taken);
  CHECK(!has(body, "round_finished") && has(body, "game_heartbeat") && has(body, "device_started"));
  s.drop(2); s.save();
  CHECK(boot(PH, &f, 6).size() == 0);   // all sent: nothing again
}

// A power-off in the middle of a write: the records before it stay, and the board writes on in a new sector.
static void cutShort() {
  using telemetry::P;
  static RamFlash f;
  const telemetry::Prop p[] = {P("i", 0L)};
  telemetry::Queue& q = boot(PH, &f, 1);
  q.record("a", p, 1); q.save();
  static RamFlash was; memcpy(was.b, f.b, sizeof f.b);
  q.record("b", p, 1); q.save();
  for (uint32_t i = 0; i < sizeof f.b; i++) if (f.b[i] != was.b[i]) { f.b[i + 6] = 0xff; break; }   // b's record, cut
  telemetry::Queue& r = boot(PH, &f, 2);
  CHECK(r.size() == 1);
  r.record("c", p, 1); r.save();
  telemetry::Queue& s = boot(PH, &f, 3);
  static char body[8192]; int taken = 0;
  s.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && has(body, "\"event\":\"a\"") && has(body, "\"event\":\"c\""));
  // A crash's core dump over the log: nothing of it is taken for an event, and the log starts again.
  for (uint32_t i = 0; i < sizeof f.b; i++) f.b[i] = (uint8_t)(i * 7 + (i >> 9));
  telemetry::Queue& t = boot(PH, &f, 4);
  CHECK(t.size() == 0);
  t.record("d", p, 1); t.save();
  CHECK(boot(PH, &f, 5).size() == 1);
}

// A failed read of the log is not a bad record: tried again, every event and every 'sent' comes back. One that keeps
// failing skips the rest of its sector for that boot (nothing taken as sent), and a later boot reads it all.
static void readFails() {
  using telemetry::P;
  static RamFlash f;
  const telemetry::Prop p[] = {P("i", 0L)};
  telemetry::Queue& q = boot(PH, &f, 1);
  q.record("a", p, 1); q.record("b", p, 1); q.save();
  q.drop(1); q.save();   // a went out: its 'A' is on flash
  q.record("c", p, 1); q.save();
  static char body[8192]; int taken = 0;
  f.flaky = true;
  telemetry::Queue& r = boot(PH, &f, 2);
  f.flaky = false;
  r.batch(body, sizeof body, &taken);
  CHECK(taken == 2 && !has(body, "\"event\":\"a\"") && has(body, "\"event\":\"b\"") && has(body, "\"event\":\"c\""));
  // The sector cannot be read past b's record this boot: a and b come back, nothing is sent twice for good, and the
  // new event goes to a fresh sector, never into the part it could not read.
  f.deadTo = telemetry::Flash::SECTOR;
  for (uint32_t at = 12; f.deadFrom == RamFlash::SIZE; ) {   // a's 'A' record, after b's
    uint16_t len; memcpy(&len, f.b + at, 2);
    if (f.b[at + 4] == 'A') f.deadFrom = at;
    at += 4 + len;
  }
  telemetry::Queue& s = boot(PH, &f, 3);
  CHECK(s.size() == 2);   // a and b: its 'A' was not read, so a waits (sent again only if this boot sends it)
  s.record("d", p, 1); s.save();
  CHECK(f.b[telemetry::Flash::SECTOR] != 0xff);   // d opened the next sector
  s.drop(3); s.save();    // a, b and d went out: no 'A' this boot, it would cover c, which it never saw
  f.deadFrom = RamFlash::SIZE;
  telemetry::Queue& t = boot(PH, &f, 4);
  t.batch(body, sizeof body, &taken);
  CHECK(taken == 3 && !has(body, "\"event\":\"a\"") && has(body, "\"event\":\"b\"") && has(body, "\"event\":\"c\"") &&
        has(body, "\"event\":\"d\""));
  t.drop(2); t.save();   // b and c went out; d, numbered at the boot that could not read c, is not taken for one of them
  CHECK(boot(PH, &f, 5).size() == 1);
  // The newest sector's header unread: the log is left alone that boot (the ring would erase that sector next).
  f.deadFrom = telemetry::Flash::SECTOR; f.deadTo = f.deadFrom + 1;
  telemetry::Queue& u = boot(PH, &f, 6);
  u.record("e", p, 1); u.save();
  f.deadFrom = RamFlash::SIZE;
  telemetry::Queue& v = boot(PH, &f, 7);
  v.batch(body, sizeof body, &taken);
  CHECK(taken == 1 && has(body, "\"event\":\"d\""));   // d kept; e lived in RAM only
}

// Days offline: the log keeps the newest events it holds, in order; the oldest go first.
static void full() {
  using telemetry::P;
  static RamFlash f;
  telemetry::Queue& q = boot(PH, &f, 1);
  for (long i = 0; i < 3000; i++) {
    const telemetry::Prop p[] = {P("game", "racing"), P("i", i)};
    q.record("game_heartbeat", p, 2);
    if (i % 25 == 24) q.save();
  }
  q.save();
  telemetry::Queue& r = boot(PH, &f, 2);
  CHECK(r.size() > 900 && r.size() <= telemetry::Queue::CAP);   // short events: about 70 a sector
  static char body[1 << 20]; int taken = 0;
  r.batch(body, sizeof body, &taken);
  CHECK(taken == r.size() && has(body, "\"i\":2999}"));
  char want[32]; snprintf(want, sizeof want, "\"i\":%d}", 3000 - r.size());
  const char* first = strstr(body, "\"i\":");
  CHECK(first && !strncmp(first, want, strlen(want)));   // the newest, with none missing
}

// Usage stats Off keeps nothing, in RAM or in flash; another level never sends what the last one kept.
static void optOut() {
  using telemetry::P;
  static RamFlash f;
  const telemetry::Prop p[] = {P("game", "racing")};
  telemetry::Queue& q = boot(PH, &f, 1);
  q.record("game_opened", p, 1); q.save();
  CHECK(!f.blank());
  telemetry::Queue& a = boot("posthog https://h.example phc_k anonymous", &f, 2);
  CHECK(a.size() == 0);   // kept under personal: never sent under anonymous
  a.save();   // the anonymous boot wipes the personal log
  telemetry::Queue& b = boot(PH, &f, 3);
  CHECK(b.size() == 0);   // nothing of before comes back under personal either
  b.record("game_opened", p, 1); b.save();
  telemetry::Config off; telemetry::parseConfig("off", off);
  b.configure(off); b.save();
  CHECK(b.size() == 0 && f.blank());
  b.record("game_opened", p, 1); b.save();
  CHECK(f.blank());
  // Off at boot with a log from before (switched off and unplugged before it was wiped): wiped at the first save.
  telemetry::Queue& c = boot(PH, &f, 4);
  c.record("game_opened", p, 1); c.save();
  telemetry::Queue& d = boot("off", &f, 5);
  CHECK(d.size() == 0);
  d.save();
  CHECK(f.blank());
  const int erased = f.erases;
  boot("off", &f, 6).save();
  CHECK(f.erases == erased);   // a blank log is not erased again
  // Turned on again from the menu: what is played right after it is kept, past the wipe of the old level's log.
  telemetry::Queue& e = boot("off", &f, 7);
  telemetry::Config on; telemetry::parseConfig(PH, on);
  e.configure(on);
  e.record("game_opened", p, 1); e.save();
  CHECK(boot(PH, &f, 8).size() == 1);
}

// Switched on and off on a car ride: each boot writes on where the last one stopped, so the ring keeps every boot's.
// The log in the coredump partition's lower half (firmware/net.cpp): whatever it holds from the whole-partition log of
// before, and however often its ring goes round, it never reads, writes or erases the upper half, nvs2's.
static void lowerHalf() {
  using telemetry::P;
  static RamFlash f;
  const telemetry::Prop p[] = {P("game", "racing"), P("secs", 61L)};
  telemetry::Queue& old = boot(PH, &f, 1);   // the old firmware: the log had all sixteen sectors
  for (int i = 0; i < 1500; i++) { old.record("game_heartbeat", p, 2); old.save(); old.drop(1); }
  CHECK(f.b[RamFlash::SIZE - telemetry::Flash::SECTOR] != 0xff);   // it went round into the upper half
  f.shown = RamFlash::SIZE / 2;
  memset(f.b + f.shown, 0x5a, RamFlash::SIZE - f.shown);   // nvs2 there now
  f.reach = 0;
  for (uint32_t b = 2; b < 6; b++) {
    telemetry::Queue& q = boot(PH, &f, b);
    for (int i = 0; i < 800; i++) { q.record("game_heartbeat", p, 2); q.save(); if (i % 3) q.drop(1); }
  }
  telemetry::Queue& q = boot(PH, &f, 6);
  CHECK(q.size() > 0);
  telemetry::Config off; telemetry::parseConfig("off", off);
  q.configure(off); q.save();   // Off wipes the log: its half only
  CHECK(f.reach <= f.shown);
  bool upperKept = true, lowerBlank = true;
  for (uint32_t i = 0; i < RamFlash::SIZE; i++) (i < f.shown ? lowerBlank : upperKept) &= f.b[i] == (i < f.shown ? 0xff : 0x5a);
  CHECK(upperKept && lowerBlank);
}

static void manyBoots() {
  using telemetry::P;
  static RamFlash f;
  const telemetry::Prop p[] = {P("game", "racing")};
  for (uint32_t i = 0; i < 40; i++) {
    telemetry::Queue& q = boot(PH, &f, i);
    CHECK(q.size() == (int)i);
    q.record("device_started", p, 1); q.save();
  }
  CHECK(f.erases == 1);   // all forty in the first sector
}

// The board id: SHA-256 of a tag and the chip's unique id (the MAC when that is blank), the same every time.
static void boardIds() {
  uint8_t unique[16], other[16], blank[16] = {0}, out[8], again[8];
  const uint8_t mac[6] = {0x28, 0x84, 0x85, 0x11, 0x22, 0x33};
  for (int i = 0; i < 16; i++) { unique[i] = (uint8_t)(i + 1); other[i] = 1; }
  other[15] = 2;
  char hex[telemetry::ID];
  auto text = [&](const uint8_t id[8]) { for (int i = 0; i < 8; i++) snprintf(hex + 2 * i, 3, "%02x", id[i]); return hex; };
  telemetry::boardId(unique, mac, out); telemetry::boardId(unique, mac, again);
  CHECK(!strcmp(text(out), "e2e289eb7c898f4b") && !memcmp(out, again, 8));   // hashlib.sha256(b"porthole-board-v1" + id)
  telemetry::boardId(other, mac, out); CHECK(!strcmp(text(out), "3df32c41acb50b46"));
  telemetry::boardId(blank, mac, out); CHECK(!strcmp(text(out), "a98ec7454366df6f"));   // blank unique id: the MAC
  CHECK(sizeof(telemetry::Config) == 216 && offsetof(telemetry::Config, device) == 196);   // the stored layout
}

int main() {
  boardIds();
  settings();
  menuSwitches();
  personal();
  anonymous();
  otlp();
  queue();
  playtestSource();
  offline();
  cutShort();
  readFails();
  full();
  optOut();
  manyBoots();
  lowerHalf();
  printf("test_telemetry: %d checks passed\n", checks);
  return 0;
}
