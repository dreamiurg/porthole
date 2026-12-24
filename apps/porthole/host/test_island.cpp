// A tiny real ISL2 file exercises the board's reader without staging a chapter on the build host.
#include "host/check.h"
#include "telemetry_queue.h"
#include "games/one-more-night/game.h"
#include "gfx565.h"
#include "fastmem.h"
#include "island_install.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <unistd.h>
#include <vector>
#include <zlib.h>

namespace {
using namespace island;
using C = Card;
using S = Scene;
using Cmd = Command;
int checks;
telemetry::Queue queue;
uint16_t panel[480 * 480];

struct Pack {
  struct Block { uint32_t offset, bytes, words; };
  using Picture = std::array<Block,10>;
  struct Entry { Picture base; Block taps; Picture extra; Block motion; };
  struct Header { char magic[4]; uint32_t layout, length, crc; };
  std::array<Entry, unsigned(C::Count)> index{};
  std::vector<uint8_t> data;
  char dir[32] = "/tmp/island-test-XXXXXX";
  char path[64];

  Block compress(const std::vector<uint16_t>& pixels) {
    const auto length = pixels.size() * sizeof(uint16_t);
    const auto start = data.size();
    uLongf size = compressBound(length);
    data.resize(start + size);
    CHECK(compress2(data.data() + start, &size, reinterpret_cast<const Bytef*>(pixels.data()),
                    length, Z_BEST_SPEED) == Z_OK);
    data.resize(start + size);
    return {uint32_t(sizeof(Header) + sizeof(index) + start), uint32_t(size), uint32_t(pixels.size())};
  }

  Pack() {
    CHECK(mkdtemp(dir));
    snprintf(path, sizeof path, "%s/art.bin", dir);
    CHECK(setenv("PORTHOLE_ISLAND_PACK", path, 1) == 0);
    // The buttons share a row, leaving the rest of the panel for actual puzzle gestures.
    std::vector<uint16_t> taps(12800);
    auto* row = reinterpret_cast<uint8_t*>(taps.data()) + 160 * 80;
    for (int i = 1; i < int(Cmd::Count); i++) row[20 + i] = i;
    row[20 + int(Cmd::Studio)] |= 128;
    Picture base, extra;
    base.fill(compress(std::vector<uint16_t>(480 * 48, 0x1000)));
    extra.fill(compress(std::vector<uint16_t>(480 * 48, 0x2345)));
    index.fill({base, compress(taps), {}, {}});
    index[int(C::Hello)].extra = index[int(C::Compare)].extra = extra;
    index[int(C::Paint)].extra[0] = compress(std::vector<uint16_t>(276 * 113, 0x7777));
    std::vector<uint16_t> animation{2, 100, 1, 0, 0x1111, 1, 0, 0x2222};
    animation.resize(480);
    index[int(C::Cover)].motion = compress(animation);
  }
  ~Pack() { std::remove(path); rmdir(dir); unsetenv("PORTHOLE_ISLAND_PACK"); }

  enum Fault { None, BadCRC, WrongLayout };
  void write(Fault fault = None, const char* target = nullptr) {
    const uint32_t length = sizeof(Header) + sizeof(index) + data.size();
    Header h{{'I', 'S', 'L', '2'}, LAYOUT, length, os::crc32(index.data(), sizeof index)};
    if (fault == BadCRC) h.crc ^= 1;
    if (fault == WrongLayout) h.layout ^= 1;
    FILE* file = fopen(target ? target : path, "wb");
    CHECK(file && fwrite(&h, sizeof h, 1, file) == 1 && fwrite(index.data(), sizeof index, 1, file) == 1);
    CHECK(fwrite(data.data(), data.size(), 1, file) == 1 && fclose(file) == 0);
  }
};

void readAhead() {
  Pack pack;
  auto& page = pack.index[int(C::Hello)];
  page.base[0] = pack.compress(std::vector<uint16_t>(480 * 48, 0x1111));
  page.base[9] = pack.compress(std::vector<uint16_t>(480 * 48, 0x9999));
  page.extra[0] = page.base[0];
  pack.write();
  static unsigned reads = 0;
  pt_services svc = *pt_services_table();
  svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) {
    ++reads;
    return pt_services_table()->island_read(f, off, dst, n);
  };
  Album a;
  a.bind(&svc);
  CHECK(a.load(C::Cover));
  a.anticipate(C::Hello);
  reads = 0;
  a.prefetch();
  CHECK(reads == 1 && a.base()[0] == 0x1000);
  CHECK(a.load(C::Hello, false));  // Finish a partial page, preserving its eight shared rows.
  CHECK(reads == 2 && a.base()[0] == 0x1111 && a.base()[480*48] == 0x1000 && a.base()[480*480-1] == 0x9999);
  CHECK(a.load(C::Cover));
  a.anticipate(C::Hello);
  for (int i = 0; i < 22; ++i) a.prefetch();
  CHECK(a.load(C::Letter) && !a.extra());  // A wrong guess must not consume the preview.
  a.anticipate(C::Hello);
  for (int i = 0; i < 22; ++i) a.prefetch();
  reads = 0;
  CHECK(a.load(C::Hello) && a.extra() && a.extra()[0] == 0x1111 && a.extra()[480*48] == 0x2345);
  CHECK(reads == 0);
  a.anticipate(C::Cover);
  a.prefetch();
  fastmem::setDark(true);  // A recalled DMA buffer and a different card after sleep.
  a.suspend();
  pack.index[int(C::Cover)].base[0] = page.base[9];
  pack.write();
  CHECK(a.load(C::Cover) && a.base()[0] == 0x9999);
  fastmem::setDark(false);
}

