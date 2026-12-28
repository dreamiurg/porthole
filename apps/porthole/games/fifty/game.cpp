#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <iterator>
#include "both.h"
#include "day.h"
#include "font.h"
#include "generated/fonts.h"
#include "gfx565.h"
#include "ground.h"
#include "howto.h"
#include "launcher_icon.h"
#include "telemetry.h"

namespace fifty {
namespace {
using earth::Lead;
constexpr uint32_t OPEN_MS = 1100;        // a round starts with the whole country
constexpr uint32_t FAR_MS = 1500;         // a long way over it
constexpr uint32_t DRIVE_MS = 600;
constexpr uint32_t FOUND_MS = 1100;       // the state lights up before its card covers half the glass
constexpr uint32_t CLOCK_SET = 1735689600;   // 2025: an earlier date is a clock nobody has set
constexpr uint32_t BLINK_MS = 350;        // of a state that glows
constexpr uint32_t WORDS_MS = 3500;       // words that ask for nothing leave the map again
constexpr uint32_t LEAVE_MS = 2000;       // how to leave, said where the question stands
constexpr uint32_t BACK_MS = 5000;        // a question's states dragged away come back
constexpr uint32_t REST_MS = 4000;        // a finger at rest that long picks nothing; a slow press of 1 to 3 s does
constexpr uint32_t SETTLE_MS = 700;       // a second tap on the button that brought a question up is no guess
constexpr uint32_t SLIDE_MS = 1000;       // of the fingertip along the arrow, twice
constexpr uint32_t IDLE_MS = 15000;       // without a touch: how the map moves, once more
constexpr float FAR = 25;                 // degrees
constexpr int UP = 92;                    // a found state stands this far above the middle, clear of its card
constexpr int OVER_BAND = 55;             // and one whose shape is asked, clear of the three
constexpr int NEARBY = 48;                // lands a tap can have around it
uint32_t today(uint32_t nowSec) { return nowSec >= CLOCK_SET ? os::dayOf(nowSec) : 0; }   // 0: nobody knows

constexpr howto::Lines LINES = {"Drag to move the map", "Tap to pick a state", howto::TAP};
void cardText(const char* s, int cx, int top, uint16_t c, bool big) {
  const font::Font& f = big ? FONT32 : FONT24;
  font::text(f, s, cx - font::textWidth(f, s) / 2, top - (big ? 6 : 4), c);
}
constexpr howto::Look LOOK = {view::WHITE, view::YELLOW, view::KERB, view::GREEN, view::INK, rgb888_to_565(0xc98f66), view::INK, cardText};

bool on(const canvas::Box& b, bool (*test)(const Input&, const ui::Box&), const Input& in) {
  const int low = b.y1 - b.y0 < 66 ? 2 : 0;   // a button that looks better flat still takes a finger a little above it
  return test(in, {b.x0 / 3, b.y0 / 3 - low, (b.x1 - b.x0) / 3, (b.y1 - b.y0) / 3 + low});
}
bool tapped(const Input& in, const canvas::Box& b) { return on(b, ui::clicked, in); }
bool pressed(const Input& in, const canvas::Box& b) { return on(b, ui::pressing, in); }
bool began(const Input& in, const canvas::Box& b, int beside = 0) {   // the finger went down there
  const int x = in.downX * 3 + 1, y = in.downY * 3 + 1;
  return x >= b.x0 - beside && x < b.x1 + beside && y >= b.y0 - beside && y < b.y1 + beside;
}
template <int N> int which(const canvas::Box (&boxes)[N], bool (*test)(const Input&, const canvas::Box&), const Input& in) {
  int hit = -1;
  for (int i = 0; i < N; i++) if (test(in, boxes[i])) hit = i;   // all of them asked: the UI audit hears of each
  return hit;
}
constexpr const char* IN_RING = "Look inside the ring!";
constexpr const char* KEY = "Tap the glowing key!";
constexpr const char* PULL[] = {"Pull the map down!", "Pull the map left!", "Pull the map up!", "Pull the map right!"};
bool inTheOpen(const view::Spot& s, bool band) {   // clear of the three shapes below, or of the one above
  return s.front && gfx565::inCircle(s.x, s.y, 38) && (band ? s.y < view::BAND_TOP : !(abs(s.x - 240) < 110 && s.y < 190) && s.y < 440);
}
bool underSign(const view::Spot& s) { return s.front && gfx565::inCircle(s.x, s.y) && s.y < 150 && abs(s.x - 240) < 150; }   // the green one
bool underKey(const view::Spot& s) { return std::any_of(std::begin(view::KEYS), std::end(view::KEYS), [&](const canvas::Box& b) { return hypotf(s.x - (b.x0 + b.x1) / 2.f, s.y - (b.y0 + b.y1) / 2.f) < 40; }); }
bool plainToSee(const view::Spot& s) { return s.front && !underKey(s) && gfx565::inCircle(s.x, s.y, 38) && !underSign(s) && s.y < 330; }   // not under the hint either
earth::View clearOfKeys(earth::View v, int state) {   // the state asked is not under one as a question starts
  if (underKey(earth::Earth::spot(v.middle, v.zoom, middleOf(state)))) v.middle.lon -= 6;
  return v;
}
earth::View clearOf(earth::View v, int state) {   // nor under the sign; one off the glass stays there
  v = clearOfKeys(v, state);
  for (int i = 0; i < 3 && underSign(earth::Earth::spot(v.middle, v.zoom, middleOf(state))); i++) v.middle.lat += 5;
  return clearOfKeys(v, state);   // it may have come down there
}
earth::View closeUp(int state, int up) { return lookAt(state, up, LANDS[state].small ? CLOSE * 0.7f : PLAY); }
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  teach_ = e.teach;
  ms_ = e.ms;
  save_ = Save{};
  for (int i = 0; i < e.n; i++)   // only this player's; a bad one starts a new wall
    if (e.who && e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  dirty_ = home_ = signTouch_ = opening_ = false;
  round_.reset(); trip_.reset();
  last_ = 0; page_ = 0;
  in_ = Input{};
  day_ = today(e.nowSec);
  seed_ = e.nowSec * 2654435761u ^ e.ms;
  if (!openGlobe(globe_, svc_, paint_)) { home_ = true; return; }
  view::make(pictures_);
  const bool teach = e.demo || !teach_ || teach_->due();
  if (teach) begin(Mode::FIND);
  show(teach ? Screen::HOWTO : Screen::MENU);
}

void Game::leave() { globe_.close(); both::stop(); }

bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_; *len = sizeof save_;
  dirty_ = false;
  return true;
}

void Game::show(Screen s) {
  missing_ = -1;
  screen_ = s;
  since_ = touched_ = ms_;   // reading a page is not idling
  leaveAt_ = 0;
  stale_ = 2;
  gate_.shown(ms_);
}

bool Game::back(uint32_t ms, const Input& raw) {
  const bool onSign = ui::pressingSign(in_);
  if (in_.pressed) { signTouch_ = onSign || (leaveAt_ && began(in_, how_, 12)); pressedAt_ = ms; }   // nor is a finger on how to leave for what it hides
  const bool tap = signTouch_ && ui::onSign(in_) && !hurried();
  const bool held = holds(ui::pressingSign(raw), ms);   // the finger itself: a screen that comes up under it does not start the wait again
  if (!inRound()) return tap;
  if (leaveAt_ && raw.pressed && !ui::pressingSign(raw)) tellHow(0);   // the game goes on
  if (ui::onSign(raw) && screen_ != Screen::FOUND) tellHow(ms);
  return held;
}

void Game::tellHow(uint32_t at) { leaveAt_ = at; stale_ = 2; }   // in place of the question, which comes back; 0: no more

bool Game::holds(bool on, uint32_t ms) {   // what leaves a round or a trip takes a hold
  hold_.step(inRound() && on, ms);
  if (leaveAt_ && ms - leaveAt_ > LEAVE_MS) tellHow(0);
  if (hold_.ring() > 0) stale_ = 3;   // the frame without it goes to both buffers too
  return hold_.progress() >= 1;
}

void Game::go(const earth::View& to) {
  const earth::View at = globe_.now();
  const float far = earth::apart(at.middle, to.middle);
  if (!globe_.moving() && far < 0.5f && fabsf(to.zoom - at.zoom) < 0.1f) return;   // there already, and a tap would meet it moving
  if (far > FAR && at.zoom > WHOLE && to.zoom > WHOLE) globe_.go(to, FAR_MS, WHOLE);
  else globe_.go(to);
}

// ---- a round

void Game::begin(Mode mode) {
  mode_ = mode;
  std::fill(std::begin(plates_), std::end(plates_), Plate{});
  roll(seed_);
  trip_.reset();
  round_.emplace(mode, save_, seed_, last_);
  dirty_ = true;
  soon_ = 0;
  startedAt_ = ms_;
  open();
  ask();
}

void Game::open() {
  opening_ = true;
  go(COUNTRY);
}

bool Game::opening() {   // a finger on the glass ends it early
  if (!opening_) return false;
  if (globe_.moving() || (ms_ - since_ < OPEN_MS && !in_.pressed)) return true;
  opening_ = false;
  const bool touched = in_.pressed && !signTouch_;
  if (touched) gate_.shown(ms_);   // that touch is no answer
  if (onTrip()) { go(lookAt(trip_->at())); return true; }
  if (isShape(round_->now().way)) { face(); return true; }
  if (touched) go(clearOfKeys({stay(globe_.now(), globe_.earth().at(in_.downX * 3 + 1, in_.downY * 3 + 1)), PLAY}, asked()));   // but the map comes closer there, or it would take away what they reached for
  else toStart();
  return true;
}

void Game::toStart() {
  constexpr float NEAR = 9;   // degrees: a state asked is not in the middle right away, or that would be no question
  earth::View start = {{-96, 39}, PLAY};
  const float off = LANDS[asked()].lon - start.middle.lon;
  if (fabsf(off) < NEAR) start.middle.lon += off < 0 ? 13 : -13;
  go(clearOf(start, asked()));
}

void Game::say(const char* text) {
  saidAt_ = ms_;
  if (!strcmp(said_, text)) return;
  snprintf(said_, sizeof said_, "%s", text);
  stale_ = 2;
}

void Game::face() {
  const Question& q = round_->now();
  if (q.way == Way::SHAPE_IN_BAND) { go(lookAt(q.state, OVER_BAND, LANDS[q.state].small ? CLOSE : PLAY)); return; }
  const View v = lookAtAll(q.choice);
  go({{v.lon, v.lat}, PLAY});
  if (!round_->misses()) say("Tap a white state!");
}

void Game::comeBack() {
  const Question& q = round_->now();
  if (in_.down || globe_.moving()) touched_ = ms_;
  if (ms_ - touched_ < BACK_MS) return;
  bool away = false;
  const bool band = q.way == Way::SHAPE_IN_BAND;
  for (int s : q.choice) away = away || !inTheOpen(spot(band ? q.state : s), band);
  if (away) face();
  touched_ = ms_;
}

void Game::ask() {
  const Question& q = round_->now();
  lead_.off();
  brought_ = false;
  clue_ = 1;
  asked_ = told_ = {};
  say("");
  if (opening_) {}
  else if (isShape(q.way)) face();
  else if (earth::apart(globe_.now().middle, COUNTRY.middle) > FAR) toStart();   // Hawaii: nothing but sea around
  else if (const earth::View v = clearOf({globe_.now().middle, PLAY}, q.state); globe_.now().zoom != PLAY) globe_.go(v, earth::Spin::ZOOM_MS);
  else go(v);
  show(q.way == Way::MYSTERY ? Screen::CLUES : Screen::HUNT);
}

// ---- every frame

void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  if (!globe_.isOpen()) return;
  in_ = in;
  if (day_ != today(nowSec)) { day_ = today(nowSec); stale_ = 2; }
  gate_.filter(in_, ms);
  const bool sign = back(ms, in);
  spin(ms);
  if (sign) { goBack(); return; }
  switch (screen_) {
    case Screen::MENU: menu(); return;
    case Screen::WALL: turnPage(); return;
    case Screen::PLATE: again(); return;
    case Screen::HOWTO: if (in_.tap) show(Screen::HUNT); return;
    case Screen::HUNT: hunt(); return;
    case Screen::ROAD: drive(); return;
    case Screen::CLUES: clues(); return;
    case Screen::FOUND: cheer(); return;
    case Screen::FACT: fact(); return;
    default: done(); return;
  }
}

