// Dawn in bad air (host/chaos.h), one seeded room a seed: two boards with unrelated clocks, frame periods and saves
// (none, a few finds, or nearly the whole valley) pair and walk the valley together, by touch or by tilt. The air loses,
// fades, delays, reorders, doubles and (hostile) corrupts frames, boards drop out for a while, loops stall, strangers
// talk; and the pair comes apart and pairs again: a board loses power and starts from its flash, one walks out of range,
// or a kid holds Back. Each board writes its save as the shell does. Checked, on every frame:
//   - a save on flash never loses anything it had, so an empty or older one never wipes a fuller one;
//   - the guest shows only a view the host has shown in this session, and never an older one after a newer one.
// Then the air calms and the kids stand still: both boards are playing, with the same save, and it holds everything that
// either flash had (hostile air: only that no save loses anything).
// `make test` runs a fast set; `--seeds A-B` sweeps, `--seed N --profile ROOM` replays (CHAOS_TRACE=1 says what happened).
#include "host/check.h"
#include <memory>
#include <vector>
#include "games/dawn/game.h"
#include "gfx565.h"
#include "host/board_svc.h"
#include "host/chaos.h"
#include "host/grip.h"

using namespace dawn;
namespace {
// The game keeps what it shows to itself; naming its members in an explicit instantiation may read them.
struct Shown { friend auto member(Shown); };
struct Pact { friend auto member(Pact); };
struct View { friend auto member(View); };
struct Way { friend auto member(Way); };
struct GameByte { friend auto member(GameByte); };
struct Valid { friend auto member(Valid); };
template <class Tag, auto M> struct Open { friend auto member(Tag) { return M; } };
template struct Open<Shown, &Game::state_>;
template struct Open<Pact, &Game::party_>;
template struct Open<View, &Game::camera>;
template struct Open<Way, &Game::waypoint>;
template struct Open<GameByte, &party::Party::game_>;
template struct Open<Valid, &Game::valid>;

struct Figures {   // all uint64_t: --keep-going adds a child's to the total word by word
  chaos::Stats air;
  uint64_t pairs = 0, breaks = 0, finds = 0, areas = 0, dawns = 0, views = 0;
};

constexpr uint32_t ROUGH_MS = 90000, CALM_MS = 120000, STILL_MS = 4000, STEP_MS = 10;
constexpr uint32_t SAVE_MS = 5000, URGENT_MS = 1000;   // the shell's cadence (Shell::flushApp)

bool holds(const Book& b, const Book& old) {   // everything `old` had
  for (int z = 0; z < ZONES; z++) if (old.found[z] & ~b.found[z]) return false;
  return !(old.visited & ~b.visited) && !(old.letters & ~b.letters) && b.awake >= old.awake;
}
void say(const char* who, const Book& b) {
  fprintf(stderr, "  %s: zone %d quest %d visited %03x letters %03x awake %d found", who, b.zone, b.quest, b.visited,
          b.letters, b.awake);
  for (auto f : b.found) fprintf(stderr, " %04x", f);
  fprintf(stderr, "\n");
}

// A kid's save so far: none, a few finds, much of the valley, or all but the ending.
bool past(chaos::Rng& rng, Book& b) {
  const uint32_t how = rng.below(4);
  if (!how) return false;
  const int share = how == 1 ? 8 : 60;
  for (int z = 0; z < ZONES; z++) {
    if (z && !rng.pct(share + 20)) continue;
    b.visited |= 1 << z;
    for (int i = 0; i < SPOTS; i++) if (rng.pct(share)) b.found[z] |= 1 << i;
    if (rng.pct(share)) b.letters |= 1 << z;
    if (rng.pct(30)) b.zone = (Zone)z;
  }
  b.quest = (Quest)rng.below(QUESTS);
  if (how == 3) {   // at the last bell: the pair can reach the grove and the dawn
    b.visited = ALL;
    for (Zone z : BELLS) b.found[z] |= FOOD | 2;
    b.found[HOLLOW] |= FOOD;
    b.zone = HOLLOW; b.quest = MORNING;
  }
  b.found[HOLLOW] &= ~2;
  if (how == 2 && rng.pct(30)) { b.found[HOLLOW] |= 2; b.awake = 1; }
  return true;
}

// What a board shows of the valley: where the view is, and the two in it.
struct Sight {
  uint32_t session;
  uint16_t epoch;
  uint8_t zone, phase;
  int x, y, hero[4];
  uint16_t ms, hold, reversed;
  uint8_t stage, step, choice, flags;
  uint16_t roll;
  uint8_t xBun, yBun, lure, gate;
  uint32_t quest;  // a crc of the river or the mine
  bool operator==(const Sight&) const = default;
};

struct Air { chaos::Bus& bus; const chaos::Faults& f; chaos::Stats* st; chaos::Weather* w; uint32_t seed; };
struct Board {
  chaos::Port port;
  chaos::Link link;
  BoardSvc own{&link};
  std::unique_ptr<Game> g;
  InputTracker finger;
  chaos::Rng rng;
  Profile who{};
  Save flash{};               // what this board's NVS holds
  bool stored = false;        // it holds a save at all
  uint32_t clock0, period, next = 0, writeAt = 0, actAt = 0, onAt = 0;
  bool off = false, tilted = false, still = false;
  int press = 0, px = 80, py = 80;   // a finger down for this many more frames
  Point lean{};
  Sight last{};
  std::vector<Sight> seen;    // as the host, every view it has shown
  uint64_t dawns = 0;
  size_t at = 0;              // as the guest, the newest of the host's it has shown