void badBlocks(Pack& pack) {
  Album album;
  album.bind(pt_services_table());
  auto& e = pack.index[int(C::Cover)];
  const auto good = e;
  e.base[9].offset = UINT32_MAX;
  pack.write();
  CHECK(!album.load(C::Cover) && !album.base());
  e = good;
  e.motion = pack.compress(std::vector<uint16_t>(480, 173));   // Invalid frame count.
  pack.write();
  CHECK(!album.load(C::Cover));
  e = good;
  e.taps = pack.compress(std::vector<uint16_t>(12800, 0x7f));
  pack.write();
  CHECK(!album.load(C::Cover));  // Unknown command.
  e = good;
  pack.write();
  CHECK(album.load(C::Cover));
  CHECK(album.command(-1, 80) == Cmd::None && album.command(0, 160) == Cmd::None);
  album.animate(0);
  CHECK(panel[0] == 0x1111 && panel[481] == panel[0]);
  album.animate(100);
  CHECK(panel[0] == 0x2222);
  album.suspend();
  CHECK(album.load(C::Compare) && album.extra()[0] == 0x2345);
  CHECK(album.load(C::Paint) && album.extra()[276 * 113 - 1] == 0x7777);
}

void packServices() {
  pt_services svc = *pt_services_table();
  Album album;
  svc.size = offsetof(pt_services, island_run);  // A board built before the pack service.
  album.bind(&svc);
  CHECK(!album.load(C::Cover) && !album.runId() && album.cancel());

  svc.size = sizeof svc;
  svc.island_run = [] { return 77u; };
  svc.island_read = [](void*, uint32_t, void*, uint32_t) -> int32_t { return 0; };
  static bool repair = false;
  svc.island_repair = [] { repair = true; };
  album.bind(&svc);
  CHECK(album.runId() == 77 && !album.load(C::Cover) && !repair);  // An I/O error bypasses repair.
}

void earlyTravel() {
  Trip t;
  CHECK(t.valid() && t.goal() == 0);
  t.back();
  CHECK(t.card() == C::Menu);
  t.depth = 0;  // An old menu bookmark may no longer have a parent screen.
  CHECK(t.goal() == 0);
  t.back();
  CHECK(t.card() == C::Cover);
  t.go(S::Globe);
  t.next();
  CHECK(t.card() == C::TitleNotes);
  t.go(S::Islands);
  t.next();
  CHECK(t.card() == C::FreeNotes);
  t.travel(S::Horta);
  CHECK(t.card() == C::HortaEarly && t.goal() == 3);
  t.go(S::Harbour);
  CHECK(t.card() == C::WallEarly);
  t.travel(S::Madalena);
  CHECK(t.card() == C::PicoEarly && t.visited == 3);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Cover && !t.contains(S::Harbour));
  t.go(S::Favor);
  t.travel(S::Horta);
  CHECK(t.goal() == 5 && t.card() == C::HortaLetter);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::StreetGuide);
  t.next();
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Street);
  t.go(S::Cafe);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Street);
  t.go(S::Atlantic);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Street);
  t.back();
  CHECK(t.at.scene == S::Atlantic);
  t.back();
  CHECK(t.card() == C::Street);
  for (int i = 0; i < Trip::LIMIT; i++) t.travel(i % 2 ? S::Horta : S::Madalena);
  CHECK(t.valid() && t.depth == Trip::LIMIT);
  t.back();
  CHECK(t.at.place == S::Madalena);
  t.trail[0].page = 255;
  CHECK(!t.valid());
}

