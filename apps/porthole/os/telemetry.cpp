// Telemetry's portable half: the owner's settings, the queue and the two wire formats. See telemetry.h.
#include "telemetry.h"
#include <stdio.h>
#include <string.h>
#include "crc32.h"

namespace telemetry {
namespace {
// The words of the SD file or the serial line: lines and spaces both separate them (no value holds a space).
int words(const char* text, char (*w)[128], int max) {
  int n = 0;
  while (*text && n < max) {
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
    if (!*text) break;
    size_t len = strcspn(text, " \t\r\n");
    if (len >= sizeof w[0]) return -1;   // too long for any field
    memcpy(w[n], text, len); w[n][len] = 0;
    n++; text += len;
  }
  while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
  return *text ? -1 : n;   // more words than any setting has
}
bool lastIsLevel(const char* w, uint8_t* level) {
  if (!strcmp(w, "anonymous")) { *level = ANONYMOUS; return true; }
  if (!strcmp(w, "personal")) { *level = PERSONAL; return true; }
  return false;
}

// A JSON body written into a fixed buffer: ok goes false (and stays) once something did not fit.
struct Out {
  char* p; size_t cap, n = 0; bool ok = true;
  Out(char* buf, size_t c) : p(buf), cap(c) { if (cap) p[0] = 0; }
  void put(const char* s) {
    const size_t len = strlen(s);
    if (!ok || n + len + 1 > cap) { ok = false; return; }
    memcpy(p + n, s, len + 1); n += len;
  }
  void str(const char* s) {   // a quoted JSON string; control bytes become spaces (no value needs them)
    put("\"");
    for (; *s; s++) {
      const char c = (unsigned char)*s < 0x20 ? ' ' : *s;
      char b[3] = {c, 0, 0};
      if (c == '"' || c == '\\') { b[0] = '\\'; b[1] = c; }
      put(b);
    }
    put("\"");
  }
  void num(long v) { char b[16]; snprintf(b, sizeof b, "%ld", v); put(b); }
};

// UTC seconds as "2026-11-16T09:30:00Z" (days to a civil date: H. Hinnant's algorithm).
void iso(uint32_t utc, char out[32]) {
  const int64_t z = utc / 86400 + 719468;
  const int64_t era = z / 146097, doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  const int d = (int)(doy - (153 * mp + 2) / 5 + 1), m = (int)(mp < 10 ? mp + 3 : mp - 9);
  const int y = (int)(yoe + era * 400 + (m <= 2));
  const uint32_t s = utc % 86400;
  snprintf(out, 32, "%04d-%02d-%02dT%02lu:%02lu:%02luZ", y, m, d, (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60),
           (unsigned long)(s % 60));
}
void hex(const uint8_t* b, int n, char* out) {
  static const char D[] = "0123456789abcdef";
  for (int i = 0; i < n; i++) { out[2 * i] = D[b[i] >> 4]; out[2 * i + 1] = D[b[i] & 15]; }
  out[2 * n] = 0;
}
// The anonymous level keeps only what says which games get played, never by whom or how well.
const char* const ANON_EVENTS[] = {"device_started", "game_opened", "game_closed", "crashed"};
const char* const ANON_KEYS[] = {"game", "seconds", "reset", "channel"};
template <size_t N> bool listed(const char* const (&list)[N], const char* s) {
  for (const char* x : list) if (!strcmp(x, s)) return true;
  return false;
}
// SHA-256 (FIPS 180-4), only for boardId: run once a boot, so plain and small beats fast.
struct Sha256 {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  uint8_t buf[64]; size_t n = 0; uint64_t bits = 0;
  static uint32_t ror(uint32_t x, int r) { return x >> r | x << (32 - r); }
  void block() {
    static const uint32_t K[64] = {
      0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
      0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
      0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
      0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
      0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
      0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
      0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)buf[4 * i] << 24 | buf[4 * i + 1] << 16 | buf[4 * i + 2] << 8 | buf[4 * i + 3];
    for (int i = 16; i < 64; i++) {
      const uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3;
      const uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10;
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
      const uint32_t t1 = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
      const uint32_t t2 = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
      memmove(v + 1, v, 7 * sizeof v[0]);
      v[4] += t1; v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
  }
  void add(const void* data, size_t len) {
    const uint8_t* p = (const uint8_t*)data;
    bits += (uint64_t)len * 8;
    while (len--) { buf[n++] = *p++; if (n == 64) { block(); n = 0; } }
  }
  void first8(uint8_t out[8]) {
    const uint64_t total = bits;
    const uint8_t pad = 0x80, zero = 0;
    add(&pad, 1);
    while (n != 56) add(&zero, 1);
    for (int i = 7; i >= 0; i--) { buf[n++] = (uint8_t)(total >> (8 * i)); }
    block();
    for (int i = 0; i < 8; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
  }
};
}  // namespace

void boardId(const uint8_t unique[16], const uint8_t mac[6], uint8_t out[8]) {
  static const uint8_t blank[16] = {0};
  const bool none = !memcmp(unique, blank, 16);
  Sha256 s;
  s.add("porthole-board-v1", 17);
  if (none) s.add(mac, 6); else s.add(unique, 16);
  s.first8(out);
}

// The URL and the optional token: w[1] and, when last is 3, w[2].
static bool takeUrl(const char (*w)[128], int last, Config& c) {
  const size_t url = strlen(w[1]), token = last == 3 ? strlen(w[2]) : 0;
  if (last > 3 || strncmp(w[1], "https://", 8) || url <= 8 || url >= sizeof c.url || token >= sizeof c.token) return false;
  memcpy(c.url, w[1], url + 1);
  if (token) memcpy(c.token, w[2], token + 1);
  return true;
}
bool parseConfig(const char* text, Config& out) {
  char w[4][128];
  const int n = text ? words(text, w, 4) : -1;
  if (n == 1 && !strcmp(w[0], "off")) { out = Config{}; return true; }
  if (n < 2) return false;
  Config c;
  if (!strcmp(w[0], "posthog")) c.format = POSTHOG;
  else if (!strcmp(w[0], "otlp")) c.format = OTLP;
  else return false;
  c.level = PERSONAL;
  const int last = n > 2 && lastIsLevel(w[n - 1], &c.level) ? n - 1 : n;
  if (!takeUrl(w, last, c)) return false;
  if (c.format == POSTHOG && !c.token[0]) return false;   // PostHog takes no event without the project's key
  out = c;
  return true;
}
bool sameConfig(const Config& a, const Config& b) {
  return a.level == b.level && a.format == b.format && !strcmp(a.url, b.url) && !strcmp(a.token, b.token);
}
// PostHog's public ingest key for the Porthole project: it only writes events, and the website ships it too.
static const char BUILT_IN_URL[] = "https://us.i.posthog.com", BUILT_IN_KEY[] = "phc_pEwaRFHbZf9VxTuHZACX4gbDQESydbm2CNG6xijiXtgy";
Config withLevel(const Config& now, uint8_t level) {
  if (level == OFF) return Config{};
  Config c = now;
  if (c.level == OFF) {
    c = Config{};
    memcpy(c.url, BUILT_IN_URL, sizeof BUILT_IN_URL); memcpy(c.token, BUILT_IN_KEY, sizeof BUILT_IN_KEY);
  }
  c.level = level > PERSONAL ? (uint8_t)PERSONAL : level;
  return c;
}
const char* host(const Config& c, char* out, size_t cap) {
  const char* h = strstr(c.url, "://");
  h = h ? h + 3 : c.url;
  snprintf(out, cap, "%.*s", (int)strcspn(h, "/:"), h);
  return out;
}

void Queue::begin(uint32_t (*utcNow)(), const char* version, uint32_t boot) { utc_ = utcNow; version_ = version; boot_ = boot; }
void Queue::configure(const Config& c) {
  if (c.level != cfg_.level) {   // what was kept under one level never goes out under another
    head_ = n_ = 0;
    wipe_ = true;
    savedSeq_ = seq_;   // what is recorded from now on is the new level's, for the log after the wipe
  }
  cfg_ = c;
}
void Queue::player(const char* id) { snprintf(player_, sizeof player_, "%s", id ? id : ""); }
bool Queue::keep(const char* name) const {
  return cfg_.level == PERSONAL || (cfg_.level == ANONYMOUS && listed(ANON_EVENTS, name));
}
void Queue::record(const char* name, const Prop* p, int n) {
  if (!keep(name)) return;
  Event& e = push();
  e.name = name; e.utc = utc_ ? utc_() : 0; e.seq = seq_++; e.boot = boot_; e.n = 0;
  const bool personal = cfg_.level == PERSONAL;
  snprintf(e.player, sizeof e.player, "%s", personal ? player_ : "");
  for (int i = 0; i < n && e.n < MAX_PROPS; i++) {
    if (!personal && !listed(ANON_KEYS, p[i].key)) continue;
    auto& q = e.p[e.n++];
    q.key = p[i].key; q.text = p[i].str != nullptr; q.num = p[i].num;
    snprintf(q.str, sizeof q.str, "%s", q.text ? p[i].str : "");
  }
}
Event& Queue::push() {
  if (n_ == CAP) { head_ = (head_ + 1) % CAP; n_--; }   // full: the oldest goes
  return q_[(head_ + n_++) % CAP];
}
void Queue::drop(int n) {
  if (n > n_) n = n_;
  if (n <= 0) return;
  sentSeq_ = q_[(head_ + n - 1) % CAP].seq; sent_ = true;
  head_ = (head_ + n) % CAP; n_ -= n;
}
// Two crc32s over the secret salt, the profile and the name: stable, short, and with the salt unknown to whoever reads
// the data, no way back to the name. shortcut: not a cryptographic hash; fine while only the owner sees the ids.
void Queue::playerId(int profile, const char* name, char out[ID]) const {
  uint8_t mix[8 + 1 + 16] = {0};
  memcpy(mix, cfg_.salt, 8); mix[8] = (uint8_t)profile;
  snprintf((char*)mix + 9, 16, "%s", name ? name : "");
  const uint32_t a = os::crc32(mix, sizeof mix), b = os::crc32(mix + 1, sizeof mix - 1) ^ os::crc32(cfg_.salt, 8);
  uint8_t id[8]; memcpy(id, &a, 4); memcpy(id + 4, &b, 4);
  hex(id, 8, out);
}
// Personal: the device's own id. Anonymous: a hash of it and the month, so months cannot be joined up.
void Queue::deviceId(char out[ID]) const { hex(cfg_.device, 8, out); }
void Queue::distinctId(const Event& e, char out[ID]) const {
  if (cfg_.level == PERSONAL) { hex(cfg_.device, 8, out); return; }
  char month[32]; iso(e.utc, month);
  uint8_t mix[8 + 7]; memcpy(mix, cfg_.device, 8); memcpy(mix + 8, month, 7);   // "2026-11"
  const uint32_t a = os::crc32(mix, sizeof mix), b = os::crc32(mix, sizeof mix - 1) ^ 0x5bd1e995u;
  uint8_t id[8]; memcpy(id, &a, 4); memcpy(id + 4, &b, 4);
  hex(id, 8, out);
}
void Queue::endpoint(char* out, size_t cap) const {
  if (cfg_.format == OTLP) { snprintf(out, cap, "%s", cfg_.url); return; }
  const size_t n = strlen(cfg_.url);
  snprintf(out, cap, "%.*s/batch/", (int)(n && cfg_.url[n - 1] == '/' ? n - 1 : n), cfg_.url);
}
void Queue::auth(char* out, size_t cap) const {
  if (cfg_.format == OTLP && cfg_.token[0]) snprintf(out, cap, "Bearer %s", cfg_.token);
  else if (cap) out[0] = 0;
}
size_t Queue::batch(char* out, size_t cap, int* taken) const {
  *taken = 0;
  if (!n_ || !on()) return 0;
  return cfg_.format == OTLP ? otlp(out, cap, taken) : posthog(out, cap, taken);
}

namespace {
void posthogEvent(Out& o, const Event& e, const char* device, const char* version) {
  // The event's uuid, from the board's id, this boot and the event's count: a batch sent again after its reply was
  // lost is the same events to PostHog, not new ones.
  char ts[32], uuid[40]; iso(e.utc, ts);
  snprintf(uuid, sizeof uuid, "%.8s-%.4s-%.4s-%04lx-%04lx%08lx", device, device + 8, device + 12, (unsigned long)(e.boot >> 16),
           (unsigned long)(e.boot & 0xffff), (unsigned long)e.seq);
  o.put("{\"event\":"); o.str(e.name);
  o.put(",\"distinct_id\":"); o.str(e.player[0] ? e.player : device);
  o.put(",\"timestamp\":"); o.str(ts);
  o.put(",\"uuid\":"); o.str(uuid);
  o.put(",\"properties\":{\"$lib\":\"porthole\",\"app_version\":"); o.str(version);
  o.put(",\"device\":"); o.str(device);
  if (e.player[0]) {   // the kid is a person in PostHog, tied to the board
    o.put(",\"player\":"); o.str(e.player); o.put(",\"$set\":{\"device\":"); o.str(device); o.put("}");
  }
  else o.put(",\"$process_person_profile\":false");   // a device's own events make no person in PostHog
  for (int i = 0; i < e.n; i++) {
    o.put(","); o.str(e.p[i].key); o.put(":");
    if (e.p[i].text) o.str(e.p[i].str); else o.num(e.p[i].num);
  }
  o.put("}}");
}
void otlpAttr(Out& o, const char* key, const char* text, long num, bool isText) {
  o.put("{\"key\":"); o.str(key);
  if (isText) { o.put(",\"value\":{\"stringValue\":"); o.str(text); }
  else { char b[16]; snprintf(b, sizeof b, "%ld", num); o.put(",\"value\":{\"intValue\":"); o.str(b); }
  o.put("}}");
}
void otlpRecord(Out& o, const Event& e, const char* device) {
  char ns[24]; snprintf(ns, sizeof ns, "%lu000000000", (unsigned long)e.utc);
  o.put("{\"timeUnixNano\":"); o.str(ns);
  o.put(",\"severityNumber\":9,\"severityText\":\"INFO\",\"body\":{\"stringValue\":"); o.str(e.name);
  o.put("},\"attributes\":[");
  otlpAttr(o, "event.name", e.name, 0, true);
  o.put(","); otlpAttr(o, "device.id", device, 0, true);
  if (e.player[0]) { o.put(","); otlpAttr(o, "player.id", e.player, 0, true); }
  for (int i = 0; i < e.n; i++) { o.put(","); otlpAttr(o, e.p[i].key, e.p[i].str, e.p[i].num, e.p[i].text); }
  o.put("]}");
}
}  // namespace

// shortcut: a batch whose reply was lost, or that went out less than a save before a power-off, is sent again; PostHog
// keeps one per uuid, an OTLP collector counts it twice. Add an id to the OTLP record if a family's numbers look doubled.
size_t Queue::posthog(char* out, size_t cap, int* taken) const {
  static const char END[] = "]}";
  Out o(out, cap > sizeof END ? cap - sizeof END + 1 : 0);
  o.put("{\"api_key\":"); o.str(cfg_.token); o.put(",\"batch\":[");
  for (int i = 0; i < n_ && o.ok; i++) {
    const size_t mark = o.n;
    char device[ID]; distinctId(q_[(head_ + i) % CAP], device);
    if (i) o.put(",");
    posthogEvent(o, q_[(head_ + i) % CAP], device, version_);
    if (!o.ok) { o.n = mark; out[mark] = 0; break; }
    *taken = i + 1;
  }
  if (!*taken) return 0;
  memcpy(out + o.n, END, sizeof END);
  return o.n + sizeof END - 1;
}
size_t Queue::otlp(char* out, size_t cap, int* taken) const {
  static const char END[] = "]}]}]}";
  Out o(out, cap > sizeof END ? cap - sizeof END + 1 : 0);
  o.put("{\"resourceLogs\":[{\"resource\":{\"attributes\":[");
  otlpAttr(o, "service.name", "porthole", 0, true); o.put(","); otlpAttr(o, "service.version", version_, 0, true);
  o.put("]},\"scopeLogs\":[{\"scope\":{\"name\":\"porthole\"},\"logRecords\":[");
  for (int i = 0; i < n_ && o.ok; i++) {
    const size_t mark = o.n;
    char device[ID]; distinctId(q_[(head_ + i) % CAP], device);
    if (i) o.put(",");
    otlpRecord(o, q_[(head_ + i) % CAP], device);
    if (!o.ok) { o.n = mark; out[mark] = 0; break; }
    *taken = i + 1;
  }
  if (!*taken) return 0;
  memcpy(out + o.n, END, sizeof END);
  return o.n + sizeof END - 1;
}
}  // namespace telemetry
