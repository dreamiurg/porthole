#include "game.h"
#include <stdio.h>
#include <string.h>
#include "launcher_icon.h"
#include "telemetry.h"
#include "gfx565.h"

namespace dawn {
namespace {
// Both players must see the same moving targets and follow the same route.
constexpr uint8_t VERSION = 9;
constexpr uint8_t LOBBY = party::game<party::Id::Dawn, VERSION>();

// Every release's save, with what it did not know yet left at none.
Save opened(const void* data, size_t len) {
  os::save::Head head;
  if (!os::save::mine(data, len, MAGIC, SAVE_VERSION, &head)) return {};
  constexpr size_t SIZES[] = {0, SAVE_V1_SIZE, SAVE_V2_SIZE, sizeof(Save)};
  if (head.version > SAVE_VERSION || len != SIZES[head.version]) return {};
  Save s;
  memcpy(&s, data, len - sizeof(uint32_t));  // fields are only ever added in front of the crc
  if (!good(s.book)) return {};
  if (!s.river.valid()) s.river = {};
  if (!s.marks.valid()) s.marks.river = 0;
  if (s.job > SLUICE) s.job = NO_JOB;
  return s;
}
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::show(Page page) {
  page_ = page;
  // Kickoff is automatic. Accept any new press, still swallow a held finger's lift.
  fresh_.shown(page == PLAY ? ms_ - ui::FreshGate::FRESH_MS : ms_);
  back_ = {};
  down_ = false;
}

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  radio_ = air_.of(svc_);
  home_ = lost_ = false;
  ms_ = e.ms;
  teach_ = e.teach;
  save_ = {};
  dirty_ = urgent_ = false;
  for (int i = 0; e.saves && e.who && e.all && i < e.n; ++i) {
    if (e.all[i].id != e.who->id) continue;
    const SaveSlot& slot = e.saves[i];
    save_ = opened(slot.data, slot.len);
  }
  show(PICK);
}

bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_;
  *len = sizeof save_;
  dirty_ = urgent_ = false;
  return true;
}

void Game::leave() {
  if (page_ == PAIR) pairing(false);
  if (page_ == PLAY) finish(stopReason());
  if (page_ != PICK && radio_) {
    party_.leave();
    radio_->stop();
  }
  show(PICK);
}

void Game::join(bool tilted) {
  if (!radio_) return;
  tilted_ = tilted;
  started_ = ms_;
  statsPeriod_ = svc_->personal_period();
  grip_.begin(tilted ? howto::TRAY : howto::TAP, false);
  filter_.reset();
  lost_ = false;
  session_ = 0;
  party_.begin(radio_, LOBBY);   // anonymous: keep the default empty name and avatar
  party_.setCheck(valid);
  radio_->start();
  party_.open(true);
  party_.tick(ms_);
  party_.tap();
  show(PAIR);
}

bool Game::Frame::validBun() const {
  if (bun.lure > 1 || bun.gate > 2 || bun.x >= 160 || bun.y >= 160) return false;
  if (phase < HONEY || phase > FREE) return true;
  return book.zone == BAKERY && (phase <= CHASE || bun.gate != 0);
}

bool Game::valid(const void* payload, uint16_t len) {
  if (len != sizeof(Frame)) return false;
  Frame f;
  memcpy(&f, payload, len);
  if (f.version != VERSION || f.phase > DAWN || !good(f.book) || f.cmd.motion > VOTE) return false;
  // Only a lobby book may have no home. A live view must keep its zone through combine().
  if (f.epoch && !(f.book.visited & (1u << f.book.zone))) return false;
  if (f.flies > 7 || f.notice > SPOTS + 2) return false;
  return f.validBun() && f.validTrial() && f.validPoses() && f.validRiver();
}