void journal(Trip& t, Card book, Card collection) {
  const auto origin = t.card();
  t.go(S::Journal);
  CHECK(t.card() == book);
  t.next();
  CHECK(t.card() == collection);
  t.resume();
  CHECK(t.card() == origin);
}

void optionalStops() {
  Trip t;
  t.go(S::Favor);
  journal(t, C::Book4_0, C::Collection1);
  t.go(S::Photo);
  journal(t, C::Book4_0, C::WithPrint);
  t.go(S::Tiles);
  t.progress = {{0, 1, 2, 3}, {}, 0};
  t.solved();
  CHECK(t.valid() && t.card() == C::Solved);
  t.go(S::Tram);
  CHECK(t.card() == C::TramMap);
  t.go(S::Studio);
  CHECK(t.card() == C::StudioAgain);
  t.go(S::Pattern);
  t.next();
  CHECK(t.card() == C::PatternText);
  t.travel(S::Madalena);
  journal(t, C::Book7_1, C::Collection2);
  t.go(S::Deckhand);
  t.go(S::Ferry);
  journal(t, C::Book16_1, C::Collection2);
  t.travel(S::Horta);
  t.go(S::Harbour);
  CHECK(t.card() == C::WallWait);
  t.go(S::Boat);
  CHECK(t.card() == C::BoatFlag);
  t.solved();
  journal(t, C::Book10_3, C::Collection3);
  t.go(S::Keepsake);
  t.next();
  CHECK(t.card() == C::PrintWhaleOne);
  t.travel(S::Lisbon);
  CHECK(t.goal() == 12);
  t.travel(S::Horta);
  t.go(S::Balcony);
  t.solved();
  t.go(S::Keepsake);
  t.next();
  CHECK(t.card() == C::PrintSunriseBoth);
  t.go(S::Paint);
  t.progress.paint = 511;
  t.solved();
  journal(t, C::Book13_3, C::Collection5);
  t.go(S::Postcard);
  CHECK(t.card() == C::Postcard);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::ReturnGuide && t.goal() == 14);
  t.go(S::Ending);
  journal(t, C::Book15_3, C::Collection6);
  CHECK(t.valid() && t.marks() == 5);
}

struct Teacher : Teach {
  bool taught = false;
  bool due() const override { return !taught; }
  void done() override { taught = true; }
};

struct Console {
  Profile player{1, "Guest"};
  Teacher teacher;
  Game game;
  InputTracker finger;
  uint32_t ms = 1000;

  void open(const Save* save = nullptr, bool demo = false) {
    SaveSlot slot{save, save ? sizeof *save : 0};
    AppEnter enter{&player, &player, &slot, 1, ms / 1000, ms};
    enter.teach = &teacher;
    enter.demo = demo;
    game.enter(enter);
    game.render();
  }

  Save save() {
    const void* data;
    size_t len;
    CHECK(game.takeSave(&data, &len, true));
    CHECK(len == sizeof(Save) && os::save::mine(data, len, MAGIC, 1));
    Save out;
    memcpy(&out, data, len);
    CHECK(out.trip.valid());
    return out;
  }

  void step(bool down, int x, int y, unsigned elapsed = 50) {
    ms += elapsed;
    game.update(ms / 1000, ms, finger.step(down, x, y, ms));
    game.render();
  }

  void tap(int x, int y) {
    step(true, x, y, 450);
    step(false, x, y);
  }
  void drag(int x, int y, int endX, int endY) {
    step(true, x, y, 450);
    step(true, endX, endY);
    step(false, endX, endY);
  }
  void press(Cmd cmd) { tap(20 + int(cmd), 80); }
  void path(std::initializer_list<Cmd> route) {
    for (auto cmd : route) press(cmd);
  }
  void reload(Card expected) {
    auto snapshot = save();
    CHECK(snapshot.trip.card() == expected);
    game.leaveAt(ms, "rest");
    open(&snapshot);
  }
};