void Game::cheer() {
  blink();
  if (ms_ - since_ >= (all() ? 3 * FOUND_MS : FOUND_MS) && !globe_.moving()) show(Screen::FACT);
}

void Game::goBack() {   // a round left halfway keeps the plates it gave
  if (screen_ == Screen::MENU || screen_ == Screen::HOWTO) { home_ = true; return; }
  if (screen_ == Screen::PLATE) { show(Screen::WALL); return; }
  opening_ = false;
  go(COUNTRY);
  show(Screen::MENU);
}

bool Game::mapped() const { return screen_ != Screen::WALL && screen_ != Screen::CLUES && !(screen_ == Screen::DONE && !onTrip()); }

bool Game::turns() const {   // under a finger
  return ((screen_ == Screen::HUNT || screen_ == Screen::ROAD) && !opening_) || screen_ == Screen::MENU || (screen_ == Screen::DONE && onTrip());
}

void Game::spin(uint32_t ms) {   // the globe, by a finger or by itself
  Input finger = in_;
  if (!turns() || signTouch_) finger.down = finger.pressed = finger.released = finger.tap = false;
  const bool moving = globe_.moving();
  globe_.hand(finger, ms);
  globe_.step(ms);
  ms_ = ms;
  if (((moving || globe_.moving()) && mapped()) || in_.pressed || in_.released || (in_.down && (in_.x != in_.px || in_.y != in_.py))) stale_ = 2;
}

