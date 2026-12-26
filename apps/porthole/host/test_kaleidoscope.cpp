// Self-check for Kaleidoscope (games/kaleidoscope): the glass stays in its chamber and goes where the board leans; the
// picture has the symmetry its mirrors promise, whole and inside its tables at any turn; and a kid's touches: the card,
// a tap pours the next set, a drag takes the glass along under the finger, a held finger keeps the picture, a shake scatters, the home sign fades but still works.
// Run: make test (`build/host/test_kaleidoscope --bench` prints each set's drawing time a frame, and the work in it)
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <chrono>
#include "canvas.h"
#include "fastmem.h"
#include "gfx565.h"
#include "games/kaleidoscope/game.h"

using namespace kaleido;
static int checks = 0;
static uint16_t fb[480 * 480], other[480 * 480];

struct Lesson final : Teach {
  bool is = false; int dones = 0;
  bool due() const override { return is; }
  void done() override { is = false; dones++; }
};

// A board in a kid's hands: flat unless told otherwise, 33 ms a frame.
struct Hand {
  Game g; InputTracker touch; Lesson lesson; uint32_t ms;
  int gx = 0, gy = 0, gz = -1000, step = 33;
  explicit Hand(bool teach = false, uint32_t at = 1000) : ms(at) {
    lesson.is = teach;
    AppEnter e{}; e.ms = ms; e.teach = &lesson;
    g.enter(e);
    if (!teach) wait(600);   // past the fresh screen's deaf half second
  }
  ~Hand() { g.leave(); }   // brings the borrowed RAM home
  void frame(bool down = false, int x = 80, int y = 80) {
    ms += step;
    Input in = touch.step(down, x, y, ms);
    in.gx = (int16_t)gx; in.gy = (int16_t)gy; in.gz = (int16_t)gz;
    g.update(0, ms, in);
  }
  void wait(int t) { for (; t > 0; t -= 33) frame(); }
  void press(int t, int x = 80, int y = 80) { for (; t > 0; t -= 33) frame(true, x, y); frame(false, x, y); }
  void draw() { gfx565::target(fb); g.render(); }
};

static bool inChamber(const Chamber& c) {
  for (int i = 0; i < c.n; i++) if (hypotf(c.p[i].x, c.p[i].y) > CHAMBER + 0.5f) return false;
  return true;
}
static float speed(const Chamber& c) {
  float s = 0;
  for (int i = 0; i < c.n; i++) s += hypotf(c.p[i].vx, c.p[i].vy);
  return s / (float)c.n;
}

static void chamber() {
  static Chamber c;
  for (int s = 0; s < SETS; s++) {
    CHECK(SET[s].n <= MAX_PIECES);
    c.pour(s);
    CHECK(c.n == SET[s].n && inChamber(c));
    for (int i = 0; i < 300; i++) { if (i % 40 == 0) c.shake(); c.step(0.05f, cosf((float)i * 0.1f), 1); CHECK(inChamber(c)); }
    CHECK(c.rot >= 0 && c.rot < 6.2832f);
    c.pour(s);
    for (int i = 0; i < 60; i++) c.step(0.033f, 0.7f, 0);
    for (int i = 0; i < c.n; i++) CHECK(c.p[i].vx > 40 && fabsf(c.p[i].vy) < 1);   // carried the way the board leans
    int right = 0;
    for (int i = 0; i < c.n; i++) right += c.p[i].x > 0;
    CHECK(right > c.n / 5 && right < c.n * 4 / 5);   // and never piled up on one side
  }
}

// Every texel a fold may read is the wedge's own, at any turn (the sanitizer build reads past nothing); every glass
// pixel is drawn, and nothing outside.
static void folds() {
  static uint16_t tex[TEXELS];
  static Wedge w;
  for (uint16_t& t : tex) t = 0xFFFF;
  w.tex = tex;
  for (int s = 0; s < SETS; s++) {
    w.shape(SET[s].mirrors);
    CHECK(w.rows <= ROWS && w.texels() <= TEXELS);
    for (int turn = 0; turn < 40; turn++) {
      Fan f; f.open(w.mirrors, (float)turn * 0.157f);
      for (int y = 0; y < 480; y++) {
        uint16_t row[480];
        fold(w, f, y, row);
        const float py = (float)y - 239.5f;
        for (int x = 0; x < 480; x++) {
          const float r = hypotf((float)x - 239.5f, py);
          if (r < 239.4f) CHECK(row[x] == 0xFFFF);
          if (r > 240.6f) CHECK(row[x] == 0);
        }
      }
    }
  }
}

