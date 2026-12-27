// Tiny real ISL2 and ISL3 files exercise the board's reader without staging a chapter on the build host.
#include "host/check.h"
#include "telemetry_queue.h"
#include "games/one-more-night/game.h"
#include "gfx565.h"
#include "fastmem.h"
#include "island_install.h"
#include "island_stream.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <unistd.h>
#include <utility>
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
    for (auto c : {C::Cafe,C::N_cap,C::N_harbour}) index[int(c)].extra = extra;
    index[int(C::Hello)].extra = index[int(C::Compare)].extra = extra;
    for (auto c : {C::N_tart, C::N_country, C::N_other, C::N_clock, C::N_dad}) index[int(c)].extra = extra;
    index[int(C::Paint)].extra[0] = compress(std::vector<uint16_t>(276 * 113, 0x7777));
    std::vector<uint16_t> animation{2, 100, 1, 0, 0x1111, 1, 0, 0x2222};
    animation.resize(480);
    index[int(C::Cover)].motion = compress(animation);
  }
  // On a new photo, Continue covers the place where the shutter was.
  void photoButton() {
    std::vector<uint16_t> taps(12800);
    auto* cells = reinterpret_cast<uint8_t*>(taps.data());
    cells[160 * 80 + 20 + int(Cmd::Next)] = cells[160 * 137 + 80] = int(Cmd::Next);
    index[int(C::Whale)].taps = index[int(C::Sunrise)].taps = compress(taps);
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

// The same first five streams, then a common first and last span and two variants.
struct Compact : Pack {
  static constexpr unsigned cards = unsigned(C::Count);
  std::array<uint16_t, 8> meta{0, 0, 0, 0, 1, 2, 6, 6};
  std::array<uint32_t, 8> ends{};
  std::array<std::array<uint16_t, 22>, cards> ids{};
  static constexpr uint32_t start = sizeof(Header) + 8 + sizeof ends + sizeof meta + sizeof ids;

  Compact() {
    const auto& cover = index[int(C::Cover)];
    std::vector<uint16_t> shared(480);
    auto* mask = reinterpret_cast<uint8_t*>(shared.data());
    mask[0] = 1;
    mask[179] = 128;
    for (int i = 90; i < 122; ++i) shared[i] = i < 106 ? 0xabcd : 0x4567;
    unsigned i = 0;
    for (auto block : {cover.base[0], index[int(C::Hello)].extra[0], cover.taps,
                       index[int(C::Paint)].extra[0], cover.motion, compress(shared),
                       compress(std::vector<uint16_t>(480 * 48, 0x1234)),
                       compress(std::vector<uint16_t>(480 * 48, 0x9876))})
      ends[i++] = start + block.offset + block.bytes - sizeof(Header) - sizeof index;
    for (auto& row : ids) {
      row[0] = 7;
      for (int j = 1; j < 10; ++j) row[j] = 1;
      row[10] = 3;
    }
    ids[int(C::Hello)][0] = 8;
    ids[int(C::Cover)][21] = 5;
    ids[int(C::Paint)][11] = 4;
    for (C card : {C::Hello, C::Compare}) {
      ids[int(card)][11] = 7;
      for (int j = 12; j < 21; ++j) ids[int(card)][j] = 2;
    }
  }

  // Move the first variant before the common stream, leaving the other after it.
  void sandwich() {
    auto begin = data.begin();
    std::rotate(begin + (ends[4] - start), begin + (ends[5] - start), begin + (ends[6] - start));
    ends[5] = ends[4] + (ends[6] - ends[5]);
    meta[5] = meta[7] = 7;
    meta[6] = 2;
    for (auto& row : ids) for (auto& id : row) if (id == 7) id = 6;
  }

  void write3(unsigned count = 8, bool corrupt = false) {
    std::vector<uint8_t> out(start);
    auto* p = out.data() + sizeof(Header);
    const uint32_t prefix[] = {start, count};
    for (auto [src, n] : std::initializer_list<std::pair<const void*, size_t>>{
          {prefix, sizeof prefix}, {ends.data(), sizeof ends}, {meta.data(), sizeof meta}, {ids.data(), sizeof ids}}) {
      memcpy(p, src, n);
      p += n;
    }
    Header h{{'I','S','L','3'}, LAYOUT, uint32_t(start + data.size()),
             os::crc32(out.data() + sizeof(Header), start - sizeof(Header))};
    if (corrupt) ++h.crc;
    memcpy(out.data(), &h, sizeof h);
    FILE* f = fopen(path, "wb");
    CHECK(f && fwrite(out.data(), start, 1, f) == 1 && fwrite(data.data(), data.size(), 1, f) == 1 && !fclose(f));
  }
};

void compactPages() {
  Compact pack;
  pack.write3();
  static unsigned reads, commonStart, commonRead;
  commonStart = pack.ends[4];
  pt_services svc = *pt_services_table();
  svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) {
    ++reads;
    if (off == commonStart) commonRead = n;
    return pt_services_table()->island_read(f, off, dst, n);
  };
  Album a;
  a.bind(&svc);
  CHECK(a.load(C::Cover));
  CHECK(commonRead == pack.ends[6] - commonStart);  // Adjacent pair, one physical read.
  CHECK(a.base()[0] == 0xabcd && a.base()[15] == 0xabcd && a.base()[16] == 0x1234);
  CHECK(a.base()[480*48-17] == 0x1234 && a.base()[480*48-16] == 0x4567);
  a.animate(100);
  CHECK(panel[0] == 0x2222 && a.hasHints());
  a.anticipate(C::Hello);
  reads = 0;
  a.prefetch();
  CHECK(reads == 1 && a.base()[16] == 0x1234);  // Same common spans, different variant.
  CHECK(a.load(C::Letter) && a.base()[16] == 0x1234);  // Wrong prediction.
  a.anticipate(C::Hello);
  for (int i = 0; i < 20; ++i) a.prefetch();
  reads = 0;
  CHECK(a.load(C::Hello) && reads == 0);
  CHECK(a.base()[0] == 0xabcd && a.base()[16] == 0x9876 && a.extra()[16] == 0x1234);
  CHECK(a.load(C::Paint) && a.extra()[276*113-1] == 0x7777);
  a.suspend();
  pack.sandwich();
  pack.write3();
  commonRead = 0;
  CHECK(a.load(C::Cover));
  CHECK(a.base()[16] == 0x1234);
  CHECK(a.base()[0] == 0xabcd);
  CHECK(commonRead == pack.ends[6] - commonStart);  // Variant before the common bytes.
  a.suspend();
  commonStart = pack.ends[5];
  CHECK(a.load(C::Hello, false));
  CHECK(a.base()[16] == 0x9876);
  CHECK(commonRead == pack.ends[7] - commonStart);  // Variant after the common bytes.
  a.suspend();
  pack.write();  // An old manual copy can replace a compact card during sleep.
  CHECK(a.load(C::Cover) && a.base()[0] == 0x1000);
}

void badCompact() {
  Compact pack;
  Album a;
  a.bind(pt_services_table());
  pack.write3(8, true);
  CHECK(!a.load(C::Cover));
  pack.write3(65536);
  CHECK(!a.load(C::Cover));
  auto reject = [&](auto& field, unsigned value) {
    const auto good = field;
    field = value;
    pack.write3();
    CHECK(!a.load(C::Cover) && !a.base());
    field = good;
  };
  reject(pack.ends[1], pack.ends[0]);    // Empty stream.
  reject(pack.ends[7], pack.ends[7]-1);  // Trailing data.
  reject(pack.meta[4], 481);            // Motion too large.
  reject(pack.meta[5], 1440);           // No room for a variant.
  reject(pack.meta[5], 3);              // Mask only marks two spans.
  reject(pack.meta[6], 7);              // A variant cannot be its own common stream.
  reject(pack.meta[6], 9);
  reject(pack.ids[0][0], 9);
  reject(pack.ids[0][10], 0);
  reject(pack.ids[int(C::Compare)][11], 0);
  pack.ends[7] += 60000;                 // Deflate input would overlap decoded bytes.
  pack.data.resize(pack.data.size() + 60000);
  pack.write3();
  CHECK(a.load(C::Cover));
  a.anticipate(C::Hello);
  a.prefetch();
  CHECK(a.base()[16] == 0x1234 && !a.load(C::Hello));
}

