// The handheld controller, both ends without the wire: the stick's shaping, the frame, the link to a simulated
// controller that comes, goes, talks rubbish or holds the bus, and the stick as tilt in Rally's and Tilt FC's own math.
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include "../../accessories/handheld/src/stick.h"
#include "firmware/handheld.h"
#include "games/racing/controls.h"
#include "games/tilt-fc/match.h"
#include "host/grip.h"

using namespace handheld;
static int checks = 0;

static Axis settled(int mv) { Axis a; for (int i = 0; i < Axis::SETTLE; i++) CHECK(!a.ready() && a.read(mv) == 0); CHECK(a.ready()); return a; }
static void stick() {
  Axis a = settled(1650);
  CHECK(a.read(1650) == 0);
  CHECK(a.read(0) == -1 && a.read(2500) == 1);   // the converter's top is nearer than its bottom...
  CHECK(fabsf(a.read(1650 + 425) - 0.5f) < 0.01f && fabsf(a.read(1650 - 425) + 0.5f) < 0.01f);   // ...and both ways feel alike
  for (int i = 0; i < 3 * Axis::REST; i++) a.read(2400);   // held over for long: still over
  CHECK(a.read(2400) > 0.8f && a.read(1650) == 0);
}

static void centre() {
  Axis held;   // pushed over at power-on: no centre until it is let go
  for (int i = 0; i < 100; i++) CHECK(held.read(2500) == 0 && !held.ready());
  for (int i = 0; i < 100; i++) CHECK(held.read(i & 1 ? 1000 : 1900) == 0 && !held.ready());   // moving
  for (int i = 0; i < Axis::SETTLE; i++) held.read(1600);
  CHECK(held.ready() && held.read(1600) == 0);
  Axis thumb = settled(1950);   // half over at power-on: wrong at first, right once it has rested
  CHECK(thumb.read(1650) < -0.3f);
  for (int i = 0; i < Axis::REST; i++) thumb.read(1650 + (i & 1 ? 8 : -8));
  CHECK(fabsf(thumb.read(1650)) < 0.02f);
}

static void shaping() {
  Sample s;
  shape(0, 0, s); CHECK(s.x == 0 && s.y == 0);
  shape(0.08f, -0.08f, s); CHECK(s.x == 0 && s.y == 0);   // inside the dead zone
  shape(DEAD + 0.01f, 0, s); CHECK(s.x == 1 && s.y == 0);   // no jump at its edge
  shape(-1, 0, s); CHECK(s.x == -FULL && s.y == 0);
  shape(1, 1, s); CHECK(s.x == s.y && s.x == 90);   // a corner is no further than an edge
}

static void frame() {
  uint8_t f[FRAME];
  for (int x = -FULL; x <= FULL; x++) {
    Sample in{(uint8_t)(x & 3), (int8_t)x, (int8_t)-x}, out;
    pack(in, f);
    CHECK(unpack(f, out) && out.buttons == in.buttons && out.x == in.x && out.y == in.y);
  }
  for (int bit = 0; bit < 8 * FRAME; bit++) {   // any one bit wrong
    uint8_t g[FRAME]; memcpy(g, f, sizeof g); g[bit / 8] ^= (uint8_t)(1 << bit % 8);
    Sample out; CHECK(!unpack(g, out));
  }
  for (uint8_t v : {0x00, 0xFF}) { uint8_t g[FRAME]; memset(g, v, sizeof g); Sample out; CHECK(!unpack(g, out)); }
}

struct Sim {   // the bus with a controller on it, or not
  enum State { PRESENT, ABSENT, HELD, RUBBISH } state = ABSENT;
  bool frees = true;   // a recovery lets the held line go
  Sample stick;
  int probes = 0, readCount = 0, recovers = 0;
  Bus probe() { probes++; return state == HELD ? STUCK : state == ABSENT ? NOBODY : OK; }
  Bus read(uint8_t* f) {
    readCount++;
    if (state == ABSENT || state == HELD) return STUCK;
    pack(stick, f);
    if (state == RUBBISH) f[2] ^= 0x10;
    return OK;
  }
  void recover() { recovers++; if (state == HELD && frees) state = ABSENT; }
  int traffic() const { return probes + readCount + recovers; }
};
constexpr uint32_t FRAME_MS = 16;
static void run(Link& l, Sim& w, uint32_t& ms, uint32_t forMs) { for (uint32_t t = 0; t < forMs; t += FRAME_MS, ms += FRAME_MS) l.step(w, ms); }

static void comesAndTalks() {
  uint32_t ms = 0;
  Link l; Sim w;
  run(l, w, ms, 30000);   // nobody: one probe each PROBE_MS and nothing else
  CHECK(!l.here() && w.probes >= 9 && w.probes <= 11 && w.readCount == 0 && w.recovers == 0);

  w.state = Sim::PRESENT; w.stick = {RIGHT, 50, -20};
  run(l, w, ms, Link::PROBE_MS + FRAME_MS);   // plugged in while on
  CHECK(l.here() && l.now().x == 50 && l.now().y == -20 && l.now().buttons == RIGHT);
  const int before = w.readCount, probes = w.probes;
  run(l, w, ms, 100 * FRAME_MS);
  CHECK(w.readCount == before + 100 && w.probes == probes && l.misses() == 0);   // once a frame

  w.state = Sim::RUBBISH; run(l, w, ms, FRAME_MS);   // one bad frame: the stick holds
  CHECK(l.here() && l.now().x == 50 && w.recovers == 0);
  w.state = Sim::PRESENT; run(l, w, ms, FRAME_MS);
  w.state = Sim::RUBBISH; run(l, w, ms, (Link::LOST - 1) * FRAME_MS);
  CHECK(l.here());   // the count began again
  run(l, w, ms, FRAME_MS);
  CHECK(!l.here() && l.now().x == 0 && l.now().buttons == 0);   // for good: centred
  const int t = w.traffic(); run(l, w, ms, 30000);
  CHECK(w.traffic() - t <= 11 * (1 + Link::LOST));   // rubbish for ever costs a few reads each PROBE_MS
}

