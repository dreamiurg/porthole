// What the Spools add-on (addons/spools/) sees of the spool scanner: the spools it logged, what the last tag was, and
// how far its page on the home network is. The scanner itself (the reader, the log's flash, the server and the serial
// commands) is not an app's: os/spool_scanner.h.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace spool {

// What a scan found, kept in the log. 112 bytes, persisted in chunks (os/spool_scanner.h): append-only, like a game's Save.
enum State : uint8_t { OK = 1, KEY_MISSING = 2 };   // a Bambu tag read; a tag logged by its UID only (no salt yet)
struct Spool {
  uint8_t uid[7], uidLen;   // the tag's UID (Bambu's are 4 bytes)
  uint8_t tray[16];         // tray UID, the same on both of a spool's tags: what a rescan matches; zero if unread
  char type[16];            // these four as bambu::Info has them, cut to fit (no NUL when full)
  char material[8];
  char materialId[8];
  char variantId[8];
  char made[16];            // "2022_10_15_09_36"
  uint8_t rgba[4], rgba2[4];
  uint32_t seq;             // scan order: 1 for the log's first; a rescan takes a new one
  uint32_t scanned;         // the board's local wall clock, seconds since 1970
  uint16_t weight, diameter, nozzleMin, nozzleMax, bed;   // g, mm/100, degrees C
  uint8_t state, colors;
  uint8_t reserved[4];      // zero
};
static_assert(sizeof(Spool) == 112, "Spool is persisted: append before reserved's end only with a new version");

constexpr int CAP = 128;               // the log's spools at most
constexpr const char* NS = "spools";   // the log's namespace (os/nvs_stores.h: nvs2)

void hex(const uint8_t* p, int n, char* out);   // upper case, 2n chars and a NUL
void madeText(const char (&made)[16], char out[32]);   // the tag's "2022_10_15_09_36" as "2022-10-15T09:36"
template <size_t N> void field(const char (&f)[N], char (&out)[N + 1]) {   // a fixed-size field as text
  memcpy(out, f, N);
  out[N] = 0;
}

// The log, to read.
class Scans {
 public:
  int count() const { return n_; }
  const Spool& at(int i) const { return rec_[i]; }
  int newest() const;   // the slot scanned last, -1 when empty

 protected:
  ~Scans() = default;
  Spool rec_[CAP];
  int n_ = 0;
};

// The LAN export: while the app is open and lit the board joins the saved wifi and serves /spools.json and /spools.csv.
enum Lan : uint8_t { LAN_OFF, LAN_NO_WIFI, LAN_JOINING, LAN_SERVING, LAN_COUNT };
inline const char* lanName(Lan l) {   // the sim's and the debug line's names
  static const char* const N[LAN_COUNT] = {"off", "nowifi", "joining", "serving"};
  return l < LAN_COUNT ? N[l] : "?";
}
// What the screen shows about the last tag.
enum Status : uint8_t { S_READY, S_READING, S_SAVED, S_KEY_MISSING, S_NOT_BAMBU, S_FAILED, S_COUNT };

class Station {
 public:
  virtual void open(uint32_t ms) = 0;   // the app: start polling and serving
  virtual void close() = 0;
  virtual void update(uint32_t ms, uint32_t nowSec) = 0;
  virtual Status status() const = 0;
  virtual bool replaced() const = 0;    // the last save took the oldest spool's place
  virtual bool again() const = 0;       // the last save was a spool already in the log
  virtual bool hasSalt() const = 0;
  virtual const Scans& log() const = 0;
  virtual Lan lan(char* addr, size_t n) = 0;

 protected:
  ~Station() = default;
};
Station* station();   // nullptr: this board has no reader

}  // namespace spool
