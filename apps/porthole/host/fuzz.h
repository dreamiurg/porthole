// Every byte a board takes from the air, its flash, the SD card or the network, fed to the code that reads it: one
// target per parser, each a function of a byte string. Two drivers run the same targets: host/test_fuzz.cpp (any
// compiler, `make test`) replays the committed corpus in host/fuzz/<target>/ and mutates it from a seed, and
// host/fuzz_main.cpp is the libFuzzer entry (clang, `make fuzz`), coverage-guided, for the Chaos workflow. A target fails
// by crashing, by a sanitizer's report or by a CHECK; a hang is libFuzzer's -timeout. Test-only, host-only.
//
// What the bytes mean, target by target:
//   party, rally,     the air: not frames but a tamper stream. Real boards play a scripted session; every frame one
//   tangle, dawn      of them receives takes the stream's next byte, which passes it, flips bytes, cuts it short,
//                     overwrites or grows it, or says it came from another board (Tamper). An empty input is clean air.
//   saves             first byte: the game (APPS order; top bit: reseal), the rest the blob every profile slot holds
//   island_pack       Island's art pack on the SD card. First byte's bit 0 clear: the rest is the file. Set: [two cards]
//                     [their index entries][picture data], built into a file with a right header (IslandPack). Bit 1
//                     cuts it short; bit 2 takes the touch map and the motion raw from the input's tail, since a
//                     changed byte in a deflate stream only meets its checksum.
//                     A download's bytes are only counted and hashed: test_island_install has those
//   shell             the NVS the shell boots from: records of [key (fuzz::key), top bit: reseal][length lo][hi][bytes]
//   telemetry_log     the flash log's first bytes (the rest erased), restored by telemetry::Queue::restore
//   telemetry_txt     the SD card's /porthole/telemetry.txt (the firmware reads 511 bytes of it)
//   version           the update server's version text (shell::parseVersion, shell::newer)
//   ipapi             ipapi.co/timezone/'s body (timezones::detectedZone)
//   tz, rtc_clock     "sys"/"tz" and "sys"/"rtc_clock" as the firmware loads them (timezones::validSettings, recoverRtc),
//                     a byte after the blob whose low bit reseals it, and (rtc_clock) the RTC's raw reading
//   batcal            "sys"/"batcal" and "sys"/"batpct", then raw battery readings (battery::Calibration, Gauge)
//   radar             adsb.fi's and adsbdb.com's answers (firmware/radar_planes.h), the same bytes as both
//   place             Nominatim's answer (firmware/lookup_answers.h)
// Board-only, so the host cannot build it: firmware/net.cpp's wifi.txt read (Arduino String).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <cmath>
#include <filesystem>
#include <iterator>
#include <memory>
#include <string>
#include <vector>
#include "games/apps.h"
#include "battery.h"
#include "crc32.h"
#include "firmware/lookup_answers.h"
#include "firmware/radar_planes.h"
#include "gfx565.h"
#include "host/board_svc.h"
#include "host/chaos.h"
#include "party.h"
#include "telemetry_queue.h"
#include "timezone.h"