// One round piece alone: every texel a pixel inside its edge is tinted, every one a pixel outside, a ring's hole too, is
// the bare ground, at any size and place, half out of the wedge as well. A ring's edge is as strong as the share of the
// texel it covers: laid once, however small its hole.
static void rounds() {
  static uint16_t bare[TEXELS], tex[TEXELS];
  static Paint paint; static Wedge w; static Cuts cuts; static Chamber c;
  paint.mix(SET[2]); w.tex = tex; w.shape(SET[2].mirrors);
  const auto draw = [] { cuts.cut(c, paint, w); drawWedge(cuts, paint, w, 0); drawWedge(cuts, paint, w, 1); };
  c.n = 0; draw(); memcpy(bare, tex, sizeof bare);
  const float half = 6.2831853f / 4 / (float)w.mirrors, mx = cosf(half) * R * VIEW, my = sinf(half) * R * VIEW;
  c.n = 1;
  for (int t = 0; t < 2000; t++) {
    const bool ring = t & 1;
    Piece& q = c.p[0];
    const float a = (float)t * 2.4f, r = (float)(t % 14) * 9.7f;   // short of the rim, where pieces shrink
    q = {cosf(a) * r, sinf(a) * r, 0, 0, (float)t, 0, t % 4 < 2 ? 1 + (float)(t % 37) * 0.1f : 5 + (float)(t % 46), 1, ring ? RING : DISC, (uint8_t)(t % COLS)};
    draw();
    const float in = ring ? 0.59f * q.s : -9, out = (ring ? 0.81f : 0.6f) * q.s;
    for (int k = 0; k < w.rows; k++)
      for (int u = w.u0[k]; u < w.u1[k]; u++) {
        const float d = hypotf((float)u - mx - q.x, (float)(k - 1) - my - q.y);
        const bool same = w.line[k][u] == bare[&w.line[k][u] - tex];
        if (d > out + 1 || d < in - 1) CHECK(same);
        else if (d < out - 1 && d > in + 1 && hypotf((float)u, (float)k) < R * 0.9f) CHECK(!same);
        if (!ring || hypotf((float)u, (float)k) > R * 0.75f) continue;
        const float share = fminf(1, fmaxf(0, 0.11f * q.s - fabsf(d - 0.7f * q.s) + 0.5f));
        const uint16_t* lay = paint.lay[q.col][DEPTHS + 1];
        const float under = paint.ground[1], once = under + (under * (float)lay[1] / 65536 + (float)lay[4] - under) * share;
        CHECK(fabsf((float)(w.line[k][u] >> 5 & 63) - (65535 - once) / 1040) < 1.5f);   // green, the finest channel
      }
  }
}

static int apartness(uint16_t a, uint16_t b) {   // the most any channel differs, in 5-bit steps
  const int r = abs((a >> 11) - (b >> 11)), g = abs((a >> 6 & 31) - (b >> 6 & 31)), l = abs((a & 31) - (b & 31));
  return r > g ? (r > l ? r : l) : g > l ? g : l;
}
// Turned by one mirror pair, the picture is itself: most pixels as good as equal (a turned edge falls between pixels).
static void symmetry() {
  Hand h;
  for (int s = 0; s < SETS; s++) {
    h.g.debugCmd(SET[s].name);
    h.wait(8000);   // the sign has faded by the last set; its box is left out all the same
    h.draw();
    const float a = 6.2831853f / (float)SET[s].mirrors, ca = cosf(a), sa = sinf(a);
    int n = 0, off = 0, lit = 0;
    for (int y = 0; y < 480; y++)
      for (int x = 0; x < 480; x++) {
        const float px = (float)x - 239.5f, py = (float)y - 239.5f;
        const int tx = (int)lroundf(px * ca - py * sa + 239.5f), ty = (int)lroundf(px * sa + py * ca + 239.5f);
        if (hypotf(px, py) > 236 || y < 80 || ty < 80) continue;
        n++; off += apartness(fb[y * 480 + x], fb[ty * 480 + tx]) > 6;
        lit += apartness(fb[y * 480 + x], gfx565::fb[240 * 480 + 240]) > 1;
      }
    CHECK(off * 100 < n * 6);
    CHECK(lit * 3 > n);   // and there is a picture
  }
}