void Game::menu() {
  const int hit = which(view::MENU, tapped, in_);
  if (hit < 0 || !in_.tap) return;   // or a drag along it
  if (hit == 4) { show(Screen::WALL); return; }
  if (hit < 3) { begin((Mode)hit); return; }
  startTrip();
}

void Game::hunt() {
  if (opening()) return;
  const Question& q = round_->now();
  if (in_.pressed) lead_.press(globe_, middleOf(q.state));
  if (isShape(q.way)) comeBack();
  if (q.way == Way::SHAPE_IN_BAND) { pickShape(); return; }
  help();
  if (q.way == Way::MYSTERY && !signTouch_ && tapped(in_, view::CLUE_AGAIN)) { show(Screen::CLUES); return; }
  if (zoomsOut(round_->zoomed())) {
    round_->zoomOut();
    zoomOut();
    if (round_->misses()) lead_.again(); else lead_.off();   // it told of the close view
    return;
  }
  if (flies() || !meant()) return;
  if (!onWords()) pickOnMap();
  else if (lead_.sign() != Lead::Sign::RING && !pulls()) say("");   // out of the way of what they hide
}

bool Game::zoomsOut(bool close) const {   // not a tap meant for what was there before
  return close && !*said_ && tapped(in_, view::ZOOM_OUT) && !globe_.caught();
}

int Game::keyTo() const {   // the key that leads to the state asked, from another part
  const Part to = partOf(middleOf(asked())), at = partOf(globe_.now().middle);
  return (int)(to == Part::LOWER ? at : to) - 1;
}

bool Game::flies() {
  if (isShape(round_->now().way)) return false;   // its states share a view
  const int hit = which(view::KEYS, tapped, in_);
  if (hit < 0 || !in_.tap || globe_.moving()) return false;
  const bool helped = led(), back = (int)partOf(globe_.now().middle) == hit + 1;
  const Part to = back ? Part::LOWER : (Part)(hit + 1);
  if (round_->zoomed()) round_->zoomOut();
  if (back) toStart();
  else go({to == Part::ALASKA ? middleOf(ALASKA_AT) : earth::Earth::Geo{-157.4f, 20.6f}, PLAY});
  const bool there = to == partOf(middleOf(asked()));
  lead_.off();
  pulled_ = 0;
  if (helped && there) lead_.again();   // the arrow leads on
  say(helped && !there ? KEY : "");
  return true;
}

