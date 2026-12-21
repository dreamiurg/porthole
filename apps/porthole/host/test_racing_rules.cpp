// Racing's pure rules: every track finishes for any driver, places are stable and locked once, and the speed,
// inventory, jump and rocket rules from the design brief hold at their boundaries.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "games/racing/race.h"

using namespace racing;

namespace {
// A driver who holds the middle of the road against the bend: what a kid steering by eye does.
float follow(const Race& r, float aim) {
  const Car& p = r.car[PLAYER];
  const float feed = curve(*r.track, p.dist) * DRIFT * p.speed * p.speed / STEER_RATE;
  const float s = (aim - p.x) * 2.5f + feed;
  return s < -1 ? -1 : s > 1 ? 1 : s;
}
struct Result { uint32_t ms; int place; bool finished; uint32_t lapMs[LAPS]; };
Result run(int track, int style, uint32_t seed, int level = 0) {   // style 0 idle, 1 steady, 2 steady + every action
  Race r;
  start(r, TRACK[track], seed, level);
  Result out{};
  int lap = 1;
  for (int n = 0; n < 60 * 60 * 50 && r.phase != Phase::Finished; n++) {
    Controls c;
    if (style) c.steer = follow(r, 0.1f * sinf(n / 200.0f));
    if (style == 2) { c.boost = n % 97 == 0; c.rocket = n % 61 == 0; }
    step(r, c);
    if (lapOf(r, PLAYER) != lap) { out.lapMs[lap - 1] = r.raceMs; lap = lapOf(r, PLAYER); }
    assert(r.inventory[BOOST] <= MAX_INVENTORY && r.inventory[ROCKET] <= MAX_INVENTORY);
    assert(r.car[PLAYER].speed >= 0 && r.car[PLAYER].speed <= BOOST_CAP + 1e-4f);
    assert(fabsf(r.car[PLAYER].x) <= RAIL + 1e-4f);
  }
  out.ms = r.car[PLAYER].finishMs; out.place = r.place; out.finished = r.phase == Phase::Finished;
  // Lap times add up to the finish, less the run from the grid to the line, and the best is one of them.
  const uint32_t sum = r.lapMs[0] + r.lapMs[1] + r.lapMs[2];
  assert(r.lapMs[0] && r.lapMs[1] && r.lapMs[2] && sum < r.car[PLAYER].finishMs && r.car[PLAYER].finishMs - sum < 5000);
  assert(bestLap(r) == std::min(r.lapMs[0], std::min(r.lapMs[1], r.lapMs[2])));
  return out;
}

void everyTrackFinishes() {
  for (int t = 0; t < TRACKS; t++) {
    const Result idle = run(t, 0, 7), steady = run(t, 1, 7), busy = run(t, 2, 7);
    printf("%-16s idle %5.1fs %d | steady %5.1fs %d (lap1 %4.1fs) | actions %5.1fs %d\n", TRACK[t].name,
           idle.ms / 1000.0, idle.place, steady.ms / 1000.0, steady.place, steady.lapMs[0] / 1000.0,
           busy.ms / 1000.0, busy.place);
    assert(idle.finished && steady.finished && busy.finished);   // even hands off, the player finishes
    assert(idle.place == 4);                                     // ... and fourth is a finish, not a failure
    assert(steady.ms < idle.ms);
    // Even the rivals at their slowest and most courteous beat a kid who never steers; the same seed and level is the
    // same race, to the millisecond.
    // Over many seeds: a rival's bad day must never hand a race to the idle kid (one seed once hid that), at any level.
    for (uint32_t seed = 1; seed <= 30; seed++)
      for (int level = LEVEL_MIN; level <= LEVEL_MAX - LEVEL_SHIFT[t]; level++) assert(run(t, 0, seed, level).place == 4);
    assert(run(t, 2, 11, LEVEL_MIN).ms == run(t, 2, 11, LEVEL_MIN).ms);
  }
}

// The level after a finished race: a win steps up one (two after a runaway), a loss at 0 or below steps down two,
// from 1..LEVEL_GENTLE lands at 0, above that at -2 while the rung is at most LEVEL_EASY (behind, those levels race
// alike and below 0 the rivals are slower), and from a higher rung steps down LEVEL_HIGH_LOSS; always inside
// LEVEL_MIN..LEVEL_MAX. A level out of range is clamped when the race starts.
void levels() {
  assert(nextLevel(-3, 2, 1, false) == -2 && nextLevel(-3, 2, 1, true) == -1 && nextLevel(-3, 2, 2, false) == -5);
  assert(nextLevel(1, 2, 2, false) == 0 && nextLevel(LEVEL_GENTLE, 2, 4, false) == 0);
  // Snow Track (2 rungs up): 4..7 sit on rungs 6..9, so a loss there goes to -2; from 8 (rung 10) it steps down three.
  assert(nextLevel(LEVEL_GENTLE + 1, 2, 2, false) == -2 && nextLevel(LEVEL_EASY - 2, 2, 4, false) == -2);
  assert(nextLevel(LEVEL_EASY - 1, 2, 2, false) == LEVEL_EASY - 1 - LEVEL_HIGH_LOSS);
  assert(nextLevel(LEVEL_MAX, 2, 1, true) == LEVEL_MAX && nextLevel(LEVEL_MIN + 1, 2, 3, false) == LEVEL_MIN);
  // A losing streak from each track's top: Desert 14 ... 2, 0; Industrial 15 ... 3, 0; Snow 19 ... 7, -2; Night 16
  // ... 4, -2 (Night's 4 sits on rung 9). Every track's 0 and below and 1..3 lose alike.
  const int streak[TRACKS][2] = {{0, 5}, {0, 5}, {-2, 5}, {-2, 5}};   // where it ends, after how many losses
  for (int t = 0; t < TRACKS; t++) {
    int level = clampLevel(LEVEL_MAX, t), losses = 0;
    assert(nextLevel(level, t, 3, false) == level - LEVEL_HIGH_LOSS);
    while (level > 0) { level = nextLevel(level, t, 4, false); losses++; }
    assert(level == streak[t][0] && losses == streak[t][1]);
    assert(nextLevel(LEVEL_GENTLE, t, 2, false) == 0 && nextLevel(0, t, 2, false) == -2 && nextLevel(-1, t, 2, false) == -3);
  }
}
void ladder() {
  Race r;
  r.raceMs = 100; r.firstMs = 60;
  assert(runaway(r));   // led exactly 60% of the race: a runaway, even with a rival close behind at the line
  r.firstMs = 59;
  assert(!runaway(r));
  start(r, TRACK[1], 1, 0);   // Industrial Ruins sits LEVEL_SHIFT rungs up the ladder, one rung a level all the way down
  assert(r.rung == LEVEL_SHIFT[1] && r.car[1].boosts == MAX_INVENTORY && !r.car[3].boosts);
  start(r, TRACK[1], 1, -2);   // below 0 the rivals are slower on every track, still with charges
  assert(r.rung == LEVEL_SHIFT[1] - 2 && r.car[3].top < 1 && r.car[1].boosts > 0);
  start(r, TRACK[1], 1, -LEVEL_SHIFT[1]);   // the shift spent: no charges
  assert(r.rung == 0 && !r.car[1].boosts && !r.car[2].boosts && !r.car[3].boosts);
  start(r, TRACK[1], 1, LEVEL_MAX);   // a level past the ladder's last rung is that rung
  assert(r.level == LEVEL_MAX - LEVEL_SHIFT[1] && r.rung == LEVEL_MAX);
}
// Both ends of the ladder on Desert Canyon: the bottom slows the rivals, never the kid; level 0 and the top.
void ladderEnds() {
  Race r;
  start(r, TRACK[0], 1, LEVEL_MIN - 5);
  assert(r.level == LEVEL_MIN && r.car[PLAYER].top == 1 && r.car[3].top < 1);   // slower rivals, never the kid
  start(r, TRACK[0], 1, 0);   // Desert Canyon's level 0 sits on rung 7: the slower two hold three charges, the
  assert(r.rung == LEVEL_SHIFT[0] && r.car[1].boosts == MAX_INVENTORY && r.car[2].boosts == MAX_INVENTORY);
  assert(r.car[3].boosts == 1);   // pace-setter one (charges follow the part, not the color: variety)
  start(r, TRACK[0], 1, LEVEL_MAX);   // the top: three charges each, like the kid's cap, and nobody faster than the kid
  for (int i = 1; i < CARS; i++) assert(r.car[i].boosts == MAX_INVENTORY && r.car[i].top < 1 + 1e-6f);
  assert(r.car[1].top < 1 && r.car[2].top < 1);
}

// Every race shuffles the three colors over the rivals' parts and gives each rival its own day: over many seeds every
// color plays every part, the forms spread across their band and each part stays in its own (the slowest never
// careful, nobody past the kid). The same seed is the same field.
void dayInBands(const Car& c, const Car& again, int i) {   // rival i's day, inside its part's bands, the same each time
  assert(c.paint >= 1 && c.paint < CARS);
  assert(fabsf(c.top - RIVAL_TOP[i - 1]) <= RIVAL_FORM[i - 1] + 1e-6f && c.top <= RIVAL_CAP[i - 1]);
  assert(c.cut >= RIVAL_CUT_MIN && c.cut <= RIVAL_CUT_MAX);
  assert(c.wobbleOdds >= RIVAL_WOBBLE_MIN && c.wobbleOdds <= RIVAL_WOBBLE_MAX);
  assert(RIVAL_CAREFUL[i - 1] || !c.careful);
  assert(again.paint == c.paint && again.top == c.top && again.cut == c.cut);
}
void variety() {
  int plays[CARS][CARS] = {}, careless = 0, jittery = 0;
  float lo = 1, hi = 0, cutLo = 1, cutHi = 0;
  for (uint32_t seed = 1; seed <= 300; seed++) {
    Race r, again;
    start(r, TRACK[0], seed, 0);
    start(again, TRACK[0], seed, 0);
    int seen = 0;
    for (int i = 1; i < CARS; i++) {
      const Car& c = r.car[i];
      assert(!(seen & (1 << c.paint)));
      seen |= 1 << c.paint;
      plays[c.paint][i]++;
      dayInBands(c, again.car[i], i);
      careless += !c.careful; jittery += c.wobbleOdds == RIVAL_WOBBLE_MIN;
      cutLo = fminf(cutLo, c.cut); cutHi = fmaxf(cutHi, c.cut);
      if (i == 2) { lo = fminf(lo, c.top); hi = fmaxf(hi, c.top); }   // the middle part: room both ways
    }
  }
  for (int p = 1; p < CARS; p++) for (int i = 1; i < CARS; i++) assert(plays[p][i] > 70);   // about 100 each
  assert(hi - lo > RIVAL_FORM[1] && cutHi - cutLo > (RIVAL_CUT_MAX - RIVAL_CUT_MIN) / 2);
  assert(careless > 350 && careless < 550 && jittery > 50);   // 300 slowest + about a quarter of the others
}

void countdownFreezes() {
  Race r;
  start(r, TRACK[0], 3, 0);
  const float d = r.car[PLAYER].dist;
  Controls c; c.boost = c.rocket = true; c.steer = 1;
  for (uint32_t t = 0; t + STEP_MS < COUNTDOWN_MS; t += STEP_MS) step(r, c);
  assert(r.phase == Phase::Countdown && r.car[PLAYER].dist == d && r.car[PLAYER].x == 0.35f);
  assert(r.inventory[BOOST] == 1 && r.inventory[ROCKET] == 1 && r.rocketsFired == 0);
  step(r, Controls{});
  assert(r.phase == Phase::Racing && lapOf(r, PLAYER) == 1 && r.car[PLAYER].dist < 0);   // the grid is not a lap
}

void impactRule() {
  assert(hitSpeed(1.0f, CONTACT_LOSS) == 0.65f);
  assert(hitSpeed(0.10f, OBSTACLE_LOSS) == 0.10f);   // never lifts a slow car to the floor
  assert(hitSpeed(0.40f, OBSTACLE_LOSS) == HIT_FLOOR);
  bool ice = false;
  const Track& t = TRACK[0];
  assert(terrainCap(t, 0, 0, 1.2f, &ice) == OFFROAD_CAP);
  const Feature& mud = t.features[1];
  const float inMud = featureAt(t, mud) + 2;
  assert(terrainCap(t, 0, inMud, mud.x / 100.0f, &ice) == SLOW_CAP && !ice);
  assert(terrainCap(t, 0, inMud, -1.3f, &ice) == OFFROAD_CAP);   // strongest cap, not a product
  const Feature& patch = TRACK[2].features[1];
  ice = false;
  terrainCap(TRACK[2], 0, featureAt(TRACK[2], patch) + 2, patch.x / 100.0f, &ice);
  assert(ice);
}

Race racingAt(int track, float dist, float x, int level = 0) {
  Race r;
  start(r, TRACK[track], 5, level);
  r.phase = Phase::Racing;
  for (Car& c : r.car) { c.dist = -500; c.speed = 0; }   // rivals out of the way
  r.car[PLAYER].dist = dist; r.car[PLAYER].x = x; r.car[PLAYER].speed = 1;
  return r;
}

void boostAndTerrain() {
  Race r = racingAt(0, 100, 0);
  Controls press; press.boost = true;
  step(r, press);
  assert(r.inventory[BOOST] == 0 && r.car[PLAYER].boostMs > 0);
  step(r, press);   // an empty or active boost spends nothing
  assert(r.inventory[BOOST] == 0);
  for (int i = 0; i < 40; i++) step(r, Controls{});
  assert(r.car[PLAYER].speed > 1.2f);
  r.inventory[BOOST] = 1;
  const uint32_t left = r.car[PLAYER].boostMs;
  step(r, press);   // pressing during a boost neither spends nor queues
  assert(r.inventory[BOOST] == 1 && r.car[PLAYER].boostMs < left);
  // Boost is no immunity to terrain: off the road the lower cap wins.
  r.car[PLAYER].x = 1.25f;
  for (int i = 0; i < 40; i++) step(r, Controls{});
  assert(r.car[PLAYER].speed <= OFFROAD_CAP + 0.01f);
}

void obstacleOnce() {
  const Track& t = TRACK[0];
  const Feature& rock = t.features[5];
  assert(rock.kind == Kind::Obstacle);
  Race r = racingAt(0, featureAt(t, rock) - 10, rock.x / 100.0f);
  int hits = 0;
  for (int i = 0; i < 100; i++) {
    const uint32_t before = r.impacts;
    step(r, Controls{});
    hits += r.impacts != before;
  }
  assert(hits == 1);   // one loss per contact, then eased out of the rock rather than trapped
  assert(fabsf(r.car[PLAYER].x - rock.x / 100.0f) >= rock.w / 100.0f + CAR_HALF_W - 0.05f);
}

// The Pro rungs change the track, never the rivals: a Pro hazard is not there below its rung (no hit, no slow-down)
// and is from it up, and every track's levels reach each of its rungs.
void proHazards() {
  Race top, pro;
  start(top, TRACK[0], 1, LADDER_RUNGS);
  start(pro, TRACK[0], 1, LEVEL_MAX);
  for (int i = 1; i < CARS; i++)
    assert(pro.car[i].top == top.car[i].top && pro.car[i].boosts == top.car[i].boosts && pro.car[i].refill == top.car[i].refill);
  for (int t = 0; t < TRACKS; t++) {
    const Track& k = TRACK[t];
    for (int f = 0; f < k.nFeatures; f++) {
      const Feature& o = k.features[f];
      if (!o.rung) continue;
      for (int rung : {o.rung - 1, (int)o.rung}) {
        const int level = rung - LEVEL_SHIFT[t];
        assert(level <= LEVEL_MAX - LEVEL_SHIFT[t]);
        Race r = racingAt(t, featureAt(k, o) - 10, o.x / 100.0f, level);
        assert(r.rung == rung);
        float slowest = 1;
        for (int i = 0; i < 30; i++) { step(r, Controls{}); slowest = fminf(slowest, r.car[PLAYER].speed); }
        if (o.kind == Kind::Obstacle) assert((r.impacts == 1) == (rung == o.rung));
        else assert((slowest < SLOW_CAP + 0.05f) == (rung == o.rung));
      }
    }
  }
}

void jumpsAndPickups() {
  const Track& t = TRACK[0];
  const Feature& ramp = t.features[3];
  assert(ramp.kind == Kind::Ramp && t.features[4].raised);
  Race r = racingAt(0, featureAt(t, ramp) - 5, ramp.x / 100.0f);
  r.inventory[BOOST] = 0;
  int air = 0;
  for (int i = 0; i < 60; i++) { step(r, Controls{}); air += airborne(r.car[PLAYER]); }
  assert(r.jumps == 1 && air == (int)(AIR_MS / STEP_MS));   // one fixed hop
  assert(r.inventory[BOOST] == 1);                           // the raised pickup is reached only in the air
  // The flat bypass: no jump, and the raised pickup stays out of reach.
  Race b = racingAt(0, featureAt(t, ramp) - 5, 0.5f);
  b.inventory[BOOST] = 0;
  for (int i = 0; i < 60; i++) step(b, Controls{});
  assert(b.jumps == 0 && b.inventory[BOOST] == 0);
  // A full inventory leaves the gate for a later lap and says so.
  const Feature& g = t.features[0];
  Race f = racingAt(0, featureAt(t, g) - 3, g.x / 100.0f);
  f.inventory[BOOST] = MAX_INVENTORY;
  for (int i = 0; i < 20; i++) step(f, Controls{});
  assert(f.inventory[BOOST] == MAX_INVENTORY && f.fullMs[BOOST] > 0 && f.pickups == 0);
  // At boost speed a gate is still collected exactly once.
  Race q = racingAt(0, featureAt(t, g) - 3, g.x / 100.0f);
  q.inventory[BOOST] = 0; q.car[PLAYER].speed = BOOST_CAP; q.car[PLAYER].boostMs = BOOST_MS;
  for (int i = 0; i < 20; i++) step(q, Controls{});
  assert(q.inventory[BOOST] == 1 && q.pickups == 1);
}

void rockets() {
  Race r = racingAt(0, 100, 0);
  Car& target = r.car[2];   // the rival whose lane is the middle
  target.dist = 140; target.x = 0; target.speed = 1;
  Controls fire; fire.rocket = true;
  step(r, fire);
  step(r, fire);   // cooldown: the second press spends nothing
  assert(r.rocketsFired == 1 && r.inventory[ROCKET] == 0);
  float slowest = 1;
  uint32_t shook = 0;   // the hit shows on the car it slowed (render: a shake and a flash), and only there
  for (int i = 0; i < 100; i++) {
    step(r, Controls{}); slowest = fminf(slowest, target.speed);
    shook = shook > target.struckMs ? shook : target.struckMs;
    assert(!r.car[1].struckMs && !r.car[3].struckMs && !r.car[PLAYER].struckMs);
  }
  assert(r.rocketHits == 1 && r.struck[2] == 1 && slowest < 0.7f && !target.finished);
  assert(shook > STRUCK_MS - 2 * STEP_MS && !target.struckMs);   // shown at once, then gone in STRUCK_MS
  for (int i = 0; i < 160; i++) step(r, Controls{});
  assert(target.speed > 0.9f);   // recovers by itself: no destruction
  // A miss despawns at the end of its life; an empty rack fires nothing.
  Race m = racingAt(0, 100, 0.8f);
  step(m, fire);
  for (int i = 0; i < 80; i++) step(m, Controls{});
  assert(m.rocketsFired == 1 && m.rocketHits == 0 && !m.rocket[0].live);
  step(m, fire);
  assert(m.rocketsFired == 1);
}

// A race together: the other kid's rocket slows a rival like the player's own; the rivals drive on after the player's
// finish only when asked to.
void together() {
  Race r = racingAt(0, 100, 0);
  r.car[1].speed = 1; r.car[1].protectMs = 0;
  strike(r, 1);
  assert(r.car[1].speed < 0.7f && r.rocketHits == 0 && r.car[1].struckMs == STRUCK_MS);   // the other kid's hit shows too
  strike(r, PLAYER); strike(r, CARS);   // never the player, never off the end
  Race f = racingAt(0, 3 * r.track->length - 1, 0);
  f.car[PLAYER].speed = 1;
  for (int i = 0; i < 10; i++) step(f, Controls{});
  assert(f.phase == Phase::Finished);
  const float rival = f.car[1].dist;
  step(f, Controls{});
  assert(f.car[1].dist == rival);
  f.keepField = true;
  const float home = f.car[PLAYER].dist;
  for (int i = 0; i < 10; i++) step(f, Controls{0, true, true});
  assert(f.car[1].dist > rival && f.car[PLAYER].dist == home && f.rocketsFired == 0);
}

void contactOnce() {
  Race r = racingAt(0, 100, 0);
  Car& o = r.car[2];
  o.dist = 104; o.x = 0.05f; o.speed = 0.6f;
  int hits = 0, last = -100;
  for (int i = 0; i < 60; i++) {
    const uint32_t b = r.impacts;
    step(r, Controls{});
    if (r.impacts == b) continue;
    assert(i - last >= (int)(PROTECT_MS / STEP_MS));   // never a loss every frame while still touching
    hits++; last = i;
  }
  assert(hits >= 1);
}

void finishOrder() {
  Race r;
  start(r, TRACK[0], 9, 0);
  r.phase = Phase::Racing;
  const float line = LAPS * TRACK[0].length;
  r.car[1].dist = line - 1; r.car[2].dist = line - 1; r.car[3].dist = line - 100;
  r.car[1].speed = r.car[2].speed = r.car[1].top = r.car[2].top = 1; r.car[1].x = -0.6f; r.car[2].x = 0.6f;
  for (int i = 0; i < 5; i++) step(r, Controls{});
  assert(r.car[1].finished && r.car[2].finished && r.finishedCount == 2);
  assert(placeOf(r, 1) == 1 && placeOf(r, 2) == 2);   // same crossing time: grid order, no flicker
  r.car[PLAYER].dist = line - 0.5f; r.car[PLAYER].speed = 1; r.car[PLAYER].x = 0;
  step(r, Controls{});
  assert(r.phase == Phase::Finished && r.place == 3);
  const uint32_t ms = r.car[PLAYER].finishMs;
  r.car[3].dist = line + 50;   // anything after the line changes nothing
  step(r, Controls{});
  assert(r.place == 3 && r.car[PLAYER].finishMs == ms);
}

// A rival spends a Boost only while chasing, the kid 3-40 m ahead of it: never far behind, never in front, never
// twice at once, and with the kid's own cap and duration.
void rivalBoosts() {
  Race r = racingAt(0, 100, 0, LEVEL_MAX);
  Car& c = r.car[3];
  c.dist = 100 - 45; c.x = 0.6f; c.speed = 1;   // the kid 45 m ahead: too far
  step(r, Controls{});
  assert(c.boosts == MAX_INVENTORY && !c.boostMs);
  c.dist = r.car[PLAYER].dist + 10;   // ahead of the kid
  step(r, Controls{});
  assert(c.boosts == MAX_INVENTORY && !c.boostMs);
  c.dist = r.car[PLAYER].dist - 2;   // alongside
  step(r, Controls{});
  assert(c.boosts == MAX_INVENTORY && !c.boostMs);
  c.dist = r.car[PLAYER].dist - 20;   // chasing: one charge, the kid's boost
  step(r, Controls{});
  assert(c.boosts == MAX_INVENTORY - 1 && c.boostMs == BOOST_MS);
  for (int i = 0; i < 40; i++) { c.dist = r.car[PLAYER].dist - 20; step(r, Controls{}); }
  assert(c.boosts == MAX_INVENTORY - 1 && c.speed <= BOOST_CAP + 1e-4f);   // none spent during a boost
  Car& d = r.car[2];   // a second chaser waits out RIVAL_BOOST_GAP_MS after the first boost: they never gang up
  d.x = -0.6f; d.speed = 1;
  int since = 40;   // steps since the first rival's boost
  while (!d.boostMs && since < 500) { d.dist = r.car[PLAYER].dist - 25; step(r, Controls{}); since++; }
  assert(since == (int)(RIVAL_BOOST_GAP_MS / STEP_MS));
  // The refill levels, one rival a level in LADDER_REFILL order; such a rival takes its charges back at the lap line.
  for (int level = LADDER_RUNGS - 3; level <= LADDER_RUNGS; level++) {   // as rungs
    Race q = racingAt(0, 100, 0, level - LEVEL_SHIFT[0]);
    for (int k = 0; k < 3; k++) assert(q.car[LADDER_REFILL[k]].refill == (level > LADDER_RUNGS - 3 + k));
    Car& e = q.car[LADDER_REFILL[0]];
    e.boosts = 0; e.dist = TRACK[0].length - 2; e.speed = 1;   // ahead of the kid: nothing to chase
    for (int i = 0; i < 10; i++) step(q, Controls{});
    assert(e.boosts == (level > LADDER_RUNGS - 3 ? MAX_INVENTORY : 0));
  }
}

// A competent driver: steers its favourite line around cars and hazards ahead, presses Boost after a seeded 0.2-1.2 s
// reaction whenever it holds a charge, and fires when a rival is lined up. Line and reaction vary driver to driver.
float aimAround(const Race& r, float aim, float look = 40) {
  const Car& p = r.car[PLAYER];
  for (int i = 1; i < CARS; i++) {
    const Car& o = r.car[i];
    const float d = o.dist - p.dist;
    if (!o.finished && d > -2 && d < 24 && fabsf(o.x - aim) < 0.45f) aim = o.x > 0 ? o.x - 0.5f : o.x + 0.5f;
  }
  const Track& t = *r.track;
  for (int f = 0; f < t.nFeatures; f++) {
    const Feature& o = t.features[f];
    const float d = middleAhead(t, o, p.dist), ox = o.x / 100.0f, room = o.w / 100.0f + 0.25f;
    if (o.kind != Kind::Pickup && o.kind != Kind::Ramp && active(o, r.rung) && d > 0 && d < look && fabsf(aim - ox) < room) aim = ox > 0 ? ox - room : ox + room;
  }
  return std::max(-0.85f, std::min(0.85f, aim));
}
bool linedUp(const Race& r) {
  for (int i = 1; i < CARS; i++) {
    const float d = r.car[i].dist - r.car[PLAYER].dist;
    if (d > 5 && d < 50 && fabsf(r.car[i].x - r.car[PLAYER].x) < 0.15f) return true;
  }
  return false;
}
uint32_t next(uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }
const uint8_t FULL_KIT[PARTS] = {TIERS, TIERS, TIERS, TIERS, TIERS};   // Power 15
struct Drove { bool ran = false; int raced = 0; uint32_t ms = 0; };   // a runaway, the level clamped, the time
int competent(int track, uint32_t seed, int level, Drove* out = nullptr, const uint8_t* kit = nullptr) {
  Race r;
  start(r, TRACK[track], seed, level, kit);
  uint32_t s = seed * 2654435761u + 7;
  int wait = -1;
  const float lane = ((int)(next(s) % 61) - 30) / 100.0f;   // each driver's favourite line
  for (int n = 0; n < 60 * 60 * 50 && r.phase != Phase::Finished; n++) {
    Controls c;
    c.steer = follow(r, aimAround(r, lane));
    if (r.phase == Phase::Racing && r.inventory[BOOST] && !r.car[PLAYER].boostMs) {
      if (wait < 0) wait = (200 + (int)(next(s) % 1000)) / (int)STEP_MS;
      if (wait-- == 0) { c.boost = true; wait = -1; }
    }
    c.rocket = linedUp(r);
    step(r, c);
  }
  assert(r.phase == Phase::Finished);
  if (out) *out = {runaway(r), r.level, r.car[PLAYER].finishMs};   // r.level: as the game stores it
  return r.place;
}

// A kid driver: sees the road 300 ms late, judges a bend at 70% of what it needs, looks 30 m ahead and wobbles its
// line; boosts and fires like the competent driver.
int kid(int track, uint32_t seed, int level, const uint8_t* kit = nullptr) {
  Race r;
  start(r, TRACK[track], seed, level, kit);
  uint32_t s = seed * 2654435761u + 7;
  int wait = -1;
  const float lane = ((int)(next(s) % 61) - 30) / 100.0f;
  float seenX[16] = {}, seenFeed[16] = {}, wobble = 0;
  for (int n = 0; n < 60 * 60 * 50 && r.phase != Phase::Finished; n++) {
    const Car& p = r.car[PLAYER];
    seenX[n % 16] = p.x;
    seenFeed[n % 16] = curve(*r.track, p.dist) * DRIFT * p.speed * p.speed / STEER_RATE;
    const int late = n >= 15 ? (n - 15) % 16 : 0;   // 15 steps: 300 ms
    if (n % 50 == 0) wobble = ((int)(next(s) % 41) - 20) / 100.0f;
    Controls c;
    c.steer = std::max(-1.0f, std::min(1.0f, (aimAround(r, lane + wobble, 30) - seenX[late]) * 1.8f + 0.7f * seenFeed[late]));
    if (r.phase == Phase::Racing && r.inventory[BOOST] && !p.boostMs) {
      if (wait < 0) wait = (200 + (int)(next(s) % 1000)) / (int)STEP_MS;
      if (wait-- == 0) { c.boost = true; wait = -1; }
    }
    c.rocket = linedUp(r);
    step(r, c);
  }
  assert(r.phase == Phase::Finished);
  return r.place;
}
// The Pro rungs make a track harder, never easier: on every rung that switches a hazard on, the competent driver and
// the kid each place no better than on the rung below (places summed over N races, within TOLERANCE: the rivals are
// the same from LADDER_RUNGS up, so only the hazard differs).
void proNoEasier() {
  constexpr int N = 30, TOLERANCE = 2;
  auto places = [](int t, int rung, bool kidDriver) {
    int sum = 0;
    for (int k = 0; k < N; k++) {
      const uint32_t seed = 9000 + k * 7919u;
      sum += kidDriver ? kid(t, seed, rung - LEVEL_SHIFT[t]) : competent(t, seed, rung - LEVEL_SHIFT[t]);
    }
    return sum;
  };
  for (int t = 0; t < TRACKS; t++)
    for (int f = 0; f < TRACK[t].nFeatures; f++) {
      const int rung = TRACK[t].features[f].rung;
      for (int d = 0; rung && d < 2; d++) {
        const int below = places(t, rung - 1, d), on = places(t, rung, d);
        printf("%-16s Pro rung %d, %s: places %d, %d below (%d races)\n", TRACK[t].name, rung, d ? "kid" : "competent", on, below, N);
        assert(on >= below - TOLERANCE);
      }
    }
}
// Neighbouring levels race alike: a competent driver's wins move at most 20 in 40 a level from -4 to 4. Most steps are
// under 10 (25 points); two known cliffs reach 17-18 (2 races of headroom) and are held here so they grow no worse, for the game designer:
// where the slow-down starts (-1 to 0: even 0.35% off the pace-setter's top hands it the race) and Industrial Ruins'
// level 1, rung 7, the pace-setter's first Boost charge. A rung skipped a level (the old fade) made 19-20. Its own
// seeds, apart from the ones the levels were tuned on.
void neighbourLevels() {
  for (int t = 0; t < TRACKS; t++) {
    int last = -1;
    printf("%-16s competent driver, wins/40 at levels -4..4:", TRACK[t].name);
    for (int level = -4; level <= 4; level++) {
      int wins = 0;
      for (int k = 0; k < 40; k++) wins += competent(t, 3000 + k * 6007u, level) == 1;
      printf(" %d", wins);
      if (last >= 0) assert(abs(wins - last) <= 20);
      last = wins;
    }
    printf("\n");
  }
}
int climb(int t, const uint8_t* kit, int* wins, int* level) {   // 80 Auto races from level 0: wins in the last 40
  int settled = 0;
  *wins = 0; *level = 0;
  for (int k = 0; k < 80; k++) {
    Drove d;
    const int place = competent(t, 5000 + k * 104729u, *level, &d, kit);
    *wins += place == 1;
    settled += k >= 40 && place == 1;
    *level = clampLevel(nextLevel(d.raced, t, place, d.ran), t);
  }
  return settled;
}
// The rule the levels exist for: a competent driver climbing from level 0 keeps winning some races and losing others
// on every track once the level has settled (the last 40 of 80 races: 55-75% wins; today 55-70%, so a track's base
// strength can move a race or two either way before this fails).
void staircase() {
  for (int t = 0; t < TRACKS; t++) {
    int wins, level;
    const int settled = climb(t, nullptr, &wins, &level);
    printf("%-16s competent driver from level 0: %d/80 wins, %d of the last 40, level %+d\n", TRACK[t].name, wins, settled, level);
    assert(settled >= 22 && settled <= 30);
  }
}
// The garage buys a little, never the race (tune.h KIT_*): on every track a full kit (Power 15) makes a competent
// driver at most 1% quicker over a race (today 0.3-0.5%) and keeps its Hard wins at most 24/40 (today 18-24); a kid
// driver wins Hard at least 4 more races in 40 than stock (today +6 to +12) and still at most 24 (today 18-23); Auto
// still settles the competent driver into winning some and losing some (a few levels higher).
void fairKit() {
  for (int t = 0; t < TRACKS; t++) {
    double stock = 0, tuned = 0;
    int hard = 0, kidStock = 0, kidTuned = 0;
    for (int k = 0; k < 40; k++) {
      const uint32_t seed = 9000 + k * 7919u;
      Drove a, b;
      competent(t, seed, 0, &a);
      competent(t, seed, 0, &b, FULL_KIT);
      stock += a.ms; tuned += b.ms;
      hard += competent(t, seed, HARD_LEVEL[t], nullptr, FULL_KIT) == 1;
      kidStock += kid(t, seed, HARD_LEVEL[t]) == 1;
      kidTuned += kid(t, seed, HARD_LEVEL[t], FULL_KIT) == 1;
    }
    int wins, level;
    const int settled = climb(t, FULL_KIT, &wins, &level);
    const double gain = stock / tuned - 1;
    printf("%-16s Power 15: %.2f%% quicker, Hard %d/40; kid Hard %d -> %d/40; Auto %d/80 wins, %d of the last 40, level %+d\n",
           TRACK[t].name, gain * 100, hard, kidStock, kidTuned, wins, settled, level);
    assert(gain > 0 && gain <= 0.01 && hard <= 24);
    assert(kidTuned >= kidStock + 4 && kidTuned <= 24);
    assert(settled >= 18 && settled <= 32);
  }
}
// The fixed settings stay what the chip promises on every track: Normal (level 0) is a race a competent driver wins
// 40-80% of (today 45-73%), Hard 20-50% (today 33-43%), and Hard is harder than Normal for the competent driver and
// the kid alike.
void modeBands() {
  for (int t = 0; t < TRACKS; t++) {
    int normal[2] = {0, 0}, hard[2] = {0, 0};
    for (int k = 0; k < 40; k++) {
      const uint32_t seed = 9000 + k * 7919u;
      normal[0] += competent(t, seed, 0) == 1; hard[0] += competent(t, seed, HARD_LEVEL[t]) == 1;
      normal[1] += kid(t, seed, 0) == 1; hard[1] += kid(t, seed, HARD_LEVEL[t]) == 1;
    }
    printf("%-16s Normal %d/40, Hard %d/40 (competent); Normal %d/40, Hard %d/40 (kid)\n", TRACK[t].name, normal[0], hard[0],
           normal[1], hard[1]);
    assert(normal[0] >= 16 && normal[0] <= 32 && hard[0] >= 8 && hard[0] <= 20);
    assert(hard[0] < normal[0] && hard[1] < normal[1]);
  }
}
}  // namespace

int main() {
  countdownFreezes();
  impactRule();
  boostAndTerrain();
  obstacleOnce();
  jumpsAndPickups();
  proHazards();
  rockets();
  contactOnce();
  together();
  finishOrder();
  levels();
  ladder();
  ladderEnds();
  variety();
  rivalBoosts();
  everyTrackFinishes();
  staircase();
  modeBands();
  fairKit();
  neighbourLevels();
  proNoEasier();
  puts("test_racing_rules: ok");
  return 0;
}