void prefetchControls() {
  Pack pack;
  std::vector<uint16_t> taps(12800);
  taps[0] = uint16_t(Cmd::Next);
  pack.index[int(C::Cover)].taps = pack.compress(taps);
  pack.write();
  static unsigned reads;
  pt_services svc = *pt_services_table();
  svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) {
    ++reads;
    return pt_services_table()->island_read(f, off, dst, n);
  };
  Album a;
  a.bind(&svc);
  CHECK(a.load(C::Letter));
  a.anticipate(C::Cover);
  for (int i = 0; i < 25; ++i) a.prefetch();
  CHECK(a.command(0, 0) == Cmd::None);
  reads = 0;
  CHECK(a.load(C::Cover) && !reads && a.command(0, 0) == Cmd::Next);
  a.animate(100);
  CHECK(panel[0] == 0x2222);
  CHECK(a.load(C::N_tart));
  auto* art = a.extra();
  CHECK(art && a.load(C::N_country) && a.extra() == art);
}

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

// A browser fetches the pack while the game runs. Nothing here may count as damage or draw a buffer that was not filled.
struct Slow {
  static inline uint32_t from, to;   // the bytes that have not come yet
  static inline unsigned late;
  static inline bool repair;
  pt_services svc = *pt_services_table();
  Slow() {
    hold(0, UINT32_MAX);
    repair = false;
    svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) -> int32_t {
      if (off < to && off + n > from) { ++late; return -1; }
      return pt_services_table()->island_read(f, off, dst, n);
    };
    svc.island_repair = [] { repair = true; };
  }
  static void hold(uint32_t a, uint32_t b) { from = a; to = b; late = 0; }
  static void hold(const Pack::Block& b) { hold(b.offset, b.offset + b.bytes); }
  static void come() { hold(0, 0); }
};

void latePages() {
  Pack pack;
  auto& page = pack.index[int(C::Hello)];
  page.base[0] = pack.compress(std::vector<uint16_t>(480 * 48, 0x1111));
  std::vector<uint16_t> taps(12800);
  taps[0] = uint16_t(Cmd::Next);
  page.taps = pack.compress(taps);
  pack.write();
  Slow slow;
  Album a;
  a.bind(&slow.svc);
  slow.come();
  CHECK(a.load(C::Cover) && !a.late() && a.base()[0] == 0x1000);
  a.animate(100);
  CHECK(panel[0] == 0x2222);

  slow.hold(page.base[0].offset, page.taps.offset + page.taps.bytes);   // nothing to touch: not a page yet
  CHECK(!a.load(C::Hello) && a.late());
  slow.hold(page.base[0]);
  CHECK(a.load(C::Hello) && a.late() && !a.extra() && a.command(0, 0) == Cmd::Next);
  CHECK(a.base()[0] == Album::BLANK && a.base()[480 * 48] == 0x1000);
  a.anticipate(C::Cover);
  slow.late = 0;
  a.prefetch();
  CHECK(!slow.late);   // the page itself comes first
  slow.hold(page.extra[0]);
  CHECK(a.load(C::Hello) && a.late() && !a.extra() && a.base()[0] == 0x1111);
  slow.come();
  CHECK(a.load(C::Hello) && !a.late() && a.extra() && a.extra()[0] == 0x2345 && !slow.repair);
}

void latePuzzles() {
  Pack pack;
  pack.write();
  Slow slow;
  Album a;
  a.bind(&slow.svc);
  CHECK(!a.load(C::Cover) && a.late() && !slow.repair);   // not even the index
  slow.hold(pack.index[int(C::Paint)].extra[0]);   // a puzzle cannot open without its second layer
  CHECK(!a.load(C::Paint) && a.late());
  slow.hold(pack.index[int(C::Compare)].base[0]);   // nor while its own picture is still coming
  CHECK(!a.load(C::Compare) && a.late());
  slow.hold(pack.index[int(C::Compare)].extra[0]);
  CHECK(!a.load(C::Compare) && a.late());
  slow.come();
  CHECK(a.load(C::Compare) && !a.late() && a.extra()[0] == 0x2345);
}

void lateGuess() {
  Pack pack;
  auto& page = pack.index[int(C::Hello)];
  page.base[3] = pack.compress(std::vector<uint16_t>(480 * 48, 0x3333));
  page.base[7] = pack.compress(std::vector<uint16_t>(480 * 48, 0x7777));
  pack.write();
  Slow slow;
  slow.come();
  Album a;
  a.bind(&slow.svc);
  CHECK(a.load(C::Cover));
  a.anticipate(C::Hello);
  slow.hold(page.base[7]);
  for (int i = 0; i < 30; ++i) a.prefetch();
  CHECK(slow.late && !a.late() && a.base()[0] == 0x1000);   // a guess never disturbs the page on show
  CHECK(a.load(C::Hello) && a.late());
  CHECK(a.base()[480 * 48 * 3] == 0x3333 && a.base()[480 * 48 * 7] == Album::BLANK && a.base()[480 * 480 - 1] == 0x1000);
  slow.hold(0, UINT32_MAX);
  CHECK(a.load(C::Hello) && a.base()[480 * 48 * 3] == 0x3333);   // what is in stays in
  CHECK(!a.load(C::Letter) && a.late());   // turning the page asks again
  slow.come();
  CHECK(a.load(C::Letter) && !a.late() && a.base()[480 * 48 * 3] == 0x1000);
}

void lateGuessLasts() {
  Pack pack;
  auto& page = pack.index[int(C::Hello)];
  page.base[7] = pack.compress(std::vector<uint16_t>(480 * 48, 0x7777));
  pack.write();
  Slow slow;
  slow.come();
  Album a;
  a.bind(&slow.svc);
  CHECK(a.load(C::Letter));
  a.anticipate(C::Hello);
  slow.hold(page.base[7]);
  for (int i = 0; i < 30; ++i) a.prefetch();
  slow.come();
  for (int i = 0; i < 30; ++i) a.prefetch();
  slow.hold(0, UINT32_MAX);
  CHECK(a.load(C::Hello) && !a.late() && a.extra() && !slow.late);   // a guess survives the wait
}

void lateCompact() {
  Compact pack;
  pack.write3();
  Slow slow;
  Album a;
  a.bind(&slow.svc);
  slow.hold(pack.ends[4], pack.ends[5]);   // the common half of the first strip
  CHECK(a.load(C::Cover) && a.late() && a.base()[0] == Album::BLANK);
  slow.hold(pack.ends[5], pack.ends[6]);   // then its own half
  CHECK(a.load(C::Cover) && a.late() && a.base()[0] == Album::BLANK);
  slow.come();
  CHECK(a.load(C::Cover) && !a.late() && a.base()[0] == 0xabcd && a.base()[16] == 0x1234);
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

// From a page of the opening, the ports lead back to it.
void openingTravel() {
  Trip t;
  t.next();
  for (auto port : {S::Horta, S::Madalena}) {
    t.go(S::Menu);
    CHECK(t.card() == C::MenuEarly);
    t.travel(port);
    CHECK(t.card() == (port == S::Horta ? C::HortaOpening : C::PicoOpening));
    t.travel(S::Lisbon);
    CHECK(t.at.scene == S::Arrival && t.at.page == 1);
  }
  t.next();
  t.travel(S::Madalena);
  t.trail[t.depth++] = {S::Arrival, S::Lisbon, 0};   // an older save can hold a second title page above it
  CHECK(t.card() == C::PicoOpening);
  t.travel(S::Lisbon);
  CHECK(t.at.scene == S::Arrival && t.at.page == 2);
}

// Lisbon leads back to the letter's second page until its own button has been pressed.
Trip letterKept(Trip t) {
  t.go(S::Favor);
  t.travel(S::Horta);
  CHECK(t.goal() == 5 && t.card() == C::HortaLetter);
  t.travel(S::Madalena);
  CHECK(t.card() == C::PicoLetter);
  t.back();
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Favor);   // the page the player left, not the street past it
  for (Scene s : {S::Menu, S::Globe, S::Atlantic}) t.go(s);
  t.travel(S::Lisbon);
  CHECK(t.card() == C::Favor);
  Trip late = t;
  late.clues |= Trip::TILE;
  late.travel(S::Horta);
  late.travel(S::Lisbon);
  CHECK(late.at.scene == S::Lisbon);   // read again after the tiles, it no longer holds the way home
  t.travel(S::Horta);
  for (Scene s : {S::Journal, S::Letter, S::Favor}) t.go(s);
  t.travel(S::Lisbon);   // its own button goes on, on an island too
  CHECK(t.card() == C::StreetGuide);
  return t;
}