void Game::zoomOut() {
  globe_.go({globe_.now().middle, PLAY}, earth::Spin::ZOOM_MS);
  say("");
}

bool Game::onButton() const {   // the finger went down on one and slipped off: no answer about the land behind it
  if (onTrip()) return trip_->zoomed() && !*said_ && began(in_, view::ZOOM_OUT);
  if (!isShape(round_->now().way) && (began(in_, view::KEYS[0]) || began(in_, view::KEYS[1]))) return true;
  return (round_->now().way == Way::MYSTERY && began(in_, view::CLUE_AGAIN)) || (round_->zoomed() && !*said_ && began(in_, view::ZOOM_OUT));
}

bool Game::hurried() const { return pressedAt_ - since_ < SETTLE_MS; }   // a slow second press on the button that brought this up

bool Game::meant() const {   // a tap that may be an answer: about the place the finger went down on, however it wobbled
  return in_.tap && !signTouch_ && !onButton() && !globe_.caught() && ms_ - since_ >= SETTLE_MS && ms_ - judgedAt_ >= SETTLE_MS && ms_ - pressedAt_ <= REST_MS;
}

int Game::nearTap(Near* near) const {
  earth::Earth::Near found[NEARBY];
  const int n = globe_.earth().near(in_.downX * 3 + 1, in_.downY * 3 + 1, CROWD_PX, found, NEARBY);
  for (int i = 0; i < n; i++) near[i] = {found[i].country, found[i].px};
  return n;
}

bool Game::onWords() const {
  auto in = [this](const canvas::Box& b) { return b.x1 && began(in_, b, 12); };   // a finger meant for them that lands a little off
  if (!in(asked_) && !(*said_ && in(told_)) && !(pulls() && in(arrow_))) return false;
  Near near[NEARBY];   // what lies under words hides nothing: a tap on the state itself counts
  const int n = nearTap(near), land = under(near, n);
  return onTrip() ? !trip_->lit(land - 1) : land != landOf(asked());
}

void Game::blink() {
  const bool now = ms_ / BLINK_MS % 2;
  if (now != bright_) { bright_ = now; stale_ = 2; }
}

bool Game::led() const {   // the words lead to the state
  return round_->now().way != Way::SHAPE_ON_MAP && (lead_.on() || brought_ || round_->misses() >= (away() ? 1 : 2));
}

bool Game::away() const { return partOf(globe_.now().middle) != partOf(middleOf(asked())); }

bool Game::pulls() const { return lead_.sign() == Lead::Sign::PULL && !plainToSee(spot(asked())); }

void Game::guide() {   // after a first miss, while the map is dragged
  switch (lead_.follow(globe_, in_, middleOf(asked()), round_->glowing())) {
    case Lead::Say::AS_IT_WAS: return;
    case Lead::Say::NOTHING: say(""); break;
    case Lead::Say::GLOWS: say("Tap the glowing one!"); break;
    case Lead::Say::IN_RING: say(IN_RING); break;
    case Lead::Say::PULL_IN: say(pulls() ? PULL[(int)lead_.to()] : look(240, 240)); break;
    case Lead::Say::OTHER_WAY: {
      const auto way = lead_.inward();
      const int dx = in_.x - in_.downX, dy = in_.y - in_.downY, back = -(dx * way.x + dy * way.y);   // beside an arrow to the side it would name a third way
      say(!pulls() ? look(240, 240) : back > std::max(abs(dx), abs(dy)) / 2 ? "Pull it the other way!" : PULL[(int)lead_.to()]);
      break;
    }
  }
  stale_ = 2;
}

void Game::help() {
  if (round_->glowing()) blink();
  if (led() && away()) blink();
  else if (led() && (lead_.on() || (in_.down && globe_.dragged()))) { guide(); backAndForth(); }
  if (lead_.sign() == Lead::Sign::PULL && ms_ - lead_.since() < 2 * SLIDE_MS + 100) stale_ = 2;
  if (in_.down || globe_.moving()) touched_ = ms_;
  if (round_->now().way != Way::SHAPE_ON_MAP && ms_ - touched_ > IDLE_MS) alone();
  else if (ms_ - saidAt_ > WORDS_MS) shorten();
}

void Game::backAndForth() {   // pulls as long as the glass go past the state each time
  if (!pulls() || in_.down || globe_.moving()) return;
  const int to = (int)lead_.to();
  pulled_ |= 1 << to;
  if (pulled_ & 1 << (to + 2) % 4) bringIt();
}

void Game::shorten() {   // once they have been read: fewer words over the map
  if (!led()) say("");
  else if (away()) say(KEY);
  else if (lead_.sign() == Lead::Sign::RING) say(IN_RING);
}

void Game::alone() {   // nobody touched the glass for a while
  if (!led()) { say(away() ? "Tap a round key!" : "Drag to move the map"); return; }   // and it stays until a touch
  if (lead_.sign() == Lead::Sign::NONE && !away()) return;
  bringIt();
}

void Game::bringIt() {   // no luck with the arrow: the map goes there by itself, at no cost
  pulled_ = 0;
  brought_ = true;
  lead_.off();
  if (!LANDS[asked()].small) round_->zoomOut();   // it goes there from the closer look
  go(closeUp(asked(), 0));
  say("Look in the middle!");
}