void blankCard() {
  char dir[] = "/tmp/island-card-XXXXXX";
  CHECK(mkdtemp(dir) && setenv("PORTHOLE_ISLAND_SD", dir, 1) == 0);
  CHECK(setenv("PORTHOLE_ISLAND_SOURCE", "/dev/null", 1) == 0);
  Console c;
  c.open();
  CHECK(!strcmp(c.game.screenName(), "card.1"));
  c.step(false, 0, 0);
  CHECK(!strcmp(c.game.screenName(), "card.2"));  // Interrupted download. Nothing was published.
  c.tap(80, 112);
  CHECK(!strcmp(c.game.screenName(), "card.1"));
  c.game.leave();
  CHECK(!packStatus().busy());
  CHECK(!unsetenv("PORTHOLE_ISLAND_SD") && !unsetenv("PORTHOLE_ISLAND_SOURCE"));
  char sub[128];
  snprintf(sub, sizeof sub, "%s/porthole", dir);
  CHECK(rmdir(sub) == 0 && rmdir(dir) == 0);
}

void offlineFallback(Pack& pack) {
  namespace fs = std::filesystem;
  char dir[] = "/tmp/island-sd-XXXXXX";
  CHECK(mkdtemp(dir) && setenv("PORTHOLE_ISLAND_SD", dir, 1) == 0);
  const auto sub = fs::path(dir) / "porthole";
  CHECK(fs::create_directory(sub));
  const auto manual = sub / "island.bin";
  const auto cache = sub / (std::string("island-") + PACK_ID + ".bin");
  pack.write(Pack::None, manual.c_str());
  pack.write(Pack::BadCRC, cache.c_str());
  Album album;
  album.bind(pt_services_table());
  CHECK(album.load(C::Cover) && !packStatus().busy());
  album.close();

  // A later scene is corrupt but the cover and index are intact.
  const auto offset = pack.index[int(C::Hello)].extra[0].offset;
  auto& byte = pack.data[offset - sizeof(Pack::Header) - sizeof(pack.index)];
  byte ^= 1;
  pack.write(Pack::None, cache.c_str());
  byte ^= 1;
  CHECK(album.load(C::Cover));
  CHECK(album.load(C::Hello) && album.extra() && album.extra()[0] == 0x2345 && !packStatus().busy());
  CHECK(album.load(C::Hello) && !album.extra());
  album.close();

  CHECK(fs::remove(manual));
  CHECK(album.load(C::Cover));
  CHECK(!album.load(C::Compare) && packStatus().busy());
  cancelPack();
  CHECK(!album.load(C::Compare) && !packStatus().busy());  // No automatic repair loop.
  album.close();
  CHECK(!album.load(C::Compare) && packStatus().busy());  // An explicit retry can start over.
  cancelPack();

  CHECK(fs::remove(cache));
  fs::create_symlink(cache.filename(), cache);  // ELOOP is an I/O failure, not a missing file.
  album.close();
  CHECK(!album.load(C::Cover) && packStatus().state == Media::Write);
  CHECK(fs::remove(cache) && fs::remove(sub) && fs::remove(dir));
  CHECK(!unsetenv("PORTHOLE_ISLAND_SD"));
}

void retry(Pack& pack) {
  Console c;
  c.open();
  CHECK(c.game.icon().px && !strcmp(c.game.screenName(), "card.0"));
  CHECK(c.game.surface() == SURFACE_INDEXED);
  pack.write(Pack::BadCRC);
  c.tap(80, 112);
  CHECK(c.game.surface() == SURFACE_INDEXED);
  pack.write();
  c.tap(80, 112);
  CHECK(c.game.surface() == SURFACE_RGB565);
  c.game.suspend();
  c.press(Cmd::Next);
  CHECK(panel[0] == 0x2345);
  c.step(false, 0, 0, 1600);
  CHECK(panel[0] == 0x1000);
  c.game.suspend();
  pack.write(Pack::WrongLayout);  // A swapped card must not erase the current page.
  c.press(Cmd::Next);
  CHECK(c.game.surface() == SURFACE_INDEXED);
  pack.write();
  c.tap(80, 112);
  CHECK(!strcmp(c.game.screenName(), "arrival.2") && c.save().trip.card() == C::CardFromInes);
  c.game.leave();
}

void restore() {
  Console c;
  Save bad;
  bad.trip.at.scene = S::Tiles;
  bad.trip.progress.order[1] = bad.trip.progress.order[0];
  seal(bad);
  c.open(&bad);   // Valid envelope, impossible tile order.
  CHECK(!strcmp(c.game.screenName(), "arrival.0"));
  const void* data;
  size_t len;
  CHECK(!c.game.takeSave(&data, &len, true));
  c.press(Cmd::Next);
  CHECK(!c.game.takeSave(&data, &len, false));
  c.reload(C::Hello);
  CHECK(!strcmp(c.game.screenName(), "arrival.1"));
  c.press(Cmd::Next);
  c.step(true, 20 + int(Cmd::Next), 80);
  c.step(false, 0, 0);   // A double tap should only turn one page.
  CHECK(c.save().trip.card() == C::CardFromInes);
  c.game.leave();
}

