#include "game.h"
#include "telemetry.h"

namespace dawn {
namespace {
using telemetry::P;
const char* role(Job job) { return job == STEER ? "steer" : job == SLUICE ? "water" : "none"; }
}  // namespace

// embark() runs only on the host, after the two sets of marks have merged.
void Game::startRiverStats() {
  if (!recording()) return;
  ++walk_.trips;
  voyage_ = {};
  voyage_.start = state_.marks.river + 1;
  voyage_.replay = state_.marks.rims & RIVER_RIM;
  voyage_.began = ms_;
}

void Game::riverAction(int seat, const River& before) {
  const River& r = state_.river;
  auto& v = voyage_;
  if (!v.start || !recording() || r.arrived()) return;
  if (!r.board) {
    if (!r.job[seat]) return;
    if (!v.first[0] && !v.first[1]) v.vote = ms_;
    if (!v.first[seat]) v.first[seat] = r.job[seat];
    v.conflict |= r.job[0] == r.job[1];
    return;
  }
  if (r.to == before.to && r.high == before.high) {
    ++v.stage.misses;
    return;
  }
  if (r.job[seat] == SLUICE) {
    ++v.stage.water;
    return;
  }
  ++v.stage.steer;
  if (r.board == 3 && r.at == 1) riverChannel();
}

void Game::riverChannel() {
  // At the split, the lower channel drops over a fall. The same upper channel can be tried repeatedly.
  const River& r = state_.river;
  auto& v = voyage_;
  const auto way = reach(r).pools[r.to].bed > reach(r).pools[r.at].bed ? RiverStats::LOWER : RiverStats::UPPER;
  if (v.way == way) return;
  telemetry::emit(svc_, "dawn_river_choice", {P("game", name()), P("lead", 1L), P("trip", walk_.trips),
    P("stage", 3L), P("choice", "channel"), P("result", way == RiverStats::UPPER ? "upper" : "lower"),
    P("changed", v.way != RiverStats::NONE), P("ms", ms_ - v.stage.began)});
  v.way = way;
}

void Game::riverJobs(bool agreed) {
  const auto& v = voyage_;
  if (!v.start || !recording()) return;
  telemetry::emit(svc_, "dawn_river_choice", {P("game", name()), P("lead", 1L), P("trip", walk_.trips),
    P("stage", 0L), P("choice", "jobs"), P("result", agreed ? "agreed" : "left"),
    P("first_host", role(v.first[0])), P("first_peer", role(v.first[1])), P("conflict", v.conflict),
    P("host_job", agreed ? role(state_.river.job[0]) : "none"),
    P("vote_ms", v.first[0] || v.first[1] ? long(ms_ - v.vote) : -1L), P("ms", ms_ - v.began)});
}

// Repeated bumps and circling back don't reset the gap. Radio waits don't count against the crew.
void Game::riverProgress() {
  if (!voyage_.start) return;
  auto& s = voyage_.stage;
  const uint32_t active = ms_ - s.began - s.link;
  s.gap = std::max(s.gap, active - s.last);
  if (state_.river.at > s.furthest) {
    s.furthest = state_.river.at;
    s.last = active;
  }
}

void Game::riverStage(const char* result) {
  if (!voyage_.start || !recording()) return;
  const auto& s = voyage_.stage;
  const River& r = state_.river;
  telemetry::emit(svc_, "dawn_river_stage", {P("game", name()), P("lead", 1L), P("trip", walk_.trips),
    P("stage", r.board), P("result", result), P("ms", ms_ - s.began), P("steer", s.steer), P("water", s.water),
    P("misses", s.misses), P("tries", r.tries), P("gap_ms", s.gap), P("link_ms", s.link)});
}

void Game::riverEnd(const char* result) {
  if (!voyage_.start || !recording()) return;
  const River& r = state_.river;
  if (!r.board) riverJobs(false);
  else if (!r.arrived()) {
    riverProgress();
    riverStage(result);
  }
  telemetry::emit(svc_, "dawn_river_end", {P("game", name()), P("lead", 1L), P("trip", walk_.trips),
    P("mode", tilted_ ? "tilt" : "tap"), P("stage", r.board), P("result", result), P("ms", ms_ - voyage_.began),
    P("start_stage", voyage_.start), P("replay", voyage_.replay), P("arrived", r.arrived())});
  voyage_ = {};
}
}  // namespace dawn