void Game::pickOnMap() {
  Near near[NEARBY];
  const int n = nearTap(near);
  const Question& q = round_->now();
  if (q.way == Way::SHAPE_ON_MAP) {
    const int i = round_->lit(near, n);
    const Verdict v = round_->choose(i);
    if (v == Verdict::FOUND) found();
    else if (v == Verdict::WRONG) { judgedAt_ = ms_; missed(v, landOf(q.choice[i])); }
    else say("Tap a white state!");
    return;
  }
  const earth::Earth::Geo at = globe_.earth().at(in_.downX * 3 + 1, in_.downY * 3 + 1);
  const float off = earth::apart(at, middleOf(q.state));
  if (globe_.dragged() && !round_->near(near, n, off)) return;   // a short pull at the sea
  const Verdict v = round_->tap(near, n, off);
  if (v == Verdict::FOUND) { found(); return; }
  if (v == Verdict::NOTHING) return;
  judgedAt_ = ms_;   // a second press of the same tap is no other answer
  if (v == Verdict::ZOOM) {
    globe_.go({at, CLOSE}, earth::Spin::ZOOM_MS);
    lead_.off();
    say("Look closer!\nTap again.");
    return;
  }
  missed(v, under(near, n));
  if (v != Verdict::NUDGE) go(closeUp(q.state, 0));
}

const char* Game::advice(Verdict v) const {   // what to do after a miss
  if (v == Verdict::TURN) return "Look in the middle!";
  if (v == Verdict::GLOW) return "Tap the glowing one!";
  if (v != Verdict::NUDGE) return "Try again!";
  if (away()) return KEY;
  if (lead_.sign() == Lead::Sign::RING) return IN_RING;
  if (pulls()) return PULL[(int)lead_.to()];
  return look(in_.downX * 3, in_.downY * 3);
}

const char* Game::look(int x, int y) const {
  const view::Spot s = spot(asked());
  const int dx = s.x - x, dy = s.y - y;
  return abs(dx) > abs(dy) ? dx < 0 ? "Look to the left!" : "Look to the right!" : dy < 0 ? "Look higher!" : "Look lower!";
}

void Game::missed(Verdict v, int land) {
  char text[96];
  lead_.off();
  if (v == Verdict::NUDGE && !away()) lead_.miss(globe_, middleOf(asked()));
  pulled_ = 0;
  const bool leaves = v == Verdict::TURN || v == Verdict::GLOW;   // the map leaves it, so "that" would be another
  const char* then = advice(v);
  if (!land) { say(then); return; }
  snprintf(text, sizeof text, "%s %s.\n%s", leaves ? "Not" : "That is", landName(land), then);
  say(text);
}

void Game::pickShape() {
  if (!round_->misses() && ms_ - saidAt_ > WORDS_MS) say("");
  const int i = which(view::BAND, tapped, in_);
  if (i < 0 || hurried()) return;
  const Verdict v = round_->choose(i);
  if (v == Verdict::FOUND) found();
  else if (v == Verdict::WRONG) {
    char text[96];
    snprintf(text, sizeof text, "That is %s!", STATES[round_->now().choice[i]].name);
    say(text);
  }
}

void Game::clues() {
  const int hit = two(view::LEFT, view::RIGHT, tapped);
  if (hit < 0 || hurried()) return;
  if (!hit) {   // round and round, so an earlier one can be read again
    if (pressedAt_ - turnedAt_ < SETTLE_MS) return;
    turnedAt_ = ms_;
    clue_ = clue_ % CLUES + 1;
    while (round_->clues() < clue_) round_->nextClue();
    stale_ = 2;
    return;
  }
  round_->know();
  if (!round_->misses()) say(round_->clues() < CLUES ? "Now find me on the map!" : "Not sure? Just guess!");
  show(Screen::HUNT);
}

const char* Game::praise(const Plate& p, bool golden) const {   // golden: it was already
  if (p.first && count(save_.found) == N_STATES) return "That makes fifty!\nYou found them all!";
  if (round_->now().way == Way::MYSTERY && round_->clues() == 1 && !round_->misses()) return "With only one clue!";
  if (p.gold) return p.first ? "First try!\nA new gold plate!" : golden ? "First try!" : "First try!\nNow it is gold!";
  return p.first ? "You found it!\nA new plate!" : "You found it!";
}

void Game::found() {
  const int at = round_->at(), state = asked();
  const bool golden = has(save_.gold, state);
  plates_[at] = round_->stamp(save_);
  soon_ += round_->misses() < 2;
  dirty_ = true;
  if (teach_) teach_->done();   // a find is what the card taught
  lead_.off();
  say(praise(plates_[at], golden));
  go(closeUp(state, UP));
  show(Screen::FOUND);
}

void Game::fact() {
  if (!tapped(in_, view::NEXT)) return;
  if (onTrip()) {
    const int extra = trip_->crossed() - trip_->shortest();
    telemetry::roundFinished(svc_, {STORE, 4, "done", (long)((ms_ - startedAt_) / 1000), extra});
    go({{COUNTRY.middle.lon, COUNTRY.middle.lat - 5}, 2});   // the 48 between the title and the words below
    show(Screen::DONE);
    return;
  }
  round_->next();
  if (!round_->over()) { ask(); return; }
  last_ = round_->states();
  dirty_ = true;
  telemetry::roundFinished(svc_, {STORE, (long)mode_ + 1, "done", (long)((ms_ - startedAt_) / 1000), soon_});
  show(Screen::DONE);
}

void Game::done() {
  const int hit = two(view::AGAIN, view::PLATES, tapped);
  if (hit < 0 || hurried()) return;
  if (hit) { show(Screen::WALL); return; }
  if (!onTrip()) { begin(mode_); return; }
  startTrip();
}

// ---- a road trip

