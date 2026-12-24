// One More Night. Scene, goal, mode and via are fixed game codes, never player text.
// View strings must stay valid until the next transition. Show only meaningful changes, not redraws.
#pragma once
#include <stdint.h>
#include <array>
#include "telemetry.h"

namespace island {
struct View { const char* scene; const char* goal; const char* mode; unsigned marks; };
enum class Action : uint8_t { Miss, Hint, Turn, Swap, Spin, Retry, Inspect, Paint, Cancel, Reveal };

class TripStats {
 public:
  void open(const pt_services* svc, uint32_t run, uint32_t ms, const View& first) {
    *this = {};
    if (!svc || !run || run > INT32_MAX) return;
    svc_ = svc;
    period_ = svc->personal_period();
    run_ = run;
    since_ = ms;
    view_ = first;
    show(ms, first, "open");
  }
  void note(Action a) {
    const unsigned i = (unsigned)a;
    if (active() && i < counts_.size() && counts_[i] < UINT16_MAX) counts_[i]++;
  }
  void show(uint32_t ms, const View& next, const char* via) {
    if (!active()) return;
    visit(ms, next.scene, via, next.marks);
    view_ = next;
  }
  // Called during play. A long puzzle keeps its work so far, with no events while quiet.
  void checkpoint(uint32_t ms) {
    if (active() && ms - since_ >= 30000 && anyFrom(Action::Miss)) visit(ms, view_.scene, "stay", view_.marks);
  }
  void close(uint32_t ms, const char* exit) {
    if (active()) visit(ms, "exit", exit, view_.marks);
    run_ = 0;
  }

 private:
  bool active() {
    // A trip that saw stats off or anonymous stays silent until the next open.
    if (!run_) return false;
    if (!period_ || svc_->personal_period() != period_) run_ = 0;
    return run_ != 0;
  }
  bool anyFrom(Action first) const {
    for (unsigned i = (unsigned)first; i < counts_.size(); i++) if (counts_[i]) return true;
    return false;
  }
  long count(Action a) const { return counts_[(unsigned)a]; }
  void visit(uint32_t ms, const char* to, const char* via, unsigned marks) {
    using telemetry::P;
    if (marks > 5) { run_ = 0; return; }
    telemetry::emit(svc_, "island_visit", {P("rev", 1L), P("run", run_), P("step", step_),
                                     P("scene", view_.scene), P("goal", view_.goal), P("mode", view_.mode),
                                     P("to", to), P("via", via), P("marks", marks), P("secs", (ms - since_) / 1000),
                                     P("miss", count(Action::Miss)), P("hints", count(Action::Hint))});
    if (anyFrom(Action::Turn)) {   // Miss and Hint are already on the visit.
      telemetry::emit(svc_, "island_actions", {P("run", run_), P("step", step_),
                                         P("turns", count(Action::Turn)), P("swaps", count(Action::Swap)),
                                         P("spins", count(Action::Spin)), P("retries", count(Action::Retry)),
                                         P("inspect", count(Action::Inspect)), P("paint", count(Action::Paint)),
                                         P("cancel", count(Action::Cancel)), P("reveal", count(Action::Reveal))});
    }
    counts_.fill(0);
    since_ = ms;
    if (step_ == INT32_MAX) run_ = 0;
    else step_++;
  }

  const pt_services* svc_ = nullptr;
  uint32_t period_ = 0;
  View view_{};
  std::array<uint16_t, (unsigned)Action::Reveal + 1> counts_{};
  uint32_t run_ = 0, step_ = 0, since_ = 0;
};
}  // namespace island