namespace fuzz {

// Every blob the board keeps ends in a crc32 of all the bytes before it (os/api/save.h and the "sys" keys alike), so a
// random byte would only ever meet the crc check. Where the input says so, the harness puts the crc right first, as
// another firmware or a bad field would look: the loader itself has to refuse what makes no sense.
inline void reseal(uint8_t* b, size_t n) {
  if (n < 4) return;
  const uint32_t c = os::crc32(b, n - 4);
  memcpy(b + n - 4, &c, 4);
}

// The input, read a byte at a time; past its end every read is 0 (pass the frame, no change).
struct Feed {
  const uint8_t* d; size_t n, at = 0;
  Feed(const uint8_t* data, size_t len) : d(data), n(len) {}
  uint8_t byte() { return at < n ? d[at++] : 0; }
};

// The addresses a frame can claim: the boards of the scripted session, a stranger, nobody.
constexpr uint32_t ADDRS[] = {11, 22, 33, 44, 0xF0000001u, 0};
constexpr int N_ADDRS = (int)std::size(ADDRS);

// A board's radio as the stream treats it: what it receives is tampered with, what it sends goes out as is.
struct Tamper final : lan::Radio {
  lan::Radio* in; Feed* feed;
  Tamper(lan::Radio* r, Feed* f) : in(r), feed(f) {}
  int8_t rssi() override { return in->rssi(); }
  void start() override { in->start(); }
  void stop() override { in->stop(); }
  lan::State state() override { return in->state(); }
  uint32_t self() override { return in->self(); }
  void send(const void* d, size_t len, uint32_t to) override { in->send(d, len, to); }
  size_t recv(void* buf, size_t cap, uint32_t* from) override {
    const size_t n = in->recv(buf, cap, from);
    return n ? tamper((uint8_t*)buf, n, cap, from) : 0;
  }
  size_t tamper(uint8_t* b, size_t n, size_t cap, uint32_t* from) {
    const uint8_t op = feed->byte();
    switch (op >> 5) {
      case 4: for (int k = (op & 7) + 1; k; k--) { const size_t at = feed->byte() % n; b[at] ^= feed->byte(); } return n;
      case 5: return feed->byte() % (n + 1);   // cut short, to nothing at most (recv's 0 is "none waiting")
      case 6: {                                // overwritten from the stream, and longer if it runs past the end
        size_t at = feed->byte() % n;
        for (int k = feed->byte(); k && at < cap; k--) b[at++] = feed->byte();
        return at > n ? at : n;
      }
      case 7: *from = ADDRS[(op & 31) % N_ADDRS]; return n;   // someone else's (a stranger, a member, itself)
      default: return n;
    }
  }
};

// --- party: three boards in a lobby, all tap in, lock, send payloads; one leaves. ---------------------------------
inline void saneParty(const party::Party& p, uint32_t ms) {
  assert(p.count() >= 0 && p.count() <= party::MAX);
  if (p.locked()) assert(p.selfIndex() >= 0 && p.selfIndex() < p.count());
  for (int i = 0; i < p.count(); i++) assert(memchr(p.member(i).name, 0, 12) && p.member(i).len <= party::PAYLOAD);
  const party::Peer* near[party::NEAR];
  const int k = p.nearby(ms, near, party::NEAR);
  assert(k >= 0 && k <= party::NEAR);
  for (int i = 0; i < k; i++) assert(memchr(near[i]->name, 0, 12));
  (void)p.left(); (void)p.host(); (void)p.msLeft(ms);
}
inline void party(const uint8_t* d, size_t n) {
  constexpr int B = 3;
  Feed feed(d, n);
  chaos::Bus bus;
  std::vector<std::unique_ptr<chaos::Port>> port;
  std::vector<std::unique_ptr<Tamper>> radio;
  static party::Party p[B];
  const char* const names[B] = {"Sam", "Oki", "Kai"};
  for (int i = 0; i < B; i++) {
    port.push_back(std::make_unique<chaos::Port>(&bus, ADDRS[i]));
    bus.ports.push_back(port.back().get());
    radio.push_back(std::make_unique<Tamper>(port.back().get(), &feed));
    radio.back()->start();
    p[i].begin(radio.back().get(), 7);
    p[i].setMe(names[i], (uint8_t)i);
    p[i].open(true);
  }
  uint8_t payload[party::PAYLOAD];
  for (uint32_t ms = 10; ms <= 9000; ms += 10) {
    for (int i = 0; i < B; i++) {
      if (ms == 200 + 300u * i) p[i].tap();
      if (ms == 7000 && i == 2) p[i].leave();
      memset(payload, (int)(ms / 10 + i), sizeof payload);
      p[i].setPayload(payload, 1 + 60 * i);
      p[i].tick(ms);
      saneParty(p[i], ms);
    }
  }
  // Clean air (no input) must reach the states the fuzzing is for, or a harness that drifted would test the lobby only.
  if (!n) assert(p[0].locked() && p[0].count() == B && p[0].left() == B - 1 && p[0].member(1).gen > 50);
}

// --- rally: two kids race together from the track cards to the finish, both boards in the tampered air. ------------
struct Racer {
  chaos::Port port;
  Tamper radio;
  BoardSvc own{&radio};
  racing::Game g;
  InputTracker tracker;
  Profile who;
  uint32_t ms = 1000, wallet = 0;
  Racer(chaos::Bus& bus, Feed& feed, int i) : port(&bus, ADDRS[i]), radio(&port, &feed), who{(uint8_t)i, {}, (uint8_t)i, 8, 0} {
    static uint8_t px[2][20 * 20];
    static const gfx::Sprite avatars[2] = {{20, 20, px[0]}, {20, 20, px[1]}};
    snprintf(who.name, sizeof who.name, "%s", i ? "Oki" : "Sam");
    bus.ports.push_back(&port);
    static const racing::Save raced = [] { racing::Save v{}; v.finishes = 1; racing::seal(v); return v; }();
    static const SaveSlot slot{&raced, sizeof raced};   // raced before: Rally opens on the track cards
    AppEnter e{&who, &who, &slot, 1, 1000000, ms, false, &wallet, avatars, 2};
    e.svc = own.svc();
    g.enter(e);
  }
  void frame(bool down, const ui::Box& b, bool draw) {
    static std::vector<uint16_t> fb(480 * 480);
    ms += 40;
    Input in = tracker.step(down, b.x + b.w / 2, b.y + b.h / 2, ms);
    in.gx = 0; in.gy = 1000; in.gz = 0;   // held upright, like a wheel
    g.update(1000000 + ms / 1000, ms, in);
    (void)g.duo();
    if (draw) { gfx565::target(fb.data()); g.render(); }
  }
};
inline void rally(const uint8_t* d, size_t n) {
  Feed feed(d, n);
  chaos::Bus bus;
  std::unique_ptr<Racer> r[2] = {std::make_unique<Racer>(bus, feed, 0), std::make_unique<Racer>(bus, feed, 1)};
  // Who presses what, and when (frames of 40 ms): Race! on the cards; held like a wheel, the ring page starts the race.
  struct Press { int frame, kid; ui::Box box; };
  const Press presses[] = {{20, 0, racing::paint::TOGETHER}, {32, 1, racing::paint::TOGETHER}};
  bool raced = false;
  for (int f = 0; f < 520; f++)
    for (int k = 0; k < 2; k++) {
      bool down = false; ui::Box box = racing::paint::TOGETHER;
      for (const Press& p : presses) if (p.kid == k && (f == p.frame || f == p.frame + 1)) { down = true; box = p.box; }
      r[k]->frame(down, box, f % 40 == 20 * k);   // a frame drawn now and then: the rest of the time goes to the air
      raced |= k == 1 && r[1]->g.screen() == racing::Game::Screen::Race && r[1]->g.duo().on;
    }
  for (auto& x : r) x->g.leave();
  if (!n) assert(raced);   // clean air reaches the race together (see party)
}

// --- tangle: two boards from TOGETHER on the title through the lobby and the lock into a match, in the tampered air. -
// A kid who has finished a match: the title, not the how-to card.
struct TangleLearned final : Teach { bool due() const override { return false; } void done() override {} };
inline TangleLearned learned;
struct Tangler {
  chaos::Port port;
  Tamper radio;
  BoardSvc own{&radio};
  tangle::Game g;
  InputTracker tracker;
  Profile who;
  uint32_t ms = 1000;
  Tangler(chaos::Bus& bus, Feed& feed, int i) : port(&bus, ADDRS[i]), radio(&port, &feed), who{(uint8_t)i, {}, (uint8_t)i, 18, 0} {
    snprintf(who.name, sizeof who.name, "%s", i ? "Oki" : "Sam");
    bus.ports.push_back(&port);
    AppEnter e{&who, &who, nullptr, 1, 1790000000u, ms, false};
    e.teach = &learned;   // the title, not the how-to card: TOGETHER is on it
    e.svc = own.svc();
    g.enter(e);
  }
  void frame(bool down, const ui::Box& b, bool draw) {
    static std::vector<uint16_t> fb(480 * 480);
    ms += 40;
    Input in = tracker.step(down, b.x + b.w / 2, b.y + b.h / 2, ms);
    in.gx = 0; in.gy = 1000; in.gz = 0;   // held upright, like a wheel
    g.update(1790000000u + ms / 1000, ms, in);
    if (draw) { gfx565::target(fb.data()); g.render(); }
  }
};
inline void tangleTogether(const uint8_t* d, size_t n) {
  Feed feed(d, n);
  chaos::Bus bus;
  std::unique_ptr<Tangler> b[2] = {std::make_unique<Tangler>(bus, feed, 0), std::make_unique<Tangler>(bus, feed, 1)};
  bool played = false;
  for (int f = 0; f < 600; f++)
    for (int k = 0; k < 2; k++) {
      const bool down = f == 20 + 8 * k || f == 21 + 8 * k;   // TOGETHER on the title
      b[k]->frame(down, tangle::paint::TOGETHER, f % 40 == 20 * k);
      played |= k == 1 && b[1]->g.together() && b[1]->g.screen() == tangle::Game::Screen::Play;
    }
  for (auto& x : b) x->g.leave();
  if (!n) assert(played);   // clean air reaches a round together (see party)
}

// --- dawn: two boards that found different things pair and walk the shared valley, in the tampered air. ------------
struct Dawner {
  chaos::Port port;
  Tamper radio;
  BoardSvc own{&radio};
  dawn::Game g;
  InputTracker tracker;
  Profile who;
  dawn::Save start;
  uint32_t ms = 1000;
  Dawner(chaos::Bus& bus, Feed& feed, int i) : port(&bus, ADDRS[i]), radio(&port, &feed), who{(uint8_t)i, {}, (uint8_t)i, 8, 0} {
    bus.ports.push_back(&port);
    start.book.visited = 1 << dawn::VILLAGE;
    start.book.found[dawn::WOODS] = i ? 8 : 4;
    start.book.found[dawn::HEIGHTS] = i ? dawn::FAMILY : 0;
    dawn::seal(start);
    const SaveSlot slot{&start, sizeof start};
    AppEnter e{&who, &who, &slot, 1, 1790000000u, ms, false};
    e.svc = own.svc();
    g.enter(e);
  }
  void frame(bool down, int x, int y, bool draw) {
    static std::vector<uint16_t> fb(480 * 480);
    ms += 40;
    g.update(1790000000u + ms / 1000, ms, tracker.step(down, x, y, ms));
    if (draw) { gfx565::target(fb.data()); g.render(); }
  }
  // Whatever the air said, the board keeps a book it would load again, with all it had found itself.
  void checkSave() {
    const void* data; size_t n;
    if (!g.takeSave(&data, &n, true)) return;   // nothing new: the board keeps the one it had
    dawn::Save s;
    assert(n == sizeof s);
    memcpy(&s, data, n);
    assert(dawn::good(s.book) && (s.book.visited & start.book.visited) == start.book.visited);
    for (int z = 0; z < dawn::ZONES; z++) assert(dawn::has(s.book, (dawn::Zone)z, start.book.found[z]));
  }
};
inline void dawnTogether(const uint8_t* d, size_t n) {
  Feed feed(d, n);
  chaos::Bus bus;
  std::unique_ptr<Dawner> b[2] = {std::make_unique<Dawner>(bus, feed, 0), std::make_unique<Dawner>(bus, feed, 1)};
  constexpr int WALK[][2] = {{110, 60}, {124, 35}, {59, 130}, {80, 60}};   // a step, the map, its next quest, away
  bool played = false;
  for (int f = 0; f < 600; f++)
    for (int k = 0; k < 2; k++) {
      const int at = f - 20 - 8 * k;   // TAP on the title first, then a tap a second
      constexpr int TAP[] = {50, 110};
      const int* to = at < 25 ? TAP : WALK[at / 25 % 4];
      b[k]->frame(at >= 0 && at % 25 < 2, to[0], to[1], f % 40 == 20 * k);
      played |= k == 1 && !strcmp(b[1]->g.screenName(), "dawn_play");
    }
  for (auto& x : b) { x->g.leave(); x->checkSave(); }
  if (!n) assert(played);   // clean air reaches the walk together (see party)
}

// --- island_pack: Island's album opens two cards of a pack on a card in the slot, through the device's own reader. --
struct IslandPack {
  struct Block { uint32_t offset, size, words; };
  struct Entry { Block image[10], targets, extra[10], animation; };   // Album::Entry's layout
  struct Header { char magic[4]; uint32_t layout, length, crc; };
  static constexpr unsigned SLOTS = unsigned(island::Card::Count);
  static constexpr size_t DATA = sizeof(Header) + sizeof(Entry) * SLOTS, CARDS = 3, PREFIX = CARDS + 2 * sizeof(Entry);
  static constexpr size_t MOTION = 960, TAPS = 256, TAIL = MOTION + TAPS;   // raw: one row of motion, the map's cells over and over
  // The file an input stands for: the first card's entry in every slot but the second's.
  static std::vector<uint8_t> file(const uint8_t* d, size_t n) {
    if (!(d[0] & 1)) return {d + 1, d + n};
    uint8_t head[PREFIX]{};
    memcpy(head, d, n < PREFIX ? n : PREFIX);
    Entry of[2];
    memcpy(of, head + CARDS, sizeof of);
    IslandPack p;
    if (n > PREFIX) p.data.assign(d + PREFIX, d + n);
    if (d[0] & 4 && n >= PREFIX + TAIL) p.raw(d + n - TAIL, of);
    std::vector<Entry> index(SLOTS, of[0]);
    index[card(head[2])] = of[1];
    const size_t bytes = sizeof(Entry) * SLOTS;
    const Header h{{'I', 'S', 'L', '2'}, island::LAYOUT, (uint32_t)(DATA + p.data.size()), os::crc32(index.data(), bytes)};
    std::vector<uint8_t> out((const uint8_t*)&h, (const uint8_t*)(&h + 1));
    out.insert(out.end(), (const uint8_t*)index.data(), (const uint8_t*)index.data() + bytes);
    out.insert(out.end(), p.data.begin(), p.data.end());
    if (d[0] & 2) out.resize(out.size() - p.data.size() / 2 - 1);
    return out;
  }
  static unsigned card(uint8_t b) { return b % SLOTS; }

