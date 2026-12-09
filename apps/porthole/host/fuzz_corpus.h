// The seed corpus (test_fuzz --corpus): real bytes from the code that writes them, one file each under
// host/fuzz/<target>/seed-*. Rewritten whole on purpose only (a seed's bytes change when a save layout grows);
// crash-* files are regressions and stay. Included once, by host/test_fuzz.cpp, after its file helpers.
#pragma once
#include <sys/stat.h>
#include "host/fixtures/kingdom_save_v1.h"
#include "host/fixtures/times_cards_save_v3.h"

namespace {
struct Seeds {
  std::string dir;
  int n = 0;
  explicit Seeds(const char* root, const char* target) : dir(std::string(root) + "/" + target) {
    mkdir(root, 0755); mkdir(dir.c_str(), 0755);
    if (DIR* d = opendir(dir.c_str())) {   // the old seeds go; the crashes stay
      while (const dirent* e = readdir(d)) if (!strncmp(e->d_name, "seed-", 5)) unlink((dir + "/" + e->d_name).c_str());
      closedir(d);
    }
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

// A save the game wrote: from its own header where random play would not make one, else from a minute of play.
template <typename T, typename Seal> Bytes sealed(T s, Seal seal) { seal(s); return Bytes((uint8_t*)&s, (uint8_t*)&s + sizeof s); }
Bytes made(App* a) {
  const char* ns = a->store();
  if (!strcmp(ns, "crago")) { Save s; pet::adopt(s, 1790000000u - 86400 * 40, "Sam", "Rex"); return sealed(s, pet::seal); }
  if (!strcmp(ns, biscuit::STORE)) return sealed(biscuit::create(1790000000u - 86400), biscuit::seal);
  if (!strcmp(ns, marble::STORE)) return sealed(marble::Save{}, marble::seal);
  if (!strcmp(ns, fc::STORE)) return sealed(fc::Save{}, fc::seal);
  if (!strcmp(ns, "radar")) return sealed(radar::Save{}, radar::seal);
  if (!strcmp(ns, "racing")) return sealed(racing::Save{}, racing::seal);
  if (!strcmp(ns, "toytown")) return sealed(toytown::fresh(), toytown::seal);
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
void saveSeeds(Seeds& s) {
  for (int i = 0; i < N_APPS; i++) {
    Bytes b = made(APPS[i]);
    if (b.empty()) continue;   // a game that saves nothing
    b.insert(b.begin(), (uint8_t)i);
    s.add(b);
  }
  Bytes k(KINGDOM_SAVE_V1, KINGDOM_SAVE_V1 + sizeof KINGDOM_SAVE_V1), c(TIMES_CARDS_SAVE_V3, TIMES_CARDS_SAVE_V3 + sizeof TIMES_CARDS_SAVE_V3);
  for (int i = 0; i < N_APPS; i++) {
    if (!strcmp(APPS[i]->store(), "kingdom")) { k.insert(k.begin(), (uint8_t)(0x80 | i)); s.add(k); }
    if (!strcmp(APPS[i]->store(), cards::STORE)) { c.insert(c.begin(), (uint8_t)(0x80 | i)); s.add(c); }
  }
}

// The NVS of a board in use: two kids, a grown-up's settings, a game played; as records of the keys the target knows.
Bytes records(const fuzz::Store& st) {
  Bytes b;
  for (const auto& e : st.e)
    for (int k = 0; k < fuzz::N_KEYS; k++) {
      if (e.ns != fuzz::KEYS[k].ns || e.key != fuzz::KEYS[k].key) continue;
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
  sh.createProfile("Zoe", 9, "");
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

void writeCorpus(const char* root) {
  Seeds party(root, "party"), rally(root, "rally"), saves(root, "saves"), shell(root, "shell"), log(root, "telemetry_log");
  for (Seeds* s : {&party, &rally}) { s->add(Bytes{}); s->add(random(1, 64)); s->add(random(2, 600)); }
  saveSeeds(saves);
  shellSeeds(shell);
  logSeeds(log);
  smallSeeds(root);
  printf("test_fuzz: corpus written under %s\n", root);
}
}  // namespace