const char* events() {
  static char body[1 << 17];
  int n;
  CHECK(queue.batch(body, sizeof body, &n) && n == queue.size());
  queue.drop(n);
  return body;
}

void firstPlay(Console& c) {
  c.open();
  CHECK(c.game.surface() == SURFACE_RGB565);
  c.press(Cmd::Next);
  CHECK(panel[0] == 0x2345);
  c.tap(80, 55);  // Reveal the caption without leaving the scene.
  CHECK(panel[0] == 0x1000);
  c.path({Cmd::Menu, Cmd::Back});
  CHECK(c.save().trip.card() == C::Hello);
  for (int i = 0; i < 4; i++) c.press(Cmd::Next);
  CHECK(c.save().trip.card() == C::Envelope);
  c.path({Cmd::Letter, Cmd::Favor, Cmd::TravelLisbon, Cmd::Next});
  const int highlighted = 240 * 480 + 3 * (20 + int(Cmd::Studio));
  c.tap(80, 55);
  CHECK(panel[highlighted] != 0x1000);
  c.step(false, 0, 0, 1800);
  CHECK(panel[highlighted] == 0x1000);
  c.path({Cmd::Studio, Cmd::Photo, Cmd::Stripes, Cmd::Mountain});
  CHECK(c.save().trip.card() == C::PhotoMountain);
  c.path({Cmd::Diary, Cmd::Pieces, Cmd::Tiles});
  c.drag(55, 72, 55, 110);
  c.path({Cmd::Menu, Cmd::Journal, Cmd::Menu, Cmd::Home});
  CHECK(c.game.wantsHome());
  c.reload(C::Tiles);
  c.drag(101, 72, 101, 110);
  c.drag(55, 110, 101, 110);
  for (int i = 0; i < 2; i++) c.tap(55, 72);
  for (int i = 0; i < 3; i++) c.tap(55, 110);
  c.tap(101, 110);
  CHECK(c.save().trip.card() == C::Solved);
  auto body = events();
  CHECK(strstr(body, R"("scene":"arrival.0","goal":"intro","mode":"new","to":"arrival.0","via":"open")"));
  CHECK(strstr(body, R"("miss":1,"hints":1)") && strstr(body, R"("reveal":1)"));
  CHECK(strstr(body, R"("mode":"resume")") && strstr(body, R"("via":"rest")"));
  CHECK(strstr(body, R"("swaps":1)") && strstr(body, R"("turns":6,"swaps":2)"));
}

void crossing(Console& c) {
  c.path({Cmd::Next, Cmd::Atlantic, Cmd::PortIslands, Cmd::IslandMadalena});
  CHECK(c.save().trip.card() == C::Pico);
  c.path({Cmd::Next, Cmd::Deckhand, Cmd::Ferry, Cmd::TravelHorta, Cmd::Next, Cmd::Boat, Cmd::Next});
  c.tap(80, 137);  // Wrong whale.
  c.tap(32, 82);
  c.tap(80, 137);
  CHECK(c.save().trip.card() == C::Whale);
  c.path({Cmd::Next, Cmd::Balcony, Cmd::Next});
  c.drag(59, 27, 101, 27);
  c.tap(80, 137);
  CHECK(c.save().trip.card() == C::Sunrise);
  c.path({Cmd::Next, Cmd::Harbour, Cmd::Paint});
  c.drag(45, 96, 110, 96);
  c.reload(C::Paint);
  c.drag(45, 108, 110, 108);
  c.drag(45, 122, 110, 122);
  CHECK(c.game.saveUrgent());
  const auto mural = c.save().trip;
  CHECK(mural.card() == C::Mural && mural.marks() == 4 && mural.visited == 3);
  CHECK(mural.has(Trip::WHALE) && mural.has(Trip::SUN) && mural.has(Trip::FLAG));
}