void Game::startTrip() {
  round_.reset();
  std::fill(std::begin(plates_), std::end(plates_), Plate{});
  roll(seed_);
  const bool ofTheDay = day_ && os::newDay(day_, save_.trip);   // once it is done, others
  trip_.emplace(ofTheDay ? day_ : 0, seed_);
  way_[0] = (uint8_t)trip_->start();
  driven_ = 1;
  startedAt_ = ms_;
  asked_ = told_ = {};
  open();
  char text[96];
  const int goal = trip_->goal();
  const char* what = ofTheDay ? "Trip of the day!" : "A surprise trip!";
  if (has(save_.found, goal)) snprintf(text, sizeof text, "%s\nFrom %s.", what, STATES[trip_->start()].name);
  else snprintf(text, sizeof text, "%s\nWin the %s plate!", what, LANDS[goal].code);
  say(text);
  show(Screen::ROAD);
}

void Game::waitForDriver() {
  const bool idle = ms_ - touched_ > IDLE_MS && !trip_->zoomed();
  if (!idle && !trip_->crossed() && ms_ - saidAt_ > WORDS_MS) say("Tap a white state!");
  if (idle) { say("Tap a white state\nto drive there!"); if (!globe_.moving()) go(lookAt(trip_->at())); }
}

bool Game::onCar(int land) const {
  const view::Spot car = spot(trip_->at());
  return land == landOf(trip_->at()) && hypotf(in_.downX * 3 + 1 - car.x, in_.downY * 3 + 1 - car.y) < 22;
}

void Game::drive() {
  if (opening()) return;
  if (in_.down || globe_.moving()) touched_ = ms_;
  if (zoomsOut(trip_->zoomed())) { trip_->zoomOut(); zoomOut(); return; }
  waitForDriver();
  if (!meant() || onWords()) return;
  Near near[NEARBY];
  const int n = nearTap(near);
  const Trip::Tap t = onCar(under(near, n)) ? Trip::Tap::NOTHING : trip_->tap(near, n);
  if (t == Trip::Tap::NOTHING) {
    if (globe_.dragged() && !under(near, n)) return;   // a short pull at the sea
    say("Tap a white state!");
    const view::Spot car = spot(trip_->at());
    if (!car.front || !gfx565::inCircle(car.x, car.y, 38)) { trip_->zoomOut(); go(lookAt(trip_->at())); }   // they lie around the car
  }
  else if (t == Trip::Tap::ZOOM) {
    globe_.go({globe_.earth().at(in_.downX * 3 + 1, in_.downY * 3 + 1), CLOSE}, earth::Spin::ZOOM_MS);
    say("Look closer!\nTap again.");
  } else steer(trip_->at());
}

void Game::steer(int state) {
  if (driven_ == (int)std::size(way_)) memmove(way_, way_ + 1, --driven_);
  way_[driven_++] = (uint8_t)state;
  if (teach_) teach_->done();
  if (trip_->over()) {
    plates_[0] = trip_->stamp(save_);
    dirty_ = true;
    say(plates_[0].first && count(save_.found) < N_STATES ? "You made it!\nA new plate!" : "You made it!");
    go(closeUp(state, UP));
    show(Screen::FOUND);
    return;
  }
  const int left = hops(state, trip_->goal());
  char text[96];
  snprintf(text, sizeof text, "%s!\n%d so far, %d to go!", STATES[state].name, trip_->crossed(), left);
  say(text);
  globe_.go(lookAt(state), DRIVE_MS);
}

// ---- the plate wall

void Game::turnPage() {
  if (hurried()) return;
  const int turn = tapped(in_, view::ONWARD) ? 1 : tapped(in_, view::BEFORE) ? view::PAGES - 1 : 0;
  if (turn) { page_ = (page_ + turn) % view::PAGES; missing_ = -1; stale_ = 2; return; }
  for (int i = 0; i < view::SLOTS; i++) {
    if (!tapped(in_, view::slot(i))) continue;
    if (!has(save_.found, view::stateAt(page_, i))) { missing_ = view::stateAt(page_, i); stale_ = 2; return; }   // its name, to look out for
    state_ = view::stateAt(page_, i); fact_ = 0;
    go(closeUp(state_, UP));
    show(Screen::PLATE);
    return;
  }
}

void Game::again() {
  if (!tapped(in_, view::NEXT)) return;
  fact_ = !fact_;
  stale_ = 2;
}

// ---- drawing

void Game::lightQuestion(uint8_t* lit) const {
  const Question& q = round_->now();
  if (q.way == Way::SHAPE_ON_MAP) for (int i = 0; i < 3; i++) lit[landOf(q.choice[i])] = round_->dimmed(i) ? OUT : LIT;
  else if (q.way == Way::SHAPE_IN_BAND) lit[landOf(q.state)] = LIT;
  else if (round_->glowing()) lit[landOf(q.state)] = bright_ ? GLOW : LIT;
}

void Game::light(uint8_t* lit) const {
  switch (screen_) {
    case Screen::PLATE: lit[landOf(state_)] = LIT; return;
    case Screen::FOUND: case Screen::FACT:
      lit[landOf(onTrip() ? trip_->goal() : asked())] = screen_ == Screen::FOUND && bright_ ? GLOW : LIT;
      return;
    case Screen::ROAD: for (int s = 0; s < N_STATES; s++) if (trip_->lit(s) && !opening_) lit[landOf(s)] = LIT; return;
    case Screen::HUNT: if (!opening_) lightQuestion(lit); return;
    default: return;
  }
}

