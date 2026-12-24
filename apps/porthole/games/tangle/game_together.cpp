// Tangle together (together.h, os/api/party.h): the Game's side of it. Each board moves its own trail and the host the
// bots; every other trail is a puppet placed where its board says. The host starts each round (its id and seed), and
// its scores are the match's truth; a guest follows it from round to round and to the Win page.
#include <string.h>
#include "game.h"

namespace tangle {
using together::Stage;
namespace {
bool has(uint8_t bits, int seat) { return (bits >> seat) & 1; }
}  // namespace

void Game::radioOn(const char* name) {
  party_.setMe(name, *name ? me_.avatar : 0);
  radio_->start(); on_ = true; callMs_ = ms_;
}
// Saying a board is here, with no name: the card's first second, and once a board was heard (it may be on its card too,
// listening) the title and the round before it.
bool Game::calling() const {
  return !together_ && ((screen_ == Screen::Card && ms_ - callMs_ < together::CALL_MS) || (screen_ != Screen::Lobby && met_));
}
bool Game::someoneNear(bool playing) const {   // playing: in a match, so not to be joined now
  const party::Peer* near[1];
  return on_ && party_.nearby(ms_, near, 1, playing);
}
const gfx::Sprite* Game::face(int avatar) const { return avatars_ && nAvatars_ > 0 ? &avatars_[avatar % nAvatars_] : nullptr; }

// Member i left, or is silent here too. The side of a healed split that gives way takes the other's word on who is
// gone, and can hold one so for a moment that this board never stopped hearing: no news (as Rally's).
bool Game::away(int i) const {
  const party::Member& m = party_.member(i);
  return m.gone && (m.quit || ms_ - m.heardMs >= party::DROP_MS);
}

// A friend to go back to the lobby for. Solo, any board near; together, one that is in there, and room for it.
bool Game::friendWaits() const {
  if (!together_) return someoneNear() || (screen_ == Screen::Title && someoneNear(true));   // the lobby says who plays
  int here = 0;
  for (int i = 0; i < party_.count(); i++) here += i == you_ || !away(i);
  const party::Peer* near[party::MAX];
  const int n = here < party::MAX ? party_.nearby(ms_, near, party::MAX) : 0;
  for (int i = 0; i < n; i++) if (near[i]->in) return true;   // not one saying goodbye, nor one with no name yet
  return false;
}

// TOGETHER on the title: the radio starts, and after LOOK_MS this board is in the party's lobby.
void Game::openLobby() {
  endTogether();
  radioOn(me_.name);
  go(Screen::Lobby);
  lookMs_ = ms_;
}

// The sign's arrow leaves the lobby for the title (the party hears this board is out, or that it left the lock).
void Game::updateLobby() {
  if (ui::onSign(in_)) { endTogether(); go(Screen::Title); return; }
  if (party_.state() != lan::S_READY) lookMs_ = ms_;   // LOOK_MS counts from when the radio listens
  if (!together_ && !party_.amIn() && ms_ - lookMs_ >= together::LOOK_MS) party_.tap();   // on this page is in
}

void Game::togetherTick() {
  if (!on_) return;
  if (party_.state() != lan::S_READY) callMs_ = ms_;   // the radio can wait seconds for another radio job
  party_.open((screen_ == Screen::Lobby && !together_) || calling());
  if (together_) fillWire();
  party_.tick(ms_);
  if (!together_ && screen_ != Screen::Lobby && someoneNear()) met_ = true;
  if (!together_ && party_.locked() && screen_ == Screen::Lobby) joinParty();
  if (!together_) return;
  hear();
  if (screen_ == Screen::Lobby && party_.amHost()) startMatch();   // the host starts it (or the next, if it went first)
}

// Locked: the party's slot is this board's seat; the host starts the first round.
void Game::joinParty() {
  together_ = true; you_ = party_.selfIndex();
  boards_ = (uint32_t)party_.count();
  roundId_ = 0; scored_ = false;
  memset(score_, 0, sizeof score_);
  rounds_ = matchMs_ = 0;
  memset(gen_, 0, sizeof gen_); memset(heard_, 0, sizeof heard_); memset(stage_, 0, sizeof stage_);
  again_ = rejoin_ = apart_ = waiting_ = false; goneSeen_ = 0; leftSeat_ = -1; gaveWay_ = party_.gaveWay();
  wire_ = {};
}

// Out of the lobby or the match, and the radio off: it listens only while one of them is open (battery).
void Game::endTogether() {
  if (party_.locked()) party_.leave();
  together_ = again_ = false; you_ = 0;
  if (!on_) return;
  party_.open(false);   // in the lobby: the goodbye goes out before the radio stops
  radio_->stop();
  on_ = false;
}

// The host's next round: a new id and seed, and a bot in every seat with no board (or whose board went).
void Game::hostRound() {
  roundId_ = (uint16_t)(roundId_ + 1);
  if (!roundId_) roundId_ = 1;   // 0 is no round yet
  bots_ = 0;
  for (int s = 0; s < MAX_PLAYERS; s++)
    if (s >= party_.count() || away(s)) bots_ = (uint8_t)(bots_ | 1 << s);
  roundSeed_ = seed_++;
  beginRound(roundSeed_);
  party_.sendNow();
}

// The round, the same on every board from the seed: this board moves its own trail (and, the host, the bots); every
// other is a puppet. A seat whose board is already gone is out at once. A guest whose own seat the host's round gives
// a bot (it was gone when the round began: back after a split, or one-way air) watches that bot play it.
void Game::beginRound(uint32_t seed) {
  if (log_.on) finishLog();   // a guest still in the last round when the host starts the next
  const int host = party_.hostIndex();
  bool human[MAX_PLAYERS];
  apart_ = has(bots_, you_) && host != you_;
  waiting_ = false;
  for (int s = 0; s < MAX_PLAYERS; s++) {
    const bool bot = has(bots_, s) && (s != you_ || apart_);
    author_[s] = (int8_t)(bot ? host : s);
    human[s] = !(bot && host == you_);
  }
  start(round_, seed, human);
  for (int s = 0; s < MAX_PLAYERS; s++) {
    round_.p[s].remote = author_[s] != you_;
    got_[s] = lead_[s] = 0; heardMs_[s] = ms_;
  }
  freshRound();
  for (int s = 0; s < MAX_PLAYERS; s++)
    if (author_[s] < 0 || away(author_[s])) putOut(round_, s, 0);
}

Stage Game::stageNow() const {
  switch (screen_) {
    case Screen::Count: return Stage::Count;
    case Screen::Play: return Stage::Play;
    case Screen::Over: return Stage::Over;
    case Screen::Win: return bringMs_ ? Stage::Lobby : again_ ? Stage::Again : Stage::Win;
    default: return Stage::Idle;
  }
}

void Game::packTrack(together::Track& t, int seat) const {
  const Player& p = round_.p[seat];
  const uint32_t airs = p.airMs / 20 > 63 ? 63 : p.airMs / 20;
  t.seat = (uint8_t)seat;
  t.flags = (uint8_t)((p.alive ? together::ALIVE : 0) | (p.hopped ? together::HOPPED : 0) | airs << together::AIR_SHIFT);
  t.outMs = p.outMs;
  const uint32_t n = round_.inked[seat];   // at least the start
  t.newest = (uint16_t)(n - 1 + lead_[seat]);
  for (uint32_t k = 0; k < (uint32_t)together::TAIL; k++)
    together::pack(t.pt[k], round_.ink[seat][(k < n ? n - 1 - k : 0) % INK_RING]);
}

// This board's word to the others: where the match is (the host's is the truth), and the trails it moves.
void Game::fillWire() {
  together::Wire& w = wire_;
  const uint8_t wasStage = w.stage;
  const uint16_t wasRound = w.roundId;
  w.magic = together::MAGIC; w.version = together::VERSION; w.seq++;
  w.stage = (uint8_t)stageNow(); w.roundId = roundId_; w.seed = roundSeed_; w.bots = bots_;
  memcpy(w.score, score_, sizeof w.score);
  w.tracks = 0;
  const bool live = roundId_ && (inRound() || screen_ == Screen::Over) && !waiting_;   // waiting: its trail is not the party's
  for (int k = 0; live && k < MAX_PLAYERS && w.tracks < together::TRACKS; k++) {
    const int s = (you_ + k) % MAX_PLAYERS;   // its own first
    if (author_[s] == you_) packTrack(w.track[w.tracks++], s);
  }
  if (w.stage != wasStage || w.roundId != wasRound) party_.sendNow();
  party_.setPayload(&w, sizeof w);
}

// The party's news since the last frame: each board's newest word (the party checked it is ours, whole), boards gone.
void Game::hear() {
  if (party_.gaveWay() != gaveWay_) {   // a split healed and this side gave way: the host's next word is the truth
    gaveWay_ = party_.gaveWay(); rejoin_ = true;
    memset(heard_, 0, sizeof heard_);
  }
  const int host = party_.hostIndex();
  for (int i = 0; i < party_.count(); i++) {
    if (i == you_) continue;
    const party::Member& m = party_.member(i);
    if (away(i)) { lost(i); continue; }
    goneSeen_ = (uint8_t)(goneSeen_ & ~(1 << i));   // back after a split: its next drop is news again
    if (m.gen == gen_[i] || m.len != sizeof(together::Wire)) continue;
    gen_[i] = m.gen;
    together::Wire w;
    memcpy(&w, m.payload, sizeof w);
    if (heard_[i] && (int16_t)(w.seq - seq_[i]) <= 0) continue;   // late, after a newer one: reordered air
    heard_[i] = true; seq_[i] = w.seq;
    together::held(w);
    stage_[i] = w.stage;
    if (i == host) followHost(w);
    if (w.roundId == roundId_ && roundId_) takeTracks(i, w);
  }
  quiet();
}

// The board that moved this bot is gone: the next host moves it from where it is, and on the others it stays a puppet.
// shortcut: a bot whose crash only some boards heard before that host went runs on here and not there, until the round
// ends; the word goes out every 50 ms, so it takes a host leaving within a frame or two of the crash.
void Game::takeBot(int s) {
  const int host = party_.hostIndex();
  if (host < 0) { putOut(round_, s, round_.ms); return; }
  author_[s] = (int8_t)host; heardMs_[s] = ms_;
  if (host != you_) return;
  lead_[s] = (uint16_t)(got_[s] + 1 - round_.inked[s]);   // points lost in the air were never counted here
  driveBot(round_, s);
}

// Member i is gone: its own trail stops here, out, its bots go to the next host, and every board says so (once).
void Game::lost(int i) {
  if (!has(goneSeen_, i)) { goneSeen_ = (uint8_t)(goneSeen_ | 1 << i); leftSeat_ = (int8_t)i; leftMs_ = ms_; }
  for (int s = 0; s < MAX_PLAYERS; s++)
    if (author_[s] == i && inRound()) { if (has(bots_, s)) takeBot(s); else putOut(round_, s, round_.ms); }
}

// A guest goes where the host is: a new round, the Win page; its score row is the host's.
// From the Win page only the host's next match (its AGAIN) moves a guest on.
void Game::followHost(const together::Wire& w) {
  const Stage s = (Stage)w.stage;
  const bool next = (s == Stage::Count || s == Stage::Play) && w.roundId != roundId_;
  if (party_.amHost()) return;
  if (rejoin_) { takeParty(w); return; }
  if (screen_ == Screen::Win && !next) return;
  if (s >= Stage::Win) { memcpy(score_, w.score, sizeof score_); scored_ = true; win(); return; }
  if (next) {
    if (screen_ == Screen::Win) rounds_ = matchMs_ = 0;   // a new match
    roundId_ = w.roundId; bots_ = w.bots; roundSeed_ = w.seed;
    memcpy(score_, w.score, sizeof score_);
    beginRound(w.seed);
    return;
  }
  // Before the host's Over its scores are the round's start, which this board holds already.
  if (w.roundId == roundId_ && (s == Stage::Over || !scored_)) { memcpy(score_, w.score, sizeof score_); scored_ = s == Stage::Over; }
}

// Back with the party after a split, this board drops what it played alone: the host's scores are the match's, its
// seats and its round the host's. A count whose seat the host gave a bot (dealt while this board was gone) it joins
// and watches; one it would play it could only start late, so that and a round under way it waits out on the
// standings (Over, "BACK NEXT ROUND"), as its own Win page does while the party plays on.
void Game::takeParty(const together::Wire& w) {
  const Stage s = (Stage)w.stage;
  rejoin_ = false;
  leftSeat_ = -1;   // whoever it said left is back
  memcpy(score_, w.score, sizeof score_);
  bots_ = w.bots;
  if (s >= Stage::Win) { roundId_ = w.roundId; scored_ = true; if (screen_ != Screen::Win) win(); return; }
  if (s == Stage::Count && w.roundId && has(w.bots, you_)) {
    roundId_ = w.roundId; roundSeed_ = w.seed;
    beginRound(w.seed);
    return;
  }
  roundId_ = w.roundId; scored_ = true;
  apart_ = false; waiting_ = true;
  if (screen_ != Screen::Over) go(Screen::Over);
}

// The trails member `from` moves, onto their puppets here (only the seats it moves this round).
void Game::takeTracks(int from, const together::Wire& w) {
  if (screen_ != Screen::Count && screen_ != Screen::Play) return;
  for (int k = 0; k < w.tracks; k++) {
    const together::Track& t = w.track[k];
    if (t.seat < MAX_PLAYERS && author_[t.seat] == from) feed(t.seat, t, (Stage)w.stage != Stage::Over);   // its own seat too while a bot plays it
  }
}

// The points newer than this puppet's newest; a gap of more than TAIL is bridged by a straight line (place). A trail
// from a board whose round is over is not news that it still moves: its round ended here once quiet() says so.
void Game::feed(int seat, const together::Track& t, bool moving) {
  Player& p = round_.p[seat];
  if (moving) heardMs_[seat] = ms_;
  const int16_t ahead = (int16_t)(t.newest - got_[seat]);
  if (ahead > 0) {
    for (int k = (ahead < together::TAIL ? ahead : together::TAIL) - 1; k >= 0; k--) {
      const Ink b = together::unpack(t.pt[k]);
      place(round_, seat, b.x, b.y, b.pen);
    }
    got_[seat] = t.newest;
  }
  const uint32_t air = (uint32_t)(t.flags >> together::AIR_SHIFT) * 20;
  p.hopped = t.flags & together::HOPPED;
  p.airMs = air < HOP_MS ? air : HOP_MS;
  if (!(t.flags & together::ALIVE)) putOut(round_, seat, t.outMs);
}

// A puppet nobody has spoken of for QUIET_MS (its board is in another round or done with this one, or its frames are
// lost) is out here, so no round waits on it. Done: a board that saw this puppet's rivals go out (one lost to it a
// moment, after a split) can end the round while they still run here.
void Game::quiet() {
  if (screen_ != Screen::Play) return;
  for (int s = 0; s < MAX_PLAYERS; s++)
    if (round_.p[s].remote && round_.p[s].alive && ms_ - heardMs_[s] > together::QUIET_MS + (has(bots_, s) ? together::TAKE_MS : 0)) putOut(round_, s, round_.ms);
}

// A seat a bot plays shows its colour; the one just left keeps its name for the note, and on Win every board here.
bool Game::named(int s, int left) const {
  return !has(bots_, s) || s == left || (screen_ == Screen::Win && !away(s));
}

// Together, what the pages say of the party: each seat's name, a board just gone, AGAIN wanted or waited for.
void Game::partyView(paint::View& v) const {
  if (leftSeat_ >= 0 && ms_ - leftMs_ < together::LEFT_MS) v.leftSeat = leftSeat_;
  for (int s = 0; s < party_.count(); s++) if (named(s, v.leftSeat)) v.name[s] = party_.member(s).name;
  v.apart = apart_ && inRound();
  v.waiting = waiting_ && screen_ == Screen::Over;
  if (screen_ != Screen::Win) return;
  if (again_ && !party_.amHost()) v.waitSeat = party_.hostIndex();
  for (int i = 0; i < party_.count() && v.againSeat < 0; i++)
    if (i != you_ && !away(i) && stage_[i] == (uint8_t)Stage::Again) v.againSeat = i;
}

// The lobby page: the boards on Tangle's lobby, nearest first, who is in, and the gather's seconds.
void Game::lobbyView(paint::View& v) const {
  const party::Peer* near[party::NEAR];
  const int n = party_.nearby(ms_, near, party::NEAR);
  v.lobby.me = face(me_.avatar);
  for (int i = 0; i < n && v.lobby.n < paint::LOBBY_ROWS; i++) {
    if (!near[i]->name[0]) continue;   // still on its how-to card or title
    int& k = v.lobby.n;
    v.lobby.name[k] = near[i]->name; v.lobby.face[k] = face(near[i]->avatar); v.lobby.in[k++] = near[i]->in;
  }
  v.lobby.goIn = (uint8_t)(party_.gathering() ? (party_.msLeft(ms_) + 999) / 1000 : 0);
  v.lobby.near = n > 0;
  if (!n && party_.nearby(ms_, near, 1, true)) v.lobby.busy = near[0]->name;
  v.lobby.ready = party_.state() == lan::S_READY;
}
}  // namespace tangle