  Board(const Air& a, int i)
      : port(&a.bus, 0x100u * (uint32_t)(i + 1)), link(&port, a.f, (uint64_t)a.seed * 31 + (uint64_t)i, a.st, a.w),
        rng(chaos::stream(a.seed * 7 + (uint32_t)i)) {
    a.bus.ports.push_back(&port);
    who.id = (uint8_t)i;
    clock0 = rng.pct(25) ? 0xFFFFFFFFu - rng.below(60000) : rng.next();   // some near the uptime wrap
    period = rng.range(30, 45);
    stored = past(rng, flash.book);
    if (stored && has(flash.book, WOODS, 2))
      flash.river = i ? Logbook{{12, 0, 5}, MILL} : Logbook{{12, 10, 0}, FERRY};
    if (stored) flash.marks = {uint8_t(rng.pct(60) ? RIVER_RIM | MINE_RIM : rng.pct(50) ? RIVER_RIM : 0), (uint8_t)rng.below(BOARDS)};
    seal(flash);
    boot(0);
  }
  const Book& book() const { return ((*g).*member(Shown{})).book; }
  const party::Party& party() const { return (*g).*member(Pact{}); }
  bool on(const char* screen) const { return !off && !strcmp(g->screenName(), screen); }
  bool playing() const { return !off && !on("dawn_pick") && !on("dawn_pair") && !on("dawn_won"); }

  void boot(uint32_t t) {
    g = std::make_unique<Game>();
    finger = {};
    press = 0; lean = {}; off = false;
    writeAt = t + SAVE_MS; actAt = t + 500 + rng.below(2000); next = t;
    const SaveSlot slot = {&flash, stored ? sizeof flash : 0};
    AppEnter e{&who, &who, &slot, 1, 0, clock0 + t};
    e.svc = own.svc();
    g->enter(e);
  }
  // Power gone: whatever the shell had not written is lost.
  void cut(uint32_t t, uint32_t ms) { off = true; onAt = t + ms; link.stop(); g.reset(); }