void Game::drawMap() {
  uint8_t lit[ELSEWHERE + 2] = {};
  light(lit);
  globe_.earth().draw(std::any_of(lit, std::end(lit), [](uint8_t s) { return s; }) ? lit : nullptr, earth::BORDER);
}

void Game::drawCapital() {
  constexpr float LON = -77.03f, LAT = 38.9f;
  const view::Spot s = globe_.earth().spot(LON, LAT);
  if (globe_.now().zoom >= PLAY && !underSign(s) && s.front && gfx565::inCircle(s.x, s.y, 16)) view::star(s, globe_.now().zoom > 2 * PLAY ? 11 : 6, view::WHITE);
}

void Game::drawArrow() {
  if (globe_.moving() || (in_.down && globe_.dragged())) return;
  constexpr int FROM[4][2] = {{240, 158}, {438, 236}, {240, 330}, {42, 236}};
  const int to = (int)lead_.to(), length = lead_.to() == earth::Compass::EAST || lead_.to() == earth::Compass::WEST ? 140 : 116;
  const uint32_t t = ms_ - lead_.since();
  const float along = t < 2 * SLIDE_MS ? std::min(1.f, (t % SLIDE_MS) * 1.3f / SLIDE_MS) : 0.f;   // it waits a little at the end, and rests where a finger starts
  const int x = FROM[to][0], y = FROM[to][1], tx = x + lead_.inward().x * length, ty = y + lead_.inward().y * length;
  arrow_ = {std::min(x, tx) - 12, std::min(y, ty) - 12, std::max(x, tx) + 12, std::max(y, ty) + 12};
  view::arrow(x, y, lead_.inward(), length, along);
}

void Game::drawShapes() {
  const Question& q = round_->now();
  if (q.way == Way::SHAPE_ON_MAP) {
    if (!leaveAt_) view::whoseShape(q.state);
    asked_ = view::WHOSE;
    if (*said_) told_ = view::hint(said_);
  } else if (!opening_) view::band(q, *round_, which(view::BAND, pressed, in_), *said_ ? said_ : "Which shape is mine?");
}

void Game::drawKeys() const {
  const int at = (int)partOf(globe_.now().middle) - 1, down = which(view::KEYS, pressed, in_), glows = led() && away() && bright_ ? keyTo() : -1;
  for (int i = 0; i < 2; i++) view::key(pictures_, i, i == at, i == glows, i == down);
}

void Game::drawLow(bool close) {
  told_ = {};
  if (*said_) told_ = view::hint(said_);
  else if (close) view::button({"Zoom out", view::Kind::PLAIN}, view::ZOOM_OUT, pressed(in_, view::ZOOM_OUT));
}

void Game::drawHunt() {
  const Question& q = round_->now();
  if (isShape(q.way)) { drawShapes(); view::dots(round_->at()); return; }
  char text[64];
  if (q.way == Way::MYSTERY) {
    asked_ = {};
    if (!leaveAt_) view::button({"See the clue", view::Kind::PLAIN}, view::CLUE_AGAIN, pressed(in_, view::CLUE_AGAIN));
  } else {
    snprintf(text, sizeof text, "Find %s", STATES[q.state].name);
    if (!leaveAt_) asked_ = view::ask(text);
  }
  if (!opening_) drawKeys();
  if (pulls()) drawArrow();
  else if (lead_.sign() == Lead::Sign::RING) view::ring({240, 240, true}, Lead::RING);
  drawLow(round_->zoomed());
  view::dots(round_->at());
}

void Game::drawWay() {
  auto leg = [&](int a, int b, int radius, bool shortest) {
    const view::Spot s = spot(a), t = spot(b);
    const float far = hypotf((float)(t.x - s.x), (float)(t.y - s.y));
    const int n = std::max(1, (int)(far / 16));
    for (int i = 0; i <= n; i++) {
      const view::Spot p = {s.x + (t.x - s.x) * i / n, s.y + (t.y - s.y) * i / n, true};
      if (gfx565::inCircle(p.x, p.y)) view::dash(p, radius, shortest);
    }
  };
  if (screen_ == Screen::DONE && trip_->crossed() > trip_->shortest()) for (int s = trip_->start(); s != trip_->goal(); s = trip_->onward(s)) leg(s, trip_->onward(s), 6, true);
  for (int i = 1; i < driven_; i++) leg(way_[i - 1], way_[i], screen_ == Screen::DONE ? 3 : 4, false);
}

void Game::drawRoad() {
  char text[64];
  snprintf(text, sizeof text, "Drive to %s", STATES[trip_->goal()].name);
  const view::Spot goal = spot(trip_->goal());
  drawWay();
  view::car(spot(trip_->at()));
  if (!leaveAt_) asked_ = view::ask(text);
  drawLow(trip_->zoomed());
  const canvas::Box low = *said_ ? told_ : trip_->zoomed() ? view::ZOOM_OUT : canvas::Box{0, 480, 0, 480};
  auto under = [&](const canvas::Box& b) { return goal.x > b.x0 - 16 && goal.x < b.x1 + 16 && goal.y > b.y0 - 16 && goal.y < b.y1 + 16; };
  if (gfx565::inCircle(goal.x, goal.y, 24) && !under(asked_) && !under(low)) view::star(goal, 17);
  else view::goalSign(goal, low.y0);
}

