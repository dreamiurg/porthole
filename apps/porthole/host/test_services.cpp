// The services table (os/api/services.h): every entry reaches the service installed, with what it was given, and is safe
// where a board has none.
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include "air.h"
#include "lan.h"
#include "lines.h"
#include "api/services.h"
#include "api/svc.h"
#include "fastmem.h"
#include "host/spool_tags.h"
#include "telemetry_queue.h"
#include "trace.h"

static const pt_services& api = *pt_services_table();
static uint32_t utcNow() { return 1790000000u; }

static void nothingInstalled() {
  static pt_sky sky;
  char addr[8] = "x";
  double lat = 1, lon = 2;
  uint32_t from = 7;
  api.emit("x", nullptr, 0);
  assert(api.personal_period() == 0);
  api.radio_start(); api.radio_send("a", 1, 0); api.radio_stop();
  assert(!api.radio_present() && api.radio_state() == lan::S_OFF && !api.radio_self() && !api.radio_recv(addr, 8, &from) && !api.radio_rssi());
  memset(&sky, 0xFF, sizeof sky);
  api.air_start(20); api.air_read(&sky); api.air_stop();
  assert(sky.state == air::S_OFF && sky.n == 0 && !api.air_spot(&lat, &lon) && lat == 1 && lon == 2);
  svc::Radio air;
  assert(!air.of(&api));
}
static void noScanner() {
  char addr[8] = "x";
  pt_spool s{};
  api.spools_open(0); api.spools_update(0, 0); api.spools_close();
  assert(!api.spools_present() && api.spools_status() == spool::S_READY && !api.spools_replaced() && !api.spools_again() && !api.spools_has_salt());
  assert(api.spools_count() == 0 && api.spools_newest() == -1 && !api.spools_at(0, &s) && api.spools_lan(addr, 8) == spool::LAN_OFF && !addr[0]);
}

static telemetry::Event g_last;
static void lastIs(const telemetry::Event& want) {
  assert(!strcmp(g_last.name, want.name) && g_last.n == want.n);
  for (int i = 0; i < want.n; i++)
    assert(!strcmp(g_last.p[i].key, want.p[i].key) && g_last.p[i].num == want.p[i].num && !strcmp(g_last.p[i].str, want.p[i].str));
}
static void sameRound(const pt_round& c, const telemetry::Round& cpp) {   // the table's round is telemetry's own
  telemetry::roundFinished(cpp);
  const telemetry::Event want = g_last;
  api.round_finished(&c);
  lastIs(want);
  telemetry::roundFinished(&api, cpp);   // as a game sends it
  lastIs(want);
}
static void telemetryEntries() {
  static telemetry::Queue q;
  q.begin(utcNow, "test");
  q.configure(telemetry::withLevel(telemetry::Config{}, telemetry::PERSONAL));
  telemetry::install(&q);
  telemetry::onTaken = [](const telemetry::Event& e) { g_last = e; };
  const pt_prop props[] = {{"track", "snow", 0}, {"lap", nullptr, 3}};
  api.emit("race", props, 2);
  assert(!strcmp(g_last.name, "race") && g_last.n == 2 && g_last.p[0].text && !strcmp(g_last.p[0].str, "snow") && !g_last.p[1].text && g_last.p[1].num == 3);
  pt_prop many[telemetry::MAX_PROPS + 3];
  for (pt_prop& p : many) p = {"k", nullptr, 1};
  api.emit("many", many, telemetry::MAX_PROPS + 3);
  assert(g_last.n == telemetry::MAX_PROPS);
  assert(api.personal_period() && api.personal_period() == telemetry::personalPeriod());

  using telemetry::P;
  const uint32_t before = telemetry::roundsEnded();
  sameRound({"rally", "won", 2, 61, 1, nullptr, 0, 0, 0}, {"rally", 2, "won", 61, 1});
  assert(telemetry::roundsEnded() == before + 3);
  const telemetry::Prop more[] = {P("track", "snow"), P("lap", 3L)};
  telemetry::Round full = {"rally", 2, "done", 61, 1};
  full.pause = false; full.more = more; full.nMore = 2; full.teach = true;
  sameRound({"rally", "done", 2, 61, 1, props, 2, 1, 1}, full);
  full.extra = P("bumps", 4L);   // a game's extra comes before more
  const pt_prop three[] = {{"bumps", nullptr, 4}, props[0], props[1]};
  sameRound({"rally", "done", 2, 61, 1, three, 3, 1, 1}, full);
  telemetry::emit(&api, "race", {P("track", "snow"), P("lap", 3L)});
  assert(!strcmp(g_last.name, "race") && g_last.n == 2 && !strcmp(g_last.p[0].str, "snow") && g_last.p[1].num == 3);
  g_last = {};
  telemetry::emit(nullptr, "race");   // a game not entered yet has no services: nothing is sent
  telemetry::roundFinished(nullptr, full);
  assert(!g_last.name);
  assert(telemetry::roundsEnded() == before + 3);   // no_pause: no break may follow
  telemetry::onTaken = nullptr;
  telemetry::install(nullptr);
}