  // An input whose file is whole: both cards open, with every kind of block an entry has.
  std::vector<uint8_t> data;
  Block pack(const std::vector<uint16_t>& px) {
    const size_t at = data.size(), bytes = px.size() * 2;
    uLongf size = compressBound(bytes);
    data.resize(at + size);
    const int ok = compress2(data.data() + at, &size, (const Bytef*)px.data(), bytes, Z_BEST_COMPRESSION);
    assert(ok == Z_OK);
    data.resize(at + size);
    return {(uint32_t)(DATA + at), (uint32_t)size, (uint32_t)px.size()};
  }
  void raw(const uint8_t* tail, Entry (&of)[2]) {
    std::vector<uint16_t> motion(MOTION / 2), taps(12800);
    memcpy(motion.data(), tail, MOTION);
    auto* cell = (uint8_t*)taps.data();
    for (int i = 0; i < 25600; i++) cell[i] = tail[MOTION + i % TAPS];
    of[0].animation = of[1].animation = pack(motion);
    of[0].targets = of[1].targets = pack(taps);
  }
  static std::vector<uint8_t> whole(island::Card a, island::Card b) {
    IslandPack p;
    Entry of[2]{};
    std::vector<uint16_t> taps(12800);
    auto* cell = (uint8_t*)taps.data();
    for (int i = 0; i < 25600; i++) cell[i] = (uint8_t)(i / 160 % (int)island::Command::Count | (i % 160 < 40 ? 128 : 0));
    std::vector<uint16_t> motion{2, 100, 1, 0, 0x1111, 1, 7, 0x2222};
    motion.resize(480);
    for (int k = 0; k < 2; k++) {
      std::fill_n(of[k].image, 10, p.pack(std::vector<uint16_t>(480 * 48, (uint16_t)(0x1000 + k))));
      std::fill_n(of[k].extra, 10, p.pack(std::vector<uint16_t>(480 * 48, (uint16_t)(0x2345 + k))));
      if ((k ? b : a) == island::Card::Paint) of[k].extra[0] = p.pack(std::vector<uint16_t>(276 * 113, 0x7777));
      of[k].targets = p.pack(taps);
      of[k].animation = p.pack(motion);
    }
    std::vector<uint8_t> in{1, (uint8_t)a, (uint8_t)b};
    in.insert(in.end(), (const uint8_t*)of, (const uint8_t*)(of + 2));
    in.insert(in.end(), p.data.begin(), p.data.end());
    return in;
  }
};
// A microSD card with this one file, where a pack copied by hand goes; gone with the object.
struct SdCard {
  char dir[32] = "/tmp/fuzz-island-XXXXXX";
  explicit SdCard(const std::vector<uint8_t>& pack) {
    const char* made = mkdtemp(dir);
    assert(made);
    std::filesystem::create_directory(std::string(dir) + "/porthole");
    FILE* f = fopen((std::string(dir) + "/porthole/island.bin").c_str(), "wb");
    assert(f);
    const size_t put = pack.empty() ? 0 : fwrite(pack.data(), 1, pack.size(), f);
    const int shut = fclose(f);
    assert(put == pack.size() && !shut);
    setenv("PORTHOLE_ISLAND_SD", dir, 1);   // and no PORTHOLE_ISLAND_SOURCE: a repair finds no Wi-Fi
  }
  ~SdCard() { unsetenv("PORTHOLE_ISLAND_SD"); std::error_code e; std::filesystem::remove_all(dir, e); }
};
inline bool showCard(island::Album& a, island::Card card, bool preview) {
  if (!a.load(card, preview)) { a.poll(); a.cancel(); return false; }
  assert(a.base());
  for (int y = 0; y < 160; y++) for (int x = 0; x < 160; x++) assert(a.command(x, y) < island::Command::Count);
  a.highlight();
  a.highlight(a.primary());
  for (uint32_t ms = 0; ms < 20000; ms += 777) a.animate(ms);
  return true;
}
inline void islandPack(const uint8_t* d, size_t n) {
  static std::vector<uint16_t> fb(480 * 480);
  static const std::vector<uint8_t> clean = IslandPack::whole(island::Card::Hello, island::Card::Compare);
  const bool whole = !n;
  if (whole) { d = clean.data(); n = clean.size(); }
  gfx565::target(fb.data());
  const SdCard sd(IslandPack::file(d, n));
  const auto first = island::Card(IslandPack::card(n > 1 ? d[1] : 0)), second = island::Card(IslandPack::card(n > 2 ? d[2] : 0));
  island::Album a;
  a.bind(pt_services_table());
  const bool one = showCard(a, first, true);
  a.anticipate(second);
  for (int i = 0; i < 21; i++) a.prefetch();   // both layers, a strip a call
  const bool two = showCard(a, second, true);
  a.suspend();
  showCard(a, first, false);
  a.close();
  if (whole) assert(one && two);   // a pack that is whole opens (see party)
}

// --- saves: one game entered with the blob in every profile slot, played a few frames, its save taken. -----------
inline void saves(const uint8_t* d, size_t n) {
  if (!n) return;
  static uint8_t blob[shell::BLOB_MAX];
  static std::vector<uint16_t> fb(480 * 480);
  App* a = APPS[(d[0] & 0x7F) % N_APPS];
  const size_t len = n - 1 < sizeof blob ? n - 1 : sizeof blob;
  memcpy(blob, d + 1, len);
  if (d[0] & 0x80) reseal(blob, len);
  Profile all[4]; SaveSlot slot[4];
  for (int i = 0; i < 4; i++) { all[i] = {(uint8_t)i, "Sam", (uint8_t)i, (uint8_t)(5 + i * 2), 0}; slot[i] = {blob, len}; }
  uint32_t stars = 50, ms = 1000;
  a->enter({&all[(d[0] & 0x7F) / N_APPS % 4], all, slot, 4, 1790000000u, ms, false, &stars});
  InputTracker t;
  const void* out; size_t outLen;
  for (int f = 0; f < 6; f++) {
    ms += 33;
    a->update(1790000000u + f, ms, t.step(f == 2 || f == 3, 80, 80, ms));
    if (a->surface() == SURFACE_RGB565) gfx565::target(fb.data());
    a->render();
    a->takeSave(&out, &outLen, true);
  }
  a->leave();
  if (a->takeSave(&out, &outLen, true)) { assert(outLen <= shell::BLOB_MAX); }
}

// --- shell: the shell boots on the NVS from the input, shows the picker, a kid is made and opens a game. ----------
// Every key the shell, its migrations and the firmware's "sys" settings read; then every game's four slots (key()).
struct Key { const char* ns; const char* key; };
constexpr Key KEYS[] = {
    {"sys", "lite"}, {"sys", "admin"}, {"sys", "sound"}, {"sys", "warmup"}, {"sys", "demo"}, {"sys", "limits"},
    {"sys", "stime"}, {"sys", "window"}, {"sys", "games"}, {"sys", "pinlock"}, {"porthole", "p0"}, {"porthole", "p1"},
    {"porthole", "p2"}, {"porthole", "p3"}, {"porthole", "m"}, {"porthole", "mb"}, {"crago", "s0"}, {"crago", "s1"},
    {"crago", "s2"}, {"crago", "s3"}, {"crago", "save"}, {"biscuit", "s0"}, {"biscuit", "pet1"}, {"zoegotchi", "pet1"},
    {"zoegotchi", "pet2"}, {"zoegotchi", "pet3"}};
constexpr int N_KEYS = (int)std::size(KEYS), N_ALL = N_KEYS + 4 * N_APPS;
static_assert(N_ALL <= 128, "a record's key is seven bits");
// Key k of N_ALL: the shell's, or game (k - N_KEYS) / 4's slot s0..s3.
inline Key key(int k) {
  if (k < N_KEYS) return KEYS[k];
  static char slot[4][3] = {"s0", "s1", "s2", "s3"};
  return {APPS[(k - N_KEYS) / 4]->store(), slot[(k - N_KEYS) % 4]};
}
struct Store final : shell::Store {
  struct Entry { std::string ns, key; std::vector<uint8_t> data; };
  std::vector<Entry> e;
  Entry* find(const char* ns, const char* key) {
    for (Entry& x : e) if (x.ns == ns && x.key == key) return &x;
    return nullptr;
  }
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    const Entry* x = find(ns, key);
    if (!x || x->data.size() > max) return 0;
    if (!x->data.empty()) memcpy(buf, x->data.data(), x->data.size());
    return x->data.size();
  }
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    if (len > shell::BLOB_MAX) return false;
    Entry* x = find(ns, key);
    if (!x) { e.push_back({ns, key, {}}); x = &e.back(); }
    x->data.assign((const uint8_t*)data, (const uint8_t*)data + len);
    return true;
  }
  void erase(const char* ns, const char* key) override {
    for (size_t i = 0; i < e.size(); i++) if (e[i].ns == ns && e[i].key == key) { e.erase(e.begin() + (long)i); return; }
  }
};
// The records into a store; a record cut short keeps what it has.
inline void fill(Store& st, const uint8_t* d, size_t n) {
  for (size_t at = 0; at + 3 <= n;) {
    static uint8_t b[shell::BLOB_MAX];
    const Key k = key((d[at] & 0x7F) % N_ALL);
    const bool seal = d[at] & 0x80;
    size_t len = d[at + 1] | (size_t)d[at + 2] << 8;
    at += 3;
    if (len > n - at) len = n - at;
    const size_t keep = len < sizeof b ? len : sizeof b;
    memcpy(b, d + at, keep);
    if (seal) reseal(b, keep);
    st.save(k.ns, k.key, b, keep);
    at += len;
  }
}
inline void shellBoot(const uint8_t* d, size_t n) {
  static Store st;
  static std::unique_ptr<Shell> sh;
  static App* open = nullptr;   // the last input's game, left before its shell goes (it holds a loan, a radio)
  static std::vector<uint16_t> fb(480 * 480);
  if (open) open->leave();
  open = nullptr;
  st.e.clear();
  fill(st, d, n);
  sh = std::make_unique<Shell>();
  sh->begin(st, APPS, N_APPS, nullptr, APP_IDS);
  InputTracker t;
  uint32_t ms = 1000;
  const auto frames = [&](int k) {
    for (int f = 0; f < k; f++) {
      ms += 33;
      sh->update(1790000000u + ms / 1000, ms, t.step(false, 0, 0, ms));
      gfx565::target(fb.data());
      sh->render();
    }
  };
  frames(3);
  (void)sh->lastSeen();
  if (sh->createProfile("Ava", 7, "") < 0) return;
  if (sh->openApp(APPS[n % N_APPS]->name())) open = APPS[n % N_APPS];
  frames(3);
}

