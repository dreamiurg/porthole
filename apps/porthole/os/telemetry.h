// Telemetry: what the kids play, kept for the family that owns the board. On by default (opt-out, 2026-11-21): a board
// that never had a setting starts with "Usage stats" on (the personal level: a board id from the chip and per-kid player
// ids made from a board-kept salt, the profile slot and name, never sent as a name; renaming a profile gives a new id);
// a grown-up turns it off on Device 1/3, and that Off is kept. From the menu, events go to the Porthole project in
// PostHog, with the public ingest key built in (the same key the website ships); the menu shows the board's id so its owner can find it there. Another backend comes from /porthole/telemetry.txt on the SD
// card or the serial command Y (firmware/main.cpp), kept in NVS "sys"/telem:
//   posthog                      or   otlp
//   https://us.i.posthog.com          https://collector.example/v1/logs
//   phc_...                           <bearer token, or an empty line>
// A fourth line "anonymous" picks the anonymous level; without it the level is personal. One line "off" turns it off.
// Personal: every event with the playing kid's player id (a crc32 mix of a random salt kept on the
// board, the profile's slot and its name: never the name itself; a rename gives a new id). Anonymous: only the device and game
// events below, no player, no details, and a device id that changes every month.
// Two wire formats, so a family can use their own backend: PostHog's /batch/ events, or OpenTelemetry logs as OTLP/HTTP
// JSON. Games and the shell only call emit(); the firmware owns the queue (firmware/net.cpp) and sends it on wifi.
// Offline (a meetup table, a car ride) the queue also goes to a small flash log (Flash below), so a power-off keeps
// what was not sent yet and the next boot sends it with its own times (telemetry_log.cpp).
// Design: docs/superpowers/specs/2026-11-16-telemetry-design.md.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <initializer_list>

namespace telemetry {
enum Level : uint8_t { OFF, ANONYMOUS, PERSONAL };
enum Format : uint8_t { POSTHOG, OTLP };

// "sys"/telem as these bytes, the one key telemetry keeps (the NVS budget has room for one). Never resized: a new
// field goes in a new key. salt is random, made when it is turned on and wiped when it is turned off; device is the
// board id (boardId below), filled in from the chip whenever it is on.
struct Config {
  uint8_t version = 1;
  uint8_t level = OFF;
  uint8_t format = POSTHOG;
  uint8_t reserved = 0;
  char url[96] = {0};
  char token[96] = {0};
  uint8_t device[8] = {0};   // sent: the board's id (personal level only)
  uint8_t salt[8] = {0};     // never sent: what makes a kid's player id
  uint32_t fileCrc = 0;      // the SD file last taken: the menu's Off holds until the file changes
};
static_assert(sizeof(Config) == 216, "the \"sys\"/telem blob's layout");

// The SD file's or the serial command's text into out. False (out untouched) for anything but "off" or a format line,
// an https URL and an optional token and level.
bool parseConfig(const char* text, Config& out);
bool sameConfig(const Config& a, const Config& b);
// The board's id: the first 8 bytes of SHA-256 over a fixed tag and the chip's factory unique id (eFuse, read-only),
// or its factory MAC when that id is blank. The same across reinstalls and erased saves; it is not the MAC.
void boardId(const uint8_t unique[16], const uint8_t mac[6], uint8_t out[8]);   // the owner's part: level, format, url, token
const char* host(const Config& c, char* out, size_t cap);   // "us.i.posthog.com", for the menu
// The menu's switches: OFF turns it off; on, it keeps the backend set up, or starts the built-in Porthole project.
Config withLevel(const Config& now, uint8_t level);

// One property: a key that is a string literal, and a short text or a number.
struct Prop { const char* key; const char* str; int32_t num; };
inline Prop P(const char* k, const char* s) { return {k, s ? s : "", 0}; }
inline Prop P(const char* k, long n) { return {k, nullptr, (int32_t)n}; }

constexpr int MAX_PROPS = 12, TEXT = 24, ID = 17;   // ID: 16 hex digits and the NUL; tangle_round sends 12 props
struct Event {
  const char* name;    // a literal
  uint32_t utc;
  uint32_t seq;        // the board's count, kept across boots by the flash log: with boot, the event's uuid
  uint32_t boot;       // the random number of the boot that recorded it (a resent batch counts once)
  char player[ID];     // "" = nobody picked
  uint8_t n;
  struct { const char* key; bool text; int32_t num; char str[TEXT]; } p[MAX_PROPS];
};

// The flash log's place: whole 4 KB sectors, erased to 0xFF; the firmware's is the coredump partition (net.cpp).
struct Flash {
  static constexpr uint32_t SECTOR = 4096;
  virtual uint32_t size() const = 0;
  virtual bool read(uint32_t at, void* out, size_t n) = 0;
  virtual bool write(uint32_t at, const void* in, size_t n) = 0;
  virtual bool erase(uint32_t sector) = 0;   // the sector starting at that offset
 protected:
  ~Flash() = default;
};

// Names and keys of events taken back from the flash log, kept once each (they are literals for the rest).
struct Pool {
  char b[2048];
  size_t n = 0;
  const char* intern(const char* s, size_t len);   // nullptr when full
};

// The events not yet sent, oldest first; a full queue drops the oldest. Main core only: emit(), the shell and the
// firmware's send all run there. Default-constructible for psram::make; begin() before use.
class Queue {
 public:
  static constexpr int CAP = 1024;
  void begin(uint32_t (*utcNow)(), const char* version, uint32_t boot = 0);   // boot: random, per power-on
  void configure(const Config& c);
  const Config& config() const { return cfg_; }
  // RAM only. Buffered summaries can detect Off and back on even between two frames.
  uint32_t personalPeriod() const { return cfg_.level == PERSONAL ? period_ : 0; }
  bool on() const { return cfg_.level != OFF; }
  void player(const char* id);   // the kid playing now ("" or nullptr: nobody); kept on every event after
  void record(const char* name, const Prop* p, int n);
  int size() const { return n_; }
  // The oldest events that fit into out as one request body; *taken = how many. 0 when none (or none fit).
  size_t batch(char* out, size_t cap, int* taken) const;
  void drop(int n);   // after the body with them was accepted
  // The flash log: restore() once after configure() at boot takes back what a power-off left unsent (from this
  // level only); save() writes what is new since, and what was sent, and wipes the log when the level changed or is
  // off. Without restore() (the sim, most tests) save() does nothing.
  void restore(Flash* f);
  void save();
  // Where batch() goes, and the Authorization header's value ("" = none).
  void endpoint(char* out, size_t cap) const;
  void auth(char* out, size_t cap) const;
  // A kid's player id, 16 hex digits: the same for the same profile and name while telemetry stays on; a new kid in a
  // deleted kid's place (another name) gets another. Never stored, and the name cannot be read back from it.
  void playerId(int profile, const char* name, char out[ID]) const;
  void deviceId(char out[ID]) const;   // the board's id as the personal level sends it, for the menu
  uint32_t lastSent = 0;            // utc of the last accepted batch, for the menu