static void card() {
  Hand h(true);
  CHECK(!strcmp(h.g.screenName(), "kaleido_card"));
  h.wait(600); h.draw();
  const int set = h.g.glass().set;
  h.press(100);   // a tap starts, and pours nothing yet
  CHECK(!h.g.carding() && h.g.glass().set == set && h.lesson.dones == 1);
  Hand tip(true);
  tip.wait(600);
  tip.gx = 500; tip.gz = -866; tip.wait(400);
  CHECK(tip.g.carding());   // too soon to have been read: it stays...
  tip.wait((int)CARD_READ_MS);
  CHECK(!tip.g.carding());  // ...and the same tip starts it then
  Hand spike(true);
  spike.wait((int)CARD_READ_MS - 60); spike.gx = 500; spike.gz = -866; spike.frame(); spike.frame(); spike.frame();
  spike.gx = 0; spike.gz = -1000; spike.wait(300);
  CHECK(spike.g.carding());  // a bump as the reading time ends is no tip
  Hand late(true);
  late.wait((int)CARD_MS - 200); late.press(500);   // pressed on the card, lifted after it left: the card's press
  CHECK(!late.g.carding() && late.g.glass().set == 0 && !late.g.fading());
  Hand slow(true);
  slow.wait((int)CARD_MS + 100);   // left alone, it goes by itself
  CHECK(!slow.g.carding());
}

static void touches() {
  Hand h;
  for (int s = 1; s <= SETS; s++) {   // a tap pours the next set, round and round, over a fade with no flash in it
    h.press(100); CHECK(h.g.glass().set == s % SETS && h.g.fading());
    float was = -1;
    for (int k = 0; k < 16; k++) {
      h.frame(); h.draw();
      float sum = 0;
      for (int i = 0; i < 480 * 480; i += 7) sum += (float)(fb[i] >> 6 & 31);
      sum /= 480 * 480 / 7 * 31;
      if (was >= 0) CHECK(fabsf(sum - was) < 0.12f);
      was = sum;
    }
    CHECK(!h.g.fading());
  }
  h.press(60); h.press(60);   // two quick taps: the second waits for the first one's fade, or it would flash
  CHECK(h.g.glass().set == 1); h.wait(500); CHECK(h.g.glass().set == 2 && h.g.fading()); h.wait(500);
  for (int s = 3; s <= SETS; s++) { h.press(60); h.wait(500); }
  h.press(1500); CHECK(h.g.glass().set == 1);   // a small kid's slow press is a tap too
  h.wait(600);
  const int set = h.g.glass().set;
  h.gx = 400; h.gz = -916; h.wait(500);
  h.frame(true); h.frame(true);   // held: the glass stops, leaning or shaken, and lifting pours nothing
  const Chamber held = h.g.glass();
  h.draw(); memcpy(other, fb, sizeof fb);
  for (int i = 0; i < 75; i++) { if (i == 30) h.gz = 1500; if (i == 32) h.gz = -916; h.frame(true); }
  CHECK(h.g.frozen() && !memcmp(&held, &h.g.glass(), sizeof held));
  h.draw(); CHECK(!memcmp(other, fb, sizeof fb));
  h.frame(false); h.wait(300);
  CHECK(!h.g.frozen() && h.g.glass().set == set && memcmp(&held, &h.g.glass(), sizeof held));
}

// Dragged from one place to another (logical px) over t ms, and still down.
struct Spot { float x, y; };
static void slide(Hand& h, Spot from, Spot to, int t) {
  const int n = t / h.step;
  for (int i = 0; i <= n; i++) {
    const float k = (float)i / (float)n;
    h.frame(true, (int)lroundf(from.x + (to.x - from.x) * k), (int)lroundf(from.y + (to.y - from.y) * k));
  }
}
// How unlike the picture round (x1, y1) now is to what was round (x0, y0) before, panel px.
static long unlike(const uint16_t* before, int x0, int y0, int x1, int y1) {
  long sum = 0;
  for (int dy = -9; dy <= 9; dy += 2)
    for (int dx = -9; dx <= 9; dx += 2) sum += apartness(before[(y0 + dy) * 480 + x0 + dx], fb[(y1 + dy) * 480 + x1 + dx]);
  return sum;
}