// --- the flash log: a board's telemetry queue restores what a power-off left in its log. --------------------------
struct RamFlash final : telemetry::Flash {
  static constexpr uint32_t SIZE = 4 * SECTOR;
  uint8_t b[SIZE];
  uint32_t size() const override { return SIZE; }
  bool read(uint32_t at, void* out, size_t n) override { if (at > SIZE || n > SIZE - at) return false; memcpy(out, b + at, n); return true; }
  bool write(uint32_t at, const void* in, size_t n) override {   // NOR: a write only clears bits
    if (at > SIZE || n > SIZE - at) return false;
    const uint8_t* v = (const uint8_t*)in;
    for (size_t i = 0; i < n; i++) { if ((b[at + i] & v[i]) != v[i]) return false; b[at + i] = v[i]; }
    return true;
  }
  bool erase(uint32_t at) override { if (at % SECTOR || at >= SIZE) return false; memset(b + at, 0xff, SECTOR); return true; }
};
inline uint32_t fixedUtc() { return 1794817800u; }
inline telemetry::Queue& bootQueue(RamFlash* f) {
  static std::unique_ptr<telemetry::Queue> q;
  q = std::make_unique<telemetry::Queue>();
  q->begin(fixedUtc, "1.2.3", 0x11112222u);
  telemetry::Config c;
  telemetry::parseConfig("posthog https://h.example phc_k", c);
  for (int i = 0; i < 8; i++) { c.device[i] = (uint8_t)(i + 1); c.salt[i] = (uint8_t)(0x40 + i); }
  q->configure(c);
  if (f) q->restore(f);
  return *q;
}
inline void telemetryLog(const uint8_t* d, size_t n) {
  static RamFlash f;
  static char body[32 * 1024];
  memset(f.b, 0xff, sizeof f.b);
  if (n) memcpy(f.b, d, n < sizeof f.b ? n : sizeof f.b);
  telemetry::Queue& q = bootQueue(&f);
  int taken = 0;
  q.batch(body, sizeof body, &taken);
  q.drop(taken / 2);
  const telemetry::Prop p[] = {telemetry::P("game", "racing"), telemetry::P("secs", 61L)};
  q.record("round_finished", p, 2);
  q.save();
}

