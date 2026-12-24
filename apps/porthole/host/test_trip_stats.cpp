// One More Night through the firmware queue, including an offline play with the shell's own events.
#include "host/check.h"
#include "telemetry_queue.h"
#include <stdio.h>
#include <string.h>
#include "game_telemetry.h"
#include "games/one-more-night/trip_stats.h"

using island::Action;
using island::TripStats;
using island::View;
static int checks = 0;
static telemetry::Queue queue;
static constexpr telemetry::Config PERSONAL{.level = telemetry::PERSONAL, .token = "test"};
static constexpr View TILES{"tiles", "workshop", "new", 1};

static const char* batch() {
  static char body[8192];
  int n;
  CHECK(queue.batch(body, sizeof body, &n) && n == queue.size());
  queue.drop(n);
  return body;
}

static void transitions() {
  TripStats trip;
  trip.open(pt_services_table(), 7, 100, {"report", "report", "resume", 4});
  for (unsigned i = 0; i <= (unsigned)Action::Reveal; i++)
    for (unsigned j = 0; j <= i; j++) trip.note((Action)i);
  trip.show(3999, {"ending", "finished", "resume", 5}, "solve");
  trip.note(Action::Miss);
  trip.close(8000, "home");
  trip.close(9000, "home");
  CHECK(queue.size() == 4 && !telemetry::roundsEnded());
  const char* body = batch();
  CHECK(strstr(body, R"("event":"island_visit")"));
  CHECK(strstr(body, R"("rev":1,"run":7,"step":0,"scene":"report","goal":"report","mode":"resume",)"
                     R"("to":"report","via":"open","marks":4,"secs":0,"miss":0,"hints":0})"));
  CHECK(strstr(body, R"("step":1,"scene":"report","goal":"report","mode":"resume",)"
                     R"("to":"ending","via":"solve","marks":5,"secs":3,"miss":1,"hints":2})"));
  CHECK(strstr(body, R"("event":"island_actions")"));
  CHECK(strstr(body, R"("run":7,"step":1,"turns":3,"swaps":4,"spins":5,"retries":6,"inspect":7,"paint":8,"cancel":9,"reveal":10})"));
  CHECK(strstr(body, R"("step":2,"scene":"ending","goal":"finished","mode":"resume",)"
                     R"("to":"exit","via":"home","marks":5,"secs":4,"miss":1,"hints":0})"));
}

static void checkpoints() {
  TripStats trip;
  const uint32_t start = UINT32_MAX - 15000;
  trip.open(pt_services_table(), INT32_MAX, start, TILES);
  trip.note(Action::Hint);
  trip.checkpoint(start + 29999);
  CHECK(queue.size() == 1);
  trip.checkpoint(start + 30000);
  trip.checkpoint(start + 61000);
  CHECK(queue.size() == 2);   // quiet since the first checkpoint
  for (int i = 0; i <= UINT16_MAX; i++) trip.note(Action::Turn);
  trip.checkpoint(start + 62000);
  trip.close(start + 64000, "rest");
  CHECK(queue.size() == 5);
  const char* body = batch();
  CHECK(strstr(body, R"("to":"tiles","via":"stay","marks":1,"secs":30,"miss":0,"hints":1})"));
  CHECK(strstr(body, R"("via":"stay","marks":1,"secs":32,"miss":0,"hints":0})"));
  CHECK(strstr(body, R"("run":2147483647,"step":2,"turns":65535,)"));
  CHECK(strstr(body, R"("via":"rest","marks":1,"secs":2,"miss":0,"hints":0})"));
}

static void privacy() {
  TripStats trip;
  telemetry::install(nullptr);
  trip.open(pt_services_table(), 1, 0, TILES);
  telemetry::install(&queue);
  trip.close(1000, "home");
  CHECK(!queue.size());
  for (auto level : {telemetry::OFF, telemetry::ANONYMOUS}) {
    queue.configure({.level = level});
    trip.open(pt_services_table(), 2, 0, TILES);
    queue.configure(PERSONAL);
    trip.show(1000, TILES, "back");
    trip.close(2000, "home");
    CHECK(!queue.size());
    trip.open(pt_services_table(), 3, 0, TILES);
    trip.note(Action::Miss);
    queue.configure({.level = level});
    if (level == telemetry::OFF) trip.checkpoint(10);  // Also test changing back between frames.
    queue.configure(PERSONAL);
    trip.close(2000, "home");
    CHECK(!queue.size());
  }
}

// The lower half of the coredump partition, the board's 32 KiB offline budget.
struct Log final : telemetry::Flash {
  uint8_t bytes[8 * SECTOR];
  size_t used = 0;
  Log() { memset(bytes, 0xff, sizeof bytes); }
  uint32_t size() const override { return sizeof bytes; }
  bool read(uint32_t at, void* out, size_t n) override {
    assert(at + n <= size());
    memcpy(out, bytes + at, n); return true;
  }
  bool write(uint32_t at, const void* in, size_t n) override {
    assert(at + n <= size());
    memcpy(bytes + at, in, n); used = at + n; return true;
  }
  bool erase(uint32_t at) override {
    assert(at % SECTOR == 0 && at + SECTOR <= size());
    memset(bytes + at, 0xff, SECTOR); return true;
  }
};

static void offline() {
  static Log log;
  static telemetry::Queue playing, reboot;
  playing.begin(nullptr, "dev", 1);
  playing.configure(PERSONAL);
  playing.player("0123456789abcdef");
  playing.restore(&log);
  telemetry::install(&playing);
  shell::GameTelemetry game;
  TripStats trip;
  const char* scenes[] = {"lisbon", "studio", "photo", "pieces", "tiles", "journal"};
  game.open("one-more-night", 0, scenes[0]);
  trip.open(pt_services_table(), 8, 0, {scenes[0], "workshop", "new", 1});
  for (unsigned i = 1; i <= 60; i++) {
    const uint32_t ms = i * 10000;
    if (i % 6 == 3) trip.note(Action::Inspect);
    if (i % 6 == 5) { trip.note(Action::Turn); trip.note(Action::Swap); }
    if (i < 60) trip.show(ms, {scenes[i % 6], "workshop", "new", 1}, "next");
    else trip.close(ms, "home");
    game.tick(ms, false, i < 60 ? scenes[i % 6] : "journal");
    if (i == 60) game.close(ms, 0, "home");
    if (i % 3 == 0) playing.save();
  }
  reboot.begin(nullptr, "dev", 2);
  reboot.configure(PERSONAL);
  reboot.restore(&log);
  static char before[1 << 17], after[1 << 17];
  int n;
  CHECK(playing.size() == 61 + 20 + 60 + 10 + 2);   // visits, actions, screens, heartbeats, shell open and close
  CHECK(playing.batch(before, sizeof before, &n) && n == playing.size());
  CHECK(reboot.batch(after, sizeof after, &n) && n == playing.size() && !strcmp(before, after));
  printf("60 visits with shell events: %d events in %zu bytes of flash\n", n, log.used);
}

int main() {
  queue.begin(nullptr, "dev");
  queue.configure(PERSONAL);
  telemetry::install(&queue);
  transitions();
  checkpoints();
  privacy();
  offline();
  telemetry::install(nullptr);
  printf("test_trip_stats: %d checks passed\n", checks);
}
