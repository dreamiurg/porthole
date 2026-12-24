// A party of up to four Portholes for a game played together, on any lan::Radio (os/api/lan.h): ESP-NOW on the board,
// UDP between sims, a hub in memory in the tests. Not tied to one game: the game gives its id and its own state.
// Design: docs/specs/2026-12-09-rally-for-four/design.md, Part 1 "A shared party".
//
//   Lobby:   while the game's lobby page is open (open(true)) this board says Here every HERE_MS: its kid's name and
//            avatar, the game, and whether the kid tapped in. Others list it nearest first (nearby()).
//   Gather:  once two are in, a window opens: GATHER_MS from the second one in, at least JOIN_MS after each new one,
//            over at once at MAX. A tap again takes the kid out.
//   Lock:    when the window ends the lowest address among the first MAX in (tap order) locks the party and says so in
//            every frame; the others listed take it on hearing it. Members keep their index (tap order) all session.
//   Play:    each member sends the game's payload (setPayload) every SEND_MS, sendNow() for a change that can't wait.
//   Host:    the lowest address among the members still there; re-elected when it goes. Nobody sees it.
//   Drops:   a member silent for DROP_MS, or one that left (leave() says so at once), is gone; its slot stays. Every
//            frame says which members its board lost, so a member lost by one is lost to all.
//   Heals:   one that left is gone for good; one lost (silent) is heard again on this session when it comes back. A
//            split (each side lost the other, and each has its host) heals the moment the sides hear each other: the
//            side whose host has the lower address is the party, and the other gives way to it (gaveWay()), taking its
//            word on who is still there. The game then takes the party's state from the host. A board that went off
//            the air itself (a dark screen: its game stood still) stays apart, as it would hold the party back.
// What goes over the air: the profile's name (12 bytes) and avatar, and the game's payload. Nothing else about the kid
// (AGENTS.md rule 4). A frame from another version or game is ignored.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "lan.h"

namespace party {

constexpr int MAX = 4;                // a party at most; a fifth board is left out and can start another
constexpr int NEAR = 8;               // other boards remembered for the lobby
constexpr size_t PAYLOAD = 180;       // a game's own state in one frame at most
// DROP_MS: a member silent this long is gone; a lobby board is listed and counted in while heard within it, so a face
// holds through a short drop.
constexpr uint32_t HERE_MS = 250, SEND_MS = 50, DROP_MS = 3000;
constexpr uint32_t GATHER_MS = 5000, JOIN_MS = 3000;
constexpr uint32_t MAGIC = 0x31595450;   // "PTY1", a frame's first word
constexpr uint8_t VERSION = 2;   // 2: splits heal (F_STRAY, lost members taken back)

// Every game on the party link, append only: a frame's game byte is the game's id in the high nibble and its own wire
// version in the low, so boards on different games or versions never meet in the lobby.
enum class Id : uint8_t { Rally = 1, Tangle, Dawn };
template <Id G, int V>
constexpr uint8_t game() {
  static_assert((int)G < 16, "the id fits the game byte's high nibble");
  static_assert(V > 0 && V < 16, "the version fits the game byte's low nibble");
  return (uint8_t)((int)G << 4 | V);
}

// Another board, as the lobby lists it.
struct Peer {
  uint32_t addr = 0;
  char name[12] = {};      // always terminated
  uint8_t avatar = 0;
  bool in = false, ready = false;
  int8_t rssi = 0;         // dBm of its last frame (0 where the radio can't tell)
  uint32_t heardMs = 0, inSinceMs = 0;   // inSinceMs: when its kid tapped in, on this board's clock
  uint32_t lobbyMs = 0;    // last heard unlocked (0 never)
  uint32_t session = 0;    // the party it is locked in, 0 for none
  uint8_t state[8] = {};   // locked: the first bytes of its game's payload (what its kid is doing there); else 0
};

// A member of the locked party. Slot `selfIndex()` is this board (its payload is not kept).
struct Member {
  uint32_t addr = 0;
  char name[12] = {};
  uint8_t avatar = 0;
  bool ready = false;
  bool joined = false;     // it has taken the lock (its frames carry this session)
  bool gone = false;       // left, or silent for DROP_MS (lost: it can come back this session)
  bool quit = false;       // gone because it said it left (leave(), another party), not lost: for good
  uint32_t heardMs = 0;
  uint32_t backMs = 0;     // when it last came back from lost (0 never): DROP_MS on, others' word it is lost is older
  uint32_t gen = 0;        // +1 for every payload from it
  uint16_t len = 0;
  uint8_t payload[PAYLOAD] = {};
};

class Party {
 public:
  void begin(lan::Radio* r, uint8_t game);   // game: from game<>(). A fresh lobby; call when the game opens
  void setMe(const char* name, uint8_t avatar);
  void open(bool on);           // the lobby page is showing: say Here. Closing it unlocked takes this kid out
  void tap();                   // in, or out again (unlocked only)
  bool amIn() const { return in_; }
  void setReady(bool r) { ready_ = r; }   // a game's own "ready" (a grip set), shown to the others
  void tick(uint32_t ms);       // every frame: reads the radio, runs the window, sends what is due

