// The one table behind AppEnter::svc (os/api/services.h), over the services the firmware, the sim or a test installed:
// telemetry's queue, lan::radio(), air::feed(), spool::scanner(), trace::sink(). Looked up on every call, so what is
// installed later counts.
#include "api/services.h"
#include <new>
#include <stddef.h>
#include <string.h>
#include <type_traits>
#include <unistd.h>
#include "asset_reader.h"
#include "fastmem.h"
#include "installed.h"
#include "island_card.h"
#ifdef __EMSCRIPTEN__
#include "island_stream.h"
#endif
#include "lines_writer.h"
#include "spool_scanner.h"
#include "telemetry_queue.h"
#include "trace.h"

namespace {
// The table's structs are these, field for field, so the bytes of one are the other.
template <class A, class B> constexpr bool twins() {
  return sizeof(A) == sizeof(B) && alignof(A) == alignof(B) && std::is_trivially_copyable<A>::value && std::is_trivially_copyable<B>::value;
}
static_assert(twins<pt_plane, air::Plane>() && offsetof(pt_plane, call) == offsetof(air::Plane, call) && offsetof(pt_plane, kind) == offsetof(air::Plane, kind), "pt_plane is air::Plane");
static_assert(sizeof(pt_sky) == sizeof(air::Snapshot) && offsetof(pt_sky, planes) == offsetof(air::Snapshot, planes), "pt_sky is air::Snapshot");
static_assert(PT_MAX_PLANES == air::MAX_PLANES, "pt_sky is air::Snapshot");
static_assert(twins<pt_spool, spool::Spool>() && offsetof(pt_spool, seq) == offsetof(spool::Spool, seq) && offsetof(pt_spool, state) == offsetof(spool::Spool, state), "pt_spool is spool::Spool");

void roundFinished(const pt_round* r) {
  telemetry::Round out = {r->game, r->level, r->result, r->secs, r->score};
  out.pause = !r->no_pause;
  out.more = r->more; out.nMore = r->n_more;
  out.teach = r->teach;
  telemetry::roundFinished(out);
}

void airRead(pt_sky* out) {   // built in the caller's 2 KB: neither the loop's stack nor a copy of our own
  air::Snapshot* sky = new (out) air::Snapshot;
  if (air::Feed* f = air::feed()) f->read(*sky);
}

int32_t linesAsk(const pt_ask* a) {
  lines::Ask ask;
  ask.start = a->start; ask.seed = a->seed; ask.words = a->words; ask.nWords = a->n_words;
  if (a->max_tokens > 0) ask.maxTokens = a->max_tokens;
  return lines::ask(ask);
}

int32_t spoolsAt(int32_t i, pt_spool* out) {
  const spool::Scanner* s = spool::scanner();
  if (!s || i < 0 || i >= s->log().count()) return 0;
  memcpy(out, &s->log().at(i), sizeof *out);
  return 1;
}
int32_t spoolsLan(char* addr, size_t n) {
  if (spool::Scanner* s = spool::scanner()) return s->lan(addr, n);
  if (n) addr[0] = 0;
  return spool::LAN_OFF;
}

constexpr void addTelemetry(pt_services& t) {
  t.emit = [](const char* name, const pt_prop* p, int32_t n) { telemetry::record(name, p, (int)n); };   // int32_t is long on the board
  t.round_finished = roundFinished;
  t.personal_period = telemetry::personalPeriod;
}
constexpr void addRadio(pt_services& t) {
  t.radio_present = [] { return (int32_t)(lan::radio() != nullptr); };
  t.radio_start = [] { if (lan::Radio* r = lan::radio()) r->start(); };
  t.radio_stop = [] { if (lan::Radio* r = lan::radio()) r->stop(); };
  t.radio_state = [] { lan::Radio* r = lan::radio(); return (int32_t)(r ? r->state() : lan::S_OFF); };
  t.radio_self = [] { lan::Radio* r = lan::radio(); return r ? r->self() : 0u; };
  t.radio_send = [](const void* data, size_t len, uint32_t to) { if (lan::Radio* r = lan::radio()) r->send(data, len, to); };
  t.radio_recv = [](void* buf, size_t cap, uint32_t* from) { lan::Radio* r = lan::radio(); return r ? r->recv(buf, cap, from) : (size_t)0; };
  t.radio_rssi = [] { lan::Radio* r = lan::radio(); return (int32_t)(r ? r->rssi() : 0); };
}
constexpr void addAir(pt_services& t) {
  t.air_start = [](float km) { if (air::Feed* f = air::feed()) f->start(km); };
  t.air_stop = [] { if (air::Feed* f = air::feed()) f->stop(); };
  t.air_read = airRead;
  t.air_spot = [](double* lat, double* lon) { air::Feed* f = air::feed(); return (int32_t)(f && f->spot(lat, lon)); };
}
constexpr void addLines(pt_services& t) {
  t.lines_ask = linesAsk;
  t.lines_state = [] { return (int32_t)lines::state(); };
  t.lines_line = lines::line;
  t.lines_cancel = lines::cancel;
  t.lines_stop = lines::stop;
}
constexpr void addSpools(pt_services& t) {
  t.spools_present = [] { return (int32_t)(spool::scanner() != nullptr); };
  t.spools_open = [](uint32_t ms) { if (spool::Scanner* s = spool::scanner()) s->open(ms); };
  t.spools_close = [] { if (spool::Scanner* s = spool::scanner()) s->close(); };
  t.spools_update = [](uint32_t ms, uint32_t now) { if (spool::Scanner* s = spool::scanner()) s->update(ms, now); };
  t.spools_status = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s ? s->status() : spool::S_READY); };
  t.spools_replaced = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s && s->replaced()); };
  t.spools_again = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s && s->again()); };
  t.spools_has_salt = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s && s->hasSalt()); };
  t.spools_count = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s ? s->log().count() : 0); };
  t.spools_newest = [] { spool::Scanner* s = spool::scanner(); return (int32_t)(s ? s->log().newest() : -1); };
  t.spools_at = spoolsAt;
  t.spools_lan = spoolsLan;
}
constexpr void addTrace(pt_services& t) {
  t.trace_on = [] { return (int32_t)trace::on(); };
  t.trace_set = [](int32_t on) { trace::on() = on != 0; };
  t.trace_line = trace::line;
}
constexpr void addMemory(pt_services& t) {
  t.mem_take = fastmem::take;
  t.mem_give = fastmem::give;
  t.mem_spare = [](size_t n) { return (int32_t)fastmem::spare(n); };
}
// The SD driver reads PSRAM destinations one sector at a time. Borrow a DMA buffer
// for aligned runs only, and release it on close or when the updater needs it.
constexpr uint32_t SD_BATCH = 8192, SECTOR = 512;
void* sdBuffer = nullptr;
void releaseSd(void*) {
  fastmem::give(sdBuffer);
  sdBuffer = nullptr;
}
bool readSd(int fd, uint32_t offset, void* dst, uint32_t bytes) {
  if (offset > INT32_MAX || lseek(fd, offset, SEEK_SET) != off_t(offset)) return 0;
  auto* p = static_cast<uint8_t*>(dst);
  if (!sdBuffer || bytes < 2 * SECTOR) return read(fd, p, bytes) == ssize_t(bytes);
  const uint32_t head = (SECTOR - offset % SECTOR) % SECTOR;
  if (head && read(fd, p, head) != ssize_t(head)) return 0;
  p += head;
  bytes -= head;
  while (bytes) {
    const uint32_t n = bytes < SD_BATCH ? bytes : SD_BATCH;
    if (read(fd, sdBuffer, n) != ssize_t(n)) return 0;
    memcpy(p, sdBuffer, n);
    p += n;
    bytes -= n;
  }
  return 1;
}
constexpr void addIsland(pt_services& t) {
  t.island_run = island::runId;
  t.island_open = [](int32_t* manual) -> void* {
    bool copy = *manual != 0;
    assets::Reader* pack = island::openPack(copy);
    if (pack && !sdBuffer) sdBuffer = fastmem::take(SD_BATCH, releaseSd, nullptr);
    *manual = copy;
    return pack;
  };
#ifdef __EMSCRIPTEN__
  t.island_size = [](void* pack) { return island::web::on() ? island::web::size() : static_cast<assets::Reader*>(pack)->size(); };
#else
  t.island_size = [](void* pack) { return static_cast<assets::Reader*>(pack)->size(); };
#endif
  t.island_read = [](void* pack, uint32_t offset, void* dst, uint32_t bytes) -> int32_t {
#ifdef __EMSCRIPTEN__
    if (island::web::on()) return island::web::read(offset, dst, bytes);
#endif
    return static_cast<assets::Reader*>(pack)->read(offset, dst, bytes, readSd);
  };
  t.island_close = [](void* pack) {
    releaseSd(nullptr);
    island::closePack(static_cast<assets::Reader*>(pack));
  };
  t.island_status = [](uint32_t* percent) {
    const auto status = island::packStatus();
    *percent = status.percent;
    return int32_t(status.state);
  };
  t.island_poll = island::pollPack;
  t.island_repair = island::repairPack;
  t.island_cancel = [] { return int32_t(island::cancelPack()); };
}
constexpr pt_services make() {
  pt_services t{};
  t.abi = PT_API;
  t.size = sizeof t;
  addTelemetry(t);
  addRadio(t);
  addAir(t);
  addLines(t);
  addSpools(t);
  addMemory(t);
  addTrace(t);
  addIsland(t);
  return t;
}
constexpr pt_services TABLE = make();   // in flash
}  // namespace

const pt_services* pt_services_table(void) { return &TABLE; }
