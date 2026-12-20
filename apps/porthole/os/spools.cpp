#include "spools.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "psram.h"
#include "save.h"

namespace spool {
namespace {
constexpr uint32_t FIND_MS = 120;    // between looks for a tag while the field is empty or holds the last one
constexpr uint32_t RESULT_MS = 1500; // a result stays on screen at least this long, then "ready" once the tag is gone

bool zero(const uint8_t* p, int n) {
  for (int i = 0; i < n; i++)
    if (p[i]) return false;
  return true;
}
bool sameUid(const uint8_t* a, int na, const uint8_t* b, int nb) { return na == nb && !memcmp(a, b, (size_t)na); }
bool same(const Tag& a, const Tag& b) { return sameUid(a.uid, a.uidLen, b.uid, b.uidLen); }
void cut(char* dst, size_t n, const char* src) { strncpy(dst, src, n); }   // no NUL when full: readers stop at n

// Seconds since 1970 as "YYYY-MM-DDTHH:MM:SS".
void isoTime(uint32_t t, char out[32]) {
  const time_t tt = (time_t)t;
  tm c{};
  gmtime_r(&tt, &c);
  strftime(out, 32, "%Y-%m-%dT%H:%M:%S", &c);
}
struct Row {   // one spool's export fields as text
  char uid[15], tray[33], type[17], material[9], materialId[9], variantId[9], made[32], scanned[32], color[9], color2[9];
  explicit Row(const Spool& s) {
    hex(s.uid, s.uidLen, uid);
    hex(s.tray, zero(s.tray, 16) ? 0 : 16, tray);
    field(s.type, type);
    field(s.material, material);
    field(s.materialId, materialId);
    field(s.variantId, variantId);
    madeText(s.made, made);
    isoTime(s.scanned, scanned);
    hex(s.rgba, s.state == OK ? 4 : 0, color);
    hex(s.rgba2, s.colors > 1 ? 4 : 0, color2);
  }
};
const char* stateName(const Spool& s) { return s.state == OK ? "ok" : "key_missing"; }
// Oldest scan first.
template <class F> void inOrder(const Log& log, F each) {
  int order[CAP];
  const int n = log.count();
  for (int i = 0; i < n; i++) order[i] = i;
  for (int i = 1; i < n; i++)   // insertion sort by seq: 128 at most, mostly in order already
    for (int j = i; j > 0 && log.at(order[j - 1]).seq > log.at(order[j]).seq; j--) {
      const int t = order[j]; order[j] = order[j - 1]; order[j - 1] = t;
    }
  for (int i = 0; i < n; i++) each(log.at(order[i]));
}
}  // namespace

// The tag's "2022_10_15_09_36" as "2022-10-15T09:36"; anything else as it is.
void madeText(const char (&made)[16], char out[32]) {
  char m[17] = {};
  memcpy(m, made, sizeof made);
  int y, mo, d, h, mi;
  if (sscanf(m, "%4d_%2d_%2d_%2d_%2d", &y, &mo, &d, &h, &mi) == 5) snprintf(out, 32, "%04d-%02d-%02dT%02d:%02d", y, mo, d, h, mi);
  else memcpy(out, m, 17);
}

void hex(const uint8_t* p, int n, char* out) {
  static const char D[] = "0123456789ABCDEF";
  for (int i = 0; i < n; i++) { out[2 * i] = D[p[i] >> 4]; out[2 * i + 1] = D[p[i] & 15]; }
  out[2 * n] = 0;
}

Spool fromInfo(const Tag& t, const bambu::Info& i) {
  Spool s{};
  memcpy(s.uid, t.uid, sizeof s.uid);
  s.uidLen = t.uidLen;
  memcpy(s.tray, i.tray, 16);
  cut(s.type, sizeof s.type, i.type);
  cut(s.material, sizeof s.material, i.material);
  cut(s.materialId, sizeof s.materialId, i.materialId);
  cut(s.variantId, sizeof s.variantId, i.variantId);
  cut(s.made, sizeof s.made, i.made);
  memcpy(s.rgba, i.rgba, 4);
  memcpy(s.rgba2, i.rgba2, 4);
  s.weight = i.weight; s.diameter = i.diameter; s.nozzleMin = i.nozzleMin; s.nozzleMax = i.nozzleMax; s.bed = i.bed;
  s.colors = i.colors;
  s.state = OK;
  return s;
}

int Log::newest() const {
  int best = -1;
  for (int i = 0; i < n_; i++)
    if (best < 0 || rec_[i].seq > rec_[best].seq) best = i;
  return best;
}

// The spool's entry (same tray UID), and in *tagOnly an entry of its tag by UID that has no tray, or any entry of
// its tag when s itself has none.
int Log::find(const Spool& s, int* tagOnly) const {
  const bool decoded = !zero(s.tray, 16);
  int slot = -1;
  for (int i = 0; i < n_; i++) {
    const bool tray = !zero(rec_[i].tray, 16);
    if (decoded && tray && !memcmp(rec_[i].tray, s.tray, 16)) slot = i;
    else if (sameUid(rec_[i].uid, rec_[i].uidLen, s.uid, s.uidLen) && (!tray || !decoded)) *tagOnly = i;
  }
  return slot;
}

int Log::add(const Spool& s, bool* replaced) {
  if (replaced) *replaced = false;
  const bool decoded = !zero(s.tray, 16);
  int tagOnly = -1;
  int slot = find(s, &tagOnly);
  if (!decoded && tagOnly >= 0 && !zero(rec_[tagOnly].tray, 16)) {   // a decoded spool's tag read without the key
    rec_[tagOnly].scanned = s.scanned;
    rec_[tagOnly].seq = ++seq_;
    return tagOnly;
  }
  if (slot < 0) slot = tagOnly;
  else if (tagOnly >= 0) {   // the spool's other entry, logged before the key: merged into this one
    drop(tagOnly);
    if (slot == n_) slot = tagOnly;   // drop() moved the last entry into its place
  }
  if (slot < 0 && n_ < CAP) slot = n_++;
  if (slot < 0) {   // full: the spool scanned longest ago gives way
    slot = 0;
    for (int i = 1; i < n_; i++)
      if (rec_[i].seq < rec_[slot].seq) slot = i;
    if (replaced) *replaced = true;
  }
  rec_[slot] = s;
  rec_[slot].seq = ++seq_;
  return slot;
}

void Log::dropKeyMissing() {
  for (int i = n_ - 1; i >= 0; i--)
    if (rec_[i].state == KEY_MISSING) drop(i);
}

void Log::drop(int slot) {
  rec_[slot] = rec_[--n_];
  repack_ = true;
}

void Log::fill(int chunk, Chunk& c) const {
  c = Chunk{};
  const int from = chunk * PER_CHUNK, n = n_ - from;
  c.count = (uint8_t)(n < 0 ? 0 : n > PER_CHUNK ? PER_CHUNK : n);
  c.index = (uint8_t)chunk;
  memcpy(c.rec, rec_ + from, c.count * sizeof(Spool));
  os::save::seal(&c, sizeof c, CHUNK_MAGIC, CHUNK_VERSION);
}

// 1.8 KB for one chunk at a time: off the 8 KB loop stack and out of static internal RAM. Main loop only.
static Chunk& scratch() { static Chunk& c = psram::make<Chunk>(); return c; }
static void chunkKey(int i, char key[4]) { key[0] = 'c'; key[1] = char('0' + i); key[2] = 0; }

bool Log::save(Flash& f, int slot) {
  const bool all = repack_;
  bool ok = true;
  for (int i = 0; i < CHUNKS; i++) {
    if (!all && i != slot / PER_CHUNK) continue;
    Chunk& c = scratch();
    fill(i, c);
    char key[4];
    chunkKey(i, key);
    ok = f.save(NS, key, &c, sizeof c) && ok;
  }
  repack_ = !ok;
  return ok;
}

void Log::load(Flash& f) {
  Chunk& c = scratch();
  n_ = 0;
  seq_ = 0;
  repack_ = false;
  for (int i = 0; i < CHUNKS; i++) {
    char key[4];
    chunkKey(i, key);
    const size_t got = f.load(NS, key, &c, sizeof c);
    if (got != sizeof c || !os::save::mine(&c, got, CHUNK_MAGIC, CHUNK_VERSION) || c.count > PER_CHUNK) continue;
    for (int k = 0; k < c.count; k++) {
      const Spool& s = c.rec[k];
      if ((s.state != OK && s.state != KEY_MISSING) || s.uidLen > sizeof s.uid) continue;
      if (n_ != i * PER_CHUNK + k) repack_ = true;   // packed into another slot than its chunk's
      rec_[n_++] = s;
      if (s.seq > seq_) seq_ = s.seq;
    }
  }
}

void Log::erase(Flash& f) const {
  for (int i = 0; i < CHUNKS; i++) {
    char key[4];
    chunkKey(i, key);
    f.erase(NS, key);
  }
}

void json(const Log& log, Put put, void* ctx) {
  char buf[600];
  snprintf(buf, sizeof buf, "{\"format\":\"porthole-spools\",\"version\":1,\"count\":%d,\"spools\":[", log.count());
  put(ctx, buf);
  bool first = true;
  inOrder(log, [&](const Spool& s) {
    const Row r(s);
    int n = snprintf(buf, sizeof buf, "%s\n{\"seq\":%lu,\"scanned\":\"%s\",\"state\":\"%s\",\"uid\":\"%s\"", first ? "" : ",",
                     (unsigned long)s.seq, r.scanned, stateName(s), r.uid);
    if (s.state == OK)
      snprintf(buf + n, sizeof buf - (size_t)n,
               ",\"tray_uid\":\"%s\",\"material\":\"%s\",\"type\":\"%s\",\"material_id\":\"%s\",\"variant_id\":\"%s\","
               "\"colors\":[\"%s\"%s%s%s],\"weight_g\":%u,\"diameter_mm\":%u.%02u,\"nozzle_min_c\":%u,"
               "\"nozzle_max_c\":%u,\"bed_c\":%u,\"made\":\"%s\"",
               r.tray, r.material, r.type, r.materialId, r.variantId, r.color, s.colors > 1 ? ",\"" : "", r.color2,
               s.colors > 1 ? "\"" : "", s.weight, s.diameter / 100, s.diameter % 100, s.nozzleMin, s.nozzleMax, s.bed,
               r.made);
    put(ctx, buf);
    put(ctx, "}");
    first = false;
  });
  put(ctx, "\n]}\n");
}

void csv(const Log& log, Put put, void* ctx) {
  put(ctx, "seq,scanned,state,uid,tray_uid,material,type,material_id,variant_id,color,color2,weight_g,diameter_mm,"
           "nozzle_min_c,nozzle_max_c,bed_c,made\n");
  char buf[400];
  inOrder(log, [&](const Spool& s) {
    const Row r(s);
    if (s.state == OK)
      snprintf(buf, sizeof buf, "%lu,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%u,%u.%02u,%u,%u,%u,%s\n", (unsigned long)s.seq,
               r.scanned, stateName(s), r.uid, r.tray, r.material, r.type, r.materialId, r.variantId, r.color, r.color2,
               s.weight, s.diameter / 100, s.diameter % 100, s.nozzleMin, s.nozzleMax, s.bed, r.made);
    else
      snprintf(buf, sizeof buf, "%lu,%s,%s,%s,,,,,,,,,,,,,\n", (unsigned long)s.seq, r.scanned, stateName(s), r.uid);
    put(ctx, buf);
  });
}

void Station::load() {
  if (!flash_) return;
  log_.load(*flash_);
  salted_ = flash_->load(KEY_NS, "k", salt_, sizeof salt_) == sizeof salt_;
}

bool Station::setSalt(const uint8_t salt[bambu::SALT]) {
  if (!flash_ || !flash_->save(KEY_NS, "k", salt, bambu::SALT)) return false;
  memcpy(salt_, salt, sizeof salt_);
  salted_ = true;
  const int before = log_.count();
  gen_++;
  log_.dropKeyMissing();
  gen_++;
  if (log_.count() != before) log_.save(*flash_, 0);   // every chunk: the entries moved
  return true;
}

void Station::clear() {
  gen_++;
  log_.clear();
  gen_++;
  if (flash_) log_.erase(*flash_);
  replaced_ = false;
}

void Station::copyLog(Log& out) const {
  for (;;) {
    const uint32_t g = gen_.load();
    if (g & 1) continue;
    out = log_;
    if (gen_.load() == g) return;
  }
}

void Station::open(uint32_t ms) {
  open_ = true;
  phase_ = PH_FIND;
  present_ = false;
  last_ = Tag{};
  nextFind_ = ms;
  show(S_READY, ms);
  if (server_) server_->start();
}

void Station::close() {
  open_ = false;
  if (reader_) reader_->idle();
  if (server_) server_->stop();
}

void Station::save(const Spool& s, Status st, uint32_t ms) {
  gen_++;
  const int before = log_.count();
  const int slot = log_.add(s, &replaced_);
  again_ = !replaced_ && log_.count() <= before;
  gen_++;
  if (flash_) log_.save(*flash_, slot);   // a failed write keeps the spool in RAM; the next save writes every chunk
  show(st, ms);
}

void Station::found(const Tag& t, uint32_t nowSec, uint32_t ms) {
  tag_ = t;
  last_ = t;
  present_ = true;
  if (t.sak != 0x08 || t.uidLen != 4) { show(S_NOT_BAMBU, ms); return; }   // not a MIFARE Classic 1K with a 4-byte UID
  if (!salted_) {
    Spool s{};
    memcpy(s.uid, t.uid, sizeof s.uid);
    s.uidLen = t.uidLen;
    s.state = KEY_MISSING;
    s.scanned = nowSec;
    save(s, S_KEY_MISSING, ms);
    return;
  }
  bambu::keys(t.uid, t.uidLen, salt_, keys_);
  phase_ = PH_READ;
  block_ = 0;
  show(S_READING, ms);
}

void Station::readStep(uint32_t nowSec, uint32_t ms) {
  const uint8_t b = bambu::BLOCKS[block_];
  const Poll p = reader_->read(b, keys_[b / 4], blocks_[block_]);
  if (p == P_BUSY) return;
  if (p != P_DONE) {   // refused at once: not Bambu's keys; refused later: the tag moved, so read it again
    phase_ = PH_FIND;
    if (block_) last_ = Tag{};
    show(block_ ? S_FAILED : S_NOT_BAMBU, ms);
    return;
  }
  if (++block_ < bambu::NBLOCKS) return;
  phase_ = PH_FIND;
  bambu::Info info;
  if (!bambu::decode(blocks_, info)) { show(S_NOT_BAMBU, ms); return; }
  Spool s = fromInfo(tag_, info);
  s.scanned = nowSec;
  save(s, S_SAVED, ms);
}

void Station::update(uint32_t ms, uint32_t nowSec) {
  if (!open_ || !reader_) return;
  if (phase_ == PH_READ) { readStep(nowSec, ms); return; }
  if ((int32_t)(ms - nextFind_) < 0) return;
  Tag t{};
  const Poll p = reader_->find(t);
  if (p == P_BUSY) return;
  nextFind_ = ms + FIND_MS;
  if (p == P_DONE && present_ && same(t, last_)) return;   // the tag just read, still there
  if (p == P_DONE) { found(t, nowSec, ms); return; }
  present_ = false;   // an empty field (or a reader that did not answer)
  if (status_ != S_READY && status_ != S_READING && ms - shownAt_ >= RESULT_MS) show(S_READY, ms);
}

}  // namespace spool
