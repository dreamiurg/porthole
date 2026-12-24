// Spool tags without hardware: synthetic Bambu-style MIFARE Classic dumps (the RFID-Tag-Guide's block layout, made-up
// spools, keys from a made-up salt, never Bambu's) and a Reader that answers like the board's, a step at a time. The
// sim's `spool` commands, host/test_spools.cpp and host/test_services.cpp use them. Header-only.
#pragma once
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include "bambu.h"
#include "spool_scanner.h"

namespace spooltags {

// The salt these tags are keyed with: a test value, not Bambu's (which never enters this repository).
constexpr uint8_t SALT[bambu::SALT] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
                                       0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F};

struct Dump {
  spool::Tag tag;
  uint8_t b[64][16];
};

struct Made {   // what a canned spool's tag says
  uint8_t uid[4];
  const char *type, *material, *materialId, *variantId, *made;
  uint32_t rgba, rgba2;   // 0xRRGGBBAA; rgba2 0: one colour
  uint16_t weight, nozzleMin, nozzleMax, bed;
  uint8_t tray;           // the tray UID's bytes: 16 of this, so a spool's two tags can share it
};

inline void put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
inline void putText(uint8_t* p, const char* s, size_t n) { memset(p, 0, n); memcpy(p, s, strlen(s) < n ? strlen(s) : n); }

// Every sector trailer holds key A from `salt` (the factory's for a blank card when salt is null: FF x 6).
inline Dump bambuDump(const Made& m, const uint8_t* salt = SALT) {
  Dump d{};
  memcpy(d.tag.uid, m.uid, 4);
  d.tag.uidLen = 4;
  d.tag.sak = 0x08;
  memcpy(d.b[0], m.uid, 4);
  putText(d.b[1], m.variantId, 8);
  putText(d.b[1] + 8, m.materialId, 8);
  putText(d.b[2], m.material, 16);
  putText(d.b[4], m.type, 16);
  for (int i = 0; i < 4; i++) d.b[5][i] = (uint8_t)(m.rgba >> (24 - 8 * i));
  put16(d.b[5] + 4, m.weight);
  const float dia = 1.75f;
  memcpy(d.b[5] + 8, &dia, 4);   // little endian, like the tag (and both hosts)
  put16(d.b[6] + 0, 55);         // drying temperature
  put16(d.b[6] + 2, 8);          // drying hours
  put16(d.b[6] + 4, 1);          // bed temperature type
  put16(d.b[6] + 6, m.bed);
  put16(d.b[6] + 8, m.nozzleMax);
  put16(d.b[6] + 10, m.nozzleMin);
  memset(d.b[9], m.tray, 16);
  putText(d.b[12], m.made, 16);
  if (m.rgba2) {
    put16(d.b[16], 2);
    put16(d.b[16] + 2, 2);
    for (int i = 0; i < 4; i++) d.b[16][4 + i] = (uint8_t)(m.rgba2 >> (8 * i));   // ABGR
  }
  uint8_t keys[bambu::SECTORS][bambu::KEY];
  if (salt) bambu::keys(m.uid, 4, salt, keys);
  else memset(keys, 0xFF, sizeof keys);
  for (int s = 0; s < bambu::SECTORS; s++) memcpy(d.b[4 * s + 3], keys[s], bambu::KEY);
  return d;
}

// A sticker that is no MIFARE Classic: an NTAG215, 7-byte UID.
inline Dump ntag() {
  Dump d{};
  const uint8_t uid[7] = {0x04, 0x51, 0x2A, 0xC2, 0x6B, 0x11, 0x90};
  memcpy(d.tag.uid, uid, 7);
  d.tag.uidLen = 7;
  d.tag.sak = 0x00;
  return d;
}