  void write(uint32_t t) {
    const void* data;
    size_t n;
    if (!g->takeSave(&data, &n, true)) return;
    writeAt = t + SAVE_MS;
    Save s;
    assert(n == sizeof s);
    memcpy(&s, data, sizeof s);
    assert(os::save::mine(&s, sizeof s, MAGIC, SAVE_VERSION) && good(s.book) && s.river.valid() && s.marks.valid());
    assert((s.marks.rims & flash.marks.rims) == flash.marks.rims);
    for (int i = 0; i < 3; ++i) assert(s.river.clear[i] >= flash.river.clear[i]);
    if (flash.river.ending) assert(s.river.ending == flash.river.ending);
    if (stored && !holds(s.book, flash.book)) {
      say("flash had", flash.book); say("now writes", s.book);
      assert(!"a save lost something it had");
    }
    flash = s;
    stored = true;
  }
  void tap(float x, float y) {
    press = 3;
    px = (int)std::clamp(x, 24.f, 136.f);
    py = (int)std::clamp(y, 24.f, 128.f);
  }

  Point aim(int me, Point self) {
    const auto& s = (*g).*member(Shown{});
    using Phase = decltype(s.phase);
    switch (s.phase) {
      case Phase::FIELD: {
        const Cell way = ((*g).*member(Way{}))(self);
        return way.x < 0 ? self : center(way);
      }
      case Phase::HONEY: return {80, 86};
      case Phase::CHASE: return me == s.bun.lure ? Point{54, 49} : Point{32, 81};
      case Phase::NET: case Phase::PULL: return {me ? 126.f : 34.f, 82};
      case Phase::RIVER: return {self.x, rng.pct(50) ? 50.f : 116.f};
      case Phase::TRIAL: return {rng.pct(50) ? 35.f : 125.f, rng.pct(50) ? 50.f : 110.f};
      default: return goal(me, std::min<int>(s.hero[me].done, STAGES - 1));
    }
  }

  void quest() {
    if (on("dawn_mine")) tap(rng.range(16, 144), rng.pct(50) ? 100 : 45);  // the rocks, a post or the hole
    else if (rng.pct(30)) tap(80, 118);  // the gate
    else tap(rng.range(16, 144), rng.range(40, 125));
  }

