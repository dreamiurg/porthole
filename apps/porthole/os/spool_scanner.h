// The spool scanner (addons/spools/): an NFC reader under the board reads a Bambu Lab spool's tag, the scan log on the
// board keeps what it said, and the log goes to a computer as JSON or CSV (docs: addons/spools/export.md). The board
// (firmware/pn532.cpp, firmware/net.cpp) or the sim (host/sim.cpp) gives the Scanner a Reader, a Flash and a Server
// and sets it with setScanner() before the shell starts; with no reader there is no station and no Spools app.
// Everything here runs on the main loop, but copyLog(), which the board's LAN server calls from core 0.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <atomic>
#include "api/spools.h"
#include "bambu.h"

namespace spool {

// The log: at most CAP spools. A rescan (same tray UID, or the same tag) updates its spool in place with a new seq;
// a new spool at the cap takes the place of the one scanned longest ago (the screen says so). Saved as CHUNKS blobs of
// PER_CHUNK spools, "c0".."c7" in nvs2 namespace "spools", so a scan rewrites one chunk (59 NVS entries), not the log.
constexpr int PER_CHUNK = 16, CHUNKS = CAP / PER_CHUNK;
constexpr const char* KEY_NS = "spoolkey";   // the salt, key "k": its own namespace, so RESET (every app's store) keeps it
struct Chunk {
  uint32_t magic; uint16_t version, size;   // os/save.h's envelope
  uint8_t count, index, reserved[2];
  Spool rec[PER_CHUNK];
  uint32_t crc;
};
constexpr uint32_t CHUNK_MAGIC = 0x4C4F4F53;   // "SOOL"
constexpr uint16_t CHUNK_VERSION = 1;
static_assert(sizeof(Chunk) == 1808, "a chunk is persisted: a new layout is a new version, read alongside this one");

// NVS blobs by namespace and key: board::loadBlob/saveBlob on the board, files in the sim, a map in the tests.
class Flash {
 public:
  virtual size_t load(const char* ns, const char* key, void* buf, size_t max) = 0;   // 0: none
  virtual bool save(const char* ns, const char* key, const void* data, size_t len) = 0;
  virtual void erase(const char* ns, const char* key) = 0;

 protected:
  ~Flash() = default;
};

class Log : public Scans {
 public:
  // Adds or updates; returns the slot. A spool is its tray UID: a decoded scan takes the place of its tag's UID-only
  // (key missing) entry, and a UID-only scan of a decoded spool only marks it scanned again. *replaced: a new spool
  // took the oldest one's place at the cap.
  int add(const Spool& s, bool* replaced = nullptr);
  void clear() { n_ = 0; seq_ = 0; repack_ = false; }
  // What is stored, packed: a chunk that does not read is skipped, and every chunk is written again on the next save.
  void load(Flash& f);
  // The chunk holding slot, or every chunk while the slots in RAM differ from the chunks on flash (after a packed
  // load, a merge, or a write that failed). False: a write failed; the next save writes every chunk.
  bool save(Flash& f, int slot);
  void dropKeyMissing();         // the UID-only entries: gone once the key is set (scan those tags again)
  void erase(Flash& f) const;    // every chunk

 private:
  void fill(int chunk, Chunk& c) const;   // a chunk as stored
  int find(const Spool& s, int* tagOnly) const;
  void drop(int slot);
  uint32_t seq_ = 0;
  bool repack_ = false;
};

// The log as text, oldest scan first, a piece at a time through put (docs: addons/spools/export.md).
using Put = void (*)(void* ctx, const char* text);
void json(const Log& log, Put put, void* ctx);
void csv(const Log& log, Put put, void* ctx);

// One step of a tag read at a time, so the frame never waits on the I2C bus: each call does at most one short
// transfer and says P_BUSY until its answer is in.
enum Poll : uint8_t { P_BUSY, P_NONE, P_DONE, P_FAIL };
struct Tag { uint8_t uid[7], uidLen, sak; };
class Reader {
 public:
  virtual Poll find(Tag& t) = 0;   // P_NONE: no tag in the field; P_DONE: t is the tag
  // One 16-byte block of the tag find() last gave, after key A of its sector (the reader authenticates when the
  // sector changes). P_FAIL: the key was refused or the tag left; find() again before the next read.
  virtual Poll read(uint8_t block, const uint8_t key[bambu::KEY], uint8_t out[16]) = 0;
  virtual void idle() {}   // the app closed: the field off until the next find()

 protected:
  ~Reader() = default;
};

class Server {
 public:
  virtual void start() = 0;
  virtual void stop() = 0;
  virtual Lan state(char* addr, size_t n) = 0;   // addr: "porthole-1a2b.local  192.168.1.23" while serving

 protected:
  ~Server() = default;
};

class Scanner final : public Station {
 public:
  void attach(Reader* r, Flash* f, Server* s) { reader_ = r; flash_ = f; server_ = s; }
  void load();                   // the log and the salt, at boot
  void open(uint32_t ms) override;
  void close() override;
  void update(uint32_t ms, uint32_t nowSec) override;
  Status status() const override { return status_; }
  bool replaced() const override { return replaced_; }
  bool again() const override { return again_; }
  const Log& log() const override { return log_; }
  Lan lan(char* addr, size_t n) override { return server_ ? server_->state(addr, n) : LAN_OFF; }
  // The serial and sim commands.
  // false: it did not save. Drops the entries logged without it: their tags read whole once scanned again.
  bool setSalt(const uint8_t salt[bambu::SALT]);
  bool hasSalt() const override { return salted_; }
  void clear();
  // A consistent copy of the log from another core (the LAN server): retried while the main loop is changing it.
  void copyLog(Log& out) const;

 private:
  enum Phase : uint8_t { PH_FIND, PH_READ };
  Reader* reader_ = nullptr;
  Flash* flash_ = nullptr;
  Server* server_ = nullptr;
  Log log_;
  std::atomic<uint32_t> gen_{0};   // odd while the log changes (copyLog's check)
  uint8_t salt_[bambu::SALT] = {};
  bool salted_ = false, open_ = false, present_ = false, replaced_ = false, again_ = false;
  Phase phase_ = PH_FIND;
  Status status_ = S_READY;
  Tag tag_{}, last_{};           // the tag being read; the one read last (not read again while it stays)
  uint8_t keys_[bambu::SECTORS][bambu::KEY] = {};
  uint8_t blocks_[bambu::NBLOCKS][16] = {};
  int block_ = 0;
  uint32_t nextFind_ = 0, shownAt_ = 0;
  void found(const Tag& t, uint32_t nowSec, uint32_t ms);
  void readStep(uint32_t nowSec, uint32_t ms);
  void save(const Spool& s, Status st, uint32_t ms);
  void show(Status s, uint32_t ms) { status_ = s; shownAt_ = ms; }
};

// The one scanner, set by the firmware or the sim before the shell starts; nullptr: this board has no reader. Games
// see it as station().
inline Scanner*& scannerSlot() { static Scanner* s = nullptr; return s; }
inline void setScanner(Scanner* s) { scannerSlot() = s; }
inline Scanner* scanner() { return scannerSlot(); }

Spool fromInfo(const Tag& t, const bambu::Info& i);   // a Bambu tag's spool (state OK)

}  // namespace spool
