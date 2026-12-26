// The spool scanner: SHA-256/HMAC/HKDF against their RFCs' vectors, Bambu key derivation against an independent
// HKDF (Python's hmac, test salt), tag decoding, the station's read flow through a reader that answers a step at a
// time, the log (rescans, the cap, a power cycle) and its JSON and CSV. host/spool_tags.h has the synthetic tags.
#include "host/check.h"
#include "firmware/packets.h"
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include <vector>
#include "bambu.h"
#include "host/spool_tags.h"
#include "spool_scanner.h"

static int checks = 0;
using namespace spooltags;

static std::string hexs(const uint8_t* p, int n) {
  char b[200];
  spool::hex(p, n, b);
  std::string s(b);
  for (char& c : s) c = (char)(c >= 'A' && c <= 'F' ? c - 'A' + 'a' : c);
  return s;
}

static void vectors() {
  uint8_t h[32];
  bambu::sha256((const uint8_t*)"abc", 3, h);
  CHECK(hexs(h, 32) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  bambu::sha256(nullptr, 0, h);
  CHECK(hexs(h, 32) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  const char* two = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";   // 56 bytes: the padding takes a second block
  bambu::sha256((const uint8_t*)two, strlen(two), h);
  CHECK(hexs(h, 32) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
  // RFC 4231 case 2
  const char* data = "what do ya want for nothing?";
  bambu::hmac((const uint8_t*)"Jefe", 4, (const uint8_t*)data, strlen(data), h);
  CHECK(hexs(h, 32) == "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
  // RFC 5869 cases 1 and 3
  uint8_t ikm[22], salt[13], info[10], okm[42];
  memset(ikm, 0x0b, sizeof ikm);
  for (int i = 0; i < 13; i++) salt[i] = (uint8_t)i;
  for (int i = 0; i < 10; i++) info[i] = (uint8_t)(0xf0 + i);
  CHECK(bambu::hkdf({salt, 13}, {ikm, 22}, {info, 10}, okm, 42));
  CHECK(hexs(okm, 42) == "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865");
  CHECK(bambu::hkdf({nullptr, 0}, {ikm, 22}, {nullptr, 0}, okm, 42));
  CHECK(hexs(okm, 42) == "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8");
  // A tag's keys: Python's hmac gives, for this UID and the test salt, info "RFID-A\0", 96 bytes:
  const uint8_t uid[4] = {0x5A, 0x3C, 0x91, 0x0E};
  uint8_t k[bambu::SECTORS][bambu::KEY];
  bambu::keys(uid, 4, SALT, k);
  CHECK(hexs(k[0], 6) == "6c1fb8cd1b29" && hexs(k[1], 6) == "c1e7000979d4" && hexs(k[15], 6) == "9a60b5fee5e7");
}

static void numbers(const bambu::Info& in);
static void decoding() {
  const Dump& d = *shelf(2);   // the two-colour silk
  uint8_t b[bambu::NBLOCKS][16];
  for (int i = 0; i < bambu::NBLOCKS; i++) memcpy(b[i], d.b[bambu::BLOCKS[i]], 16);
  bambu::Info in;
  CHECK(bambu::decode(b, in));
  CHECK(!strcmp(in.type, "PLA Silk+") && !strcmp(in.material, "PLA") && !strcmp(in.materialId, "GFA06"));
  CHECK(!strcmp(in.variantId, "A06-D1") && !strcmp(in.made, "2024_11_20_08_41"));
  numbers(in);
}

static void numbers(const bambu::Info& in) {
  CHECK(in.rgba[0] == 0xE4 && in.rgba[1] == 0xBD && in.rgba[2] == 0x68 && in.rgba[3] == 0xFF);
  CHECK(in.colors == 2 && in.rgba2[0] == 0xC0 && in.rgba2[2] == 0xC8 && in.rgba2[3] == 0xFF);
  CHECK(in.weight == 1000 && in.diameter == 175 && in.nozzleMin == 200 && in.nozzleMax == 230 && in.bed == 55);
  CHECK(in.tray[0] == 0x33 && in.tray[15] == 0x33);
}

static void junk() {
  uint8_t b[bambu::NBLOCKS][16];
  bambu::Info in;
  memset(b, 0, sizeof b);   // all zero: nothing a Bambu tag says
  CHECK(!bambu::decode(b, in));
  memset(b[2], 0xFF, 16);   // junk text is kept printable and safe for CSV and JSON
  memcpy(b[1], "PL\"A,\\x", 7);
  CHECK(bambu::decode(b, in) && !strcmp(in.material, "PL?A??x") && in.type[0] == '?');
}

struct Bench {
  FakeReader r;
  MemFlash f;
  FakeServer srv;
  spool::Scanner& st = *new spool::Scanner;   // 14 KB: not on the stack
  uint32_t ms = 1000, now = 1790000000;
  Bench() { st.attach(&r, &f, &srv); st.load(); }
  ~Bench() { delete &st; }
  void run(int frames) { for (int i = 0; i < frames; i++) { ms += 33; st.update(ms, now); } }
  void scan(int i) { r.tag = i < 0 ? nullptr : shelf(i); run(40); }
};

static void notBambu(Bench& b);
static Stored scans() {
  Bench b;
  b.st.update(b.ms, b.now);
  CHECK(b.r.finds == 0);   // closed: the field is never polled
  b.st.open(b.ms);
  CHECK(b.srv.on && b.st.status() == spool::S_READY);
  CHECK(b.st.setSalt(SALT));
  b.r.tag = shelf(0);
  b.run(2);
  CHECK(b.st.status() == spool::S_READING);
  b.run(30);
  CHECK(b.st.status() == spool::S_SAVED && b.st.log().count() == 1);
  const spool::Spool& s = b.st.log().at(0);
  CHECK(s.state == spool::OK && !strncmp(s.type, "PLA Basic", 16) && s.weight == 1000 && s.scanned == b.now && s.seq == 1);
  const int reads = b.r.reads;
  b.run(60);   // the tag stays: not read again
  CHECK(b.r.reads == reads && b.st.status() == spool::S_SAVED);
  b.scan(-1);
  CHECK(b.st.status() == spool::S_READY);   // lifted, and the result has shown its 1.5 s
  b.scan(1);
  b.scan(3);
  b.scan(4);   // the white ABS's other tag: the same spool, a new scan
  CHECK(b.st.again());
  CHECK(b.st.log().count() == 3);
  CHECK(b.st.log().at(2).seq == 4 && b.st.log().at(2).uid[3] == 0x3E && b.st.log().newest() == 2);
  b.scan(0);   // a rescan: updated in place, a new seq
  CHECK(b.st.log().count() == 3 && b.st.log().at(0).seq == 5 && b.st.log().newest() == 0);
  notBambu(b);
  return b.f.m;
}

static void notBambu(Bench& b) {
  b.scan(5);   // a blank MIFARE Classic: the derived key is refused
  CHECK(b.st.status() == spool::S_NOT_BAMBU && b.st.log().count() == 3);
  b.scan(6);   // an NTAG sticker
  CHECK(b.st.status() == spool::S_NOT_BAMBU && b.st.log().count() == 3);
  // Taken away mid-read: a failure, read again when it comes back.
  b.r.tag = shelf(2);
  b.run(8);
  CHECK(b.st.status() == spool::S_READING);
  b.r.tag = nullptr;
  b.run(4);
  CHECK(b.st.status() == spool::S_FAILED);
  b.scan(2);
  CHECK(b.st.status() == spool::S_SAVED && b.st.log().count() == 4);
  b.st.close();
  CHECK(!b.srv.on && b.r.idles == 1);
}

// A power cycle: the log comes back from flash, the next scan continues its seq.
static Stored keyMissing(const Stored& before) {
  Bench c;
  c.f.m = before;
  c.f.m.erase("spoolkey/k");
  c.st.load();
  CHECK(c.st.log().count() == 4 && !c.st.hasSalt());
  int newest = c.st.log().newest();
  CHECK(c.st.log().at(newest).seq == 6 && c.st.log().at(newest).colors == 2);

  // No salt: logged by UID; the same tag read whole once the salt is set takes that entry's place.
  c.st.open(c.ms);
  c.scan(-1);
  const uint8_t uid[4] = {0x01, 0x02, 0x03, 0x04};
  Made m = {{0x01, 0x02, 0x03, 0x04}, "TPU 95A", "TPU", "GFU01", "U01-K0", "2024_01_01_00_00", 0x000000FF, 0, 500, 220, 240, 35, 0x55};
  const Dump tpu = bambuDump(m);
  c.r.tag = &tpu;
  c.run(40);
  CHECK(c.st.status() == spool::S_KEY_MISSING && c.st.log().count() == 5);
  newest = c.st.log().newest();
  CHECK(c.st.log().at(newest).state == spool::KEY_MISSING && !memcmp(c.st.log().at(newest).uid, uid, 4));
  CHECK(c.st.setSalt(SALT) && c.st.hasSalt() && c.st.log().count() == 4);   // the UID-only entry goes with the key
  c.scan(-1);
  c.r.tag = &tpu;
  c.run(40);
  CHECK(c.st.status() == spool::S_SAVED && c.st.log().count() == 5 && c.st.log().at(newest).state == spool::OK);
  return c.f.m;
}

static void saltKept(const Stored& before) {
  Bench d;   // the salt is kept
  d.f.m = before;
  d.st.load();
  CHECK(d.st.hasSalt());
  d.st.clear();
  CHECK(d.st.log().count() == 0);
  Bench e;
  e.f.m = d.f.m;
  e.st.load();
  CHECK(e.st.log().count() == 0 && e.st.hasSalt());   // a clear empties the log, never the salt
}

static void cap() {
  spool::Log log;
  spool::Spool s{};
  s.state = spool::OK;
  s.uidLen = 4;
  bool replaced = false;
  for (int i = 0; i < spool::CAP; i++) {
    memset(s.tray, i + 1, 16);
    memcpy(s.uid, &i, 4);
    log.add(s, &replaced);
    CHECK(!replaced);
  }
  CHECK(log.count() == spool::CAP);
  memset(s.tray, 0xEE, 16);
  memset(s.uid, 0xEE, 4);
  const int slot = log.add(s, &replaced);
  CHECK(replaced && slot == 0 && log.count() == spool::CAP && log.at(0).seq == spool::CAP + 1);
  MemFlash f;
  for (int i = 0; i < spool::CAP; i += spool::PER_CHUNK) CHECK(log.save(f, i));
  CHECK(f.m.size() == (size_t)spool::CHUNKS && f.m.begin()->second.size() == sizeof(spool::Chunk));
  f.m["spools/c3"][40] ^= 1;   // a damaged chunk is skipped, the rest load
  spool::Log back;
  back.load(f);
  CHECK(back.count() == spool::CAP - spool::PER_CHUNK);
  // The next save writes every chunk as RAM holds them: nothing lost or doubled after another boot.
  memset(s.tray, 0xDD, 16);
  memset(s.uid, 0xDD, 4);
  const int at = back.add(s);
  CHECK(at == spool::CAP - spool::PER_CHUNK && back.save(f, at));
  spool::Log again;
  again.load(f);
  CHECK(again.count() == spool::CAP - spool::PER_CHUNK + 1);
  for (int i = 0; i < again.count(); i++) CHECK(!memcmp(&again.at(i), &back.at(i), sizeof(spool::Spool)));
  f.full = true;   // a write that fails: the next one writes every chunk
  CHECK(!again.save(f, 0));
  f.full = false;
  f.saves = 0;
  CHECK(again.save(f, 0) && f.saves == spool::CHUNKS);
}

// One spool, two tags, one of them first scanned without the key: a single entry, never a UID-only one over a decoded one.
static void merge() {
  spool::Log log;
  spool::Spool a{}, b{};
  a.state = spool::KEY_MISSING; a.uidLen = 4; memset(a.uid, 0xA1, 4);
  log.add(a);   // tag A, no key
  b = a; b.state = spool::OK; memset(b.uid, 0xB2, 4); memset(b.tray, 0x77, 16);
  log.add(b);   // tag B, decoded
  CHECK(log.count() == 2);
  spool::Spool a2 = b; memset(a2.uid, 0xA1, 4);
  const int slot = log.add(a2);   // tag A, decoded: the same tray, its UID-only entry merged away
  CHECK(log.count() == 1 && slot == 0 && log.at(0).state == spool::OK && log.at(0).uid[0] == 0xA1);
  a.scanned = 99;
  log.add(a);   // tag A again without the key: only marked scanned
  CHECK(log.count() == 1 && log.at(0).state == spool::OK && log.at(0).scanned == 99 && log.at(0).seq == 4);
}

static void put(void* ctx, const char* t) { *(std::string*)ctx += t; }
static int countOf(const std::string& s, char c) { int n = 0; for (char x : s) n += x == c; return n; }

static void exports() {
  Bench b;
  b.st.open(b.ms);
  CHECK(b.st.setSalt(SALT));
  b.scan(2);
  b.scan(0);
  std::string j, c;
  spool::json(b.st.log(), put, &j);
  spool::csv(b.st.log(), put, &c);
  printf("%s%s", j.c_str(), c.c_str());
  CHECK(j.find("{\"format\":\"porthole-spools\",\"version\":1,\"count\":2,\"spools\":[") == 0);
  CHECK(j.find("\"seq\":1,\"scanned\":\"2026-09-21T14:13:20\",\"state\":\"ok\",\"uid\":\"23E45DA8\"") != std::string::npos);
  CHECK(j.find("\"colors\":[\"E4BD68FF\",\"C0C0C8FF\"],\"weight_g\":1000,\"diameter_mm\":1.75") != std::string::npos);
  CHECK(j.find("\"made\":\"2024-11-20T08:41\"") != std::string::npos);
  CHECK(j.find("\"tray_uid\":\"11111111111111111111111111111111\"") != std::string::npos);
  CHECK(j.find("\"uid\":\"23E45DA8\"") < j.find("\"uid\":\"5A3C910E\""));   // oldest scan first
  CHECK(countOf(j, '{') == countOf(j, '}') && countOf(j, '[') == countOf(j, ']') && countOf(j, '"') % 2 == 0);
  CHECK(countOf(c, '\n') == 3);
  for (size_t at = 0, end; (end = c.find('\n', at)) != std::string::npos; at = end + 1)
    CHECK(countOf(c.substr(at, end - at), ',') == 16);   // 17 columns on every row
  CHECK(c.find("2,2026-09-21T14:13:20,ok,5A3C910E,") != std::string::npos);
  std::string e;
  spool::Log empty;
  spool::json(empty, put, &e);
  CHECK(e == "{\"format\":\"porthole-spools\",\"version\":1,\"count\":0,\"spools\":[\n]}\n");
  spool::Log copy;
  b.st.copyLog(copy);
  CHECK(copy.count() == 2 && copy.newest() == b.st.log().newest());
}

static std::vector<std::string> sent;
static std::string joined() { std::string all; for (const std::string& p : sent) all += p; return all; }
// The export reaches the network in packets: nothing lost or doubled where a packet fills, and no empty one, which
// would end the answer early.
static void packets() {
  static net::Packets p;
  p.send = [](const char* data, size_t len) { sent.emplace_back(data, len); };
  const size_t full = sizeof p.buf;
  p.flush();
  net::Packets::put(&p, "");
  p.flush();
  CHECK(sent.empty());
  const std::string almost(full - 1, 'a');
  net::Packets::put(&p, almost.c_str());
  CHECK(sent.empty());
  net::Packets::put(&p, "b");   // full to the byte: out at once
  CHECK(sent.size() == 1 && sent[0] == almost + "b");
  p.flush();
  CHECK(sent.size() == 1);
  std::string text = "x";
  for (size_t i = 0; i < 2 * full + 10; i++) text += (char)('0' + i % 10);   // one piece over three packets
  sent.clear();
  net::Packets::put(&p, "x");
  net::Packets::put(&p, text.c_str() + 1);
  CHECK(sent.size() == 2 && sent[0].size() == full && sent[1].size() == full);
  p.flush();
  CHECK(sent.size() == 3 && sent[2].size() == 11 && joined() == text);

  spool::Log log;
  spool::Spool s{};
  s.state = spool::OK;
  s.uidLen = 4;
  for (int i = 0; i < 40; i++) { memset(s.tray, i + 1, 16); memcpy(s.uid, &i, 4); log.add(s); }
  for (auto write : {spool::json, spool::csv}) {
    std::string whole;
    sent.clear();
    write(log, put, &whole);
    write(log, net::Packets::put, &p);
    p.flush();
    CHECK(sent.size() == (whole.size() + full - 1) / full && joined() == whole);
  }
}

int main() {
  vectors();
  decoding();
  junk();
  saltKept(keyMissing(scans()));
  merge();
  cap();
  exports();
  packets();
  printf("test_spools: %d checks\n", checks);
  return 0;
}