bool Game::Frame::validPoses() const {
  const World& w = world(book.zone);
  const int width = phase == FIELD ? w.width * TILE : 160;
  const int height = phase == FIELD ? w.height * TILE : phase < GROVE ? 160 : START + 1;
  for (auto p : hero) {
    if (p.done > STAGES || (unsigned)p.x >= (unsigned)width || (unsigned)p.y >= (unsigned)height) return false;
  }
  return true;
}

void Game::send() {
  state_.version = VERSION;
  ++state_.seq;
  state_.cmd = input_;
  if (party_.selfIndex()) state_.request = request_;
  party_.setPayload(&state_, sizeof state_);
}

void Game::receive(const party::Member& other) {
  if (other.len != sizeof(Frame)) return;
  Frame p;
  memcpy(&p, other.payload, sizeof p);
  if (peer_.version && (int16_t)(p.seq - peer_.seq) <= 0) return;
  peer_ = p;
  if (!party_.selfIndex() || !p.epoch) return;
  if (p.epoch != state_.epoch) {
    input_ = {};
    trips_ = map_ = false;
    settle((Phase)p.phase);
  }
  const uint16_t seq = state_.seq;
  state_ = p;
  state_.seq = seq;
  // Preserve a local stamp on reconnect even if the other side missed the last frame.
  combine(state_.book, save_.book);
}

void Game::calibrate(const Input& in) {
  if (tilted_ && grip_.go() && in.tap && page_ == PAIR) {
    grip_.begin(howto::TRAY, false);
    filter_.reset();
  }
  if (!grip_.go()) grip_.step({in.gx, in.gy, in.gz}, ms_, true);
}

void Game::start() {
  if (!party_.selfIndex()) {
    combine(state_.book, peer_.book);
    state_.log.merge(peer_.log);
    state_.marks.merge(peer_.marks);
    state_.book.quest = MORNING;  // what the opening card has just promised
    arrive(state_.book.zone, -1);
  }
  if (!state_.epoch) return;
  route();
  pairing(true);
  started_ = visit_ = ms_;
  maps_ = resets_ = stretched_ = 0;
  show(PLAY);
}

void Game::disconnect(uint32_t dt) {
  if (page_ == PLAY && party_.session() == session_ && party_.selfIndex() == 1) {
    // Party retains the last snapshot even when a goodbye arrives in the same radio drain.
    const Book before = state_.book;
    receive(party_.member(0));
    progress(before, 0);
  }
  if (page_ == WON) {
    party_.leave();
    radio_->stop();
    return;
  }
  lost_ = true;
  // A timeout skips sample(), even when one late frame spans the entire wait.
  if (voyage_.start && !strcmp(stopReason(), "timeout")) voyage_.stage.link += dt;
  leave();
}

// A new pal. Start from this board's own save.
void Game::meet() {
  session_ = party_.session();
  read_ = false;
  fresh_.shown(ms_);  // a tap from the waiting screen doesn't count as reading the card
  state_ = peer_ = {};
  state_.book = save_.book;
  state_.log = save_.river;
  state_.marks = save_.marks;
  input_ = {};
  trips_ = map_ = false;
  request_ = follow_ = 0;
}

void Game::pair(const Input& in, uint32_t dt) {
  if (page_ == PAIR && session_ && session_ == party_.session() && in.tap) read_ = true;
  calibrate(in);
  party_.setReady(read_ && grip_.go());
  party_.tick(ms_);
  if (!party_.locked()) return;
  if (party_.count() != 2 || party_.left() != 2) {
    disconnect(dt);
    return;
  }
  if (session_ != party_.session()) meet();
  together(in, dt, party_.member(1 - party_.selfIndex()));
}

void Game::together(const Input& in, uint32_t dt, const party::Member& other) {
  const bool playing = page_ == PLAY;
  const Book before = state_.book;
  const uint16_t epoch = state_.epoch;
  receive(other);
  if (page_ == PAIR) {
    if (read_ && grip_.go() && other.ready && peer_.version) start();
  } else step(in, dt, epoch, ms_ - other.heardMs);
  if (page_ == PLAY) progress(playing ? before : state_.book, dt);
  if (playing && page_ == PLAY && epoch == state_.epoch) sample(dt);
  if (page_ == PLAY) stepStats(dt);
  send();
}