void Game::draw() {
  ground::show(nullptr);
  if (mapped()) drawMap();
  drawScreen();
  if (leaveAt_) how_ = view::leave();
  ui::sign565(screen_ != Screen::MENU && screen_ != Screen::HOWTO, ui::pressingSign(in_), inRound() ? hold_.ring() : 0);
  ground::mark(240 - 48, 0, 96, 90);
}

// Which of two buttons, -1: neither.
int Game::two(const canvas::Box& a, const canvas::Box& b, bool (*test)(const Input&, const canvas::Box&)) const {
  const canvas::Box both[] = {a, b};
  return which(both, test, in_);
}

Plate Game::kept(Plate p) const {   // as the wall has it: gold stays gold
  p.gold = has(save_.gold, p.state);
  return p;
}

bool Game::all() const {   // this round or trip brought the last one
  return count(save_.found) == N_STATES && std::any_of(std::begin(plates_), std::end(plates_), [](const Plate& p) { return p.first; });
}

void Game::drawDone() {
  const int down = two(view::AGAIN, view::PLATES, pressed);
  bool opened = plates_[0].openedPack;
  char text[96];
  if (onTrip()) {
    drawWay();
    view::star(spot(trip_->goal()), 14);
    const int mine = trip_->crossed(), best = trip_->shortest();
    if (mine == best) snprintf(text, sizeof text, "You drove to %d states.\nThe shortest way!", mine);
    else snprintf(text, sizeof text, "You drove to %d states.\nShortest: %d, in yellow.", mine, best);
    view::arrived(all() ? "All fifty states!" : opened ? "New states to find!" : "What a trip!", text, down);
    return;
  }
  Plate plates[STOPS];
  int fresh = 0;
  for (int i = 0; i < STOPS; i++) { plates[i] = kept(plates_[i]); opened = opened || plates_[i].openedPack; fresh += plates_[i].first; }
  snprintf(text, sizeof text, fresh ? "%d new plate%s!" : "Well done!", fresh, fresh == 1 ? "" : "s");
  view::done(all() ? "All fifty states!" : opened ? "New states to find!" : text, plates, down);
}

void Game::drawScreen() {
  switch (screen_) {
    case Screen::MENU: view::menu(which(view::MENU, pressed, in_), day_ && !os::newDay(day_, save_.trip)); break;
    case Screen::HOWTO: {
      howto::Card card;
      card.begin(howto::TAP, true);
      ground::mark(0, 0, 480, 480);
      howto::draw(card, LINES, LOOK);
      break;
    }
    case Screen::HUNT: drawHunt(); break;
    case Screen::ROAD: drawRoad(); break;
    case Screen::CLUES:
      view::page();
      if (!leaveAt_) view::ask("Mystery state");
      view::clueCard(round_->now(), clue_, two(view::LEFT, view::RIGHT, pressed));
      view::dots(round_->at());
      break;
    case Screen::FOUND: view::hint(said_); if (!onTrip()) view::dots(round_->at() + 1); break;
    case Screen::FACT:
      drawCapital();
      view::factCard(kept(plates_[onTrip() ? 0 : round_->at()]), {"Next", view::Kind::MAIN}, pressed(in_, view::NEXT));
      break;
    case Screen::DONE: drawDone(); break;
    case Screen::WALL: view::wall(save_, page_, missing_, two(view::BEFORE, view::ONWARD, pressed), bench_); break;
    case Screen::PLATE: drawCapital(); view::factCard(kept({(uint8_t)state_, fact_, false, false, false}), {"More", view::Kind::MAIN}, pressed(in_, view::NEXT)); break;
  }
}

void Game::render() {
  if (!globe_.isOpen()) return;
  if (epoch_ != canvas::overdrawn()) { epoch_ = canvas::overdrawn(); stale_ = 2; }
  if (!stale_ && !gfx::textLogEnabled) return;   // both buffers show it already
  if (stale_) stale_--;
  draw();
}

const char* Game::screenName() const {
  static const char* const N[] = {"fifty_menu", "fifty_howto", "fifty_hunt", "fifty_clues", "fifty_found", "fifty_fact", "fifty_done", "fifty_road", "fifty_wall", "fifty_plate"};
  return N[(int)screen_];
}
void Game::debugPrint() {
  printf("[fifty found=%d gold=%d", count(save_.found), count(save_.gold));
  if (onTrip()) {
    const int next = trip_->onward(trip_->at());
    const view::Spot s = spot(next);
    printf(" car=%s goal=%s next=%s at=%d,%d crossed=%d shortest=%d zoomed=%d", STATES[trip_->at()].name, STATES[trip_->goal()].name, STATES[next].name, s.x / 3, s.y / 3, trip_->crossed(), trip_->shortest(), trip_->zoomed());
  } else if (round_) {
    const Question& q = round_->now();
    const view::Spot s = spot(q.state);
    printf(" stop=%d way=%d state=%s at=%d,%d%s misses=%d zoomed=%d", round_->at(), (int)q.way, STATES[q.state].name, s.x / 3, s.y / 3, s.front ? "" : " behind", round_->misses(), round_->zoomed());
    for (int i = 0; isShape(q.way) && i < 3; i++) if (q.choice[i] == q.state) printf(" shape=%d", i);
  }
  printf("]\nscreen=%s\n", screenName());
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "most")) { save_.found |= packBits(0) | packBits(1) | packBits(2) | packBits(3); dirty_ = true; stale_ = 2; }   // the last pack is open
  if (strcmp(cmd, "show")) return;
  if (onTrip()) go(lookAt(trip_->at()));
  else if (round_ && !round_->over()) go(lookAt(asked()));
}
}  // namespace fifty