 private:
  bool keep(const char* name) const;
  size_t posthog(char* out, size_t cap, int* taken) const;
  size_t otlp(char* out, size_t cap, int* taken) const;
  void distinctId(const Event& e, char out[ID]) const;
  Event& push();   // a new slot at the end; a full queue drops the oldest
  bool replay(const uint8_t* rec, size_t n);
  uint32_t replaySector(uint32_t at);
  uint32_t skipUnreadable();
  bool append(const uint8_t* rec, size_t n);
  bool openSector();
  void wipe();
  uint32_t (*utc_)() = nullptr;
  const char* version_ = "dev";
  uint32_t boot_ = 0, seq_ = 0, period_ = 0;
  Config cfg_;
  char player_[ID] = {0};
  Event q_[CAP];
  int head_ = 0, n_ = 0;
  Flash* flash_ = nullptr;
  uint32_t at_ = 0;                // where the next record goes; 0: open a new sector first
  uint32_t sector_ = 0, gen_ = 0;  // the newest sector and the next one's number in the ring
  uint32_t savedSeq_ = 0;          // events from this seq on are not in the log yet
  uint32_t sentSeq_ = 0;           // the newest event sent, for the log's next 'A' record
  bool sent_ = false, wipe_ = false, skipped_ = false;   // skipped_: part of the log could not be read this boot
  Pool pool_;                      // the names and keys of events taken back from the log
};

#ifdef HOST_BUILD
inline void (*onTaken)(const Event&) = nullptr;   // the sim's --record (host/record.h) sees each event as the queue takes it
#endif
// The queue the firmware installed; nullptr (the sim, the tests, a board with telemetry off): every call is a no-op.
inline Queue*& slot() { static Queue* q = nullptr; return q; }
inline void install(Queue* q) { slot() = q; }
inline bool active() { return slot() && slot()->on(); }
inline uint32_t personalPeriod() { return slot() ? slot()->personalPeriod() : 0; }
inline void player(const char* id) { if (slot()) slot()->player(id); }
inline void emit(const char* name, std::initializer_list<Prop> p = {}) {
  if (active()) slot()->record(name, p.begin(), (int)p.size());
}
// The one event every game sends when a round, race, match or level ends, in one shape so the weekly review can
// compare games (docs/telemetry-events.md). result: "won", "lost" or "done" (no winner); level: how hard it was;
// score: the game's own (a place, points, a stage reached); extra: one more of the game's own, or none.
// pause: a break may follow (the shell's warm-up, shell/warmup.cpp); false where nothing may wait, a race together.
struct Round {
  const char* game; long level; const char* result; long secs; long score; Prop extra = {nullptr, nullptr, 0}; bool pause = true;
  const Prop* more = nullptr; int nMore = 0;   // a game's further fields (Rally's race together: 4)
  bool teach = false;   // a teaching round (AppEnter::teach): sent as teach=1, absent otherwise, so it stays out of balance numbers
};
// Rounds ended since boot where a break may follow, counted whether telemetry is on or off: the shell's warm-up
// starts when this moves.
inline uint32_t& roundsEnded() { static uint32_t n = 0; return n; }
inline void roundFinished(const Round& r) {
  if (r.pause) roundsEnded()++;
  Prop p[MAX_PROPS] = {P("game", r.game), P("level", r.level), P("result", r.result), P("secs", r.secs), P("score", r.score), r.extra};
  int n = r.extra.key ? 6 : 5;
  for (int i = 0; i < r.nMore && n < MAX_PROPS; i++) p[n++] = r.more[i];
  if (r.teach && n < MAX_PROPS) p[n++] = P("teach", 1L);
  if (active()) slot()->record("round_finished", p, n);
}
}  // namespace telemetry