void returnHome(Console& c) {
  c.path({Cmd::Next, Cmd::TravelLisbon, Cmd::Next, Cmd::Cafe, Cmd::Report, Cmd::Rethink, Cmd::Compare});
  c.drag(80, 104, 115, 102);
  c.path({Cmd::Report, Cmd::Ending, Cmd::Gift, Cmd::Next, Cmd::North, Cmd::Next});
  const auto finished = c.save().trip;
  CHECK(finished.card() == C::NorthText && finished.marks() == 5 && c.teacher.taught);
  c.path({Cmd::Journal, Cmd::Next, Cmd::Keepsake, Cmd::Next, Cmd::Swap});
  CHECK(c.save().trip.card() == C::PrintWhale);
  c.path({Cmd::Journal, Cmd::Menu, Cmd::Replay, Cmd::Next});
  const auto bookmark = c.save().trip;
  CHECK(bookmark.marks() == 5 && !strcmp(c.game.screenName(), "arrival.1"));
  c.step(false, 0, 0, 1600);
  c.path({Cmd::Next, Cmd::Menu});
  const void* data;
  size_t len;
  CHECK(!c.game.takeSave(&data, &len, true));  // Replay cannot overwrite the bookmark.
  c.press(Cmd::Replay);
  CHECK(c.save().trip.card() == bookmark.card());
  c.path({Cmd::Compare, Cmd::Report});
  CHECK(c.save().trip.card() == C::Report);
  c.path({Cmd::TravelLisbon, Cmd::Next, Cmd::Cafe, Cmd::Report});
  CHECK(c.save().trip.card() == C::Ending);
  c.path({Cmd::TravelLisbon, Cmd::Next, Cmd::Tram, Cmd::Studio});
  CHECK(c.save().trip.card() == C::Ending);
  c.path({Cmd::Journal, Cmd::Reset, Cmd::Erase});
  CHECK(c.save().trip.card() == C::Cover);
  c.press(Cmd::Home);
  CHECK(c.game.wantsHome() && !c.game.wantsHome());
  c.game.leaveAt(c.ms, "home");
  auto body = events();
  CHECK(strstr(body, R"("paint":3)") && strstr(body, R"("paint":6)"));
  CHECK(strstr(body, R"("retries":1)") && strstr(body, R"("marks":5)"));
  CHECK(strstr(body, R"("mode":"replay")") && strstr(body, R"("via":"restore")"));
}

void detour() {
  Console c;
  c.open();
  c.press(Cmd::Globe);
  c.drag(80, 80, 28, 106);
  c.tap(65, 68);   // Inspect a country, then open water.
  c.tap(82, 65);
  c.tap(80, 39);   // Recenter on Portugal.
  c.tap(80, 39);
  CHECK(c.save().trip.card() == C::Atlantic0);
  c.path({Cmd::Next, Cmd::Globe});
  c.tap(80, 39);
  CHECK(c.save().trip.card() == C::Atlantic0);
  c.path({Cmd::PinIslands, Cmd::Next, Cmd::Atlantic, Cmd::PinIslands});
  CHECK(c.save().trip.card() == C::Islands0);
  c.path({Cmd::IslandHorta, Cmd::TravelLisbon});
  CHECK(c.save().trip.card() == C::Cover);
  c.path({Cmd::Menu, Cmd::Journal, Cmd::Resume});
  CHECK(c.save().trip.card() == C::Cover);
  c.game.leave();
  const auto* body = events();
  CHECK(strstr(body, R"("spins":2)") && strstr(body, R"("inspect":1)"));
  CHECK(strstr(body, R"("miss":1)") && strstr(body, R"("via":"pin")"));
}

void telemetryModes() {
  Console demo;
  demo.open(nullptr, true);
  demo.press(Cmd::Next);
  demo.game.leave();
  CHECK(!queue.size());
  for (auto level : {telemetry::ANONYMOUS, telemetry::OFF}) {
    queue.configure({.level = level});
    Console c;
    c.open();
    c.press(Cmd::Next);
    c.game.leave();
    CHECK(!queue.size());
  }
}
}  // namespace

int main() {
  gfx565::target(panel);
  blankCard();
  readAhead();
  Pack pack;
  offlineFallback(pack);
  retry(pack);
  badBlocks(pack);
  packServices();
  restore();
  earlyTravel();
  optionalStops();
  queue.begin(nullptr, "dev");
  queue.configure({.level = telemetry::PERSONAL, .token = "test"});
  telemetry::install(&queue);
  Console console;
  firstPlay(console);
  crossing(console);
  returnHome(console);
  detour();
  telemetryModes();
  telemetry::install(nullptr);
  printf("test_island: %d checks passed\n", checks);
}
