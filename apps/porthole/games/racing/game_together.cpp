// Rally's race together (together.h, os/api/party.h): the Game's side of it. The host (the lowest address
// still there and in time) starts each race on the first kid in's last track and runs the rivals; the others drive
// their own cars among the host's rivals. A race keeps a field of five: the kids and rivals to fill. Races together never touch Best times or
// the adaptive level: kids racing each other is not a time trial.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "palette.h"
#include "telemetry.h"
#include "ticks.h"

namespace racing {
using together::Stage;
namespace {
float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
struct Entry { bool finished; uint32_t finishMs; float dist; uint64_t tie; };
// Finished by time on the race clocks, others by progress; ties by address, the rivals after every kid.
bool ahead(const Entry& a, const Entry& b) {
  if (a.finished != b.finished) return a.finished;
  if (a.finished && a.finishMs != b.finishMs) return a.finishMs < b.finishMs;
  if (!a.finished && a.dist != b.dist) return a.dist > b.dist;
  return a.tie < b.tie;
}
int bit(int slot) { return 1 << slot; }
// Race a was started before race b: ids count up 1..63 and round (startAs), so half way round is before.
bool earlier(uint8_t a, uint8_t b) { return b && ((a >> 2) - (b >> 2) + 63) % 63 > 31; }
// Any board on the air can send anything: numbers that would not draw are held to the track (the grid starts behind 0).
float sane(float v, float lo, float hi) { return isfinite(v) ? (v < lo ? lo : v > hi ? hi : v) : 0; }
// A time kept where 0 means none: never 0, and never past `ms` (ms | 1 could be ms + 1, and ms - it would wrap).
uint32_t stamp(uint32_t ms) { return ms ? ms : ms - 1; }
void held(together::Wire& w, float far) {   // a frame from the air, held to a track `far` long
  w.dist = sane(w.dist, -far, far); w.x = sane(w.x, -2, 2); w.speed = sane(w.speed, 0, 2);
  w.track %= TRACKS;
  for (together::Bot& b : w.bot) {
    b.dist = sane(b.dist, -far, far); b.x = sane(b.x, -2, 2); b.vx = sane(b.vx, -4, 4); b.speed = sane(b.speed, 0, 2);
  }
}
}  // namespace

Stage Game::stageNow() const {
  if (!duo_) return Stage::Idle;
  switch (screen_) {
    case Screen::Calibrate: return gripDone_ ? Stage::Ready : Stage::Grip;
    case Screen::Race: case Screen::Pause: case Screen::Confirm: return Stage::Race;
    case Screen::Results: return late_ ? Stage::Late : Stage::Done;
    default: return Stage::Idle;
  }
}

void Game::fillWire() {
  together::Wire& w = wire_;
  const together::Wire was = w;
  w.magic = together::MAGIC; w.version = together::VERSION; w.seq++;
  w.stage = (uint8_t)stageNow();
  w.paused = screen_ == Screen::Pause || screen_ == Screen::Confirm;
  uint32_t& since = mates_[party_.selfIndex()].pausedMs;   // this board's own pause, timed as the others time it
  since = !w.paused ? 0 : since ? since : stamp(ms_);
  w.track = (uint8_t)track_; w.raceId = raceId_; w.racers = racers_;
  for (int t = 0; t < TRACKS; t++) w.level[t] = (int8_t)levelOn(t);
  w.raceLevel = race_.level;
  const Car& me = race_.car[PLAYER];
  w.dist = me.dist; w.x = me.x; w.speed = me.speed;
  memcpy(w.line, line_, sizeof w.line);
  for (int i = 1; i < CARS; i++) {
    w.hits[i - 1] = race_.struck[i];
    const Car& c = race_.car[i];
    // every board: the rivals as it shows them, so a new host's first frame carries them on (never zeros)
    w.bot[i - 1] = {c.dist, c.x, c.vx, c.speed, rivalLine_[i], (uint16_t)c.boostMs, (uint16_t)c.airMs, c.finished, {}};
  }
  if (w.stage != was.stage || w.paused != was.paused || w.raceId != was.raceId ||
      memcmp(w.line, was.line, sizeof w.line))
    party_.sendNow();
  party_.setPayload(&w, sizeof w);
}

// The radio is on on the cards and their menus (the garage, Times) and through a race together, and off from a solo
// race's ring page to its results: a solo kid's battery is not spent listening, and a trip to the garage
// does not restart ESP-NOW. start() and stop() only on a change.
void Game::air() {
  if (party_.state() != lan::S_READY) callMs_ = ms_;
  const bool solo = !duo_ && !listening() && (screen_ == Screen::Calibrate || screen_ == Screen::Race ||
                                              screen_ == Screen::Pause || screen_ == Screen::Confirm || screen_ == Screen::Results);
  const bool want = radio_ && !solo;
  if (want == airOn_) return;
  airOn_ = want;
  if (want) { radio_->start(); return; }
  party_.open(false);   // a kid in on the cards says goodbye first, as leave() does
  radio_->stop();
}

void Game::togetherTick(uint32_t dt) {
  air();
  if (party_.state() == lan::S_OFF) return;
  const bool wasIn = party_.amIn();
  party_.open((screen_ == Screen::Tracks || calling()) && !duo_);
  party_.setReady(duo_ && gripDone_);
  if (duo_) fillWire();
  if (raced_ && ms_ - slotMs_ >= party::SEND_MS) { slotMs_ = ms_; sendSlots_++; }   // what the others could send
  party_.tick(ms_);
  if (wasIn && !party_.amIn() && !party_.locked()) partyEvent("backed_out");
  if (!duo_) return;
  hear();
  showMates(dt);
  payTogether();
  if (host_ && raceId_ && race_.phase == Phase::Finished) driveRivals(dt);
}

// The host's rivals keep driving after its kid is home, while another kid is still out there.
void Game::driveRivals(uint32_t dt) {
  bool out = false;
  for (int i = 0; i < party_.count(); i++) {
    // inRace, not racing: the host's Again must not stop the others' rivals
    if (!inRace(i) || line_[i] || away(i)) continue;
    if (holdsAll(i)) return;   // everyone's race waits for a kid who paused
    out = true;
  }
  if (!out) return;
  stepMs_ += dt;
  while (stepMs_ >= STEP_MS) { stepMs_ -= STEP_MS; step(race_, Controls{}); }
  timeLines();
}

// A car over the line in the last steps, on the race clock: now, less the steps not yet run, less how long ago it
// crossed in the race (holds stop the race, not the clock, so a kid who paused longer than the others is timed so).
uint32_t Game::lineNow(int car) const {
  const int32_t at = (int32_t)(clockMs_ - goMs_) - (int32_t)stepMs_ - (int32_t)(race_.raceMs - race_.car[car].finishMs);
  return at > 0 ? (uint32_t)at : 1;   // 0 means not yet; a GO sooner than the countdown (a test's skip) is 1
}

void Game::timeLines() {
  if (!duo_ || !raceId_) return;   // after Again too: the host still times the rivals of a kid out there
  const int me = party_.selfIndex();
  if (race_.car[PLAYER].finished && !line_[me]) line_[me] = lineNow(PLAYER);
  // The rivals' come from the host; once it is in another race (Again without this kid), this board times its own.
  const int h = lowest(racers_);
  const bool mine = host_ || (h >= 0 && !inRace(h));
  for (int c = 1; mine && c < CARS; c++)
    if (race_.car[c].finished && !race_.car[c].out && !rivalLine_[c]) rivalLine_[c] = lineNow(c);
}

// Friends' cars on this screen: carried on at their speed, then a share of the gap to where their frames put them, at
// most FIX_M a frame. Late, lost or out-of-order frames make a car slow or hurry a little, never jump.
void Game::showMates(uint32_t dt) {
  for (int i = 0; i < party_.count(); i++) {
    Mate& t = mates_[i];
    if (!onRoad(i) || !t.showing) { t.showing = onRoad(i); t.shown = mateDist(i); continue; }   // shows up where it is
    if (t.w.paused || pausedBy_) continue;
    const float target = mateDist(i);
    t.shown += t.w.speed * V_MAX * (float)dt / 1000;
    t.shown += sane((target - t.shown) * together::BLEND, -together::FIX_M, together::FIX_M);
  }
}

// The ring page together: a full ring sets this kid's grip (ready), then everyone waits for the race to start.
void Game::gripTogether() {
  awaitStart();
  if (screen_ != Screen::Calibrate || gripDone_ || !card_.go()) return;
  neutral_ = card_.neutral();
  gripDone_ = true;
  awaitStart();
}

// A frame that came late, after a newer one (reordered air): skipped, or the friend's car and place would step back.
bool Game::stale(Mate& t, const party::Member& m) {
  together::Wire w;
  memcpy(&w, m.payload, sizeof w);
  if (!t.heard || (int16_t)(w.seq - t.w.seq) > 0) return false;
  t.gen = m.gen;
  return true;
}

// The party's news since the last frame: new payloads, kids gone, a new host.
void Game::hear() {
  for (int i = 0; i < party_.count(); i++) {
    if (i == party_.selfIndex()) continue;
    const party::Member& m = party_.member(i);
    Mate& t = mates_[i];
    if (m.gen != t.gen && !stale(t, m)) {   // whole and this version: the party checks it (setCheck)
      t.frames += m.gen - t.gen; t.gen = m.gen; t.heard = true;
      t.apart = t.heardMs && ms_ - t.heardMs > party::DROP_MS;
      t.heardMs = stamp(ms_);
      memcpy(&t.w, m.payload, sizeof t.w);
      if (!t.w.paused) t.pausedMs = 0;
      else if (!t.pausedMs) t.pausedMs = stamp(ms_);
      onMate(i);
    }
    if (!away(i)) t.said = false;   // back (it went to a party that gave way to this one): its next drop is news too
    else if (!t.said) { mateGone(i); if (!duo_) return; }
  }
  hostMoved();
  awaitAgain();
}

// A frame from member i: held to the track; the first kid in's track is this party's; this race, the host takes the
// kid's rocket hits and the others take the host's rivals.
void Game::onMate(int i) {
  together::Wire& w = mates_[i].w;
  held(w, (LAPS + 1) * (race_.track ? race_.track->length : 4000.0f));
  if (i == 0 && screen_ == Screen::Calibrate && !gripDone_) track_ = w.track;
  if (!inRace(i)) return;
  for (int j = 0; j < party::MAX; j++)   // finishes heard by anyone are passed on: every board ranks from the same times
    if (j != party_.selfIndex() && w.line[j] && !line_[j]) line_[j] = w.line[j];
  if (!raced_) return;   // back on the ring page: only who is home matters
  if (host_) takeHits(i);
  else if (i == lowest(racers_)) followRivals(w);
}

// The host: member i's rocket hits on the rivals. A kid unheard here for DROP_MS (a split) fired at its own board's
// rivals: those rockets are not news to these.
void Game::takeHits(int i) {
  const together::Wire& w = mates_[i].w;
  for (int c = 1; c < CARS; c++) {
    if (mates_[i].apart) applied_[i][c] = w.hits[c - 1];
    else for (; applied_[i][c] < w.hits[c - 1]; applied_[i][c]++) strike(race_, c);
  }
}

// The host's rivals on a guest: a share of the gap each frame, not a snap. After lost frames or a new host, a rival
// glides back in ~0.5 s; after a split healed, at most RIVAL_FIX_M a frame.
void Game::followRivals(const together::Wire& w) {
  for (int c = 1; c < CARS; c++) {
    const together::Bot& b = w.bot[c - 1];
    Car& car = race_.car[c];
    const float k = b.finished ? 1 : together::BLEND;   // one over the line is on it, off the road
    car.dist += sane((b.dist - car.dist) * k, -together::RIVAL_FIX_M, together::RIVAL_FIX_M); car.x += (b.x - car.x) * k;
    car.vx = b.vx; car.speed = b.speed;
    car.boostMs = b.boostMs; car.airMs = b.airMs; car.finished = b.finished;
    rivalLine_[c] = b.finished ? b.finishMs : 0;   // the host's word, the same on every board
  }
}

void Game::say(const char* fmt, const char* name) {
  snprintf(notice_, sizeof notice_, fmt, name);
  noticeMs_ = ms_ + together::NOTICE_MS;
}

// Member i left or went quiet. In a race the others race on (no winner if nobody is left who could finish); before it,
// the rest carry on, and a kid left alone goes back to the cards.
void Game::mateGone(int i) {
  Mate& t = mates_[i];
  t.said = true;
  const char* name = party_.member(i).name;
  const bool left = party_.member(i).quit;
  if (raced_ && !satOut()) {   // in a race, whoever goes, the race goes on (one left out is no news)
    if (!(racers_ & bit(i)) || line_[i]) return;
    drops_ = (uint8_t)(drops_ + 1);
    gone_ = true;
    say(left ? "%s left. Keep racing!" : "Lost %s, keep racing!", name);
    return;
  }
  if (here() > 1) { say("%s left", name); return; }
  endTogether();
  say(left ? "%s left the race" : "Race is off: lost %s", name);   // "the race": back on the cards, their face may be live over it
  go(Screen::Tracks);
  const ui::Box &a = paint::CARD[2], &b = paint::CARD[3];
  gate_.shownAlone(ms_, {a.x, a.y, b.x + b.w - a.x, a.h});   // two tracks sit where Results had Again and Tracks
}

// Member i left, or is silent here too. A split that heals can call one gone that this board never stopped hearing
// (the side that gives way takes the other's word): it is back within a few frames, so that is no news.
bool Game::away(int i) const {
  const party::Member& m = party_.member(i);
  return m.gone && (m.quit || ms_ - m.heardMs >= party::DROP_MS);
}

// The kids still here, this one too.
int Game::here() const {
  int n = 0;
  for (int i = 0; i < party_.count(); i++) n += !away(i);
  return n;
}

// The lowest address still there among these slots, -1 for none.
int Game::lowest(uint8_t slots) const {
  int at = -1;
  for (int i = 0; i < party_.count(); i++)
    if ((slots & bit(i)) && !away(i) && (at < 0 || party_.member(i).addr < party_.member(at).addr)) at = i;
  return at;
}

// What member i is doing, this board too.
Stage Game::stageOf(int i) const { return i == party_.selfIndex() ? stageNow() : (Stage)mates_[i].w.stage; }

// Member i can't start a race: it is late (Stage::Late), still in a race older than the newest, or paused for so long
// that nobody waits for it.
bool Game::sitsOut(int i) const {
  const bool me = i == party_.selfIndex();
  const Stage s = stageOf(i);
  if (s != Stage::Race) return s == Stage::Late;
  const uint32_t since = mates_[i].pausedMs;
  return earlier(me ? raceId_ : mates_[i].w.raceId, lastRace()) || (since && ms_ - since >= together::HOLD_ALL_MS);
}

// Who starts the next race: the lowest address of those who can.
int Game::starter() const {
  uint8_t can = 0;
  for (int i = 0; i < party_.count(); i++) if (!sitsOut(i)) can = (uint8_t)(can | bit(i));
  return lowest(can);
}

void Game::setHost(int slot) {
  hostAddr_ = slot < 0 ? 0 : party_.member(slot).addr;
  host_ = slot == party_.selfIndex();
}

// Who runs this race's rivals: its lowest address (before a first race, who will start it). When that one goes, the
// next carries them on from its copy (the race is a pure function of state and inputs) and takes each kid's rocket
// hits from here. A race under way never changes hands for a late kid: they are not in it.
void Game::hostMoved() {
  const uint32_t was = hostAddr_;
  const bool wasMe = host_;
  setHost(raceId_ ? lowest(racers_) : starter());
  if (hostAddr_ == was) return;
  if (was && raced_) hostMoved_ = 1;
  if (host_ && !wasMe)
    for (int m = 0; m < party::MAX; m++) for (int c = 1; c < CARS; c++) applied_[m][c] = mates_[m].w.hits[c - 1];
}

void Game::partyEvent(const char* outcome) {
  if (told_) return;
  told_ = true;
  long players = 1;
  if (party_.locked()) players = racers_ ? __builtin_popcount(racers_) : party_.count();
  telemetry::emit(svc_, "together_party", {telemetry::P("players", players), telemetry::P("wait_ms", (long)(ms_ - joinMs_)),
                                           telemetry::P("outcome", outcome)});
}

void Game::endTogether() {
  if ((duo_ || party_.amIn()) && !told_) partyEvent(raced_ ? "raced" : "backed_out");
  if (party_.locked()) party_.leave();
  notice_[0] = 0;   // who left belongs to the party we just left
  duo_ = host_ = raced_ = late_ = false; pausedBy_ = nullptr;
  racers_ = 0;
  wire_.stage = (uint8_t)Stage::Idle;
}

// In, and nobody left to wait for: they started without this kid (four were in first), or went.
void Game::friendsWent() {
  const party::Peer* busy[paint::MATES];
  bool started = false;
  for (int i = party_.nearby(ms_, busy, paint::MATES, true) - 1; i >= 0; i--) started = started || !strcmp(busy[i]->name, friend_);
  party_.tap();
  say(started ? "They started without you" : "Race is off: %s is out", friend_);
}

// Friends at an arcade, on the track cards: the faces of the boards near this one light up Race!; a tap says this kid
// is in (more taps change nothing), and everyone in when the party's few seconds are up goes to the ring page. While
// those run only the sign leaves: a card tapped then used to split the friends without a word (a playtest finding).
// True when it took the frame.
bool Game::tracksTogether() {
  if (party_.state() == lan::S_OFF) return false;
  if (party_.locked()) { joinParty(); return true; }
  const party::Peer* near[paint::MATES];
  const int n = party_.nearby(ms_, near, paint::MATES);
  if (!n && party_.amIn()) friendsWent();
  for (int i = 0; i < n; i++) if (!i || near[i]->in) memcpy(friend_, near[i]->name, sizeof friend_);
  if (n && ui::clicked(in_, paint::TOGETHER)) {
    if (party_.amIn()) return true;
    party_.tap();
    joinMs_ = ms_; told_ = false;
    if (news_) news_->seen("together");
    return true;
  }
  return party_.amIn() && party_.gathering() && !ui::onSign(in_);
}

// Locked: everyone in goes to the ring page on the first kid in's last track.
void Game::joinParty() {
  duo_ = true; raced_ = gone_ = late_ = false; pausedBy_ = nullptr;
  wasFirst_ = false; starsGot_ = 0; newBest_ = 0;   // the last race's: one left out sees Results with no race of its own
  track_ = save_.last;   // not one looked at in Times since, or a friend's from the last race
  setHost(party_.hostIndex());
  raceId_ = racers_ = 0; readyMs_ = dueMs_ = 0;
  for (Mate& m : mates_) m = {};
  go(Screen::Calibrate);
}

// Seconds until a kid not ready is left out (two or more ready, not everyone), 0 when nobody will be. On Results too:
// the others tapped Again.
uint8_t Game::readyIn() const {
  const bool waits = screen_ == Screen::Results || (screen_ == Screen::Calibrate && !raced_);
  if (!duo_ || !waits || !readyMs_) return 0;
  uint8_t here = 0;
  const uint8_t ready = readyNow(&here);
  if (ready == here || __builtin_popcount(ready) < 2) return 0;
  const uint32_t gone = ms_ - readyMs_;
  return (uint8_t)(gone >= together::READY_WAIT_MS ? 0 : (together::READY_WAIT_MS - gone + 999) / 1000);
}

// Who could race now (`here`: still in the party) and whose grip is set, as party slot bits.
uint8_t Game::readyNow(uint8_t* here) const {
  const int me = party_.selfIndex();
  uint8_t ready = 0;
  *here = 0;
  for (int i = 0; i < party_.count(); i++) {
    if (away(i)) continue;
    *here = (uint8_t)(*here | bit(i));
    const bool set = i == me ? gripDone_ : mates_[i].heard && (Stage)mates_[i].w.stage == Stage::Ready;
    if (set) ready = (uint8_t)(ready | bit(i));
  }
  return ready;
}

// The starter starts once every kid still here has set their grip, or with those who have once one has waited
// READY_WAIT_MS (not ready itself, it sits out, so the next one starts it). The others start its race as soon as they
// hear it.
void Game::awaitStart() {
  const int me = party_.selfIndex();
  uint8_t here = 0;
  const uint8_t ready = readyNow(&here);
  const bool waited = waitOver(ready);
  if (overdue(ready == here || waited)) { leftOut("no_start", "Race is off"); return; }
  if (missedRace(me)) { sitOut(); return; }
  if (followStarter(me) || starter() != me) return;
  if ((ready == here && __builtin_popcount(here) >= 2) || (waited && (ready & bit(me)))) { racers_ = ready; startJointRace(-1); }
  else if (waited) sitOut();
}

// Not ready in time: the others race on. This kid waits on Results, in the party, for the next one. Before its first
// race here it counts as having run the race before theirs, so that only theirs is missed and Again opens after it.
void Game::sitOut() {
  if (!raceId_) {
    partyEvent("not_ready");
    const int theirs = lastRace() ? lastRace() >> 2 : 1;   // not started yet: it will be 1
    raceId_ = (uint8_t)(((theirs + 61) % 63 + 1) << 2 | party_.selfIndex());
    racers_ = 0;
    memset(line_, 0, sizeof line_); memset(rivalLine_, 0, sizeof rivalLine_);
  }
  raced_ = late_ = true; dueMs_ = 0;
  go(Screen::Results);
}

// A kid's grip has been set for READY_WAIT_MS, and two are ready: they race without the others.
bool Game::waitOver(uint8_t ready) const {
  return readyMs_ && ms_ - readyMs_ >= together::READY_WAIT_MS && __builtin_popcount(ready) >= 2;
}

// That wait runs on every page, so that every board counts the same seconds: a kid still on Results after the others
// tapped Again sees "Starting in N". Over, they race without this kid; one who should have started them says it is late,
// so that the next one does. While the starter still drives the last race nobody's seconds run.
void Game::awaitAgain() {
  uint8_t here = 0;
  const uint8_t ready = readyNow(&here);
  const int s = starter(), me = party_.selfIndex();
  if (!ready || (s >= 0 && stageOf(s) == Stage::Race)) readyMs_ = 0;
  else if (!readyMs_) readyMs_ = stamp(ms_);
  if (s == me && screen_ == Screen::Results && waitOver(ready)) late_ = true;
}

// A race was due (everyone ready, or two and the wait over) and none came: nobody waits on this page for good.
bool Game::overdue(bool due) {
  if (!due) dueMs_ = 0;
  else if (!dueMs_) dueMs_ = stamp(ms_);
  return dueMs_ && ms_ - dueMs_ >= together::START_BY_MS;
}

// A guest starts the race it hears as soon as it hears a new one with this kid in it.
bool Game::followStarter(int me) {
  uint8_t on = 0;
  for (int i = 0; i < party_.count(); i++) {
    const together::Wire& w = mates_[i].w;
    if (i != me && mates_[i].heard && (Stage)w.stage == Stage::Race && w.raceId != raceId_ && (w.racers & bit(me)) &&
        !earlier(w.raceId, raceId_)) on = (uint8_t)(on | bit(i));
  }
  const int from = lowest(on);
  if (from >= 0) startJointRace(from);
  return from >= 0;
}

// The newest race anyone here has run: a new host that sat some out counts on from it.
uint8_t Game::lastRace() const {
  uint8_t last = raceId_;
  for (int i = 0; i < party_.count(); i++)
    if (mates_[i].heard && (!last || earlier(last, mates_[i].w.raceId))) last = mates_[i].w.raceId;
  return last;
}

// A mate races a race this board never started: one without this kid (it was off the air or not ready when it began),
// or one this board would run now, its host gone while this board was away. The others have lost this kid; it is left
// out, never waits on the ring page for good, and never starts late. A guest still starts a race with it in that is
// under way (followStarter). A mate in an older race than this board's last one missed that, not this kid. A mate on
// the Results of a newer one can still tap Again, so it counts only for a kid who raced none here (asleep since the ring page).
bool Game::missedRace(int me) const {
  for (int i = 0; i < party_.count(); i++) {
    const together::Wire& w = mates_[i].w;
    const Stage s = (Stage)w.stage;
    if (i == me || !mates_[i].heard || away(i) || w.raceId == raceId_ || earlier(w.raceId, raceId_)) continue;
    if ((s == Stage::Done || s == Stage::Late) && !raceId_ && w.racers) return true;   // no racers: it sat out too
    if (s == Stage::Race && (!(w.racers & bit(me)) || lowest(w.racers) == me)) return true;
  }
  return false;
}

// On Results: the others race again without this kid, who can join the one after.
bool Game::missed() const { return duo_ && missedRace(party_.selfIndex()); }

// Not ready in time (the others race on), or no race came: this kid is back on the cards, free to join the next party.
void Game::leftOut(const char* outcome, const char* why) {
  partyEvent(outcome);
  endTogether();
  say(why, "");
  go(Screen::Tracks);
}

// The same race on every board, this one's (from -1) or member `from`'s: the host's track, seed and level (the weakest
// kid's, so the rivals suit everyone).
void Game::startAs(int from) {
  const int me = party_.selfIndex();
  if (from < 0) {
    // The host's slot in the low bits: two hosts that never heard each other (one board dark) never share an id.
    static_assert(party::MAX <= 4, "the slot fits two bits");
    raceId_ = (uint8_t)(((lastRace() >> 2) % 63 + 1) << 2 | me);
    wire_.seed = seed_ + ++runs_;
    int level = levelOn(track_);
    for (int i = 0; i < party_.count(); i++)
      if (i != me && (racers_ & bit(i)) && mates_[i].w.level[track_] < level) level = mates_[i].w.level[track_];
    start(race_, TRACK[track_], wire_.seed, level);
    return;
  }
  const together::Wire* h = &mates_[from].w;
  raceId_ = h->raceId; racers_ = h->racers; track_ = h->track % TRACKS; wire_.seed = h->seed;
  start(race_, TRACK[track_], h->seed, h->raceLevel);
}

// This kid's place on the grid among the kids: the weakest first (ties: who joined first).
int Game::gridSlot(int me) const {
  auto levelOf = [&](int i) { return i == me ? levelOn(track_) : mates_[i].w.level[track_]; };
  int k = 0;
  for (int i = 0; i < party_.count(); i++)
    if (i != me && (racers_ & bit(i)) && (levelOf(i) < levelOf(me) || (levelOf(i) == levelOf(me) && i < me))) k++;
  return k;
}

// Five cars: the kids, rivals to fill. The kids start at the back, half a slot apart.
void Game::startJointRace(int from) {
  const int me = party_.selfIndex();
  startAs(from);
  setHost(lowest(racers_));
  field(race_, together::rivalsFor(__builtin_popcount(racers_)));
  race_.keepField = true;
  const int k = gridSlot(me);
  Car& car = race_.car[PLAYER];
  car.dist = -(float)(CARS * GRID_SPACING) + GRID_SPACING / 2.0f - k * GRID_SPACING / 2.0f;
  car.x = k % 2 ? -0.35f : 0.35f;
  memset(applied_, 0, sizeof applied_);
  memset(line_, 0, sizeof line_); memset(rivalLine_, 0, sizeof rivalLine_);
  goMs_ = clockMs_ + COUNTDOWN_MS;
  for (int i = 0; i < party_.count(); i++) {
    mates_[i].frames = 0;
    if (i != me && !(racers_ & bit(i)) && !away(i)) say("%s is not ready", party_.member(i).name);
  }
  pausesLeft_ = together::PAUSES; raced_ = true; gone_ = false; finishedWith_ = false; pausedBy_ = nullptr; starsGot_ = 0;
  drops_ = hostMoved_ = 0; readyMs_ = dueMs_ = 0; slotMs_ = ms_; sendSlots_ = 0;
  partyEvent("raced");
  fresh();
}

bool Game::inRace(int i) const {
  return i != party_.selfIndex() && (racers_ & bit(i)) && mates_[i].heard && mates_[i].w.raceId == raceId_;
}
bool Game::racing(int i) const { return raced_ && inRace(i); }
bool Game::onRoad(int i) const { return racing(i) && !line_[i] && !away(i); }
bool Game::counted(int i) const {
  return i != party_.selfIndex() && (racers_ & bit(i)) && (line_[i] || (racing(i) && !away(i)));
}

void Game::jointFinish() {
  countFinish();   // a rank counts every finish, together too
  payTogether();
}

// Stars are for a race finished together: a mate counted when this kid finished, or one whose finish is heard later.
void Game::payTogether() {
  if (finishedWith_ || !recorded_ || !raced_) return;
  for (int i = 0; i < party_.count(); i++) finishedWith_ = finishedWith_ || counted(i);
  if (finishedWith_) starsGot_ = (uint8_t)purse::payFinish(book_, wallet_, pay_, now_, true);
}

// round_finished's own fields for a race together: who raced, who dropped, whether the rivals changed hands, and the
// share of the others' frames lost.
void Game::raceTelemetry(telemetry::Prop* p) const {
  long want = 0, got = 0;
  for (int i = 0; i < party_.count(); i++) {
    if (i == party_.selfIndex() || !(racers_ & bit(i))) continue;
    want += (long)sendSlots_;   // a frame each SEND_MS, at most one a game frame, as Party::tick sends
    got += (long)mates_[i].frames;
  }
  const long lost = want > 0 && got < want ? (want - got) * 100 / want : 0;
  p[0] = telemetry::P("players", (long)__builtin_popcount(racers_));
  p[1] = telemetry::P("drops", (long)drops_);
  p[2] = telemetry::P("host_moved", (long)hostMoved_);
  p[3] = telemetry::P("lost_pct", lost);
}

bool Game::peerHold() {
  for (int i = 0; duo_ && i < party_.count(); i++)
    if (holdsAll(i)) {
      pausedBy_ = party_.member(i).name; pausedEnd_ = mates_[i].pausedMs + together::HOLD_ALL_MS; boost_ = rocket_ = false;
      return true;
    }
  if (pausedBy_) { pausedBy_ = nullptr; resumeMs_ = RESUME_MS; }   // they're back: a Ready beat for everyone
  return false;
}

// Member i paused, and everyone waits for it, for HOLD_ALL_MS at most (one kid on a menu can't stop the race).
bool Game::holdsAll(int i) const {
  const Mate& t = mates_[i];
  return inRace(i) && !away(i) && t.w.paused && ms_ - t.pausedMs < together::HOLD_ALL_MS;
}

// Where member i is now: carried on its last speed for GUESS_MS after its last frame, then frozen in place.
// Where a friend's car is for this board's live place: where it is drawn while it is on the road, so the place and
// the picture never disagree.
float Game::liveDist(int i) const { return mates_[i].showing ? mates_[i].shown : mateDist(i); }

float Game::mateDist(int i) const {
  const together::Wire& w = mates_[i].w;
  if (line_[i] || w.paused || away(i)) return w.dist;
  const uint32_t age = ms_ - party_.member(i).heardMs;
  return w.dist + w.speed * V_MAX * (float)(age < together::GUESS_MS ? age : together::GUESS_MS) / 1000;
}

// The tailwind: for any kid behind the leading kid still racing.
float Game::windTop() const {
  if (!duo_ || !raced_) return 1;
  bool any = false;
  float lead = 0;
  for (int i = 0; i < party_.count(); i++) {
    if (!onRoad(i)) continue;
    const float d = mateDist(i);
    if (!any || d > lead) lead = d;
    any = true;
  }
  if (!any) return 1;
  const float behind = (lead - race_.car[PLAYER].dist) / V_MAX;   // seconds
  using namespace together;
  return 1 + TAILWIND * clamp01((behind - WIND_FROM_S) / (WIND_FULL_S - WIND_FROM_S));
}

// `who`'s place, 1..5, among the kids and the rivals: once finished, from the same times on every board (together.h
// Wire::line); 0 for a kid who went before finishing.
uint8_t Game::placeOf(int who) const {
  const int me = party_.selfIndex();
  Entry e[party::MAX + CARS];
  int n = 0, at = -1;
  for (int i = 0; i < party_.count(); i++) {
    if (i != me && !counted(i)) continue;
    if (i == who) at = n;
    e[n++] = {line_[i] != 0, line_[i], i == me ? race_.car[PLAYER].dist : liveDist(i), party_.member(i).addr};
  }
  for (int c = 1; c < CARS; c++) {
    if (race_.car[c].out) continue;
    if (who == party::MAX + c) at = n;
    e[n++] = {rivalLine_[c] != 0, rivalLine_[c], race_.car[c].dist, (1ull << 32) + (uint64_t)c};
  }
  if (at < 0) return 0;
  int p = 1;
  for (int i = 0; i < n; i++) p += i != at && ahead(e[i], e[at]);
  return (uint8_t)p;
}

const pic::Pic* Game::face(int slot, int avatar) {
  if (!avatars_ || nAvatars_ <= 0) return nullptr;
  const gfx::Sprite& s = avatars_[avatar % nAvatars_];
  if (s.w * s.h > 20 * 20) return nullptr;
  if (faceOf_[slot] == avatar + 1) return &faces_[slot];   // decoded already: avatars never change mid-visit
  faceOf_[slot] = (int16_t)(avatar + 1);
  static uint16_t pal[C_COUNT + 1];   // the avatars' palette, one up: 0 is transparent
  for (int i = 0; i < C_COUNT; i++) pal[i + 1] = rgb888_to_565(PALETTE_RGB[i]);
  for (int i = 0; i < s.w * s.h; i++) facePx_[slot][i] = s.px[i] == C_T ? pic::CLEAR : (uint8_t)(s.px[i] % C_COUNT + 1);
  faces_[slot] = {s.w, s.h, facePx_[slot], pal};
  return &faces_[slot];
}

// The track cards: the boards near, nearest first, and whether each kid tapped Race!.
void Game::nearView(paint::Duo& d) {
  const party::Peer* near[paint::MATES];
  d.mates = party_.nearby(ms_, near, paint::MATES);
  if (!d.mates) {   // nobody to race with now: the boards near that are in a race together, or on its Results
    const int n = party_.nearby(ms_, near, paint::MATES, true);
    for (int i = 0; i < n; i++) {
      const Stage s = (Stage)near[i]->state[offsetof(together::Wire, stage)];
      if (s == Stage::Idle) continue;
      near[d.mates++] = near[i];
      d.racing = d.racing || (s != Stage::Done && s != Stage::Late);
    }
    d.away = d.mates;
  }
  for (int k = 0; k < d.mates; k++) {
    paint::Mate& m = d.mate[k];
    m.face = face(k, near[k]->avatar); m.name = near[k]->name; m.in = !d.away && near[k]->in;
  }
  d.ready = party_.amIn();
  d.goIn = (uint8_t)(party_.gathering() ? (party_.msLeft(ms_) + 999) / 1000 : 0);
  d.isNew = news_ && news_->isNew("together");
}

// Member i as the pages show it.
void Game::mateView(int i, paint::Mate& m, paint::Duo& d) {
  const party::Member& pm = party_.member(i);
  const together::Wire& w = mates_[i].w;
  const bool on = racing(i);
  m.face = face(i, pm.avatar); m.name = pm.name; m.gone = away(i);
  m.in = raced_ ? (racers_ & bit(i)) != 0 : !m.gone;
  m.ready = mates_[i].heard && (Stage)w.stage == Stage::Ready;
  m.onRoad = onRoad(i) && mates_[i].showing;   // from the next frame on: where it is, not where it was
  m.dist = on ? mates_[i].shown : 0; m.x = w.x;
  m.paused = on && w.paused;
  m.finished = raced_ && line_[i]; m.finishMs = line_[i];
  m.place = placeOf(i);
  const Stage s = (Stage)w.stage;
  if (screen_ == Screen::Results && !m.gone && (s == Stage::Grip || s == Stage::Ready)) d.again = pm.name;
}

// The party: the others in join order.
void Game::raceView(paint::Duo& d) {
  const int me = party_.selfIndex();
  bool any = false;
  for (int i = 0; i < party_.count() && d.mates < paint::MATES; i++) {
    any = any || counted(i);
    if (i != me) mateView(i, d.mate[d.mates++], d);
  }
  if (!away(0)) d.picker = me ? d.mate[0].face : d.face;   // slot 0: the first kid in
  d.soloEnd = raced_ && !any && !finishedWith_;   // the others went later: this kid still finished a race
  d.place = raced_ ? placeOf(me) : 0;
  d.lineMs = line_[me];
  rivalsAhead(d);
}

// The rivals home before every kid, so Results starts at 1st: a rival's win is named.
void Game::rivalsAhead(paint::Duo& d) const {
  uint8_t first = party::MAX + CARS;   // the best place a kid home holds
  for (int i = 0; i < party_.count(); i++) {
    const uint8_t p = line_[i] ? placeOf(i) : 0;
    if (p && p < first) first = p;
  }
  for (int c = 1; c < CARS; c++) {
    const uint8_t p = rivalLine_[c] ? placeOf(party::MAX + c) : 0;
    if (p && p < first) d.rival[d.rivals++] = {p, race_.car[c].paint, rivalLine_[c]};
  }
}

void Game::duoView(paint::Duo& d) {
  d.on = duo_; d.radio = party_.state() != lan::S_OFF; d.host = host_;
  d.waiting = gripDone_; d.missed = screen_ == Screen::Results && missed(); d.satOut = satOut();
  d.readyIn = readyIn();
  d.face = face(party::MAX, avatar_);
  d.gone = gone_; d.alone = duo_ && here() <= 1; d.holdOff = duo_ && raced_ && !pausesLeft_;
  d.wind = clamp01((race_.car[PLAYER].top - 1) / together::TAILWIND);
  d.paused = pausedBy_;
  d.pauseIn = (uint8_t)(pausedBy_ && os::before(ms_, pausedEnd_) ? (pausedEnd_ - ms_ + 999) / 1000 : 0);
  d.races = pay_.joint; d.stars = starsGot_;
  if (duo_) raceView(d);
  else if (screen_ == Screen::Tracks && party_.state() != lan::S_OFF) nearView(d);
}
}  // namespace racing
