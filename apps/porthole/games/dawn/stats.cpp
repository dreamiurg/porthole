#include "game.h"
#include "telemetry.h"

namespace dawn {
namespace {
using telemetry::P;
constexpr const char* GOAL[] = {"bells", "family", "lights", "gold", "mail"};
static_assert(sizeof GOAL / sizeof *GOAL == QUESTS);
constexpr uint32_t SUMMARY_MS = 120000;

}  // namespace

bool Game::recording() const {
  return statsPeriod_ && statsPeriod_ == svc_->personal_period();
}

const char* Game::stopReason() const {
  if (!lost_) return "leave";
  if (party_.count() != 2) return "split";
  return party_.member(1 - party_.selfIndex()).quit ? "peer_left" : "timeout";
}

void Game::pairing(bool ready) {
  voyage_ = {};
  if (!recording()) return;
  const char* mode = tilted_ ? "tilt" : "tap";
  if (!ready) {
    telemetry::emit(svc_, "dawn_pair", {P("game", name()), P("mode", mode), P("result", stopReason()), P("wait_ms", ms_ - started_)});
    return;
  }
  // Both boards start counting from the shared book. Importing a friend's save isn't play.
  const Book& b = state_.book;
  walk_ = {};
  walk_.finds = total(b);
  walk_.bells = bells(b);
  walk_.mail = count(b.letters);
  telemetry::emit(svc_, "dawn_pair", {P("game", name()), P("mode", mode), P("result", "ready"), P("wait_ms", ms_ - started_),
    P("lead", !party_.selfIndex()), P("area", world(b.zone).name), P("quest", GOAL[b.quest]), P("finds", walk_.finds),
    P("bells", walk_.bells), P("mail", walk_.mail), P("awake", b.awake), P("shared", walk_.finds - total(save_.book))});
}

void Game::aimStats(bool tap) {
  if (!recording() || state_.phase != FIELD) return;
  walk_.aimMs = ms_;
  if (!tap) return;  // holding to steer refreshes AIM every frame
  auto& a = walk_.area[state_.book.zone];
  ++a.taps;
  if (!clear(world(state_.book.zone), {(float)input_.x, (float)input_.y})) ++a.misses;
}

bool Game::stalled(uint32_t dt) {
  const Point here = state_.hero[party_.selfIndex()].point();
  const Point cmd = {(float)input_.x, (float)input_.y};
  // A tap target survives until the next command. Don't turn an old tap into minutes of struggling.
  const bool trying = input_.motion == AIM ? ms_ - walk_.aimMs < 2000 && distance(here, cmd) > 6 :
                      input_.motion == TIP && hypotf(cmd.x, cmd.y) > DEAD_ZONE;
  if (!trying || distance(here, walk_.anchor) > 2) {
    walk_.anchor = here;
    walk_.still = 0;
    return false;
  }
  walk_.still += dt;
  return walk_.still >= 600;
}

void Game::sample(uint32_t dt) {
  if (!recording()) return;
  const int area = state_.phase == GROVE ? ZONES : (int)state_.book.zone;
  Controls& a = walk_.area[area];
  const uint32_t elapsed = dt;
  dt = std::min<uint32_t>(dt, 66);
  if (input_.motion == WAIT || peer_.cmd.motion == WAIT) {
    if (voyage_.start) voyage_.stage.link += elapsed;
    a.link += dt;
    walk_.still = 0;
  } else if (map_ || trips_ || !grip_.go()) {
    walk_.still = 0;
    return;
  } else {
    a.play += dt;
    const auto* h = state_.hero;
    if (state_.phase == FIELD) {
      if (distance(h[0].point(), h[1].point()) >= REACH - 2) a.apart += dt;
      if (nearDoor() >= 0) a.door += dt;
      if (stalled(dt)) a.stuck += dt;
    } else if (h[0].done != h[1].done) a.door += dt;
  }
  // Repeated short visits share a bucket. Keep the flash log for a whole offline walk.
  if (a.play + a.link >= SUMMARY_MS) controls(area);
}

void Game::gains(const Book& before) {
  if (!recording()) return;
  const Book& b = state_.book;
  if (before.zone != b.zone) {
    ++walk_.visits;
    walk_.still = 0;
  }
  if (before.quest != b.quest) ++walk_.changes;
  const int gained = total(b) - total(before) + count(b.letters) - count(before.letters);
  if (gained <= 0) return;
  walk_.area[state_.phase == DAWN ? ZONES : (int)before.zone].gains += gained;
  if (walk_.first < 0) walk_.first = (ms_ - started_) / 1000;
}

void Game::controls(int area) {
  Controls& a = walk_.area[area];
  if (!a.play && !a.link && !a.taps && !a.gains) return;
  telemetry::emit(svc_, "dawn_controls", {P("game", name()), P("area", area == ZONES ? "Grove" : world((Zone)area).name),
    P("mode", tilted_ ? "tilt" : "tap"), P("lead", !party_.selfIndex()), P("play_ms", a.play),
    P("apart_ms", a.apart), P("gate_ms", a.door), P("stuck_ms", a.stuck), P("link_ms", a.link),
    P("taps", a.taps), P("misses", a.misses), P("gains", a.gains)});
  a = {};
}

void Game::report() {
  if (!recording()) return;
  const Book& b = save_.book;
  telemetry::emit(svc_, "dawn_visit", {P("game", name()), P("area", world(b.zone).name),
    P("mode", tilted_ ? "tilt" : "tap"), P("secs", (ms_ - visit_) / 1000),
    P("apart_ms", stretched_), P("maps", maps_), P("resets", resets_), P("finds", total(b)),
    P("bells", bells(b)), P("mail", count(b.letters)), P("awake", b.awake), P("drop", lost_ ? 1L : 0L)});
  visit_ = ms_;
  maps_ = resets_ = stretched_ = 0;
}

void Game::stepDone() {
  if (step_.number && recording())
    telemetry::emit(svc_, "dawn_step", {P("game", name()), P("mode", tilted_ ? "tilt" : "tap"), P("quest", step_.quest),
      P("step", step_.number), P("secs", step_.ms / 1000), P("tries", step_.tries), P("job", step_.job)});
  step_ = {};
}

// The board or the pile being played. A step ends when its last action lands, not when the party after it is over.
Game::Step Game::stepNow() const {
  const River& r = state_.river;
  const Mine& m = state_.mine;
  const int me = party_.selfIndex();
  if (state_.phase == VOYAGE && r.board && !r.arrived()) return {"river", r.job[me] == STEER ? "steer" : "water", r.board, r.tries};
  if (state_.phase == MINING && !m.card() && m.act != Mine::FREE) return {"mine", me == m.digger() ? "dig" : "prop", m.pile, m.tries};
  return {};
}

void Game::stepStats(uint32_t dt) {
  Step now = stepNow();
  if (now.number != step_.number) stepDone();
  if (!now.number) return;
  now.ms = step_.ms + std::min<uint32_t>(dt, 66);
  step_ = now;
}

void Game::finish(const char* result) {
  riverEnd(result);
  stepDone();
  if (!recording()) return;
  report();
  for (int i = 0; i <= ZONES; ++i) controls(i);
  const Book& b = save_.book;
  const long secs = (ms_ - started_) / 1000;
  if (state_.phase == DAWN) telemetry::roundFinished(svc_, {name(), 1, "won", secs, total(b), {}, false});
  telemetry::emit(svc_, "dawn_walk", {P("game", name()), P("mode", tilted_ ? "tilt" : "tap"), P("lead", !party_.selfIndex()),
    P("result", result), P("secs", secs), P("visits", walk_.visits), P("quest", GOAL[b.quest]),
    P("changes", walk_.changes), P("first_s", walk_.first), P("new_finds", total(b) - walk_.finds),
    P("new_bells", bells(b) - walk_.bells), P("new_mail", count(b.letters) - walk_.mail)});
}
}  // namespace dawn