static void unplugged() {
  uint32_t ms = 0;
  Link l; Sim w;
  w.state = Sim::PRESENT; w.stick = {0, 127, 0};
  run(l, w, ms, 2 * Link::PROBE_MS); CHECK(l.here() && l.now().x == 127);
  w.state = Sim::HELD;   // pulled off in the middle of a byte
  run(l, w, ms, FRAME_MS); CHECK(w.recovers == 1 && w.state == Sim::ABSENT);   // freed the same frame: touch reads on
  run(l, w, ms, Link::LOST * FRAME_MS); CHECK(!l.here() && l.now().x == 0);
  w.state = Sim::PRESENT; run(l, w, ms, Link::PROBE_MS + FRAME_MS); CHECK(l.here() && l.now().x == 127);   // and back

  w.state = Sim::HELD; w.frees = false;   // a short that no clocking frees
  run(l, w, ms, Link::LOST * FRAME_MS); CHECK(!l.here());
  const int t = w.traffic(); run(l, w, ms, 30000);
  CHECK(!l.here() && w.traffic() - t <= 2 * 11);   // tried again, but never each frame
  Link fresh; Sim shorted; shorted.state = Sim::HELD;   // held from the start
  fresh.step(shorted, ms); CHECK(shorted.recovers == 1 && !fresh.here());
}

static void restsFirst() {
  Rest r;
  const int a = 0, b = 0;   // two games
  const Sample held{LEFT, 100, 0}, rest{};
  CHECK(r.pass(rest, nullptr).x == 0 && r.pass(held, nullptr).x == 100);
  for (int i = 0; i < 100; i++) CHECK(r.pass(held, &a).x == 0 && r.pass(held, &a).buttons == LEFT);   // held while it opens
  CHECK(r.pass({0, 0, 5}, &a).y == 0);   // nearly let go is not let go
  CHECK(r.pass(rest, &a).x == 0 && r.pass(held, &a).x == 100);
  CHECK(r.pass(held, nullptr).x == 0 && r.pass(rest, nullptr).x == 0);   // home, then the same game again
  CHECK(r.pass(held, &a).x == 0 && r.pass(rest, &a).x == 0 && r.pass(held, &a).x == 100);
  CHECK(r.pass(held, &b).x == 0);   // straight into another
}

static const grip::Grav GRIPS[] = {grip::FLAT, grip::LEANED, grip::UPRIGHT, grip::FACE_DOWN, {300, 800, -520}};
static void tilts() {
  for (auto g : GRIPS) {
    const tilt::Grav same = tipped(g, Sample{});
    CHECK(same.x == g.x && same.y == g.y && same.z == g.z);   // at rest, nothing: a board without a controller too
    const float mag = grip::mag(g), full = sinf(FULL_DEG / steer::DEG) * mag;
    for (Sample s : {Sample{0, 127, 0}, Sample{0, -127, 0}, Sample{0, 0, 127}, Sample{0, 0, -127}, Sample{0, 90, -90}, Sample{0, 40, 10}}) {
      const tilt::Grav t = tipped(g, s);
      CHECK(fabsf(grip::mag(t) - mag) < 2);   // still 1 g: no game takes it for a jolt
      const tilt::Vec v = tilt::from(t, g);
      const float push = hypotf(s.x, s.y), want = push > 126 ? full : sinf(push / FULL * FULL_DEG / steer::DEG) * mag;
      CHECK(fabsf(v.x - want * s.x / push) < 3 && fabsf(v.y - want * s.y / push) < 3);
    }
  }
  const tilt::Grav none = tipped({0, 0, 0}, Sample{0, 127, 0});
  CHECK(!none.x && !none.y && !none.z);   // a dead sensor stays one
}

static void games() {
  for (auto n : {grip::UPRIGHT, grip::LEANED}) {   // Rally: full lock both ways, and a race never stops for the stick
    CHECK(racing::controls::steer(tipped(n, {0, 127, 0}), n) == 1 && racing::controls::steer(tipped(n, {0, -127, 0}), n) == -1);
    const float half = racing::controls::steer(tipped(n, {0, 50, 0}), n);
    CHECK(half > 0.2f && half < 0.9f);
    for (int8_t y : {(int8_t)127, (int8_t)-127}) CHECK(racing::controls::held(tipped(n, {0, 0, y})));
    const float lean = racing::controls::steer(tipped(grip::rolled(8, n), {0, 40, 0}), n);
    CHECK(lean > racing::controls::steer(tipped(n, {0, 40, 0}), n));   // leaning into the turn helps
  }
  for (auto n : GRIPS)   // Tilt FC: the player runs where the stick points, from any grip
    for (int deg = 0; deg < 360; deg += 30) {
      const float a = (float)deg / steer::DEG;
      const Sample s{0, (int8_t)lroundf(cosf(a) * 60), (int8_t)lroundf(sinf(a) * 60)};
      const fc::Vec h = fc::heading(tilt::from(tipped(n, s), n));
      CHECK(fabsf(hypotf(h.x, h.y) - 1) < 0.01f && fabsf(h.x - cosf(a)) < 0.03f && fabsf(h.y - sinf(a)) < 0.03f);
    }
}

int main() {
  stick(); centre(); shaping(); frame(); comesAndTalks(); unplugged(); restsFirst(); tilts(); games();
  printf("handheld: %d checks\n", checks);
}