// In every set, whichever wedge the finger is in: what was under it is under it still, far more than if the glass had
// stayed, or gone the other way (a mirror turned round).
static void follows() {
  for (int s = 0; s < SETS; s++) {
    Hand h;
    h.g.debugCmd(SET[s].name);
    long with = 0, stayed = 0, against = 0;
    for (int k = 0; k < 60; k++) {
      const float at = (float)k * 0.7f, way = (float)k * 2.4f, r = 25 + (float)(k % 4) * 9;
      const float x = 80 + cosf(at) * r, y = 84 + sinf(at) * r, dx = cosf(way) * 12, dy = sinf(way) * 12;
      h.frame(true, (int)lroundf(x - dx), (int)lroundf(y - dy));   // off the tap's ground, so it drags
      for (int i = 0; i < 9; i++) h.frame(true, (int)lroundf(x), (int)lroundf(y));
      h.draw(); memcpy(other, fb, sizeof fb);
      slide(h, {x, y}, {x + dx, y + dy}, 200);
      for (int i = 0; i < 8; i++) h.frame(true, (int)lroundf(x + dx), (int)lroundf(y + dy));
      h.draw();
      const auto px = [](float v) { return (int)lroundf(v) * 3 + 1; };
      with += unlike(other, px(x), px(y), px(x + dx), px(y + dy));
      stayed += unlike(other, px(x + dx), px(y + dy), px(x + dx), px(y + dy));
      against += unlike(other, px(x), px(y), px(x - dx), px(y - dy));
      h.frame(); h.wait(200);
    }
    CHECK(with * 10 < stayed * 6 && with * 10 < against * 6);
  }
}

static void round(Hand& h, float laps, int t) {   // round the middle, well out
  const int n = t / h.step;
  for (int i = 0; i <= n; i++) {
    const float a = laps * 6.2831853f * (float)i / (float)n;
    h.frame(true, (int)lroundf(80 + cosf(a) * 60), (int)lroundf(80 + sinf(a) * 60));
  }
}
static float turned(float from, float to) { return remainderf(to - from, 6.2831853f); }

// A flick is as strong at any frame rate the board may have: how far the pattern turns by itself after the lift.
static void flicks() {
  float turns[4]; int n = 0;
  for (int dt : {16, 33, 50, 66}) {
    Hand h; h.step = dt;
    round(h, 0.19f, 600);
    const float left = h.g.glass().rot;
    for (int i = 0; i * dt < 1500; i++) h.frame();
    turns[n++] = turned(left, h.g.glass().rot);
  }
  for (float t : turns) CHECK(t > 0.4f && fabsf(t - turns[1]) < 0.25f * turns[1]);
}

static void drags() {
  Hand h;
  for (float way : {0.25f, -0.25f}) {   // a quarter round, either way: the pattern comes along
    const float rot = h.g.glass().rot;
    round(h, way, 800);
    CHECK(turned(rot, h.g.glass().rot) * way > 0 && fabsf(turned(rot, h.g.glass().rot)) > 1.1f);
    const float left = h.g.glass().rot;
    h.frame(); h.wait(200);
    CHECK(turned(left, h.g.glass().rot) * way > 0.02f);   // let go in motion: it goes on...
    h.wait(1000);
    const float slow = h.g.glass().rot;
    h.wait(330);
    CHECK(fabsf(turned(slow, h.g.glass().rot) - TURN * 0.33f) < 0.03f);   // ...and in about a second only its own slow turn is left
    CHECK(h.g.glass().set == 0);
  }
  slide(h, {60, 80}, {20, 80}, 300); h.frame();
  const Piece was = h.g.glass().p[0]; h.wait(100);
  const Piece now = h.g.glass().p[0];
  CHECK(hypotf(now.x - was.x, now.y - was.y) > 8 && speed(h.g.glass()) < 1);   // a flick is not the lean's current
  h.wait(1500); const Piece rest = h.g.glass().p[0]; h.wait(200);
  CHECK(hypotf(h.g.glass().p[0].x - rest.x, h.g.glass().p[0].y - rest.y) < 1);
  CHECK(h.g.glass().set == 0);
  slide(h, {80, 80}, {80, 80}, 60);
  const Chamber before = h.g.glass(); slide(h, {80, 80}, {88, 80}, 200);
  CHECK(h.g.frozen() && !memcmp(&before, &h.g.glass(), sizeof before));           // a rolling fingertip keeps the picture...
  h.frame(); CHECK(h.g.glass().set == 1);                                         // ...and is a tap
  const float poured = h.g.glass().rot; h.wait(330);
  CHECK(turned(poured, h.g.glass().rot) < 0.03f);                                 // whose new glass was not flicked
  h.wait(600);
  slide(h, {80, 80}, {100, 80}, 200); slide(h, {100, 80}, {80, 80}, 200); h.frame(); h.wait(500);
  CHECK(h.g.glass().set == 1);                                                    // there and back is a drag
  const Piece still = h.g.glass().p[0]; h.frame(true, 60, 95); h.frame(true, 69, 95); h.frame(); h.wait(200);
  CHECK(h.g.glass().set == 1 && hypotf(h.g.glass().p[0].x - still.x, h.g.glass().p[0].y - still.y) > 3);   // a slip is never lost
  h.gx = 400; h.gz = -916; h.wait(500);
  slide(h, {60, 90}, {100, 90}, 300);
  for (int i = 0; i < 12; i++) h.frame(true, 100, 90);
  const float x = h.g.glass().p[0].x; for (int i = 0; i < 12; i++) h.frame(true, 100, 90);
  CHECK(fabsf(h.g.glass().p[0].x - x) < 0.5f);                                    // leaning or not, a finger that stops stops the glass...
  h.frame(); h.wait(200); CHECK(h.g.glass().p[0].x != x && speed(h.g.glass()) > 20);   // ...and the lean goes on once it lifts
  slide(h, {70, 90}, {80, 12}, 200); h.frame(false, 80, 12); h.wait(500);
  CHECK(h.g.glass().set == 1 && !h.g.wantsHome());                                // ended on the home sign: still a drag
  Hand c(true);
  c.wait(600); slide(c, {60, 90}, {100, 90}, 300);
  CHECK(!c.g.carding() && c.lesson.dones == 1); c.frame(); c.wait(500); CHECK(c.g.glass().set == 0);   // the card's own move starts it
}

