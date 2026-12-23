#include "game.h"
#include <stdio.h>
#include <string.h>
#include "launcher_icon.h"
#include "telemetry.h"
#include "gfx565.h"

namespace dawn {
namespace {
// Both players must see the same moving targets and follow the same route.
constexpr uint8_t VERSION = 4;
constexpr uint8_t LOBBY = 0x30 | VERSION;
static_assert(VERSION < 16);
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
  radio_ = lan::radio();
  home_ = lost_ = false;
  ms_ = e.ms;
  teach_ = e.teach;
  save_ = {};
  dirty_ = urgent_ = false;
  for (int i = 0; e.saves && e.who && e.all && i < e.n; ++i) {
    if (e.all[i].id != e.who->id) continue;
    const SaveSlot& slot = e.saves[i];
    if (slot.len != sizeof(Save) || !os::save::mine(slot.data, slot.len, MAGIC, 1)) break;
    memcpy(&save_, slot.data, sizeof save_);
    if (!good(save_.book)) save_ = {};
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
  if (page_ == PLAY || page_ == WON) report();
  if (page_ != PICK && radio_) {
    party_.leave();
    radio_->stop();
  }
  show(PICK);
}

void Game::join(bool tilted) {
  if (!radio_) return;
  tilted_ = tilted;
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

bool Game::valid(const void* payload, uint16_t len) {
  if (len != sizeof(Frame)) return false;
  Frame f;
  memcpy(&f, payload, len);
  if (f.version != VERSION || f.phase > DAWN || !good(f.book) || f.cmd.motion > WAIT) return false;
  if (f.flies > 7 || f.notice > SPOTS + 2) return false;
  const World& w = world(f.book.zone);
  const int width = f.phase == FIELD ? w.width * TILE : 161;
  const int height = f.phase == FIELD ? w.height * TILE : START + 1;
  for (auto p : f.hero) {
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
    map_ = false;
    fresh_.shown(ms_);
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
    arrive(state_.book.zone, -1);
  }
  if (!state_.epoch) return;
  route();
  started_ = visit_ = ms_;
  maps_ = resets_ = stretched_ = 0;
  show(PLAY);
}

void Game::disconnect() {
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
  leave();
}

void Game::pair(const Input& in, uint32_t dt) {
  calibrate(in);
  party_.setReady(grip_.go());
  party_.tick(ms_);
  if (!party_.locked()) return;
  if (party_.count() != 2 || party_.left() != 2) {
    disconnect();
    return;
  }
  if (session_ != party_.session()) {
    session_ = party_.session();
    state_ = peer_ = {};
    state_.book = save_.book;
    input_ = {};
    map_ = false;
    request_ = 0;
  }
  const auto& other = party_.member(1 - party_.selfIndex());
  const bool playing = page_ == PLAY;
  const Book before = state_.book;
  const uint16_t epoch = state_.epoch;
  receive(other);
  if (page_ == PAIR) {
    if (grip_.go() && other.ready && peer_.version) start();
  } else {
    // If only the return path fails, keep sending the pause until a fresh snapshot arrives.
    if (ms_ - other.heardMs >= 240) input_.motion = WAIT;
    else {
      if (input_.motion == WAIT) input_.motion = STOP;
      if (epoch == state_.epoch) control(in, dt);
      if (!party_.selfIndex()) simulate(dt);
    }
  }
  if (page_ == PLAY) progress(playing ? before : state_.book, dt);
  send();
}

bool Game::atlas(const Input& in) {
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
  if (state_.phase != FIELD || !ui::clicked(in, MAP_X, MAP_Y, MAP_R)) return false;
  map_ = true;
  tale_ = false;
  input_.motion = STOP;
  ++maps_;
  fresh_.shown(ms_);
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
         (state_.phase == FIELD && beganOn(MAP_X, MAP_Y, MAP_R));
}

void Game::control(const Input& in, uint32_t dt) {
  if (atlas(in)) return;
  if (tilted_) input_.motion = STOP;
  if (buttonTouch(in)) return;
  if (!tilted_) {
    if (in.tap || (in.down && in.heldMs > 260)) {
      const Point view = camera();
      input_.x = in.x + view.x;
      input_.y = in.y + view.y;
      input_.motion = AIM;
      ++input_.tap;
      if (in.tap) party_.sendNow();
    }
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

void Game::report() {
  using telemetry::P;
  const Book& b = save_.book;
  telemetry::emit("dawn_visit", {P("game", name()), P("area", world(b.zone).name),
    P("mode", tilted_ ? "tilt" : "tap"), P("secs", (ms_ - visit_) / 1000),
    P("apart_ms", stretched_), P("maps", maps_), P("resets", resets_), P("finds", total(b)),
    P("bells", bells(b)), P("mail", count(b.letters)), P("awake", b.awake), P("drop", lost_ ? 1L : 0L)});
  visit_ = ms_;
  maps_ = resets_ = stretched_ = 0;
}

void Game::progress(const Book& before, uint32_t dt) {
  const Book& b = state_.book;
  if (distance(state_.hero[0].point(), state_.hero[1].point()) >= REACH - 2)
    stretched_ += std::min<uint32_t>(dt, 66);
  if (before.zone != b.zone) report();
  if (memcmp(&b, &save_.book, sizeof b)) {
    dirty_ = true;
    urgent_ |= before.zone != b.zone || bells(b) != bells(before) || b.awake != before.awake;
    save_.book = b;
    route();
    party_.sendNow();
  }
  if (state_.phase == DAWN) {
    if (teach_) teach_->done();
    telemetry::roundFinished({name(), 1, "won", (long)((ms_ - started_) / 1000), total(b), {}, false});
    show(WON);
  }
}

void Game::update(uint32_t, uint32_t ms, const Input& raw) {
  const uint32_t dt = ms - ms_;
  ms_ = ms;
  Input in = raw;
  fresh_.filter(in, ms);
  down_ = ui::pressingSign(in);
  back_.step(down_, ms);
  const bool signTap = ui::onSign(in);
  if (page_ == PLAY ? back_.progress() >= 1 : signTap) {
    if (page_ == PICK) home_ = true;
    else leave();
    return;
  }
  if (signTap && !map_) in.tap = false;
  if (page_ == PICK) {
    if (ui::clicked(in, TAP)) join(false);
    else if (ui::clicked(in, TILT)) join(true);
  } else if (page_ == WON) {
    if (party_.locked()) {
      party_.tick(ms);
      if (party_.left() < 2) disconnect();
    }
    if (ui::clicked(in, AGAIN)) leave();
  } else pair(in, dt);
}

const char* Game::screenName() const {
  static const char* const N[] = {"dawn_pick", "dawn_pair", "dawn_play", "dawn_won"};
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