void earlyTravel() {
  Trip t;
  CHECK(t.valid() && t.goal() == 0);
  t.back();
  CHECK(t.card() == C::MenuEarly);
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
  CHECK(t.at.scene == S::Arrival && t.at.page == 1 && !t.contains(S::Harbour));   // the story begins
  t.back();
  CHECK(t.card() == C::Cover);
  t = letterKept(t);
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

// Lisbon on the title's map does what Begin does, and only until the story has begun.
void lisbonBegins() {
  Trip begin, map;
  begin.next();
  for (Scene s : {S::Globe, S::Atlantic}) map.go(s);
  map.travel(S::Lisbon);
  CHECK(map.valid() && map.card() == begin.card() && !map.depth);
  map.next();
  map.next();
  const auto cafe = map.card();
  for (Scene s : {S::Menu, S::Globe, S::Atlantic}) map.go(s);
  map.travel(S::Lisbon);   // back to the page the player left, straight away or by way of an island
  CHECK(map.valid() && map.card() == cafe && !map.depth);
  for (Scene s : {S::Menu, S::Globe, S::Atlantic, S::Islands}) map.go(s);
  map.travel(S::Madalena);
  map.travel(S::Horta);
  map.go(S::Harbour);
  map.travel(S::Lisbon);
  CHECK(map.valid() && map.card() == cafe && !map.depth && map.visited == 3);
  map.go(S::Letter);
  for (Scene s : {S::Menu, S::Globe, S::Atlantic}) map.go(s);
  map.travel(S::Lisbon);
  CHECK(map.card() == C::Letter);
  map.back();
  CHECK(map.card() == cafe);
  while (map.at.page) map.back();   // The title begins the story again.
  for (Scene s : {S::Globe, S::Atlantic}) map.go(s);
  map.travel(S::Lisbon);
  CHECK(map.card() == begin.card() && !map.depth);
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
  t.travel(S::Lisbon);
  CHECK(t.card() == C::StrollGuide);
  t.next();
  CHECK(t.card() == C::Stroll);   // the shop is done, so the street no longer sends the kid there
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
  t.travel(S::Lisbon);
  CHECK(t.card() == C::StrollGuide);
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
  const pt_services* svc = nullptr;

  void open(const void* save = nullptr, bool demo = false, size_t len = sizeof(Save)) {
    SaveSlot slot{save, save ? len : 0};
    AppEnter enter{&player, &player, &slot, 1, ms / 1000, ms};
    enter.teach = &teacher;
    enter.demo = demo;
    if (svc) enter.svc = svc;
    game.enter(enter);
    game.render();
  }

  Save save() {
    const void* data;
    size_t len;
    CHECK(game.takeSave(&data, &len, true));
    CHECK(len == sizeof(Save) && os::save::mine(data, len, MAGIC, 3));
    Save out;
    memcpy(&out, data, len);
    CHECK(out.trip.valid() && out.north.valid());
    return out;
  }

  void step(bool down, int x, int y, unsigned elapsed = 50) {
    ms += elapsed;
    game.update(ms / 1000, ms, finger.step(down, x, y, ms));
    game.render();
  }

  void tap(int x, int y, unsigned pause = 450) {
    step(true, x, y, pause);
    step(false, x, y);
  }
  void drag(int x, int y, int endX, int endY) {
    step(true, x, y, 450);
    step(true, endX, endY);
    step(true, endX, endY, 100);   // held still: no glide
    step(false, endX, endY);
  }
  void press(Cmd cmd) { tap(20 + int(cmd), 80); }
  void path(std::initializer_list<Cmd> route) {
    for (auto cmd : route) press(cmd);
  }
  void goHome() { step(false, 0, 0, 500); press(Cmd::Home); }   // it ignores a burst of taps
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

// A page that breaks halfway comes whole from the other file, whatever was already decoded.
void wholeFallback() {
  namespace fs = std::filesystem;
  char dir[] = "/tmp/island-sd-XXXXXX";
  CHECK(mkdtemp(dir) && setenv("PORTHOLE_ISLAND_SD", dir, 1) == 0);
  const auto sub = fs::path(dir) / "porthole";
  CHECK(fs::create_directory(sub));
  auto rows = [](Pack& pack, unsigned colour) {
    for (unsigned i = 0; i < 10; ++i)
      pack.index[int(C::Hello)].base[i] = pack.compress(std::vector<uint16_t>(480 * 48, uint16_t(colour + i)));
  };
  Pack cached, manual;
  rows(cached, 0x6000);
  rows(manual, 0x5000);
  cached.data[cached.index[int(C::Hello)].base[7].offset - sizeof(Pack::Header) - sizeof(cached.index)] ^= 1;
  cached.write(Pack::None, (sub / (std::string("island-") + PACK_ID + ".bin")).c_str());
  manual.write(Pack::None, (sub / "island.bin").c_str());
  for (int ahead : {0, 3}) {
    Album album;
    album.bind(pt_services_table());
    CHECK(album.load(C::Cover));
    album.anticipate(C::Hello);
    for (int i = 0; i < ahead; ++i) album.prefetch();
    CHECK(album.load(C::Hello, false) && !packStatus().busy());
    for (unsigned i = 0; i < 10; ++i) CHECK(album.base()[480 * 48 * i] == 0x5000 + i);
  }
  CHECK(!unsetenv("PORTHOLE_ISLAND_SD"));
  fs::remove_all(dir);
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

// The player's side of a slow page: blank, then text and buttons, then the picture. A quick one opens as usual.
// A finger that was down before the page came cannot press what it did not see.
void lateFinger() {
  Pack pack;
  auto& page = pack.index[int(C::CardFromInes)];
  page.base[0] = pack.compress(std::vector<uint16_t>(480 * 48, 0x1111));
  pack.write();
  for (unsigned wait : {200, 400}) {
    for (bool all : {false, true}) {   // with only a row still to come, or nothing at all
      Slow slow;
      slow.come();
      Console c;
      c.svc = &slow.svc;
      c.open();
      c.press(Cmd::Next);
      c.step(false, 0, 0, 1600);
      all ? slow.hold(0, UINT32_MAX) : slow.hold(page.base[0]);
      c.press(Cmd::Next);
      c.step(true, 20 + int(Cmd::Next), 80, 100);
      c.step(true, 20 + int(Cmd::Next), 80, wait);
      slow.come();
      c.step(true, 20 + int(Cmd::Next), 80);
      c.step(false, 20 + int(Cmd::Next), 80);
      CHECK(!strcmp(c.game.screenName(), "arrival.2"));
      c.step(false, 0, 0, 1600);
      c.press(Cmd::Next);
      CHECK(!strcmp(c.game.screenName(), "arrival.3"));
      c.game.leave();
    }
  }
}

void latePlay() {
  Pack pack;
  auto& page = pack.index[int(C::Hello)];
  page.base[0] = pack.compress(std::vector<uint16_t>(480 * 48, 0x1111));
  pack.write();
  Slow slow;
  Console c;
  c.svc = &slow.svc;
  c.open();
  CHECK(!strcmp(c.game.screenName(), "card.1"));
  c.step(false, 0, 0, 400);
  CHECK(!strcmp(c.game.screenName(), "card.1") && c.game.surface() == SURFACE_INDEXED);
  c.tap(80, 112);   // no Retry here
  c.tap(80, 8);
  CHECK(c.game.wantsHome());
  slow.come();
  c.step(false, 0, 0);
  CHECK(!strcmp(c.game.screenName(), "arrival.0") && panel[480 * 240] == 0x1000);

  slow.hold(page.base[0]);
  c.press(Cmd::Next);
  CHECK(panel[0] == Album::BLANK && panel[480 * 240] == Album::BLANK);   // blank for a moment
  slow.come();
  c.step(false, 0, 0);
  CHECK(panel[0] == 0x2345);                                  // nearly here: the picture alone first, as on a board
  c.step(false, 0, 0, 1600);
  CHECK(panel[0] == 0x1111);

  c.press(Cmd::Back);
  c.game.leave();
  c.open();
  slow.hold(page.base[0]);
  c.press(Cmd::Next);
  c.step(false, 0, 0, 400);
  CHECK(panel[0] == Album::BLANK && panel[480 * 240] == 0x1000);    // the text while the top is on its way
  slow.come();
  c.step(false, 0, 0);
  CHECK(panel[0] == 0x1111 && !slow.repair);                  // the text stays up
  slow.hold(page.base[0]);
  c.press(Cmd::Back);
  c.press(Cmd::Next);
  c.step(false, 0, 0, 400);
  CHECK(panel[0] == Album::BLANK);
  c.press(Cmd::Next);                                         // its buttons work before the picture is in
  CHECK(!strcmp(c.game.screenName(), "arrival.2") && c.save().trip.card() == C::CardFromInes);
  slow.come();
  c.game.leave();
}

void lateIceland() {
  Pack pack;
  pack.write();
  Slow slow;
  slow.come();
  Console c;
  c.svc = &slow.svc;
  c.open();
  c.path({Cmd::Menu, Cmd::Iceland});
  slow.hold(pack.index[int(C::N_tart)].extra[0]);
  c.press(Cmd::Resume);
  CHECK(panel[480 * 240] == Album::BLANK);
  c.step(false, 0, 0, 400);
  CHECK(!strcmp(c.game.screenName(), "ntart.0") && panel[480 * 240] == 0x1000);
  c.press(Cmd::Reveal);
  CHECK(panel[480 * 240] == 0x1000);   // no full picture yet
  slow.come();
  c.step(false, 0, 0, 800);   // a tap in the same place needs a pause
  CHECK(panel[480 * 240] == 0x1000);
  c.press(Cmd::Reveal);
  CHECK(panel[480 * 240] == 0x2345 && !slow.repair);
  c.game.leave();
}

struct Line {   // a stream whose pieces come when the test says so
  static inline std::vector<uint32_t> asked;
  static constexpr uint32_t SIZE = 40 * Stream::PIECE + 10;
  Stream s;
  uint8_t out[4];
  Line() { asked.clear(); s.open(SIZE, [](uint32_t piece) { asked.push_back(piece); }); }
  int32_t read(uint32_t piece) { return s.read(piece * Stream::PIECE, out, 4); }
  void come(uint32_t piece) {
    const uint32_t n = piece == 40 ? 10 : Stream::PIECE;
    auto* at = s.arrive(piece, n);
    CHECK(at);
    memset(at, int(piece), n);
  }
  std::vector<uint32_t> pump() { s.pump(); return std::exchange(asked, {}); }
};
using Pieces = std::vector<uint32_t>;

void streamReads() {
  Line l;
  CHECK(l.s.read(Line::SIZE - 2, l.out, 3) == 0 && l.s.read(UINT32_MAX, l.out, 1) == 0 && l.s.read(0, l.out, 0) == 0);
  CHECK(l.pump().empty() && l.read(0) == -1);
  CHECK(l.pump() == Pieces{0});   // nothing beside what is shown
  CHECK(!l.s.arrive(0, 7) && !l.s.arrive(9, Stream::PIECE) && !l.s.arrive(99, Stream::PIECE));
  l.come(0);
  CHECK(l.s.read(Stream::PIECE - 2, l.out, 4) == -1 && l.pump() == Pieces{1});
  l.come(1);
  CHECK(l.s.read(Stream::PIECE - 2, l.out, 4) == 1 && l.out[1] == 0 && l.out[2] == 1);
  CHECK(l.s.read(Line::SIZE - 12, l.out, 4) == -1 && l.pump() == (Pieces{40, 39}));
  l.come(39);
  l.come(40);
  CHECK(l.s.read(Line::SIZE - 12, l.out, 4) == 1);
}

void streamOrder() {
  Line l;
  auto page = [&] { for (uint32_t i : {30, 20, 10, 10}) l.read(i); };
  page();
  CHECK(l.pump() == (Pieces{10, 20}));   // the last wish of a page comes first
  page();
  CHECK(l.pump().empty());
  l.s.lost(10);
  page();
  CHECK(l.pump() == Pieces{10});
  l.come(10);
  l.come(20);
  page();
  CHECK(l.pump() == Pieces{30});

  // Once the page is in, the way ahead follows without another read, and no more than that.
  CHECK(l.read(10) == 1 && l.pump() == (Pieces{11, 12, 13, 14, 15}));   // 30 is still on its way
  for (uint32_t i = 11; i < 16; ++i) l.come(i);
  for (int i = 0; i < 40; ++i)
    for (auto piece : l.pump()) {
      CHECK(piece < 10 + Stream::AHEAD);
      l.come(piece);
    }
  CHECK(l.read(10 + Stream::AHEAD - 1) == 1 && l.read(10 + Stream::AHEAD) == -1);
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
  c.path({Cmd::Menu, Cmd::Journal, Cmd::Menu});
  c.goHome();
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
  c.step(true, 80, 137, 80);
  c.step(false, 80, 137);
  CHECK(c.save().trip.card() == C::Whale);   // A double tap must not skip the picture.
  c.step(false, 0, 0, 500);
  c.tap(80, 137);
  CHECK(c.save().trip.card() == C::WhaleMore);
  c.path({Cmd::Balcony, Cmd::Next});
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

// After the end everyone greets a friend, not a new sailor.
void townsAgain(Trip t) {
  t.travel(S::Madalena);
  CHECK(t.card() == C::PicoAgain);
  t.next();
  CHECK(t.card() == C::Port);
  t.go(S::Deckhand);
  CHECK(t.card() == C::CrewAgain);
  t.travel(S::Horta);
  t.go(S::Boat);
  CHECK(t.card() == C::BoatAgain);
  t.back();
  t.go(S::Harbour);
  CHECK(t.card() == C::Mural);
  t.next();
  CHECK(t.card() == C::SendAgain);
  t.travel(S::Lisbon);
  t.go(S::Studio);
  t.go(S::Ending);
  t.go(S::Gift);
  CHECK(t.card() == C::Gift);
  t.back();
  CHECK(t.card() == C::EndingAgain);
  t.travel(S::Lisbon);   // The journal read during an earlier stay is not the way back from this one.
  t.go(S::Menu);
  t.go(S::Journal);
  t.back();
  CHECK(t.at.scene == S::Menu);
  t.back();
  CHECK(t.at.scene == S::Lisbon);
}

void returnHome(Console& c) {
  c.path({Cmd::Next, Cmd::TravelLisbon, Cmd::Next, Cmd::Cafe, Cmd::Report, Cmd::Rethink, Cmd::Compare});
  c.drag(80, 104, 115, 102);
  c.path({Cmd::Report, Cmd::Ending});
  CHECK(c.save().trip.card() == C::Ending);
  c.path({Cmd::Gift, Cmd::Next, Cmd::North, Cmd::Next});
  const auto finished = c.save().trip;
  townsAgain(finished);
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
  c.path({Cmd::Menu, Cmd::Replay, Cmd::Iceland});
  CHECK(c.save().north.active);
  c.press(Cmd::Portugal);   // Lisbon, not the journal that lay over the mail from Iceland
  CHECK(bookmark.at.scene == S::Journal && c.save().trip.card() == C::Stroll);
  c.press(Cmd::Journal);
  c.path({Cmd::Compare, Cmd::Report});
  CHECK(c.save().trip.card() == C::Report);
  c.path({Cmd::TravelLisbon, Cmd::Next, Cmd::Cafe, Cmd::Report});
  CHECK(c.save().trip.card() == C::EndingAgain);
  c.path({Cmd::TravelLisbon, Cmd::Next, Cmd::Tram, Cmd::Studio});
  CHECK(c.save().trip.card() == C::EndingAgain);
  c.path({Cmd::Journal, Cmd::Reset, Cmd::Erase});
  CHECK(c.save().trip.card() == C::Cover);
  c.goHome();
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
  c.tap(86, 76);
  c.drag(80, 80, 30, 80);
  c.tap(80, 14);   // Recenter on Portugal.
  c.tap(80, 14);
  CHECK(c.save().trip.card() == C::Atlantic0);
  c.path({Cmd::Next, Cmd::Globe});
  c.tap(80, 14);
  CHECK(c.save().trip.card() == C::Atlantic0);
  c.path({Cmd::PinIslands, Cmd::Next, Cmd::Atlantic, Cmd::PinIslands});
  CHECK(c.save().trip.card() == C::Islands0);
  c.path({Cmd::IslandHorta, Cmd::TravelLisbon});
  CHECK(!strcmp(c.game.screenName(), "arrival.1"));   // the story begins
  c.path({Cmd::Menu, Cmd::Journal, Cmd::Resume});
  CHECK(!strcmp(c.game.screenName(), "arrival.1"));
  c.game.leave();
  const auto* body = events();
  CHECK(strstr(body, R"("spins":3)") && strstr(body, R"("inspect":1)"));
  CHECK(strstr(body, R"("miss":1)") && strstr(body, R"("via":"pin")"));
}

// The two streets with the photos in hand share one shop door: first to show them, then to see Inês again.
void shopDoor() {
  Pack pack;
  pack.write();
  for (auto [clues, door, shown] : {std::tuple{127, Cmd::Report, "report.0"}, {255, Cmd::Studio, "ending.0"}}) {
    Save s;
    s.trip.clues = clues;
    s.trip.at = {S::Lisbon, S::Lisbon, 1};
    s.trip.progress = {{0, 1, 2, 3}, {0, 0, 0, 0}, 511};
    seal(s);
    Console c;
    c.open(&s);
    c.press(door);
    CHECK(!strcmp(c.game.screenName(), shown));
    c.game.leave();
  }
}

// The street's guess is the shop. A press on the tram reads the tram while the finger is still down.
void pressAims() {
  Pack pack;
  for (auto [card, color] : {std::pair{C::Tram, 0x1111}, {C::Studio, 0x3333}, {C::Street, 0x5555}})
    pack.index[int(card)].base[0] = pack.compress(std::vector<uint16_t>(480 * 48, color));
  std::vector<uint16_t> taps(12800);
  auto* cells = reinterpret_cast<uint8_t*>(taps.data()) + 160 * 80 + 20;
  cells[int(Cmd::Studio)] = int(Cmd::Studio);
  cells[int(Cmd::Next)] = cells[int(Cmd::Next) + 1] = int(Cmd::Next);
  pack.index[int(C::StreetGuide)].taps = pack.compress(taps);
  cells[int(Cmd::Next)] = cells[int(Cmd::Tram)] = int(Cmd::Tram);   // on the street the tram is where Explore was
  cells[int(Cmd::Back)] = int(Cmd::Back);
  pack.index[int(C::Street)].taps = pack.compress(taps);
  pack.write();
  static unsigned reads;
  pt_services svc = *pt_services_table();
  svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) {
    ++reads;
    return pt_services_table()->island_read(f, off, dst, n);
  };
  Save s;
  s.trip.clues = Trip::LETTER;
  s.trip.at = {S::Lisbon, S::Lisbon, 0};
  seal(s);
  Console c;
  c.svc = &svc;
  c.open(&s);
  auto idle = [&] { c.step(false, 0, 0, 1600); for (int i = 0; i < 30; ++i) c.step(false, 0, 0); reads = 0; };
  const int tram = 20 + int(Cmd::Tram);
  idle();
  c.press(Cmd::Next);
  CHECK(!strcmp(c.game.screenName(), "lisbon.1") && !reads);   // Explore, not the shop behind it
  for (bool down : {true, true, false}) c.step(down, 20 + int(Cmd::Next), 80);
  CHECK(!strcmp(c.game.screenName(), "lisbon.1"));
  idle();   // the second tap of a double tap opens nothing: the guess is the shop
  c.press(Cmd::Studio);
  CHECK(!strcmp(c.game.screenName(), "studio.0") && !reads);
  c.press(Cmd::Back);
  idle();
  c.step(true, tram, 80, 450);
  CHECK(!reads);   // the button lights first
  for (int i = 0; i < 4; ++i) c.step(true, tram, 80);
  CHECK(reads);
  c.step(true, 90, 150);
  c.step(false, 90, 150);
  idle();   // slid off: the shop again
  c.press(Cmd::Studio);
  CHECK(!strcmp(c.game.screenName(), "studio.0") && !reads);
  c.press(Cmd::Back);
  idle();
  c.step(true, tram, 80, 450);
  for (int i = 0; i < 12; ++i) c.step(true, tram, 80);
  reads = 0;
  c.step(false, tram, 80);
  CHECK(!strcmp(c.game.screenName(), "tram.0") && !reads);
  c.game.leave();
  shopDoor();
}

// Use a real v1 envelope: its final four bytes now overlap Iceland's solved bits.
void migration() {
  Console c;
  // Fixed v1 offsets and scene IDs, independent of the current struct.
  uint8_t v1[152]{};
  v1[8] = 2;   // Favor
  for (int i = 9; i < 131; i += 3) v1[i] = 3;  // Lisbon
  v1[131] = 1; // One previous scene
  v1[134] = 1; // Letter
  const uint8_t tiles[] = {3, 2, 0, 1, 3, 1, 2, 0};
  memcpy(v1 + 136, tiles, sizeof tiles);
  v1[146] = 18; // Boat
  os::save::seal(v1, sizeof v1, 0x49534c31, 1);
  c.open(v1, false, sizeof v1);
  c.path({Cmd::Menu, Cmd::Iceland});
  const auto upgraded = c.save();
  CHECK(upgraded.head.version == 3 && upgraded.trip.card() == C::Favor);
  CHECK(upgraded.north.active && !upgraded.north.solved && upgraded.north.card(false) == C::N_tart);
  c.game.leave();

  auto broken = upgraded;
  broken.north.page[0] = 255;
  seal(broken);
  c.open(&broken);
  c.press(Cmd::Menu);
  auto recovered = c.save();
  CHECK(!recovered.north.active && recovered.trip.has(Trip::LETTER));
  c.game.leave();

  Save old;
  os::save::seal(&old, sizeof old, MAGIC, 1);   // Correct CRC, wrong size for the version.
  c.open(&old);
  CHECK(!strcmp(c.game.screenName(), "arrival.0"));
  c.game.leave();
}

Save northAt(Card target) {
  Save s;
  s.north.active = 1;
  while (s.north.card(false) != target && s.north.card(false) != C::N_end) s.north.next();
  CHECK(s.north.card(false) == target);
  seal(s);
  return s;
}

// The same in Iceland, where a button can also be left for the picture that a tap uncovers.
void northPressAims() {
  auto s = northAt(C::N_country);
  const C next = s.north.upcoming(false);
  Pack pack;
  for (auto [card, color] : {std::pair{next, 0x1111}, {C::N_menu0, 0x3333}, {s.north.photos(), 0x5555}, {C::N_country, 0x6666}})
    pack.index[int(card)].base[0] = pack.compress(std::vector<uint16_t>(480 * 48, color));
  pack.write();
  static unsigned reads;
  pt_services svc = *pt_services_table();
  svc.island_read = [](void* f, uint32_t off, void* dst, uint32_t n) {
    ++reads;
    return pt_services_table()->island_read(f, off, dst, n);
  };
  Console c;
  c.svc = &svc;
  c.open(&s);
  auto idle = [&] { c.step(false, 0, 0, 1600); for (int i = 0; i < 30; ++i) c.step(false, 0, 0); reads = 0; };
  auto hold = [&](Cmd cmd) { for (int i = 0; i < 14; ++i) c.step(true, 20 + int(cmd), 80); };
  idle();
  hold(Cmd::Menu);
  CHECK(reads);
  c.step(true, 20 + int(Cmd::Reveal), 80);
  c.step(false, 0, 0);
  CHECK(!strcmp(c.game.screenName(), "ncountry.0"));
  idle();
  c.press(Cmd::Next);
  CHECK(strcmp(c.game.screenName(), "ncountry.0") && !reads);
  c.press(Cmd::Back);
  for (auto cmd : {Cmd::Menu, Cmd::Album}) {   // each opens with nothing left to read
    const std::string from = c.game.screenName();
    idle();
    hold(cmd);
    reads = 0;
    c.step(false, 0, 0);
    CHECK(from != c.game.screenName() && !reads);
  }
  c.game.leave();
}

// Pages with a Back and a Next wide enough to slide along.
void wideButtons(Pack& pack, std::initializer_list<Card> cards) {
  std::vector<uint16_t> taps(12800);
  auto* cells = reinterpret_cast<uint8_t*>(taps.data());
  for (int y = 20; y < 60; ++y) memset(cells + 160 * y + 60, int(Cmd::Back), 40);
  for (int y = 100; y < 140; ++y) memset(cells + 160 * y + 60, int(Cmd::Next), 40);
  for (auto card : cards) pack.index[int(card)].taps = pack.compress(taps);
  pack.write();
}

// Whatever is lit at the lift opens. Out of the button, and on a globe that a drag has turned, nothing is lit.
void litButtons() {
  Pack pack;
  wideButtons(pack, {C::Letter, C::Globe, C::N_country, C::N_globe});
  Save letter;
  letter.trip.at = {S::Letter, S::Lisbon, 0};
  seal(letter);
  Save globe = letter;
  globe.trip.at.scene = S::Globe;
  seal(globe);
  auto slide = [](const Save& from, int x, std::initializer_list<int> path) {
    Console c;
    c.open(&from);
    const std::string was = c.game.screenName();
    c.step(false, 0, 0, 1600);
    c.step(true, x, 120);
    for (int to : path) c.step(true, to, 120);
    c.step(false, 0, 0);
    const bool turned = was != c.game.screenName();
    c.game.leave();
    return turned;
  };
  for (const auto& story : {letter, northAt(C::N_country)}) {
    CHECK(slide(story, 65, {77, 95}));        // along the button
    CHECK(slide(story, 65, {40, 65}));        // off it and back
    CHECK(!slide(story, 65, {77, 110}));      // off it
    CHECK(!slide(story, 110, {90, 80}));      // onto it
  }
  for (const auto& world : {globe, northAt(C::N_globe)}) {
    CHECK(slide(world, 65, {}));
    CHECK(!slide(world, 65, {77, 95}));
    CHECK(!slide(world, 65, {95, 65}));
  }
}

// A double tap with a slide in it still turns one page, by whichever end the second touch lands.
void slidDoubleTap() {
  Pack pack;
  wideButtons(pack, {C::CardFromInes, C::Invite, C::Flight});
  auto twice = [](int from, int to, int again, int last) {
    Console c;
    Save s;
    s.trip.at = {S::Arrival, S::Lisbon, 2};
    seal(s);
    c.open(&s);
    c.step(false, 0, 0, 1600);
    for (int x : {from, to}) c.step(true, x, 120);
    c.step(false, 0, 0);
    CHECK(!strcmp(c.game.screenName(), "arrival.3"));
    for (int x : {again, last}) c.step(true, x, 120);
    c.step(false, 0, 0);
    CHECK(!strcmp(c.game.screenName(), "arrival.3"));
    c.step(false, 0, 0, 1600);
    c.step(true, last, 120);
    c.step(false, 0, 0);
    CHECK(!strcmp(c.game.screenName(), "arrival.4"));
    c.game.leave();
  };
  twice(65, 65, 65, 65);
  twice(65, 65, 65, 85);
  twice(65, 85, 65, 65);
  twice(65, 85, 85, 85);
  twice(65, 85, 85, 65);
}

void northCardSwap(Pack& pack) {
  Console c;
  auto s = northAt(C::N_envelope);
  c.open(&s);
  c.game.suspend();
  pack.write(Pack::WrongLayout);
  c.press(Cmd::Choice0);
  CHECK(c.game.surface() == SURFACE_INDEXED);
  pack.write();
  c.step(false, 0, 0, 5100);
  CHECK(!strcmp(c.game.screenName(), "nenvelope.0") && c.save().north.card(false) == C::N_envelope_1);
  c.path({Cmd::Choice0, Cmd::Choice0});
  CHECK(c.game.saveUrgent() && c.save().north.card(false) == C::N_meet);
  c.game.leave();
}

void northOpening() {
  Console c;
  c.open();
  c.path({Cmd::Menu, Cmd::Iceland});
  CHECK(!strcmp(c.game.screenName(), "ntitle.0"));
  c.press(Cmd::Resume);
  CHECK(!strcmp(c.game.screenName(), "ntart.0") && panel[0] == 0x2345);
  c.step(false, 0, 0, 780);
  CHECK(panel[0] == 0x1000 && panel[3] == 0x2345);  // Gradual caption reveal.
  c.step(false, 0, 0, 310);
  CHECK(panel[3] == 0x1000);
  c.press(Cmd::Reveal);
  CHECK(panel[0] == 0x2345 && c.save().north.seen);
  c.press(Cmd::Next);  // Viewing a full picture consumes the tap.
  CHECK(!strcmp(c.game.screenName(), "ntart.0") && panel[0] == 0x1000);
  c.path({Cmd::Back, Cmd::Resume, Cmd::Next});  // A tap during preview only dismisses it.
  CHECK(!strcmp(c.game.screenName(), "ntart.0"));
  c.press(Cmd::Next);
  CHECK(!strcmp(c.game.screenName(), "ncountry.0") && panel[0] == 0x2345);
  c.step(false, 0, 0, 1200);
  c.tap(80, 52);
  c.path({Cmd::Menu, Cmd::Title, Cmd::Portugal});
  CHECK(!strcmp(c.game.screenName(), "arrival.0"));
  c.path({Cmd::Next, Cmd::Menu, Cmd::Journal, Cmd::Menu, Cmd::Iceland, Cmd::Menu, Cmd::Title, Cmd::Portugal});
  CHECK(!strcmp(c.game.screenName(), "arrival.1"));   // the page under the journal
  c.press(Cmd::Back);
  c.path({Cmd::Iceland, Cmd::Resume});
  CHECK(!strcmp(c.game.screenName(), "ncountry.0"));
  c.path({Cmd::Menu, Cmd::Reset, Cmd::Back, Cmd::Back});
  CHECK(c.save().north.at == 1);
  c.path({Cmd::Menu, Cmd::Reset, Cmd::Erase});
  CHECK(c.game.saveUrgent() && c.save().north.far == 0);
  c.step(false, 0, 0, 1200);
  c.press(Cmd::Menu);
  c.goHome();
  CHECK(c.game.wantsHome());
  c.game.leave();
  auto body = events();
  CHECK(strstr(body, R"("reveal":1)") && strstr(body, R"("via":"reset")"));
}

// An unhurried double tap on any story button turns one page.
void again(Console& c, Cmd cmd) {
  const std::string shown = c.game.screenName();
  const auto pixel = panel[0];
  c.step(true, 20 + int(cmd), 80, 250);
  c.step(false, 0, 0, 80);
  CHECK(shown == c.game.screenName() && panel[0] == pixel);
}

// Before the tile, Madalena once had a second page. A save resting there opens on the one that is left.
void oldMadalena() {
  Save s = northAt(C::N_tart);
  s.north.active = 0;
  s.trip = Trip{};
  s.trip.travel(S::Madalena);
  s.trip.at.page = 1;
  seal(s);
  Console c;
  c.open(&s);
  CHECK(!strcmp(c.game.screenName(), "madalena.0"));
  c.game.leave();

  s.trip.go(S::Harbour);
  CHECK(s.trip.trail[s.trip.depth - 1].page == 1);
  seal(s);
  c.open(&s);
  c.press(Cmd::Back);   // from the ferry
  CHECK(!strcmp(c.game.screenName(), "madalena.0"));
  c.game.leave();
}

// The goal turns the globe to the place and then names it: a double tap does only the first.
void globeDoubleTap() {
  auto s = northAt(C::N_globe);
  Console c;
  c.open(&s);
  c.step(false, 0, 0, 1200);
  c.tap(80, 14);
  CHECK(!strcmp(c.game.screenName(), "nglobe.0"));
  c.tap(80, 14, 150);
  c.tap(80, 14, 150);
  CHECK(!strcmp(c.game.screenName(), "nglobe.0"));
  c.tap(80, 14);
  CHECK(strcmp(c.game.screenName(), "nglobe.0"));
  c.game.leave();
}

void northDoubleTap() {
  int turned = 0;
  for (auto s = northAt(C::N_tart); s.north.card(false) != C::N_end; s.north.next()) {
    seal(s);
    Console c;
    c.open(&s);
    c.step(false, 0, 0, 1200);
    c.press(Cmd::Next);
    again(c, Cmd::Next);
    again(c, Cmd::Next);   // Nor does a third tap.
    turned++;
    c.game.leave();
  }
  CHECK(turned > 20);

  auto s = northAt(C::N_country);
  Console c;
  c.open(&s);
  c.step(false, 0, 0, 1200);
  c.press(Cmd::Reveal);
  c.press(Cmd::Next);   // Brings the words back.
  again(c, Cmd::Next);
  c.path({Cmd::Menu, Cmd::Title, Cmd::Resume});
  again(c, Cmd::Next);
  c.press(Cmd::Menu);
  for (int i = 0; i < 8; ++i) c.press(Cmd::Home);   // It sits under the book. Only a pause lets it leave.
  CHECK(!c.game.wantsHome());
  c.goHome();
  CHECK(c.game.wantsHome());
  c.press(Cmd::Resume);
  c.path({Cmd::Menu, Cmd::Reset, Cmd::Back});
  c.step(true, 20 + int(Cmd::Back), 80, 250);
  c.step(false, 0, 0, 80);   // Back twice is deliberate.
  CHECK(!strcmp(c.game.screenName(), "ncountry.0"));
  c.game.leave();
}

// Taps that run on into a new page end its first look at the picture and leave the words up.
void northWordsStay() {
  auto s = northAt(C::N_tart);
  Console c;
  c.open(&s);
  c.step(false, 0, 0, 1200);
  c.press(Cmd::Next);
  CHECK(!strcmp(c.game.screenName(), "ncountry.0") && panel[0] == 0x2345);
  for (int i = 0; i < 12; ++i) {
    c.tap(20 + int(Cmd::Reveal), 80, i % 3 * 250 + 100);
    CHECK(panel[0] == 0x1000);
  }
  c.step(false, 0, 0, 500);
  c.press(Cmd::Reveal);   // After a pause the picture is one tap away, and so are the words.
  CHECK(panel[0] == 0x2345);
  c.press(Cmd::Reveal);
  CHECK(panel[0] == 0x1000);
  c.game.leave();
}

void northCrossing() {
  auto s = northAt(C::N_envelope);
  Console c;
  c.open(&s);
  c.press(Cmd::Choice0);
  again(c, Cmd::Choice0);   // The next choice has the same place.
  auto saved = c.save();
  CHECK(saved.north.card(false) == C::N_envelope_1);
  c.game.leave();
  c.open(&saved);
  c.path({Cmd::Choice0, Cmd::Choice0});
  CHECK(c.save().north.card(false) == C::N_meet);
  c.press(Cmd::Back);   // Before Akureyri, Back opens the finished page as it was left.
  CHECK(!strcmp(c.game.screenName(), "nenvelope.0") && c.save().north.card(false) == C::N_envelope_3);
  c.path({Cmd::Choice0, Cmd::Next});
  CHECK(!strcmp(c.game.screenName(), "nglobe.0"));
  c.tap(40, 75);
  c.tap(58, 56);
  c.tap(80, 14);
  c.tap(78, 72);
  CHECK(c.save().north.card(false) == C::N_towns);
  c.press(Cmd::Choice0);
  c.press(Cmd::Choice0);  // Wrong landmark. Keep the first selection while the hint is visible.
  CHECK(c.save().north.card(false) == C::N_towns_1);
  c.path({Cmd::Choice2, Cmd::Choice0});
  auto landed = c.save().north;
  CHECK(landed.card(false) == C::N_flight && landed.marks() == 1);
  c.press(Cmd::Back);
  CHECK(!strcmp(c.game.screenName(), "ntowns.0"));
  c.press(Cmd::Back);
  CHECK(!strcmp(c.game.screenName(), "nglobe.0"));
  c.tap(80, 14);   // Iceland is still in view, one tap away.
  CHECK(!strcmp(c.game.screenName(), "ntowns.0"));
  c.path({Cmd::Back, Cmd::Back});
  CHECK(!strcmp(c.game.screenName(), "nmeet.0"));
  c.game.leave();
  auto body = events();
  CHECK(strstr(body, R"("scene":"nenvelope.0","goal":"iceland","mode":"resume","to":"nmeet.0","via":"solved")"));
  CHECK(strstr(body, R"("scene":"ntowns.0","goal":"iceland","mode":"resume","to":"nflight.0","via":"solved")"));
  CHECK(strstr(body, R"("spins":1)"));
}

void northRoad() {
  Console c;
  auto s = northAt(C::N_road);
  s.north.maps.turns = 1 << 4;   // One bridge to turn.
  seal(s);
  c.open(&s);
  c.tap(80, 132);
  CHECK(!c.save().north.maps.drive());
  c.tap(72, 107);
  CHECK(c.save().north.maps.drive());
  c.tap(80, 132);
  CHECK(c.save().north.act() == 1);
  c.path({Cmd::Back, Cmd::Again});
  CHECK(!c.save().north.maps.drive());
  c.game.leave();

  s = northAt(C::N_other);
  c.open(&s);
  c.press(Cmd::Next);
  CHECK(!strcmp(c.game.screenName(), "nclock.0") && panel[0] == 0x2345);  // Preview the new camera.
  c.step(false, 0, 0, 1200);
  c.press(Cmd::Next);
  CHECK(!strcmp(c.game.screenName(), "ndad.0") && panel[0] == 0x1000);  // Same camera, no second preview.
  c.game.leave();
  CHECK(strstr(events(), R"("goal":"falls")"));
}

void northDucks() {
  Console c;
  auto s = northAt(C::N_ducks);
  c.open(&s);
  c.drag(80, 60, 80, 90);
  auto moved = c.save();
  CHECK((moved.north.maps.flock[0] & 31) == 19 && moved.north.maps.flock[1]);
  c.game.leave();
  c.open(&moved);   // The rescue continues where it stopped.
  c.game.render();
  auto idle = std::vector<uint16_t>(panel, panel + 480 * 480);
  auto lit = [&] { c.game.render(); return memcmp(panel, idle.data(), idle.size() * 2) != 0; };
  CHECK(!lit());
  c.drag(80, 90, 120, 92);   // The bank is on the right.
  CHECK(lit());
  c.step(false, 0, 0, 1000);
  c.tap(132, 111);          // The mother duck.
  CHECK(lit());
  c.tap(80, 136);
  CHECK(c.save().north.maps.flock[0] == 9);
  c.game.leave();

  s = northAt(C::N_road);
  c.open(&s);
  c.drag(80, 60, 80, 90);
  const void* data;
  size_t len;
  CHECK(!c.game.takeSave(&data, &len, true));   // Roads answer taps alone.
  c.game.leave();
}

// The swim and the rest in the nest only show what the save already holds.
void northSwim() {
  Console c;
  auto s = northAt(C::N_ducks);
  const void* data;
  size_t len;
  auto cell = [&] { return c.game.takeSave(&data, &len, true) ? static_cast<const Save*>(data)->north.maps.flock[0] & 31 : 0; };
  auto shown = [&] { c.game.render(); return std::vector<uint16_t>(panel, panel + 480 * 480); };
  c.open(&s);
  c.step(false, 0, 0, 1000);
  const auto start = shown();
  c.drag(80, 60, 80, 90);
  CHECK(cell() == 19);          // Counted before she gets there.
  const auto first = shown();
  c.step(false, 0, 0, 150);
  const auto middle = shown();
  CHECK(first != start && middle != first);
  c.step(false, 0, 0, 200);
  CHECK(shown() != middle);
  CHECK(cell() == 0);           // Arriving saves nothing.

  // A tap on Undo during a swim only ends it. So does a double tap.
  c.drag(120, 80, 80, 80);
  CHECK(cell() == 17);
  c.tap(80, 136, 60);
  c.tap(80, 136, 60);
  CHECK(cell() == 0);
  c.tap(80, 136, 500);
  CHECK(cell() == 19);
  // Two quick swipes are two moves.
  c.drag(120, 80, 80, 80);
  c.step(true, 80, 100, 60);
  c.step(true, 80, 70, 30);
  c.step(false, 80, 70, 30);
  CHECK(cell() == 2);
  // The second tap of a double tap on an arrow does not hurry the swim it began.
  c.step(false, 0, 0, 1000);
  c.tap(106, 44, 500);
  const auto off = shown();
  c.tap(106, 44, 60);
  c.step(false, 0, 0, 30);
  CHECK(cell() == 3 && shown() != off);
  c.game.leave();
}

// The page turns once the family has been seen in the nest, or on a tap.
void northNest() {
  auto s = northAt(C::N_ducks);
  s.north.maps.flock[1] = s.north.maps.flock[0];
  s.north.maps.flock[0] = 10 | 63 << 6;
  seal(s);
  auto page = [](Console& c) { return std::string(c.game.screenName()); };
  Console c;
  c.open(&s);
  c.drag(80, 60, 80, 90);
  CHECK(page(c) == "nducks.0" && c.game.saveUrgent());
  auto resting = c.save();
  CHECK(resting.north.card(false) == C::N_ducks);
  c.step(false, 0, 0, 250);
  c.step(false, 0, 0, 2450);
  CHECK(page(c) == "nducks.0");
  c.step(false, 0, 0, 60);
  CHECK(page(c) == "ncaptain.0" && c.game.saveUrgent());
  c.game.leave();

  c.open(&resting);
  c.press(Cmd::Back);
  CHECK(c.save().north.at + 1 == s.north.at);
  c.game.leave();

  c.open(&resting);   // Left in the nest: it is still there, then the page turns.
  CHECK(page(c) == "nducks.0");
  c.step(false, 0, 0, 2550);
  CHECK(page(c) == "ncaptain.0");
  c.game.leave();

  c.open(&s);
  c.drag(80, 60, 80, 90);
  for (int i = 0; i < 3; ++i) c.tap(80, 136, 150);   // Three fast taps are one: the nest stays.
  CHECK(page(c) == "nducks.0");
  c.game.leave();

  c.open(&s);
  c.drag(80, 60, 80, 90);
  c.tap(80, 136, 60);       // to the nest
  CHECK(page(c) == "nducks.0");
  c.tap(80, 136, 270);      // too soon to have seen it
  CHECK(page(c) == "nducks.0");
  c.tap(80, 136, 300);      // to the next page
  CHECK(page(c) == "ncaptain.0");
  c.tap(80, 136, 100);
  c.tap(80, 136, 100);
  CHECK(page(c) == "ncaptain.0" && c.save().north.at == s.north.at + 1);
  c.game.leave();
}

void northAlbum() {
  auto s = northAt(C::N_quiet);
  Console c;
  c.open(&s);
  c.press(Cmd::Next);   // A quick tap speeds the dive up, never skipping straight to Jón.
  c.tap(20 + int(Cmd::Next), 80, 80);
  CHECK(!strcmp(c.game.screenName(), "nquiet.0"));
  c.step(false, 0, 0, 550);
  CHECK(c.save().north.card(false) == C::N_dive);
  c.game.leave();
  c.open(&s);
  c.press(Cmd::Next);
  c.press(Cmd::Back);
  c.step(false, 0, 0, 900);
  CHECK(c.save().north.card(false) == C::N_watch);
  c.game.leave();
  c.open(&s);
  c.step(false, 0, 0, 7000);
  c.press(Cmd::Next);
  CHECK(c.save().north.card(false) == C::N_dive);
  c.game.leave();
  s = northAt(C::N_send);
  c.open(&s);
  c.path({Cmd::Choice0, Cmd::Choice3});
  auto last = c.save().north;
  CHECK(last.card(false) == C::N_last_pair && !strcmp(last.art(), "pair"));
  c.press(Cmd::Next);
  CHECK(c.save().north.marks() == 5 && !strcmp(c.game.screenName(), "nend.0"));
  c.path({Cmd::Album, Cmd::Choice1});
  CHECK(!strcmp(c.game.screenName(), "nprint.0"));
  c.press(Cmd::Album);
  CHECK(!strcmp(c.game.screenName(), "nalbum.0"));
  c.press(Cmd::Back);
  CHECK(!strcmp(c.game.screenName(), "nend.0"));
  c.path({Cmd::Menu, Cmd::Album, Cmd::Back});
  CHECK(!strcmp(c.game.screenName(), "nmenu.0"));
  c.game.leave();
  auto body = events();
  CHECK(strstr(body, R"("goal":"passengers")") && strstr(body, R"("to":"nend.0","via":"page","marks":5)"));
}

void northPrediction() {
  auto n = northAt(C::N_envelope).north;
  CHECK(n.upcoming(false) == C::Count);  // The first two routes diverge.
  n.choose(0);
  CHECK(n.upcoming(false) == C::N_envelope_3);
  n.choose(0);
  CHECK(n.upcoming(false) == C::N_meet);
  CHECK(n.card(false) == C::N_envelope_3 && !n.solved);
  CHECK(northAt(C::N_road).north.upcoming(false) == C::N_stop);
  n = northAt(C::N_send).north;
  n.choose(2);
  CHECK(n.upcoming(false) == C::N_last_whales && !n.post);
}

void northProgress() {
  NorthSave n;
  CHECK(n.valid() && n.photos() == C::N_album0);
  n.at = 1;
  CHECK(!n.valid());
  n.at = 0;
  n.solved = 1u << 20;
  CHECK(!n.valid());
  CHECK(northAt(C::N_portrait).north.photos() == C::N_album1);
  CHECK(northAt(C::N_harbour).north.photos() == C::N_album2);
  CHECK(northAt(C::N_watch).north.photos() == C::N_album3);
  n = northAt(C::N_group).north;
  n.win(2);
  CHECK(n.photos() == C::N_reverse);
  CHECK(n.card(false) == C::N_party_port && !strcmp(n.name(n.card(false)), "party"));
  n = northAt(C::N_group).north;
  n.win(1);
  CHECK(n.card(false) == C::N_party && n.photos() == C::N_album4);
  n = northAt(C::N_send).north;
  n.choose(2);
  n.choose(3);
  CHECK(n.card(false) == C::N_last_whales && !strcmp(n.art(), "whales"));
  n.next();
  n.next();
  CHECK(n.valid() && n.card(false) == C::N_end && n.photos() == C::N_album4);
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

void freeTrip() {
  Console c;
  // The last two-chapter format, before the passport. Fixed bytes, including a partly turned road.
  uint8_t old[208]{};
  old[8] = old[9] = 3;   // Lisbon
  old[134] = 1;          // Ines's letter
  const uint8_t tiles[] = {3, 2, 0, 1, 3, 1, 2, 0};
  memcpy(old + 136, tiles, sizeof tiles);
  old[146] = 18;         // Boat
  old[148] = 63;         // Six Iceland puzzles solved
  old[152] = 9;          // Duck trail
  old[174] = 1;          // One road bend left
  old[176] = 1;          // Iceland active
  old[177] = old[178] = 23; // At the road
  os::save::seal(old, sizeof old, 0x49534c31, 2);
  c.open(old,false,sizeof old);
  c.press(Cmd::Menu);
  c.tap(80,27);
  CHECK(!strcmp(c.game.screenName(),"world.0"));
  c.tap(52,122);
  c.tap(80,59);
  CHECK(!strcmp(c.game.screenName(),"hunt.0"));
  c.tap(60,65);
  c.tap(54,129);
  c.tap(105,56);
  CHECK(!strcmp(c.game.screenName(),"found.0"));
  c.tap(104,128);
  c.drag(44,62,80,98);
  c.tap(80,133);
  CHECK(!strcmp(c.game.screenName(),"peek.0"));
  auto mid = c.save();
  CHECK(mid.passport.stops[0].photos == 1 && mid.passport.stops[0].puzzle.tiles[0] == 3);
  CHECK(mid.north.card(false) == C::N_road && mid.trip.at.scene == S::Lisbon);
  CHECK(mid.north.maps.turns == 1 && mid.north.solved == 63 && mid.trip.has(Trip::LETTER));
  c.open(&mid);
  c.press(Cmd::Menu);
  c.tap(80,27);
  c.tap(131,41);
  c.tap(49,58);
  c.tap(104,128);
  for (int cell : {3,1,2,5}) {
    c.tap(44,62);
    c.tap(44+cell%3*36,62+cell/3*36);
  }
  CHECK(!strcmp(c.game.screenName(),"fixed.0"));
  CHECK(c.save().passport.stops[0].cards == 1);
  c.tap(33,31);
  CHECK(!strcmp(c.game.screenName(),"passport.0"));
  c.tap(33,31);
  c.tap(29,41);
  CHECK(!strcmp(c.game.screenName(),"nmenu.0"));
  c.press(Cmd::Back);
  CHECK(!strcmp(c.game.screenName(),"nroad.0"));
  c.game.leave();
}

void freePhotos() {
  Console c;
  c.open();
  c.tap(80,68);
  c.tap(108,122);
  c.tap(80,122);
  for (auto [x,y] : {std::pair{39,82},{123,56},{60,51},{93,17},{23,59}}) {
    c.tap(55,129);
    c.tap(x,y);
    CHECK(!strcmp(c.game.screenName(),"found.0"));
    c.tap(55,129);
  }
  auto s = c.save();
  CHECK(s.passport.stops[5].photos == 5 && s.trip.card() == C::Cover);
  s.passport.stops[0].photos = 255;
  s.passport.stops[5].puzzle.tiles[0] = 99;
  seal(s);
  c.open(&s);
  c.tap(80,68);
  c.tap(108,122);
  c.tap(80,59);
  c.tap(46,37); // Edge of the heart light, outside Back.
  auto next = c.save();
  CHECK(next.passport.stops[3].photos == 1 && next.passport.stops[5].puzzle.valid());
  c.tap(33,31);
  c.tap(33,31);
  c.tap(52,122);
  c.tap(80,59);
  c.tap(39,53); // Lisbon's first bonus close-up comes around again when the counter wraps.
  CHECK(!strcmp(c.game.screenName(),"found.0"));
  CHECK(c.save().passport.stops[0].photos == 6);
  c.game.leave();
}

void mediaTests() {
  blankCard();
  compactPages();
  badCompact();
  readAhead();
  pressAims();
  northPressAims();
  litButtons();
  slidDoubleTap();
  prefetchControls();
  streamReads();
  streamOrder();
  latePages();
  latePuzzles();
  lateGuess();
  lateGuessLasts();
  lateCompact();
  lateFinger();
  latePlay();
  wholeFallback();
  lateIceland();
}

int main() {
  gfx565::target(panel);
  mediaTests();
  Pack pack;
  pack.photoButton();
  offlineFallback(pack);
  retry(pack);
  badBlocks(pack);
  packServices();
  restore();
  migration();
  freeTrip();
  freePhotos();
  northProgress();
  northPrediction();
  northCardSwap(pack);
  earlyTravel();
  openingTravel();
  lisbonBegins();
  optionalStops();
  queue.begin(nullptr, "dev");
  queue.configure({.level = telemetry::PERSONAL, .token = "test"});
  telemetry::install(&queue);
  Console console;
  firstPlay(console);
  crossing(console);
  returnHome(console);
  detour();
  oldMadalena();
  globeDoubleTap();
  northDoubleTap();
  northWordsStay();
  northCrossing();
  northRoad();
  northDucks();
  northSwim();
  northNest();
  northAlbum();
  northOpening();
  telemetryModes();
  telemetry::install(nullptr);
  printf("test_island: %d checks passed\n", checks);
}