static void motion() {
  Hand h;
  h.wait(3000); CHECK(speed(h.g.glass()) < 1);          // flat and let be: at rest...
  h.wait(4000); CHECK(speed(h.g.glass()) > 5);          // ...then wandering by itself
  h.gy = 700; h.gz = -714; h.wait(700);
  const float fast = h.g.glass().p[0].vy / h.g.glass().p[0].m;
  h.wait(12000);
  const float held = h.g.glass().p[0].vy / h.g.glass().p[0].m;
  CHECK(fast > 50 && held > 25 && held < fast);         // a lean carries it, and one held on keeps a gentler flow
  h.gy = 350; h.gz = -937; h.wait(1000);
  CHECK(h.g.glass().p[0].vy > 0);                       // eased off, it still flows downhill...
  h.gy = 0; h.gz = -1000; h.wait(1500);
  CHECK(speed(h.g.glass()) < 3);                        // ...and laid flat it stops, never runs back
  h.gy = 700; h.gz = -714; h.wait(300);
  h.gz = 1500; h.frame(); h.gz = -714; h.frame();
  CHECK(speed(h.g.glass()) > 200);                      // shaken
}

static void home() {
  Hand h;
  CHECK(h.g.signShare() == 32);
  h.wait(7000); CHECK(h.g.signShare() == SIGN_REST);
  h.draw(); CHECK(fb[20 * 480 + 240] != 0);
  h.press(100, 80, 100); CHECK(h.g.signShare() == 32);   // any touch brings it back
  h.g.debugCmd("sweets"); h.wait(7000); CHECK(h.g.signShare() == SIGN_REST_LIGHT);
  h.press(700, 80, 12);                                  // faint, and a slow finger: it is still the way out
  CHECK(h.g.wantsHome() && !h.g.wantsHome() && !strcmp(SET[h.g.glass().set].name, "sweets"));
  h.frame(true, 80, 12); for (int y = 12; y < 90; y += 6) h.frame(true, 80, y);
  h.frame(false, 80, 90);
  CHECK(!h.g.wantsHome() && !strcmp(SET[h.g.glass().set].name, "sweets"));   // slid off the sign: nothing
}

// Its picture in borrowed internal RAM or, in the dark or short of room, in its own: the same.
static void memory() {
  Hand h;
  h.wait(500); h.draw(); memcpy(other, fb, sizeof fb);
  fastmem::setDark(true); h.draw(); fastmem::setDark(false);
  CHECK(!memcmp(other, fb, sizeof fb));
}

static void bench() {
  for (int s = 0; s < SETS; s++) {
    Hand h; h.g.debugCmd(SET[s].name);
    double best = 1e9;
    for (int k = 0; k < 300; k++) {
      h.gx = 300; h.frame();
      const auto t = std::chrono::steady_clock::now();
      h.draw();
      best = fmin(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
    }
    Wedge w; w.shape(SET[s].mirrors);
    printf("%-8s mirrors=%d pieces=%d texels=%d rows folded=%d render=%.2f ms\n", SET[s].name, SET[s].mirrors, SET[s].n, w.texels(),
           SET[s].mirrors & 1 ? 480 : 240, best);
  }
}

int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "--bench")) { bench(); return 0; }
  chamber(); folds(); rounds(); symmetry(); card(); touches(); follows(); flicks(); drags(); motion(); home(); memory();
  printf("kaleidoscope: %d checks ok\n", checks);
}
