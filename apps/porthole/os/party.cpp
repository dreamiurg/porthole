#include "party.h"
#include <string.h>
#include <new>
#include "ticks.h"
#include "utf8.h"

namespace party {

constexpr uint8_t F_IN = 1, F_READY = 2;
constexpr uint8_t F_STRAY = 8;   // this board went off the air itself (dark) while locked: apart for good, no heal
constexpr int F_LOST = 4;   // flags bits 4..7: the members this board lost (silent DROP_MS), by slot
static_assert(F_LOST + MAX <= 8, "a bit a member in the flags byte");
constexpr int GOODBYES = 3;              // leave(): frames get lost, so say it a few times

// One frame on the air: who is sending, its party, then the game's payload (only while locked).
struct Party::Frame {
  uint32_t magic;
  uint8_t version, game, flags, avatar;
  uint32_t session;        // the party it is locked in, 0 for none
  uint32_t inFor;          // ms since its kid tapped in (0: out): every board puts them in the same tap order
  uint32_t member[MAX];    // locked: the party in tap order
  char name[12];
  uint8_t payload[PAYLOAD];
};
constexpr size_t HEAD = offsetof(Party::Frame, payload);
static_assert(HEAD == 44 && sizeof(Party::Frame) == HEAD + PAYLOAD, "the frame layout: little-endian 32-bit both ends");
static_assert(sizeof(Party::Frame) <= lan::MAX_PACKET, "one radio frame");

namespace {
void copyName(char* to, const char* from) { utf8::copy(to, 12, from); }   // never half a letter, always terminated
}  // namespace

void Party::begin(lan::Radio* r, uint8_t game) {
  this->~Party();
  new (this) Party();   // in place: no 1.4 KB temporary on the loop's stack
  radio_ = r; game_ = game;
}

void Party::setMe(const char* name, uint8_t avatar) { copyName(name_, name ? name : ""); avatar_ = avatar; }

void Party::open(bool on) {
  open_ = on;
  if (on || locked() || !in_) return;
  in_ = false; due_ = true;   // the next frames say this kid is out; send them now too, the radio may stop before the next tick
  goodbye();
}

void Party::tap() {
  if (locked() || !open_) return;
  in_ = !in_;
  inSinceMs_ = ms_;
  due_ = true;
}

uint32_t Party::msLeft(uint32_t ms) const { return gathering_ && os::before(ms, endMs_) ? endMs_ - ms : 0; }

int Party::left() const {
  int n = 0;
  for (int i = 0; i < count_; i++) n += !member_[i].gone;
  return n;
}

uint32_t Party::host() const {
  uint32_t h = 0;
  for (int i = 0; i < count_; i++)
    if (!member_[i].gone && (!h || member_[i].addr < h)) h = member_[i].addr;
  return h;
}

int Party::nearby(uint32_t ms, const Peer** out, int max, bool locked) const {
  const Peer* all[NEAR];
  int n = 0;
  for (const Peer& p : near_)
    if (p.addr && !p.session == !locked && ms - p.heardMs <= DROP_MS) all[n++] = &p;
  for (int i = 1; i < n; i++)   // strongest signal first, ties to the lower address
    for (int j = i; j > 0 && (all[j]->rssi > all[j - 1]->rssi ||
                              (all[j]->rssi == all[j - 1]->rssi && all[j]->addr < all[j - 1]->addr)); j--) {
      const Peer* t = all[j]; all[j] = all[j - 1]; all[j - 1] = t;
    }
  if (n > max) n = max;
  for (int i = 0; i < n; i++) out[i] = all[i];
  return n;
}

void Party::setPayload(const void* p, size_t len) {
  len_ = (uint16_t)(len < PAYLOAD ? len : PAYLOAD);
  memcpy(payload_, p, len_);
}

Peer* Party::peer(uint32_t addr) {
  Peer* slot = nullptr;   // a free one, else the one heard longest ago
  for (Peer& p : near_) {
    if (p.addr == addr) return &p;
    if (!slot || (slot->addr && (!p.addr || ms_ - p.heardMs > ms_ - slot->heardMs))) slot = &p;
  }
  *slot = Peer();
  slot->addr = addr;
  return slot;
}

void Party::take(const Frame& f, size_t len, uint32_t from, int8_t rssi) {
  Peer& p = *peer(from);
  const bool lobby = p.heardMs && !p.session;   // until this frame, heard only unlocked: it locked just now
  if (!f.session) p.lobbyMs = ms_ ? ms_ : ms_ - 1;
  const bool in = f.flags & F_IN;
  if (in && (!p.in || p.session != f.session)) p.inSinceMs = ms_ - f.inFor;
  copyName(p.name, f.name);
  p.avatar = f.avatar; p.in = in; p.ready = f.flags & F_READY; p.rssi = rssi; p.heardMs = ms_; p.session = f.session;
  memset(p.state, 0, sizeof p.state);
  if (len > HEAD) memcpy(p.state, f.payload, len - HEAD < sizeof p.state ? len - HEAD : sizeof p.state);
  if (f.session && f.session != session_) takeLock(f, p, lobby);
  if (locked()) hearMember(f, len, from);
}

// The bigger lock wins, then the one with the lower address in its list (gone or not): the order never flips.
bool Party::beats(int n, uint32_t host) const {
  uint32_t lowest = member_[0].addr;
  for (int i = 1; i < count_; i++) if (member_[i].addr < lowest) lowest = member_[i].addr;
  return n > count_ || (n == count_ && host < lowest);
}

// A lock that lists this board joins it while its kid is in, heard first from a board this one saw gathering: never a
// party that locked without it (one it left, or one from before a reboot, still listing its address). Two boards that
// saw the taps in a different order can both lock (five or more in at once): a board locked a moment ago moves to the
// bigger party (the lower addresses at a tie), so they end as one.
void Party::takeLock(const Frame& f, const Peer& p, bool lobby) {
  int n = 0;
  bool mine = false;
  uint32_t host = f.member[0];
  for (; n < MAX && f.member[n]; n++) {
    mine |= f.member[n] == self();
    if (f.member[n] < host) host = f.member[n];
  }
  if (!mine) return;
  // Unlocked: the first locked frame after unlocked ones, or a lock heard gathering just now (tapped in again at once).
  // Locked: a move only to a board heard gathering around this lock, never a party from before this board's reboot.
  const bool fresh = lobby || (p.lobbyMs && ms_ - p.lobbyMs < DROP_MS);
  const bool gathered = p.lobbyMs && (int32_t)(lockMs_ - p.lobbyMs) < (int32_t)DROP_MS;
  const bool join = !locked() ? in_ && fresh : gathered && ms_ - lockMs_ < DROP_MS && beats(n, host);
  if (join) lock(f.member, n, f.session);
}

// This session's payload from member m, kept even once it is gone (its finish still counts). False: one this game
// can't read (another version), which drops a member that never sent one it could.
bool Party::keepPayload(Member& m, const Frame& f, size_t len) {
  if (len <= HEAD) return true;
  const uint16_t n = (uint16_t)(len - HEAD);
  if (check_ && !check_(f.payload, n)) return false;   // dropped like a lost frame: one that sends no good one goes after DROP_MS
  m.len = n; memcpy(m.payload, f.payload, n); m.gen++;
  return true;
}

// A member lost by any of them is lost to all, so every board holds the same party: one this board still hears is
// gone here too; and a board the others lost (a fade one way) is alone, as they hold it.
// A member back a moment ago is not taken for gone on that word: it may be older than the news it is back.
void Party::hearLost(uint8_t flags, int from) {
  for (int k = 0; k < count_; k++) {
    if (!(flags & (1 << (F_LOST + k)))) continue;
    Member& m = member_[k == selfIdx_ ? from : k];   // it lost me: it is gone to me too (one that left stays left)
    if (!back(m)) m.gone = true;
  }
}

// Member `from`, lost here, is heard again on this session: the two sides of a split meet. Each side's host is the
// lowest address it still holds (a frame says whom its board lost), the same rule that elects one. The side whose host
// is lower is the party: it takes `from` back (true) at once. The other gives way, holding who is there as the party
// does, and then takes it back too. False: this side is the party, and `from` gives way once it hears it.
bool Party::heal(uint8_t flags, int from) {
  uint32_t theirs = 0;
  for (int k = 0; k < count_; k++)
    if (!(flags & (1 << (F_LOST + k))) && !member_[k].quit && (!theirs || member_[k].addr < theirs)) theirs = member_[k].addr;
  const uint32_t ours = host(), now = ms_ ? ms_ : ms_ - 1;
  if (theirs > ours) return false;
  if (theirs < ours) {
    for (int k = 0; k < count_; k++) {
      Member& m = member_[k];
      if (k == selfIdx_ || m.quit) continue;
      if (flags & (1 << (F_LOST + k))) m.gone = true;
      else if (m.gone) { m.gone = false; m.heardMs = m.backMs = now; }
    }
    gaveWay_++;
  }
  member_[from].backMs = now;
  return true;
}

// Member m heard on another session: still in the lobby, moving here, or gone.
void Party::hearAway(Member& m, const Frame& f) {
  const bool settling = ms_ - lockMs_ < DROP_MS;
  // Still in the lobby: it has not heard the lock yet (joined: a late frame). Not for long: one that won't take it (it
  // tapped in again after the lock) is gone like a silent one.
  if (!f.session && (f.flags & F_IN)) { if (!m.joined && settling) m.heardMs = ms_; return; }
  // In another lock just after this one: five in at once can lock twice, and it may be moving here (the bigger lock
  // wins). Not news yet: silent on this session for DROP_MS, it goes, as one that left (it may still come back).
  if (f.session && settling) { m.quit = true; return; }
  m.gone = m.quit = true;   // it left, or went with another party
}

void Party::hearMember(const Frame& f, size_t len, uint32_t from) {
  for (int i = 0; i < count_; i++) {
    Member& m = member_[i];
    if (m.addr != from || i == selfIdx_) continue;
    const bool ours = f.session == session_;
    if (ours && !keepPayload(m, f, len)) return;   // a gone one's too: a board that went dark still has its finish
    // gone for good, unless it went to another party that gave way to this one, or was lost and the split heals
    if (m.gone) {
      const bool apart = stray_ || (f.flags & F_STRAY);
      if (!ours || (!m.quit && (apart || !heal(f.flags, i)))) return;
    }
    if (ours) {
      m.gone = m.quit = false;
      m.joined = true; m.heardMs = ms_; m.ready = f.flags & F_READY;
      copyName(m.name, f.name); m.avatar = f.avatar;
      hearLost(f.flags, i);
    } else {
      hearAway(m, f);
    }
    return;
  }
}

int Party::ins(uint32_t* order) const {
  struct In { uint32_t addr, since; } in[NEAR + 1];
  int n = 0;
  if (in_) in[n++] = {self(), inSinceMs_};
  for (const Peer& p : near_)
    if (p.addr && p.in && !p.session && ms_ - p.heardMs <= DROP_MS) in[n++] = {p.addr, p.inSinceMs};
  for (int i = 1; i < n; i++)   // tap order, ties to the lower address
    for (int j = i; j > 0; j--) {
      const int32_t d = (int32_t)(in[j].since - in[j - 1].since);
      if (d > 0 || (d == 0 && in[j].addr > in[j - 1].addr)) break;
      const In t = in[j]; in[j] = in[j - 1]; in[j - 1] = t;
    }
  for (int i = 0; i < n; i++) order[i] = in[i].addr;
  return n;
}

static uint32_t lowest(const uint32_t* a, int n) {
  uint32_t low = a[0];
  for (int i = 1; i < n; i++) if (a[i] < low) low = a[i];
  return low;
}

// Who locks: the lowest address of the first MAX in by tap order. Boards that saw two taps in a different order can
// each name another, and nobody locks. Over for DROP_MS with no lock heard (a board that locked stops counting as in
// once its lobby frames are DROP_MS old): the lowest address of all in locks, in place of the last of its first MAX if
// it is not among them.
uint32_t Party::hostOf(uint32_t* order, int n, int m) const {
  const uint32_t host = lowest(order, m);
  if (host == self() || ms_ - overMs_ < DROP_MS || lowest(order, n) != self()) return host;
  bool listed = false;
  for (int i = 0; i < m; i++) listed = listed || order[i] == self();
  if (!listed) order[m - 1] = self();
  return self();
}

// The gather window, as this board sees it. Only the one that would host locks; the rest take its lock.
void Party::gather() {
  uint32_t order[NEAR + 1];
  const int n = open_ && in_ ? ins(order) : 0;
  if (n < 2) { gathering_ = false; ins_ = n; overMs_ = 0; return; }
  if (!gathering_) { gathering_ = true; endMs_ = ms_ + GATHER_MS; }
  else if (n > ins_ && os::before(endMs_, ms_ + JOIN_MS)) endMs_ = ms_ + JOIN_MS;   // at least JOIN_MS after a new one
  ins_ = n;
  if (n >= MAX) endMs_ = ms_;
  if (os::before(ms_, endMs_)) { overMs_ = 0; return; }
  if (!overMs_) overMs_ = ms_ ? ms_ : 1;
  const int m = n < MAX ? n : MAX;
  const uint32_t host = hostOf(order, n, m);
  if (host != self()) return;   // the host locks; until its lock is heard, the window stays over
  // The host's address and the moment, on its own clock: unique across locks and reboots (a counter restarts at 0).
  // shortcut: repeats only if a reboot re-locks at the same host ms; move to a hardware random number if one is seen.
  const uint32_t session = self() * 2654435761u + ms_;
  lock(order, m, session ? session : 1);
}

void Party::lock(const uint32_t* order, int n, uint32_t session) {
  session_ = session; count_ = n; selfIdx_ = -1; lockMs_ = ms_; stray_ = false;
  gathering_ = false; ins_ = 0; due_ = true;
  for (int i = 0; i < n; i++) {
    Member& m = member_[i];
    m = Member();
    m.addr = order[i]; m.heardMs = ms_;
    if (m.addr == self()) { selfIdx_ = i; m.joined = true; copyName(m.name, name_); m.avatar = avatar_; continue; }
    const Peer& p = *peer(m.addr);
    copyName(m.name, p.name); m.avatar = p.avatar;
  }
}

void Party::send() {
  Frame f;
  memset(&f, 0, HEAD);   // the payload's bytes past len never go out
  f.magic = MAGIC; f.version = VERSION; f.game = game_; f.avatar = avatar_;
  f.flags = (uint8_t)((in_ ? F_IN : 0) | (ready_ ? F_READY : 0) | (stray_ ? F_STRAY : 0));
  for (int i = 0; i < count_; i++) if (member_[i].gone && !member_[i].quit) f.flags |= (uint8_t)(1 << (F_LOST + i));
  f.session = session_;
  f.inFor = in_ ? ms_ - inSinceMs_ : 0;
  for (int i = 0; i < count_; i++) f.member[i] = member_[i].addr;
  copyName(f.name, name_);
  const size_t len = locked() ? len_ : 0;
  memcpy(f.payload, payload_, len);
  radio_->send(&f, HEAD + len, 0);
  sentMs_ = ms_; due_ = false;
}

void Party::drain() {
  Frame f;
  uint32_t from = 0;
  for (int n = 0; n < 32; n++) {   // a bounded drain: four boards at 20 Hz leave a few a frame
    const size_t len = radio_->recv(&f, sizeof f, &from);
    if (!len) return;
    const bool ours = len >= HEAD && f.magic == MAGIC && f.version == VERSION && f.game == game_;
    if (ours && from && from != self()) take(f, len, from, radio_->rssi());
  }
}

// Members silent DROP_MS are gone. Off the air that long itself (a dark screen, the radio let go), the others have
// lost this board, so it loses them all; its game stood still meanwhile, so it never heals back into the party: a
// stray, and the others never take it back.
void Party::dropSilent(bool stray) {
  if (stray) stray_ = true;
  for (int i = 0; i < count_; i++)
    if (i != selfIdx_ && (stray || ms_ - member_[i].heardMs > DROP_MS)) member_[i].gone = true;
}

void Party::tick(uint32_t ms) {
  ms_ = ms;
  if (ms - liveMs_ > DROP_MS && locked()) dropSilent(true);
  if (!radio_ || radio_->state() != lan::S_READY) return;
  liveMs_ = ms;
  drain();
  if (locked()) dropSilent(false);
  else gather();
  const uint32_t every = locked() ? SEND_MS : HERE_MS;
  if (due_ || ((locked() || open_) && ms - sentMs_ >= every)) send();
}

void Party::leave() {
  in_ = false; session_ = 0; count_ = 0; selfIdx_ = -1; stray_ = false; gathering_ = false; ins_ = 0; ready_ = false; len_ = 0;
  goodbye();
}

void Party::goodbye() {
  if (radio_ && radio_->state() == lan::S_READY) for (int i = 0; i < GOODBYES; i++) send();
}

int Party::hostIndex() const {
  for (int i = 0; i < count_; i++) if (member_[i].addr == host()) return i;
  return -1;
}

}  // namespace party
