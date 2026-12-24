// Telemetry's flash log: the queue's unsent events kept across a power-off (telemetry.h, Queue::restore/save).
// A ring of 4 KB sectors. Each starts with a header (magic, a growing number, the level it was written under) and
// holds records written one after another into erased flash: a 2-byte length, a 2-byte check, then the record:
//   'E' an event: utc, boot, seq, name, player, then each property (key, text or number)
//   'T' a hardware playtest, same payload as 'E'. Older readers skip unknown record types.
//   'A' sent: every event up to this seq went out
// Boot replays the sectors oldest first. A record cut short by a power-off fails its check and ends its sector, and
// the boot writes on in a fresh one. Full, the ring erases its oldest sector: the oldest events go, as in RAM.
#include <string.h>
#include "crc32.h"
#include "telemetry_queue.h"
#include "ticks.h"

namespace telemetry {
namespace {
constexpr uint32_t MAGIC = 0x31515450u;   // "PTQ1"
constexpr uint32_t HEAD = 12, MAX_SECTORS = 64;
constexpr size_t REC = 512;               // the largest record: MAX_PROPS properties, short keys and 23-letter text, fit
struct Head { uint32_t magic, gen; uint8_t level, pad[3]; };
static_assert(sizeof(Head) == HEAD, "the sector header's layout");

struct Put {
  uint8_t* p; size_t n = 0; bool ok = true;
  explicit Put(uint8_t* b) : p(b) {}
  void bytes(const void* v, size_t len) {
    if (!ok || n + len > REC) { ok = false; return; }
    memcpy(p + n, v, len); n += len;
  }
  void u8(uint8_t v) { bytes(&v, 1); }
  void u32(uint32_t v) { bytes(&v, 4); }
  void str(const char* s) { const size_t len = strlen(s); u8((uint8_t)len); bytes(s, len); }
};
struct Get {
  const uint8_t* p; size_t n, at = 0; bool ok = true;
  Get(const uint8_t* b, size_t len) : p(b), n(len) {}
  const uint8_t* bytes(size_t len) {
    if (!ok || at + len > n) { ok = false; return nullptr; }
    at += len; return p + at - len;
  }
  uint8_t u8() { const uint8_t* b = bytes(1); return b ? *b : 0; }
  uint32_t u32() { uint32_t v = 0; const uint8_t* b = bytes(4); if (b) memcpy(&v, b, 4); return v; }
  // A string: where it starts, its length in *len.
  const char* str(size_t* len) { *len = u8(); return (const char*)bytes(*len); }
  // A string copied into out (cap bytes with its NUL).
  void str(char* out, size_t cap) {
    size_t len; const char* s = str(&len);
    if (!s || len >= cap) { ok = false; return; }
    memcpy(out, s, len); out[len] = 0;
  }
};
// A read that fails is tried once more: a failed read is not a bad record, and taking it for one drops a sector.
bool read(Flash* f, uint32_t at, void* out, size_t n) { return f->read(at, out, n) || f->read(at, out, n); }
bool blank(const Head& h) { return h.magic == 0xffffffffu && h.gen == 0xffffffffu; }
uint16_t check(const uint8_t* rec, size_t n) { return (uint16_t)(os::crc32(rec, n) & 0xffff); }
bool after(uint32_t a, uint32_t b) { return os::before(b, a); }   // a is newer than b, across the wrap

size_t eventRecord(const Event& e, uint8_t* out) {
  Put w(out);
  w.u8(e.playtest ? 'T' : 'E'); w.u32(e.utc); w.u32(e.boot); w.u32(e.seq); w.str(e.name); w.str(e.player); w.u8(e.n);
  for (int i = 0; i < e.n; i++) {
    w.str(e.p[i].key); w.u8(e.p[i].text);
    if (e.p[i].text) w.str(e.p[i].str); else w.u32((uint32_t)e.p[i].num);
  }
  return w.ok ? w.n : 0;
}
}  // namespace

// The names and keys of events from the log: kept once each. nullptr when it is full.
const char* Pool::intern(const char* s, size_t len) {
  for (size_t at = 0; at < n; at += strlen(b + at) + 1)
    if (strlen(b + at) == len && !memcmp(b + at, s, len)) return b + at;
  if (!len || memchr(s, 0, len) || n + len + 1 > sizeof b) return nullptr;
  char* out = b + n;
  memcpy(out, s, len); out[len] = 0; n += len + 1;
  return out;
}

namespace {
const char* name(Get& r, Pool& pool) {
  size_t len; const char* s = r.str(&len);
  return s ? pool.intern(s, len) : nullptr;
}
bool readEvent(Get& r, Pool& pool, Event& e) {
  e.utc = r.u32(); e.boot = r.u32(); e.seq = r.u32();
  e.name = name(r, pool);
  r.str(e.player, sizeof e.player);
  e.n = r.u8();
  if (!r.ok || !e.name || e.n > MAX_PROPS) return false;
  for (int i = 0; i < e.n; i++) {
    auto& p = e.p[i];
    p.key = name(r, pool);
    p.text = r.u8() != 0;
    if (p.text) r.str(p.str, sizeof p.str); else p.num = (int32_t)r.u32();
    if (!r.ok || !p.key) return false;
  }
  return true;
}
}  // namespace

// One record from the log into the queue. False: not a record this build understands.
bool Queue::replay(const uint8_t* rec, size_t n) {
  Get r(rec, n);
  const uint8_t type = r.u8();
  uint32_t last;
  if (type == 'A') {
    last = r.u32();
    while (r.ok && n_ && !after(q_[head_].seq, last)) { head_ = (head_ + 1) % CAP; n_--; }
  } else {
    Event e{};
    e.playtest = type == 'T';
    if ((!e.playtest && type != 'E') || !readEvent(r, pool_, e)) return false;
    push() = e;
    last = e.seq;
  }
  if (r.ok && !after(seq_, last)) seq_ = last + 1;
  return r.ok;
}

// The rest of a sector it could not read: its events' numbers are not known, so new ones start past any it could hold,
// and no 'A' goes down this boot (it would cover them). What goes out now is sent again after a boot that reads it.
uint32_t Queue::skipUnreadable() {
  seq_ += Flash::SECTOR / 4;   // a record takes more than 4 bytes
  skipped_ = true;
  return 0;
}

// A sector's records into the queue. Where its blank tail starts, or 0 when a record was cut short, a read failed
// twice (the rest is skipped this boot, nothing taken as sent, and the log goes on in a fresh sector) or it is full.
uint32_t Queue::replaySector(uint32_t at) {
  const uint32_t end = at + Flash::SECTOR;
  uint8_t rec[REC];
  for (at += HEAD; at + 4 <= end;) {
    uint16_t lc[2];
    if (!read(flash_, at, lc, sizeof lc)) return skipUnreadable();
    if (lc[0] == 0xffff && lc[1] == 0xffff) return at;
    if (!lc[0] || lc[0] > REC || at + 4 + lc[0] > end) return 0;
    if (!read(flash_, at + 4, rec, lc[0])) return skipUnreadable();
    if (check(rec, lc[0]) != lc[1]) return 0;
    replay(rec, lc[0]);   // whole but not understood (a newer build's): skipped
    at += 4 + lc[0];
  }
  return 0;
}

namespace {
// The sectors' headers; a sector that is not this level's log gets magic 0. True when one of those is not blank:
// another level's events, or a crash's core dump.
// *unknown: a header could not be read (its sector is neither replayed nor wiped, and must not be written over).
bool heads(Flash* f, Head* h, uint32_t count, uint8_t level, bool* unknown) {
  bool foreign = false;
  for (uint32_t i = 0; i < count; i++) {
    if (!read(f, i * Flash::SECTOR, &h[i], HEAD)) { h[i].magic = 0; *unknown = true; continue; }
    if (h[i].magic == MAGIC && h[i].level == level) continue;
    foreign = foreign || !blank(h[i]);
    h[i].magic = 0;
  }
  return foreign;
}
// The log's sector with the smallest number after last (any, the first time); -1 when none is left.
int oldestAfter(const Head* h, uint32_t count, bool first, uint32_t last) {
  int next = -1;
  for (uint32_t i = 0; i < count; i++)
    if (h[i].magic && (first || after(h[i].gen, last)) && (next < 0 || after(h[next].gen, h[i].gen))) next = (int)i;
  return next;
}
}  // namespace

void Queue::restore(Flash* f) {
  flash_ = f; at_ = 0; wipe_ = skipped_ = false;
  const uint32_t count = f ? f->size() / Flash::SECTOR : 0;
  if (count < 2 || count > MAX_SECTORS) { flash_ = nullptr; return; }
  Head h[MAX_SECTORS];
  // Off, every sector is foreign: nothing of before stays on the board. Another level's never goes out under this one.
  bool unknown = false;
  wipe_ = heads(f, h, count, cfg_.level, &unknown);
  bool found = false;
  for (int next; (next = oldestAfter(h, count, !found, found ? h[sector_].gen : 0)) >= 0; found = true) {
    at_ = replaySector((uint32_t)next * Flash::SECTOR);   // the newest's blank tail is where the log goes on
    sector_ = (uint32_t)next;
  }
  gen_ = found ? h[sector_].gen + 1 : 0;
  if (!found) sector_ = count - 1;   // the first record opens sector 0
  savedSeq_ = wipe_ && n_ ? q_[head_].seq : seq_;   // a wipe takes what was taken back with it: write it again
  if (unknown) flash_ = nullptr;   // the ring could open that sector next and erase it: RAM only until a boot reads it
}

void Queue::wipe() {
  const uint32_t count = flash_->size() / Flash::SECTOR;
  for (uint32_t i = 0; i < count; i++) {
    Head h;
    if (!read(flash_, i * Flash::SECTOR, &h, HEAD) || !blank(h)) flash_->erase(i * Flash::SECTOR);
  }
  at_ = 0; wipe_ = false; sent_ = false;
}

bool Queue::openSector() {
  const uint32_t count = flash_->size() / Flash::SECTOR;
  sector_ = (sector_ + 1) % count;
  const uint32_t at = sector_ * Flash::SECTOR;
  Head h{MAGIC, gen_++, cfg_.level, {0, 0, 0}};
  if (!flash_->erase(at) || !flash_->write(at, &h, HEAD)) return false;
  at_ = at + HEAD;
  return true;
}

bool Queue::append(const uint8_t* rec, size_t n) {
  if (!n) return true;   // too big for a record: it stays in RAM only
  const uint32_t end = (sector_ + 1) * Flash::SECTOR;
  if ((!at_ || at_ + 4 + n > end) && !openSector()) { at_ = 0; return false; }
  uint8_t out[4 + REC];   // one write: each one stops the caches
  const uint16_t lc[2] = {(uint16_t)n, check(rec, n)};
  memcpy(out, lc, 4); memcpy(out + 4, rec, n);
  if (!flash_->write(at_, out, 4 + n)) { at_ = 0; return false; }
  at_ += 4 + (uint32_t)n;
  return true;
}

void Queue::save() {
  if (!flash_ || (!wipe_ && !sent_ && savedSeq_ == seq_)) return;   // nothing new
  if (wipe_) wipe();
  if (!on()) return;
  uint8_t rec[REC];
  if (sent_) {
    Put w(rec); w.u8('A'); w.u32(sentSeq_);
    if (!skipped_ && !append(rec, w.n)) return;
    sent_ = false;
  }
  const uint32_t fresh = seq_ - savedSeq_;
  for (int i = fresh < (uint32_t)n_ ? n_ - (int)fresh : 0; i < n_; i++) {   // the newest are the unsaved
    const Event& e = q_[(head_ + i) % CAP];
    if (after(savedSeq_, e.seq)) continue;   // in the log already
    if (!append(rec, eventRecord(e, rec))) return;
    savedSeq_ = e.seq + 1;
  }
  savedSeq_ = seq_;
}
}  // namespace telemetry