// The sim's shelf: five spools (the last two are one spool's two tags, the same tray UID), a blank MIFARE Classic
// card (factory keys: not a Bambu tag) and an NTAG sticker.
constexpr int SHELF = 7;
inline const Dump* shelf(int i) {
  static const Made M[] = {
      {{0x5A, 0x3C, 0x91, 0x0E}, "PLA Basic", "PLA", "GFA00", "A00-A0", "2024_03_14_10_22", 0xFF6A13FF, 0, 1000, 190, 230, 55, 0x11},
      {{0x8B, 0x02, 0x77, 0x41}, "PETG HF", "PETG", "GFG02", "G02-K0", "2024_07_02_16_05", 0x101820FF, 0, 1000, 230, 260, 70, 0x22},
      {{0x23, 0xE4, 0x5D, 0xA8}, "PLA Silk+", "PLA", "GFA06", "A06-D1", "2024_11_20_08_41", 0xE4BD68FF, 0xC0C0C8FF, 1000, 200, 230, 55, 0x33},
      {{0x6C, 0xB1, 0x0F, 0x3D}, "ABS", "ABS", "GFB00", "B00-W0", "2023_12_01_13_30", 0xF4F4F0FF, 0, 1000, 240, 270, 90, 0x44},
      {{0x6C, 0xB1, 0x0F, 0x3E}, "ABS", "ABS", "GFB00", "B00-W0", "2023_12_01_13_30", 0xF4F4F0FF, 0, 1000, 240, 270, 90, 0x44},
  };
  static Dump d[SHELF];
  static bool made = false;
  if (!made) {
    for (int k = 0; k < 5; k++) d[k] = bambuDump(M[k]);
    d[5] = bambuDump(M[0], nullptr);
    d[5].tag.uid[3] = d[5].b[0][3] = 0x99;
    d[6] = ntag();
    made = true;
  }
  return i >= 0 && i < SHELF ? &d[i] : nullptr;
}

// Answers like the PN532 driver: every request takes two calls (one to send, one to collect), a sector is
// authenticated with its trailer's key A before its first block is read, and a refused key or a tag taken away fails
// the read until the next find().
class FakeReader final : public spool::Reader {
 public:
  const Dump* tag = nullptr;   // in the field; nullptr: empty
  int finds = 0, reads = 0, idles = 0;
  spool::Poll find(spool::Tag& t) override {
    if ((pending_ = !pending_)) return spool::P_BUSY;
    finds++;
    sector_ = -1;
    listed_ = tag;
    if (!tag) return spool::P_NONE;
    t = tag->tag;
    return spool::P_DONE;
  }
  spool::Poll read(uint8_t block, const uint8_t key[bambu::KEY], uint8_t out[16]) override {
    if ((pending_ = !pending_)) return spool::P_BUSY;
    reads++;
    if (!tag || tag != listed_ || tag->tag.sak != 0x08) return spool::P_FAIL;
    if (block / 4 != sector_) {
      if (memcmp(tag->b[block / 4 * 4 + 3], key, bambu::KEY)) { listed_ = nullptr; return spool::P_FAIL; }   // halted
      sector_ = block / 4;
    }
    memcpy(out, tag->b[block], 16);
    return spool::P_DONE;
  }
  void idle() override { idles++; listed_ = nullptr; }

 private:
  bool pending_ = false;
  const Dump* listed_ = nullptr;   // the tag the last find() selected
  int sector_ = -1;
};

// A flash that keeps what it is given, and the server on the home network.
using Stored = std::map<std::string, std::string>;
struct MemFlash final : spool::Flash {
  Stored m;
  int saves = 0;
  bool full = false;
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    auto it = m.find(std::string(ns) + "/" + key);
    if (it == m.end() || it->second.size() > max) return 0;
    memcpy(buf, it->second.data(), it->second.size());
    return it->second.size();
  }
  bool save(const char* ns, const char* key, const void* d, size_t n) override {
    if (full) return false;
    saves++;
    m[std::string(ns) + "/" + key] = std::string((const char*)d, n);
    return true;
  }
  void erase(const char* ns, const char* key) override { m.erase(std::string(ns) + "/" + key); }
};

struct FakeServer final : spool::Server {
  bool on = false;
  void start() override { on = true; }
  void stop() override { on = false; }
  spool::Lan state(char* a, size_t n) override { snprintf(a, n, "porthole.local"); return on ? spool::LAN_SERVING : spool::LAN_OFF; }
};

}  // namespace spooltags