void Game::step(const Input& in, uint32_t dt, uint16_t epoch, uint32_t age) {
  // If only the return path fails, keep sending the pause until a fresh snapshot arrives.
  if (age >= 240) input_.motion = WAIT;
  else {
    if (input_.motion == WAIT) input_.motion = STOP;
    if (epoch == state_.epoch) control(in, dt);
    if (!party_.selfIndex()) simulate(dt);
  }
}

bool Game::atlas(const Input& in) {
  if (trips_) { trips(in); return true; }
  if (map_) {
    if (ui::clicked(in, TALE)) { tale_ = !tale_; return true; }
    if (ui::clicked(in, NEXT)) {
      tale_ = false;
      if (party_.selfIndex()) ++request_;
      else state_.book.quest = (Quest)((state_.book.quest + 1) % QUESTS);
      party_.sendNow();
    } else if (in.tap) { map_ = false; back_ = {}; fresh_.shown(ms_); }
    return true;
  }
  if (state_.phase != FIELD) return false;
  if (ui::clicked(in, 160 - MAP_X, MAP_Y, MAP_R)) trips_ = true;
  else if (ui::clicked(in, MAP_X, MAP_Y, MAP_R)) {
    map_ = true;
    ++maps_;
  } else return false;
  tale_ = false;
  follow_ = 0;
  input_.motion = STOP;
  fresh_.shownAt(ms_, in.x, in.y);
  return true;
}

// Sliding off Back or Map cancels that press. Only a fresh touch can steer.
bool Game::buttonTouch(const Input& in) const {
  if (!in.down && !in.tap) return false;
  const auto beganOn = [&](int x, int y, int r) {
    const int dx = in.downX - x, dy = in.downY - y;
    return dx * dx + dy * dy <= r * r;
  };
  return beganOn(ui::SIGN_CX, ui::SIGN_CY, ui::SIGN_HIT_R) ||
         (state_.phase == FIELD && (beganOn(MAP_X, MAP_Y, MAP_R) || beganOn(160 - MAP_X, MAP_Y, MAP_R)));
}

void Game::head(const Input& in) {
  if (!pressed_) {
    // The star may hang beside the way it means. A tap on it goes that way, and it may drift from under a long press.
    const Star star = state_.phase == FIELD ? beacon() : Star{};
    // Over whoever waits, they count as well: tapping on the beavers has to bring you to the beavers.
    const int dx = abs(in.downX - star.x), dy = abs(in.downY - star.y - (star.over ? 14 : 0));
    const bool onStar = star.aim.x >= 0 && std::max(dx, dy) < (star.over ? 24 : 16);
    follow_ = onStar ? state_.epoch : 0;
  }
  pressed_ = !in.tap;
  if (following()) follow();
  else {
    const Point view = camera();
    input_.x = in.x + view.x;
    input_.y = in.y + view.y;
    input_.motion = AIM;
  }
  aimStats(in.tap);
  ++input_.tap;
  if (in.tap) party_.sendNow();
}

void Game::control(const Input& in, uint32_t dt) {
  pressed_ &= in.down || in.tap;
  follow();
  if (atlas(in)) return;
  if (ownTaps()) return questTouch(in);
  if (tilted_) input_.motion = STOP;
  if (buttonTouch(in)) return;
  if (!tilted_) {
    if (in.tap || (in.down && in.heldMs > 260)) head(in);
    return;
  }
  if (in.tap && grip_.go()) {
    grip_.begin(howto::TRAY, false);
    filter_.reset();
    ++resets_;
  } else if (grip_.go() && !in.down && steer::plausible({in.gx, in.gy, in.gz})) {
    filter_.add({in.gx, in.gy, in.gz}, dt);
    const Point tip = tilt::from(filter_.get(), grip_.neutral());
    input_ = {(int16_t)tip.x, (int16_t)tip.y, TIP, 0};
  }
}