// --- the small ones: text and fixed-size blobs. ------------------------------------------------------------------
// The input as text, as long as the reader takes (cap - 1 bytes) and terminated.
inline const char* text(const uint8_t* d, size_t n, char* buf, size_t cap) {
  const size_t len = n < cap - 1 ? n : cap - 1;
  if (len) memcpy(buf, d, len);   // d is null for an empty input
  buf[len] = 0;
  return buf;
}
inline void telemetryTxt(const uint8_t* d, size_t n) {
  char t[512];
  telemetry::Config c, was;
  if (!telemetry::parseConfig(text(d, n, t, sizeof t), c)) return;
  char h[40];
  telemetry::host(c, h, sizeof h);
  (void)telemetry::sameConfig(c, was);
  for (uint8_t level = 0; level < 3; level++) (void)telemetry::withLevel(c, level);
}
inline void version(const uint8_t* d, size_t n) {
  char t[16];   // the firmware refuses a body of 16 bytes or more
  int v[3];
  if (shell::parseVersion(text(d, n, t, sizeof t), v)) { assert(v[0] >= 0 && v[1] >= 0 && v[2] >= 0); }
  (void)shell::newer(t, "0.45.9"); (void)shell::newer("0.45.9", t);
}
inline void ipapi(const uint8_t* d, size_t n) {
  char out[64];
  if (n >= 64 || !timezones::detectedZone((const char*)d, n, out)) return;   // the firmware reads at most 63 bytes
  assert(memchr(out, 0, sizeof out) && timezones::find(out));
}
inline void radar(const uint8_t* d, size_t n) {
  const std::string body((const char*)d, n);
  ArduinoJson::Allocator* mem = ArduinoJson::detail::DefaultAllocator::instance();
  net::planes::Nearest near{};
  DeserializationError e;
  net::planes::readPlanes(body, mem, {47.5, -122.25}, near, e);
  assert(near.n >= 0 && near.n <= air::MAX_PLANES);
  for (int i = 0; i < near.n; i++) {
    const net::planes::Seen& s = near.at[i];
    assert(std::isfinite(s.d2) && (!i || near.at[i - 1].d2 <= s.d2) && memchr(s.p.call, 0, sizeof s.p.call));
  }
  char route[8];
  net::planes::readRoute(body, mem, net::planes::Seen{}, route);
  assert(!route[0] || (strlen(route) == 7 && route[3] == '-'));
}
inline void place(const uint8_t* d, size_t n) {
  const std::string body((const char*)d, n);
  shell::Home h;
  const bool ok = net::readPlace(body, ArduinoJson::detail::DefaultAllocator::instance(), h);
  assert(!ok || (fabs(h.lat) <= 90 && fabs(h.lon) <= 180));
  assert(memchr(h.name, 0, sizeof h.name));
  for (const char* p = h.name; *p; p++) assert(*p >= 0x20 && *p < 0x7F);
}
template <typename T> inline bool blob(const uint8_t* d, size_t n, T& out) {
  if (n < sizeof out) return false;   // the firmware's loadBlob: a key of another size is no key
  memcpy(&out, d, sizeof out);
  if (n > sizeof out && d[sizeof out] & 1) reseal((uint8_t*)&out, sizeof out);
  return true;
}
inline void tz(const uint8_t* d, size_t n) {
  timezones::Settings s;
  if (!blob(d, n, s) || !timezones::validSettings(s)) return;
  if (timezones::select(s.zone)) (void)timezones::local(1790000000u);
  timezones::select(timezones::DEFAULT_ZONE);
}
inline void rtcClock(const uint8_t* d, size_t n) {
  timezones::RtcJournal j;
  if (!blob(d, n, j)) return;
  uint32_t raw = 1790000000u, utc = 0;
  if (n >= sizeof j + 5) memcpy(&raw, d + sizeof j + 1, 4);
  (void)timezones::recoverRtc(raw, j, utc);
  (void)timezones::fallbackUtc(raw, timezones::validJournal(j) ? j.target : 0, n & 1, (int16_t)raw);
  (void)timezones::legacyUtc(raw, n & 2, (int16_t)(raw >> 16));
}
inline void batcal(const uint8_t* d, size_t n) {
  battery::Calibration c;   // no crc: four raw bytes
  if (n < sizeof c) return;
  memcpy(&c, d, sizeof c);
  // What firmware/main.cpp does with it at boot: a garbled scale is no calibration, a learned one goes back to 10000.
  if (c.scale < battery::SCALE_MIN || c.scale > battery::SCALE_MAX) c = {};
  if (!c.manual) c.scale = 10000;
  battery::Gauge g;
  g.full(c.fullMv());
  if (n > 4) g.seed(d[4]);
  uint32_t utc = 1790000000u;
  for (size_t at = 5; at + 2 <= n; at += 2) {
    const uint16_t raw = (uint16_t)(d[at] | d[at + 1] << 8);
    utc += raw & 1 ? 600 : 10;   // now and then a sleep between two readings
    g.sample(utc, battery::calibrated(raw, c.scale));
    const battery::Reading r = g.now();
    assert(r.pct <= 100);
  }
}

struct Target { const char* name; void (*run)(const uint8_t*, size_t); };
constexpr Target TARGETS[] = {
    {"party", party}, {"rally", rally}, {"tangle", tangleTogether}, {"dawn", dawnTogether},
    {"saves", saves}, {"island_pack", islandPack}, {"shell", shellBoot}, {"telemetry_log", telemetryLog},
    {"telemetry_txt", telemetryTxt}, {"version", version}, {"ipapi", ipapi}, {"tz", tz}, {"rtc_clock", rtcClock},
    {"batcal", batcal}, {"radar", radar}, {"place", place}};
constexpr int N_TARGETS = (int)std::size(TARGETS);
inline const Target* target(const char* name) {
  for (const Target& t : TARGETS) if (name && !strcmp(t.name, name)) return &t;
  return nullptr;
}

}  // namespace fuzz