struct FakeRadio final : lan::Radio {
  bool on = false; char sent[8] = ""; uint32_t to = 0;
  void start() override { on = true; }
  void stop() override { on = false; }
  lan::State state() override { return on ? lan::S_READY : lan::S_JOINING; }
  uint32_t self() override { return 42; }
  void send(const void* d, size_t n, uint32_t t) override { memcpy(sent, d, n); to = t; }
  size_t recv(void* b, size_t cap, uint32_t* from) override { *from = 9; memcpy(b, "hey", 3); return cap < 3 ? 0 : 3; }
  int8_t rssi() override { return -60; }
};
static void radioEntries() {
  static FakeRadio r;
  lan::setRadio(&r);
  char buf[8] = ""; uint32_t from = 0;
  assert(api.radio_present() && api.radio_state() == lan::S_JOINING);
  api.radio_start();
  assert(r.on && api.radio_state() == lan::S_READY && api.radio_self() == 42 && api.radio_rssi() == -60);
  api.radio_send("hi", 2, 5);
  assert(!strcmp(r.sent, "hi") && r.to == 5);
  assert(api.radio_recv(buf, sizeof buf, &from) == 3 && !strcmp(buf, "hey") && from == 9);
  api.radio_stop();
  assert(!r.on);
  svc::Radio air;
  lan::Radio& a = *air.of(&api);   // the same radio, as party.h takes it
  a.start();
  assert(r.on && a.state() == lan::S_READY && a.self() == 42 && a.rssi() == -60);
  a.send("yo", 2, 6);
  assert(!strcmp(r.sent, "yo") && r.to == 6 && a.recv(buf, sizeof buf, &from) == 3);
  a.stop();
  assert(!r.on);
  lan::setRadio(nullptr);
}

struct FakeFeed final : air::Feed {
  float km = 0;
  void start(float r) override { km = r; }
  void stop() override { km = 0; }
  void read(air::Snapshot& o) override {
    o.state = air::S_LIVE; o.gen = 4; o.n = air::MAX_PLANES;
    o.planes[air::MAX_PLANES - 1] = {1.5f, -2.5f, 90, 420, air::NO_ALT, "ASA123", "SEA-SFO", air::K_MILITARY};
  }
  bool spot(double* a, double* b) override { *a = 47.5; *b = -122.5; return true; }
};
static void airEntries() {
  static FakeFeed f;
  static pt_sky sky;
  air::setFeed(&f);
  double lat = 0, lon = 0;
  api.air_start(30);
  assert(f.km == 30.0f);
  api.air_read(&sky);
  const pt_plane& p = sky.planes[PT_MAX_PLANES - 1];
  assert(sky.state == air::S_LIVE && sky.gen == 4 && sky.n == PT_MAX_PLANES);
  assert(p.east_km == 1.5f && p.north_km == -2.5f && p.track_deg == 90.0f && p.knots == 420 && p.alt_ft == air::NO_ALT);
  assert(!strcmp(p.call, "ASA123") && !strcmp(p.route, "SEA-SFO") && p.kind == air::K_MILITARY);
  assert(api.air_spot(&lat, &lon) && lat == 47.5 && lon == -122.5);
  api.air_stop();
  assert(f.km == 0.0f);
  air::setFeed(nullptr);
}

