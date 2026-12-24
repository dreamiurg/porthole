// A local rehearsal runs browser decisions through the same bounded queue as a board.
// The request bodies go to stdout only, with a synthetic clock and no credentials.
#include "telemetry_queue.h"
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include "games/one-more-night/trip_stats.h"

namespace {
using namespace island;
telemetry::Queue queue;
TripStats trip;
uint32_t run = 0, ms = 0;
bool playing = false;

struct Screen {
  std::string scene, goal, mode;
  unsigned marks;
  View view() const { return {scene.c_str(), goal.c_str(), mode.c_str(), marks}; }
};
Screen views[2];
int slot = 0;

bool view(std::istringstream& in) {
  Screen& v = views[slot];
  std::string via;
  if (!(in >> v.scene >> v.goal >> v.mode >> v.marks >> via) || v.marks > 5) return false;
  if (via == "open") {
    // Missing pagehide simulates a power cut. Do not invent a close.
    trip.open(pt_services_table(), ++run, ms, v.view());
    playing = true;
  } else if (playing) trip.show(ms, v.view(), via.c_str());
  else return false;
  slot ^= 1;
  return true;
}

bool note(const std::string& name) {
  constexpr const char* names[] = {"Miss","Hint","Turn","Swap","Spin","Retry","Inspect","Paint","Cancel","Reveal"};
  static_assert(std::size(names) == (unsigned)Action::Reveal + 1);
  for (unsigned i = 0; i < std::size(names); ++i) {
    if (name == names[i]) { trip.note((Action)i); return true; }
  }
  return false;
}

bool command(std::istringstream& in) {
  std::string op, value;
  if (!(in >> ms >> op)) return false;
  if (op == "view") return view(in);
  if (op == "tick") { trip.checkpoint(ms); return true; }
  if (!(in >> value)) return false;
  if (op == "note") return playing && note(value);
  if (op != "close") return false;
  trip.close(ms, value.c_str());
  playing = false;
  return true;
}

bool flush() {
  while (queue.size()) {
    char out[8192];
    int n = 0;
    if (!queue.batch(out, sizeof out, &n) || n < 1) return false;
    std::puts(out);
    queue.drop(n);
  }
  return true;
}
}  // namespace

int main() {
  telemetry::Config config;
  config.level = telemetry::PERSONAL;
  queue.begin([] { return 1800000000u + ms / 1000; }, "bench", 1);
  queue.configure(config);
  telemetry::install(&queue);
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream in(line);
    std::string rest;
    if (line.size() > 160 || !command(in) || in >> rest) return 1;
    if (queue.size() >= 64 && !flush()) return 1;
  }
  return std::cin.eof() && run && flush() ? 0 : 1;
}