  lan::State state() const { return radio_ ? radio_->state() : lan::S_OFF; }
  uint32_t self() const { return radio_ ? radio_->self() : 0; }

  // Lobby: other boards on this game's lobby heard within DROP_MS and not in another party, nearest first.
  // `locked`: those in a party instead (playing without this kid).
  int nearby(uint32_t ms, const Peer** out, int max, bool locked = false) const;
  bool gathering() const { return gathering_; }
  uint32_t msLeft(uint32_t ms) const;   // until the window ends (0 when not gathering)

  // Locked.
  bool locked() const { return session_ != 0; }
  uint32_t session() const { return session_; }
  int count() const { return count_; }
  const Member& member(int i) const { return member_[i]; }
  int selfIndex() const { return selfIdx_; }
  int left() const;             // members not gone, this board included
  uint32_t host() const;        // the lowest address still there
  bool amHost() const { return locked() && host() == self(); }
  int hostIndex() const;        // the host's slot, -1 before one is known
  // Counts up each time this board, split from the party, gave way to the other side's host: the game drops what it
  // did alone since the split and takes the party's state (its round, its scores) from the host.
  uint32_t gaveWay() const { return gaveWay_; }

  // The game's state for the others (len <= PAYLOAD). Sent every SEND_MS while locked; sendNow() at the next tick.
  void setPayload(const void* p, size_t len);
  // The game's own check of a payload (its magic and version): a member whose payload fails it is gone, as one that
  // went with another party (a board on another version of the game that locked in anyway).
  void setCheck(bool (*ok)(const void* p, uint16_t len)) { check_ = ok; }
  void sendNow() { due_ = true; }
  void leave();                 // out of the party, telling the others at once (a few frames), back to the lobby

  struct Frame;                 // one frame on the air (party.cpp)

 private:
  lan::Radio* radio_ = nullptr;
  bool (*check_)(const void*, uint16_t) = nullptr;
  uint8_t game_ = 0, avatar_ = 0;
  char name_[12] = {};
  bool open_ = false, in_ = false, ready_ = false, due_ = false, gathering_ = false;
  uint32_t ms_ = 0, inSinceMs_ = 0, sentMs_ = 0, endMs_ = 0, lockMs_ = 0, liveMs_ = 0;   // liveMs_: last tick on the air
  uint32_t overMs_ = 0;         // when the gather window went over with no lock yet (0: not over)
  int ins_ = 0;                 // boards in (this one included) when the window last moved
  Peer near_[NEAR];
  uint32_t session_ = 0;
  int count_ = 0, selfIdx_ = -1;
  uint32_t gaveWay_ = 0;
  bool stray_ = false;          // off the air DROP_MS while locked (a dark screen): its frames say so, and it never heals
  Member member_[MAX];
  uint16_t len_ = 0;
  uint8_t payload_[PAYLOAD] = {};

  void drain();
  void take(const Frame& f, size_t len, uint32_t from, int8_t rssi);
  void takeLock(const Frame& f, const Peer& p, bool lobby);
  bool beats(int n, uint32_t host) const;
  void hearMember(const Frame& f, size_t len, uint32_t from);
  void hearAway(Member& m, const Frame& f);
  bool keepPayload(Member& m, const Frame& f, size_t len);
  void hearLost(uint8_t flags, int from);
  bool heal(uint8_t flags, int from);
  void dropSilent(bool stray);
  bool back(const Member& m) const { return m.backMs && ms_ - m.backMs < DROP_MS; }
  Peer* peer(uint32_t addr);
  int ins(uint32_t* order) const;   // boards in, in tap order (this one too); order gets their addresses
  void gather();
  uint32_t hostOf(uint32_t* order, int n, int m) const;
  void lock(const uint32_t* order, int n, uint32_t session);
  void send();
  void goodbye();               // GOODBYES frames now, while the radio can still send them
};

}  // namespace party