static void linesEntries() {
  static const char* const WORDS[] = {"a", "bird", "i", "see"};
  pt_ask a{};
  a.start = "I see"; a.seed = 3;
  assert(api.lines_state() == lines::IDLE && api.lines_ask(&a));
  assert(api.lines_state() == lines::READY);   // the host writes a line inside ask()
  char line[256];
  snprintf(line, sizeof line, "%s", api.lines_line());
  assert(line[0]);
  lines::Ask same; same.start = "I see"; same.seed = 3;
  assert(lines::ask(same) && !strcmp(lines::line(), line));   // max_tokens 0 is the usual length
  a.words = WORDS; a.n_words = 4; a.max_tokens = 6;
  same.words = WORDS; same.nWords = 4; same.maxTokens = 6;
  assert(api.lines_ask(&a));
  snprintf(line, sizeof line, "%s", api.lines_line());
  assert(lines::ask(same) && !strcmp(lines::line(), line));
  api.lines_cancel();
  assert(api.lines_state() == lines::IDLE && !api.lines_line()[0]);
  api.lines_stop();
}

static void spoolEntries() {
  static spooltags::FakeReader reader; static spooltags::MemFlash flash; static spooltags::FakeServer server; static spool::Log log; static spool::Scanner st;
  spool::Spool one{};
  one.uidLen = 4; one.uid[0] = 0xAB; one.weight = 1000; one.state = spool::OK; one.tray[0] = 1;
  memcpy(one.type, "PLA Basic", 9);
  const uint8_t salt[bambu::SALT] = {1};
  assert(log.save(flash, log.add(one)) && flash.save(spool::KEY_NS, "k", salt, sizeof salt));
  st.attach(&reader, &flash, &server); st.load();
  spool::setScanner(&st);
  char addr[24] = "";
  pt_spool s{};
  api.spools_open(100); api.spools_update(200, 1790000000u);
  assert(api.spools_present() && api.spools_has_salt() && api.spools_count() == 1 && api.spools_newest() == 0);
  assert(api.spools_at(0, &s) && s.uid[0] == 0xAB && s.uid_len == 4 && s.weight == 1000 && s.state == spool::OK && !strcmp(s.type, "PLA Basic"));
  assert(!api.spools_at(1, &s) && !api.spools_at(-1, &s));
  assert(api.spools_status() == st.status() && !api.spools_replaced() && !api.spools_again());
  assert(api.spools_lan(addr, sizeof addr) == spool::LAN_SERVING && !strcmp(addr, "porthole.local"));
  api.spools_close();
  assert(!server.on);
  spool::setScanner(nullptr);
}

static void memoryEntries() {
  static void* block;
  static int owner;
  block = api.mem_take(64, [](void* o) { assert(o == &owner); api.mem_give(block); block = nullptr; }, &owner);
  assert(block && api.mem_spare(64) && !api.mem_take(64, nullptr, nullptr));   // one loan at a time
  fastmem::setDark(true);
  assert(!block && !api.mem_take(64, nullptr, nullptr));   // dark: called home, nothing lent
  fastmem::setDark(false);
  void* again = api.mem_take(64, nullptr, nullptr);
  assert(again);
  api.mem_give(again);
}

static char g_traced[16];
static void traceEntries() {
  trace::sink() = [](const char* s) { snprintf(g_traced, sizeof g_traced, "%s", s); };
  assert(!api.trace_on());
  api.trace_set(1);
  assert(api.trace_on() && trace::on());
  api.trace_line("TT 1");
  assert(!strcmp(g_traced, "TT 1"));
  api.trace_set(0);
  assert(!trace::on());
  trace::sink() = nullptr;
}

int main() {
  assert(api.abi == PT_API && api.size == sizeof(pt_services));
  // Every entry is there: past abi and size the table is nothing but function pointers.
  void (*entry[(sizeof api - offsetof(pt_services, emit)) / sizeof(void (*)())])();
  memcpy(entry, (const char*)&api + offsetof(pt_services, emit), sizeof entry);
  for (auto f : entry) assert(f);
  nothingInstalled();
  noScanner();
  telemetryEntries();
  radioEntries();
  airEntries();
  linesEntries();
  spoolEntries();
  memoryEntries();
  traceEntries();
  printf("test_services: %d entries reach their service\n", (int)(sizeof entry / sizeof entry[0]));
  return 0;
}