// The host's board count goes back to zero when the house is home. The rims never go.
void Game::keepMarks() {
  Marks now = state_.marks;
  now.rims |= save_.marks.rims;
  const Job job = state_.phase == VOYAGE && state_.river.board ? state_.river.job[party_.selfIndex()] : save_.job;
  if (!memcmp(&now, &save_.marks, sizeof now) && job == save_.job) return;
  save_.marks = now;
  save_.job = job;
  route();  // a new gold rim sends the star somewhere else
  dirty_ = urgent_ = true;
}

void Game::progress(const Book& before, uint32_t dt) {
  const Book& b = state_.book;
  const auto previous = save_.river;
  save_.river.merge(state_.log);
  if (memcmp(&previous, &save_.river, sizeof previous)) dirty_ = urgent_ = true;
  keepMarks();
  if ((state_.phase == FIELD || state_.phase >= GROVE) &&
      distance(state_.hero[0].point(), state_.hero[1].point()) >= REACH - 2)
    stretched_ += std::min<uint32_t>(dt, 66);
  if (before.zone != b.zone) report();
  if (memcmp(&b, &save_.book, sizeof b)) {
    gains(before);
    dirty_ = true;
    urgent_ |= before.zone != b.zone || bells(b) != bells(before) || b.awake != before.awake;
    save_.book = b;
    route();
    party_.sendNow();
  }
  if (state_.phase == DAWN) {
    finish("won");
    if (teach_) teach_->done();
    show(WON);
  }
}

void Game::update(uint32_t, uint32_t ms, const Input& raw) {
  const uint32_t dt = ms - ms_;
  ms_ = ms;
  Input in = raw;
  fresh_.filter(in, ms);
  down_ = ui::pressingSign(in);
  back_.step(page_ == PLAY && down_, ms);   // elsewhere a tap leaves
  const bool signTap = ui::onSign(in);
  if (page_ == PLAY ? back_.progress() >= 1 : signTap) {
    if (page_ == PICK) home_ = true;
    else leave();
    return;
  }
  if (signTap && !map_ && !trips_) in.tap = false;
  if (page_ == PICK) {
    if (ui::clicked(in, TAP)) join(false);
    else if (ui::clicked(in, TILT)) join(true);
  } else if (page_ == WON) {
    if (party_.locked()) {
      party_.tick(ms);
      if (party_.left() < 2) disconnect(dt);
    }
    if (ui::clicked(in, AGAIN)) leave();
  } else pair(in, dt);
}

const char* Game::screenName() const {
  static const char* const N[] = {"dawn_pick", "dawn_pair", "dawn_play", "dawn_won"};
  if (page_ == PLAY && trips_) return "dawn_trips";
  if (page_ == PLAY && state_.phase == VOYAGE) return "dawn_river";
  if (page_ == PLAY && state_.phase == MINING) return "dawn_mine";
  if (page_ == PLAY && state_.phase >= HONEY && state_.phase <= REWARD) return tripName();
  if (page_ == PLAY && map_) {
    if (tale_) return "dawn_tale";
    return "dawn_map";
  }
  return N[page_];
}

void Game::debugPrint() {
  printf("screen=%s mode=%s seat=%d area=%s bells=%d finds=%d scroll=%d,%d hero=%d,%d %d,%d phase=%d lit=%d,%d\n", screenName(),
         tilted_ ? "tilt" : "tap", party_.selfIndex(), world(state_.book.zone).name,
         bells(state_.book), total(state_.book), (int)camera().x, (int)camera().y, state_.hero[0].x, state_.hero[0].y, state_.hero[1].x, state_.hero[1].y,
         state_.phase, state_.hero[0].done, state_.hero[1].done);
}
}  // namespace dawn