  // In the valley: mostly after the guide's star, sometimes anywhere, now and then the map or a brush on Back.
  void walk() {
    const auto& s = (*g).*member(Shown{});
    const int me = std::max(0, party().selfIndex());
    const Point view = ((*g).*member(View{}))(), self = s.hero[me].point();
    if (on("dawn_trips")) {
      if (rng.pct(30)) {
        if (rng.pct(33)) tap(80, 85);
        else if (rng.pct(50)) tap(102, 51);
        else tap(58, 51);
      } else { press = 3; px = 80; py = 12; }
      return;
    }
    if (on("dawn_river") || on("dawn_mine")) return quest();
    if (on("dawn_map") || on("dawn_tale")) {   // the map: another quest, or close it
      if (rng.pct(30)) tap(59, 130); else tap(80, 60);
      return;
    }
    const uint32_t odd = rng.below(100);
    if (odd < 3) { tap(124, 35); return; }
    if (odd < 5) { press = 5; px = 80; py = 12; return; }
    Point to = aim(me, self);
    if (rng.pct(20)) to = {self.x + (float)rng.below(121) - 60, self.y + (float)rng.below(121) - 60};
    if (!tilted) { tap(to.x - view.x, to.y - view.y); return; }
    const float d = std::max(1.f, distance(to, self));
    lean = {(to.x - self.x) * 340 / d, (to.y - self.y) * 340 / d};
    if (s.hero[me].leveling) lean = {};
  }
  void act(uint32_t t) {
    if (press || t < actAt) return;
    actAt = t + 400 + rng.below(900);
    if (on("dawn_pick")) { tilted = rng.pct(50); lean = {}; tap(tilted ? 110 : 50, 112); }
    else if (on("dawn_won")) { dawns++; tap(80, 114); }
    else if (on("dawn_pair")) { lean = {}; tap(80, 100); }
    else if (still) lean = {};
    else walk();
  }
  void frame(uint32_t t, bool draw) {
    act(t);
    Input in = finger.step(press > 0, px, py, clock0 + t);
    if (press) press--;
    const tilt::Grav hand = grip::gravityFor((int)lean.x, (int)lean.y, grip::FLAT);
    in.gx = (int16_t)hand.x; in.gy = (int16_t)hand.y; in.gz = (int16_t)hand.z;
    g->update(0, clock0 + t, in);
    if (draw) g->render();
    if (g->wantsHome()) boot(t);
    if ((int32_t)(t - writeAt) >= 0 || (g->saveUrgent() && t + SAVE_MS - writeAt >= URGENT_MS)) write(t);
  }
  Sight sight() const {
    const auto& s = (*g).*member(Shown{});
    const Point v = ((*g).*member(View{}))();
    return {party().session(), s.epoch, s.book.zone, s.phase, (int)v.x, (int)v.y,
            {s.hero[0].x, s.hero[0].y, s.hero[1].x, s.hero[1].y},
            s.trial.ms, s.trial.hold, s.trial.reversed, s.trial.stage, s.trial.step, s.trial.choice, s.trial.flags,
            s.bun.ms, s.bun.x, s.bun.y, s.bun.lure, s.bun.gate,
            on("dawn_river") ? os::crc32(&s.river, sizeof s.river) : on("dawn_mine") ? os::crc32(&s.mine, sizeof s.mine) : 0};
  }
};

struct Room {
  const chaos::Faults& f;
  Figures& fig;
  chaos::Bus bus;
  chaos::Weather weather;
  chaos::Rng rng, fate;
  std::vector<std::unique_ptr<Board>> b;
  uint32_t t = 0, breakAt, backAt = 0;
  int breaks;
  uint8_t game = 0;   // Dawn's id on the air, once a board has said it
  Room(uint32_t seed, const chaos::Faults& faults, Figures& figures)
      : f(faults), fig(figures), rng(chaos::stream(seed)), fate(chaos::stream(seed ^ 0xDA3)) {
    bus.stats = &fig.air;
    for (int i : {0, 1}) b.push_back(std::make_unique<Board>(Air{bus, f, &fig.air, &weather, seed}, i));
    breaks = (int)fate.below(4);
    breakAt = 12000 + fate.below(20000);
  }
  // The guest's view is one the host has shown, at or after the last one it showed.
  void look() {
    for (int i : {0, 1}) {
      Board& me = *b[(size_t)i];
      if (!me.playing()) continue;
      const Sight now = me.sight();
      if (now.session != me.last.session && !me.party().selfIndex()) {
        auto frame = (*me.g).*member(Shown{});
        assert(member(Valid{})(&frame, sizeof frame));
        frame.book.visited = 0;  // Never let a local save redirect a validated view.
        assert(!member(Valid{})(&frame, sizeof frame));
      }
      if (now.session != me.last.session) fig.pairs++;
      else if (now.zone != me.last.zone) fig.areas++;
      me.last = now;
      if (!me.party().selfIndex()) {
        if (me.seen.empty() || !(me.seen.back() == now)) me.seen.push_back(now);
        continue;
      }
      const auto& host = b[(size_t)(1 - i)]->seen;
      size_t k = me.at;
      while (k < host.size() && !(host[k] == now)) k++;
      if (k == host.size()) {
        fprintf(stderr, "  at %u ms the guest shows session %x epoch %d zone %d phase %d view %d,%d\n", t, now.session,
                now.epoch, now.zone, now.phase, now.x, now.y);
        assert(!"the guest shows a view the host never had, or an older one");
      }
      me.at = k;
    }
  }
  // The pair comes apart: power, range, or a kid holding Back.
  void part() {
    if (backAt && t >= backAt) { b[0]->port.away = 0; backAt = 0; }
    for (auto& p : b) if (p->off && t >= p->onAt) { p->clock0 = p->rng.below(3000) - t; p->boot(t); }
    if (!breaks || t < breakAt) return;
    breaks--;
    breakAt = t + 12000 + fate.below(20000);
    Board& p = *b[fate.below(2)];
    if (p.off) return;
    fig.breaks++;
    const uint32_t how = fate.below(3), ms = 1000 + fate.below(9000);
    static const char* const HOW[] = {"loses power", "is out of range", "leaves"};
    if (chaos::trace()) fprintf(stderr, "  %u ms: board %d %s\n", t, p.who.id, HOW[how]);
    if (how == 0) p.cut(t, ms);
    else if (how == 1) { b[0]->port.away = 1; backAt = t + ms; }
    else { p.press = 60; p.px = 80; p.py = 12; }
  }
  void step() {
    chaos::strangers(bus, rng, f, STEP_MS, {party::MAGIC, party::VERSION, game});
    for (auto& p : b) {
      if (p->off) continue;
      if (const uint8_t id = p->party().*member(GameByte{})) game = id;
      p->link.pump(t);
      if (p->link.stalled() || t < p->next) continue;
      p->next = t + p->period;
      p->frame(t, (t / STEP_MS) % 200 < 4);
      if (f.agree) look();   // a flipped bit in hostile air may still pass for a place
    }
    t += STEP_MS;
  }
};

// The air calms, everyone is on and in range, and they pair again until both play and agree. False: they never did.
bool settle(Room& r) {
  r.breaks = 0;
  for (auto& p : r.b) { p->link.calm(); p->onAt = r.t; }
  if (r.backAt) r.backAt = r.t;
  Board &a = *r.b[0], &b = *r.b[1];
  const uint32_t end = r.t + CALM_MS;
  for (uint32_t since = r.t; r.t < end; r.step()) {
    r.part();
    a.still = b.still = a.playing() && b.playing() && a.party().session() == b.party().session();
    if (!a.still) since = r.t;
    // Different still: the last find is on its way.
    if (r.t - since >= STILL_MS && !memcmp(&a.book(), &b.book(), sizeof(Book))) return true;
  }
  return false;
}

// Each write preserves local checkpoints. After pairing, both sides must have the union.
// The first ending belongs to the profile and can differ.
bool sharedProgress(const Save& a, const Save& b) {
  return !memcmp(&a.book, &b.book, sizeof a.book) &&
         !memcmp(a.river.clear, b.river.clear, sizeof a.river.clear) &&
         !memcmp(&a.marks, &b.marks, sizeof a.marks);
}

void room(uint32_t seed, const chaos::Faults& f, Figures& fig) {
  Room r(seed, f, fig);
  Book before{}, all{};
  for (auto& p : r.b) combine(before, p->flash.book);
  while (r.t < ROUGH_MS) { r.part(); r.step(); }
  for (auto& p : r.b) combine(all, p->flash.book);
  const bool settled = settle(r);
  if (!f.agree) return;   // hostile air: surviving it with every save whole is the test
  for (auto& p : r.b) if (!p->off) p->write(r.t);
  const Save &a = r.b[0]->flash, &c = r.b[1]->flash;
  const bool same = settled && sharedProgress(a, c) && holds(a.book, all);
  if (chaos::trace() || !same) {
    say("either had", all); say("board 0", a.book); say("board 1", c.book);
    for (auto& p : r.b) fprintf(stderr, "  board %d ends on %s\n", p->who.id, p->off ? "no power" : p->g->screenName());
  }
  assert(same && "in calm air both boards play on with one save, and it holds what either had");
  fig.finds += (uint64_t)(total(a.book) - total(before));
  for (auto& p : r.b) { fig.views += p->at; fig.dawns += p->dawns; }
}
void print(const Figures& fig) {
  auto u = [](uint64_t v) { return (unsigned long long)v; };
  printf("; %llu times paired, %llu times parted, %llu finds, %llu doors, %llu dawns, %llu host views matched on the guest",
         u(fig.pairs / 2), u(fig.breaks), u(fig.finds), u(fig.areas / 2), u(fig.dawns / 2), u(fig.views));
  chaos::report(fig.air);
}
}  // namespace

int main(int argc, char** argv) {
  static uint16_t fb[gfx565::W * gfx565::H];
  gfx565::target(fb);
  return chaos::sweep(argc, argv, 18, chaos::PROFILES, chaos::Job<chaos::Faults, Figures>{room, print});
}
