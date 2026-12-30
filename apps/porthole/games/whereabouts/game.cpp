#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <iterator>
#include "both.h"
#include "day.h"
#include "earth_data.h"
#include "ground.h"
#include "howto.h"
#include "launcher_icon.h"
#include "telemetry.h"
#include "view.h"
#include "generated/fonts.h"

namespace whereabouts {
namespace {
constexpr uint32_t FOUND_MS = 1100;       // the place lights up before its card covers half the glass
constexpr uint32_t STOP_MS = 1900, HOP_MS = 700;   // of a trip looked back on, and the turn to each
constexpr uint32_t CLOCK_SET = 1735689600;   // 2025: an earlier date is a clock nobody has set
constexpr uint32_t BLINK_MS = 350;        // of a place that glows
constexpr uint32_t WORDS_MS = 3500;       // words that ask for nothing leave the globe again
constexpr uint32_t LEAVE_MS = 2000;       // how to leave, in the place of the question
constexpr uint32_t BACK_MS = 5000;        // a flag's countries turned away come back
constexpr uint32_t REST_MS = 4000;        // a finger at rest that long picks nothing; a slow press of 1 to 3 s does
constexpr uint32_t SETTLE_MS = 700;       // a second tap on the button that brought a page up is for the page before
constexpr uint32_t SLIDE_MS = 1000;       // of the fingertip along the pull arrow, twice
constexpr uint32_t IDLE_MS = 15000;       // without a touch: how the globe turns, once more
constexpr uint32_t SWAY_MS = 60000;       // behind the how-to card, then it rests: the screen may be dark by now
uint32_t today(uint32_t nowSec) { return nowSec >= CLOCK_SET ? os::dayOf(nowSec) : 0; }   // 0: nobody knows
constexpr int UP = 100;                   // a found place stands this far above the middle, clear of its card

constexpr howto::Lines LINES = {"Drag to turn the globe", "Tap to pick a place", howto::TAP};
void cardText(const char* s, int cx, int top, uint16_t c, bool big) {
  const font::Font& f = big ? FONT34 : FONT24;
  font::text(f, s, cx - font::textWidth(f, s) / 2, top, c);
}
constexpr howto::Look LOOK = {view::CREAM, view::SUN, view::SLATE, view::CORAL, view::NAVY, rgb888_to_565(0xe8b88f), view::NAVY, cardText};

bool on(const canvas::Box& b, bool (*test)(const Input&, const ui::Box&), const Input& in) {
  return test(in, {b.x0 / 3, b.y0 / 3, (b.x1 - b.x0) / 3, (b.y1 - b.y0) / 3});
}
bool tapped(const Input& in, const canvas::Box& b) { return on(b, ui::clicked, in); }
bool pressed(const Input& in, const canvas::Box& b) { return on(b, ui::pressing, in); }
bool began(const Input& in, const canvas::Box& b) {   // the finger went down there
  const int x = in.downX * 3 + 1, y = in.downY * 3 + 1;
  return x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1;
}
template <int N> int which(const canvas::Box (&boxes)[N], bool (*test)(const Input&, const canvas::Box&), const Input& in) {
  int hit = -1;
  for (int i = 0; i < N; i++) if (test(in, boxes[i])) hit = i;   // all of them asked: the UI audit hears of each
  return hit;
}

// A country's name inside a sentence. The game's own places know theirs; the map's say it in their words.
void called(int country, char* out, size_t n) {
  for (const Place& p : PLACES) if (p.map == country) { snprintf(out, n, "%s", p.name); return; }
  const char* name = earth::NAMES[country];
  for (auto [map, us] : {std::pair{"United Republic of Tanzania", "Tanzania"}, {"Democratic Republic of the Congo", "DR Congo"}, {"Republic of Serbia", "Serbia"}})
    if (!strcmp(name, map)) { snprintf(out, n, "%s", us); return; }   // two lines hold what is said
  bool the = !strncmp(name, "The ", 4) || !strcmp(name, "Netherlands") || !strcmp(name, "Philippines") || !strcmp(name, "Maldives") || !strcmp(name, "Gambia");
  for (const char* part : {"Republic", "Islands", "Emirates", "Territory", "Lands", "Kingdom"}) the = the || strstr(name, part);
  snprintf(out, n, "%s%s", the ? "the " : "", !strncmp(name, "The ", 4) ? name + 4 : name);
}
constexpr const char* IN_RING = "It is inside the ring!";
constexpr const char* PULL[] = {"Pull it in from the north!", "Pull it in from the east!", "Pull it in from the south!", "Pull it in from the west!"};
bool inSight(const view::Spot& s) { return s.front && gfx565::inCircle(s.x, s.y, 15); }
bool inRing(const view::Spot& s, bool shown = false) { return s.front && hypotf(s.x - 240.f, s.y - 240.f) < view::MIDDLE + (shown ? 8 : -8); }   // no flicker at its edge
bool inTheOpen(const view::Spot& s) {   // well inside, and under neither the question nor the words
  return s.front && gfx565::inCircle(s.x, s.y, 38) && !(abs(s.x - 240) < 116 && s.y < 166) && !(abs(s.x - 240) < 126 && s.y > 398);
}
}  // namespace

const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  teach_ = e.teach;
  view::keepFlags(flags_);
  ms_ = e.ms;
  turnedAt_ = ms_ - SETTLE_MS;
  save_ = Save{};
  for (int i = 0; i < e.n; i++)   // only this player's; a bad one starts a new passport
    if (e.who && e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  dirty_ = home_ = signTouch_ = false;
  round_.reset();
  last_ = 0;
  in_ = Input{};
  day_ = today(e.nowSec);
  seed_ = e.nowSec * 2654435761u ^ e.ms;
  if (!globe_.open(svc_)) { home_ = true; return; }
  const bool teach = e.demo || !teach_ || teach_->due();
  if (teach) begin(Mode::FIND);
  show(teach ? Screen::HOWTO : Screen::MENU);
}

void Game::leave() {
  globe_.close();
  both::stop();
}

bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_; *len = sizeof save_;
  dirty_ = false;
  return true;
}

bool Game::onCard() const { return screen_ == Screen::FACT || screen_ == Screen::PLACE || screen_ == Screen::MORE; }

void Game::show(Screen s) {
  if (onCard()) turnedAt_ = ms_;   // by a press: a card that comes up by itself takes one at once
  screen_ = s;
  since_ = touched_ = ms_;   // reading a page is not idling
  leaveAt_ = 0;
  stale_ = 3;   // the first frame still has the finger of the last screen: each buffer once more without it
  gate_.shown(ms_);
  const bool page = s == Screen::CLUES || s == Screen::COVER || s == Screen::PAGE;
  if (globe_.paint.dim(page)) ground::forget();
}

bool Game::back(uint32_t ms, const Input& raw) {
  const bool settling = onCard() && ms - turnedAt_ < SETTLE_MS;
  if (ui::pressingSign(raw) && settling) turnedAt_ = ms;   // however often it is pressed, the card stays; the gate would hide the early ones
  const bool onSign = ui::pressingSign(in_);
  if (in_.pressed) { signTouch_ = onSign; pressedAt_ = ms; }
  if (in_.released && onCard() && (int32_t)(pressedAt_ - turnedAt_) < (int32_t)SETTLE_MS) {
    in_.tap = in_.released = false;
    stale_ = 2;
    if (signTouch_) turnedAt_ = ms;
  }
  const bool tap = signTouch_ && ui::onSign(in_);
  const bool held = holds(ui::pressingSign(raw) && !settling, ms);   // the finger itself: a screen that comes up under it does not start the wait again
  if (!inRound()) return tap;
  told(raw, ms);
  if (ui::onSign(raw) && !settling && screen_ != Screen::FOUND) tellHow(ms);
  return held;
}

void Game::tellHow(uint32_t at) { leaveAt_ = at; stale_ = 2; }   // in the place of the question, which comes back; 0: no more

void Game::told(const Input& raw, uint32_t ms) {   // long enough, or a finger is on with the game: that touch counts
  if (!leaveAt_) return;
  const bool on = raw.pressed && !ui::pressingSign(raw);
  if (on && began(raw, asked_)) signTouch_ = true;   // but on these words it is no answer, whatever lies under them
  if (on || ms - leaveAt_ > LEAVE_MS) tellHow(0);
}

bool Game::holds(bool on, uint32_t ms) {   // what leaves a round takes a hold
  hold_.step(inRound() && on, ms);
  if (hold_.ring() > 0) stale_ = 3;   // the frame without it goes to both buffers too
  return hold_.progress() >= 1;
}

void Game::begin(Mode mode) {
  mode_ = mode;
  roll(seed_);
  if (mode == Mode::TRIP) {
    round_.emplace(day_, seed_);
    round_->goOn(save_);
    for (int i = 0; i < STOPS; i++) stamps_[i] = {round_->stop(i).place, 0, false, false, false};   // those of earlier today
  }
  else { round_.emplace(mode, save_, seed_, last_); dirty_ = true; }
  soon_ = 0;
  startedAt_ = ms_;
  ask();
  if (!round_->at()) return;
  char text[32];
  snprintf(text, sizeof text, "On with the trip! Stop %d", round_->at() + 1);
  say(text);
}

void Game::say(const char* text) {
  saidAt_ = ms_;
  if (!strcmp(said_, text)) return;
  snprintf(said_, sizeof said_, "%s", text);
  stale_ = 2;
}

void Game::face() {   // what a flag question is about comes into view
  const Question& q = round_->now();
  const View to = q.way == Way::FLAG_ON_MAP ? lookAtAll(q.choice) : lookAt(q.place, 40);
  const auto& e = globe_.earth();
  if (hypotf(remainderf(to.middle.lon - e.lon(), 360), to.middle.lat - e.lat()) > 1) globe_.go(to);   // else a tap would meet it moving
}

void Game::comeBack() {
  const Question& q = round_->now();
  if (in_.down || globe_.moving()) touched_ = ms_;
  if (ms_ - touched_ < BACK_MS) return;
  bool away = false;
  for (int p : q.choice) {
    if (q.way == Way::FLAG_IN_BAND) p = q.place;
    away = away || !inTheOpen(globe_.earth().spot(PLACES[p].lon, PLACES[p].lat));
  }
  if (away) face();
  touched_ = ms_;
}

void Game::ask() {
  const Question& q = round_->now();
  lead_ = Lead::NONE;
  turned_ = false;
  clue_ = 1;
  asked_ = {};
  touched_ = ms_;
  say("");
  if (mode_ == Mode::TRIP && round_->at() == 0) say(!day_ ? "A surprise trip! Stop 1" : "Trip of the day! Stop 1");
  if (isFlag(q.way)) face();
  else if (globe_.earth().zoom() > 1) globe_.zoom(1);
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
    case Screen::COVER: case Screen::PAGE: turnPage(); return;
    case Screen::PLACE: case Screen::MORE: again(); return;
    case Screen::HOWTO: howTo(); return;
    case Screen::HUNT: hunt(); return;
    case Screen::CLUES: clues(); return;
    case Screen::FOUND: blink(); if (ms_ - since_ >= FOUND_MS) show(Screen::FACT); return;
    case Screen::FACT: fact(); return;
    default: done(); return;
  }
}

void Game::goBack() {   // a round left halfway keeps the stamps it gave
  if (screen_ == Screen::MENU || screen_ == Screen::HOWTO) home_ = true;
  else if (screen_ == Screen::PLACE) show(Screen::PAGE);
  else if (screen_ == Screen::MORE) show(card_);
  else {
    if (globe_.earth().zoom() > 1) globe_.zoom(1);
    show(Screen::MENU);
  }
}

void Game::spin(uint32_t ms) {   // the globe, by a finger or by itself
  const bool turns = screen_ == Screen::HUNT || screen_ == Screen::MENU || (screen_ == Screen::DONE && mode_ == Mode::TRIP);
  Input finger = in_;
  if (!turns || signTouch_ || onButton()) finger.down = finger.pressed = finger.released = false;
  const bool moving = globe_.moving();
  globe_.hand(finger, ms);
  globe_.step(ms);
  ms_ = ms;
  if (moving || globe_.moving() || in_.pressed || in_.released || (in_.down && (in_.x != in_.px || in_.y != in_.py))) stale_ = 2;
}

void Game::howTo() {   // the globe sways behind the card: it turns, for a minute
  if (!globe_.moving() && ms_ - since_ < SWAY_MS) globe_.go({{globe_.earth().lon() > 10 ? -8.f : 28.f, 20}, 1}, 1600);
  if (in_.tap) show(Screen::HUNT);
}

void Game::menu() {
  const int hit = which(view::MENU, tapped, in_);
  if (hit < 0 || !in_.tap) return;   // or a drag along it
  if (hit == 4) { page_ = 0; show(Screen::COVER); return; }
  begin((Mode)hit);
  const Question& q = round_->now();   // not one the globe already shows: that would be no question
  const float lon = globe_.earth().lon(), off = remainderf(PLACES[q.place].lon - lon, 360);
  if (q.way == Way::FIND && fabsf(off) < 40) globe_.go({{lon + (off < 0 ? 90 : -90), 20}, 1});
}

void Game::hunt() {
  const Question& q = round_->now();
  if (in_.pressed) {
    fetches_ = lead_ == Lead::PULL;
    nearest_ = farOff_ = apart({globe_.earth().lon(), globe_.earth().lat()}, PLACES[q.place]);
  }
  if (isFlag(q.way)) comeBack();
  if (q.way == Way::FLAG_IN_BAND) {
    if (!round_->misses() && ms_ - saidAt_ > WORDS_MS) say("");
    pickFlag();
    return;
  }
  help();
  if (q.way == Way::MYSTERY && tapped(in_, view::CLUE_AGAIN)) { show(Screen::CLUES); return; }
  if (keyed()) return;
  if (!meant()) return;
  if (!onWords()) pickOnGlobe();
  else if (lead_ == Lead::NONE) say("");   // out of the way of what they hide
}

bool Game::keyed() {   // a flag's three countries stay in view, so those questions have no key
  if (isFlag(round_->now().way) || !tapped(in_, view::KEY)) return false;
  if (ms_ - keyAt_ < SETTLE_MS || ms_ - since_ < SETTLE_MS) return true;   // twice in a hurry, here or on the button before
  keyAt_ = ms_;
  const bool in = !round_->zoomed();
  round_->zoom(in);
  globe_.zoom(in ? CLOSE : 1);
  lead_ = Lead::NONE;   // it told of the other view
  turned_ = round_->misses();
  say("");
  return true;
}

bool Game::onButton() const {   // the finger went down on one: no answer about the land behind it, and no pull at the globe
  if (screen_ != Screen::HUNT || isFlag(round_->now().way)) return false;
  return began(in_, view::KEY) || (round_->now().way == Way::MYSTERY && began(in_, view::CLUE_AGAIN));
}

bool Game::hurried() const { return pressedAt_ - since_ < SETTLE_MS; }   // a slow second press on what brought this page up

bool Game::besideKey() const {   // a tap meant for a round key that just missed it
  constexpr float NEAR = 36 + 15;
  if (isFlag(round_->now().way)) return false;
  auto near = [this](const canvas::Box& b) { return hypotf(in_.downX * 3 + 1 - (b.x0 + b.x1) / 2.f, in_.downY * 3 + 1 - (b.y0 + b.y1) / 2.f) < NEAR; };
  if (!near(view::KEY) && !(round_->now().way == Way::MYSTERY && near(view::CLUE_AGAIN))) return false;
  return !round_->on(globe_.pressed().near, globe_.pressed().n);   // the place itself counts there too
}

bool Game::meant() const {   // a tap that may be an answer
  return in_.tap && !signTouch_ && !onButton() && !besideKey() && !globe_.caught() && !hurried() && ms_ - missedAt_ >= SETTLE_MS && ms_ - pressedAt_ <= REST_MS;
}

bool Game::onWords() const {
  auto in = [this](const canvas::Box& b) { return began(in_, b); };
  if (!in(asked_) && !(*said_ && in(told_)) && (*said_ || !in(view::DOTS))) return false;
  return !round_->on(globe_.pressed().near, globe_.pressed().n);   // what lies under words hides nothing: a tap on the place itself counts
}

// A drag that took the place further off: along the arrow, say. At a pole the globe does not even move.
bool Game::wrongWay(const Place& p) const {
  const auto& e = globe_.earth();
  const float more = apart({e.lon(), e.lat()}, p) - farOff_, grown = hypotf(in_.x - in_.downX, in_.y - in_.downY);
  return globe_.dragged() && grown > 12 && more > (fabsf(e.lat()) > 79 ? -0.5f : 4 / e.zoom());
}

bool Game::stands() const { return !in_.down && !globe_.moving(); }

// Turned after a miss, a pull arrow and its words stay until the place comes into view. Both change once the globe
// stands: what turns over within a flick tells nothing.
void Game::guide() {
  if (pulling()) turned_ = true;
  if (!turned_) return;
  const bool told = settled_;
  settled_ = stands();
  const Place& p = PLACES[round_->now().place];
  const auto s = globe_.earth().spot(p.lon, p.lat);
  if (!settled_) passing(s);
  brake(apart({globe_.earth().lon(), globe_.earth().lat()}, p));
  if (told || !settled_) return;
  if (round_->glowing() && inSight(s)) { lead_ = Lead::NONE; say("Tap the glowing one!"); return; }
  if (inRing(s, lead_ == Lead::RING)) { lead_ = Lead::RING; say(IN_RING); return; }
  const bool wrong = lead_ == Lead::PULL && !along() && wrongWay(p);
  pull(toward(globe_.earth().lon(), globe_.earth().lat(), p));
  say(wrong && !along() ? "Turn it the other way!" : PULL[(int)to_]);   // round the far side the same way is the short one again
}

void Game::brake(float off) {   // a quick pull along the arrow stops where the place comes closest, however fast it was
  if (fetches_ && !in_.down && off > nearest_ && along()) globe_.halt();
  nearest_ = off;
}

bool Game::along() const {   // the drag went where the arrow points
  const Step in = inward();
  const int dx = in_.x - in_.downX, dy = in_.y - in_.downY;
  return dx * in.x + dy * in.y > std::max(abs(dx), abs(dy)) / 2;
}

Game::Step Game::inward() const {
  return {to_ == Compass::EAST ? -1 : to_ == Compass::WEST ? 1 : 0, to_ == Compass::NORTH ? 1 : to_ == Compass::SOUTH ? -1 : 0};
}

void Game::pull(Compass to) {
  if (to != to_ || lead_ != Lead::PULL) slideAt_ = ms_;
  to_ = to; lead_ = Lead::PULL;
}

void Game::blink() {
  const bool now = ms_ / BLINK_MS % 2;
  if (now != bright_) { bright_ = now; stale_ = 2; }
}

bool Game::led() const {   // the words lead to the place
  return round_->now().way != Way::FLAG_ON_MAP && (lead_ != Lead::NONE || turned_ || round_->centered());
}

void Game::help() {
  if (round_->glowing()) blink();
  if (led() && (lead_ != Lead::NONE || turned_ || pulling())) guide();
  if (lead_ == Lead::PULL && ms_ - slideAt_ < 2 * SLIDE_MS + 100) stale_ = 2;
  if (in_.down || globe_.moving()) touched_ = ms_;
  if (round_->now().way != Way::FLAG_ON_MAP && ms_ - touched_ > IDLE_MS) alone();
  else hush();
}

void Game::hush() {   // words that lead stay, but those of a close look have led there
  if (in_.down || in_.released) return;   // not from under a finger
  if ((!led() || round_->zoomed()) && ms_ - saidAt_ > WORDS_MS) say("");
}

void Game::alone() {   // nobody touched the glass for a while
  if (!led()) { say("Drag to turn the globe"); return; }   // and it stays until a touch
  if (lead_ == Lead::NONE && !round_->zoomed()) return;
  lead_ = Lead::NONE;   // no luck with it: the globe goes there by itself, once, at no cost
  turned_ = false;
  round_->center();
  globe_.go(lookAt(round_->now().place));
  say("Look in the middle!");
}

void Game::pickOnGlobe() {
  const auto& [at, near, n] = globe_.pressed();
  const bool there = round_->now().way == Way::FLAG_ON_MAP ? round_->lit(near, n) >= 0 : under(near, n) || round_->on(near, n);
  if (globe_.dragged() && !there) return;   // a short pull at the sea
  if (round_->now().way == Way::FLAG_ON_MAP) {
    const int i = round_->lit(near, n);
    if (i < 0) { say("Tap one with a ring!"); return; }
    if (round_->choose(i) == Verdict::FOUND) found();
    else if (round_->dimmed(i)) missed(Verdict::WRONG, PLACES[round_->now().choice[i]].map, at);
    return;
  }
  const bool zoomed = round_->zoomed();
  const Verdict v = round_->tap(near, n, apart(at, PLACES[round_->now().place]));
  if (v == Verdict::FOUND) { found(); return; }
  if (v == Verdict::ZOOM) { globe_.zoom(at, CLOSE); closer(under(near, n)); return; }
  if (v == Verdict::NOTHING) return;
  missedAt_ = ms_;
  missed(v, under(near, n), at);
  if (v != Verdict::NUDGE) globe_.go(lookAt(round_->now().place), zoomed ? TURN_MS + ZOOM_MS : TURN_MS);
}

void Game::closer(int country) {   // never right on the place: that counts at once
  char name[48], text[96] = "Look closer! Tap again.";
  if (country) { called(country, name, sizeof name); snprintf(text, sizeof text, "That is %s.\nLook closer!", name); }
  lead_ = Lead::NONE;
  turned_ = false;
  say(text);
}

void Game::missed(Verdict v, int country, const earth::Earth::Geo& at) {
  char name[48] = "", text[96];
  const bool leaves = v == Verdict::TURN || v == Verdict::GLOW;   // the globe leaves it, so "that" would be another
  if (country) called(country, name, sizeof name);
  const Place& p = PLACES[round_->now().place];
  lead_ = Lead::NONE;
  if (v == Verdict::NUDGE) {
    if (inRing(globe_.earth().spot(p.lon, p.lat))) lead_ = Lead::RING;
    else pull(toward(globe_.earth().lon(), globe_.earth().lat(), p));
  }
  const bool agree = !country || toward(at.lon, at.lat, p) == to_;   // the way to pull may not be the way from what was tapped
  const char* then = lead_ == Lead::RING ? IN_RING : lead_ == Lead::PULL ? agree ? PULL[(int)to_] : "Pull it in this way!" : v == Verdict::TURN ? "Look in the middle!" : v == Verdict::GLOW ? "Tap the glowing one!" : "Try again!";
  const char* const is = leaves ? "Not" : "That is";
  snprintf(text, sizeof text, "%s %s. %s", is, name, then);
  if (font::textWidth(FONT24, text) > view::WORDS_W) snprintf(text, sizeof text, "%s %s.\n%s", is, name, then);
  if (!country) snprintf(text, sizeof text, "%s", then);
  turned_ = settled_ = false;
  say(text);
}

void Game::passing(const view::Spot& s) {   // the globe still turns: only what is plain to see
  if (inRing(s, lead_ == Lead::RING)) { if (lead_ == Lead::PULL && globe_.dragged()) { lead_ = Lead::RING; say(IN_RING); } }
  else if (lead_ == Lead::RING || (lead_ == Lead::NONE && !inSight(s))) { lead_ = Lead::NONE; stale_ = 2; say(""); }
}

void Game::pickFlag() {
  const int i = which(view::BAND, tapped, in_);
  if (i < 0 || hurried()) return;
  const Verdict v = round_->choose(i);
  if (v == Verdict::FOUND) found();
  else if (v == Verdict::WRONG) {
    char name[48], text[96];
    called(PLACES[round_->now().choice[i]].map, name, sizeof name);
    snprintf(text, sizeof text, "That is %s. Which is mine?", name);
    if (font::textWidth(FONT24, text) > view::BAND_W) snprintf(text, sizeof text, "That is %s.", name);
    say(text);
  }
}

void Game::clues() {
  if (tapped(in_, view::LEFT) && pressedAt_ - turnedAt_ >= SETTLE_MS) {   // round and round, so an earlier one can be read again
    turnedAt_ = ms_;
    clue_ = clue_ % CLUES + 1;
    while (round_->clues() < clue_) round_->nextClue();
    stale_ = 2;
  }
  if (!tapped(in_, view::RIGHT)) return;
  round_->know();
  if (!round_->misses()) say("Find me on the globe!");
  show(Screen::HUNT);
}

void Game::found() {
  const int at = round_->at();
  stamps_[at] = round_->stamp(save_);
  soon_ += round_->misses() < 2;
  dirty_ = true;
  if (teach_) teach_->done();   // a find is what the card taught
  lead_ = Lead::NONE;
  turned_ = false;
  const bool quick = round_->now().way == Way::MYSTERY && round_->clues() == 1 && !round_->misses();
  say(quick ? "With only one clue!" : stamps_[at].gold ? "First try! Gold stamp!" : "You found it!");
  globe_.go(lookAt(round_->now().place, UP));
  show(Screen::FOUND);
}

void Game::more(const Stamp& s) {
  card_ = screen_;
  place_ = s.place; fact_ = s.fact;
  show(Screen::MORE);
}

void Game::fact() {
  if (tapped(in_, view::BEFORE)) { more(kept(round_->at())); return; }
  if (!tapped(in_, view::ONWARD)) return;
  round_->next();
  if (!round_->over()) { ask(); return; }
  round_->finish(save_);
  last_ = round_->places();
  dirty_ = true;
  stop_ = named_ = 0;
  telemetry::roundFinished(svc_, {STORE, (long)mode_ + 1, "done", (long)((ms_ - startedAt_) / 1000), soon_});
  show(Screen::DONE);
}

void Game::done() {
  if (mode_ == Mode::TRIP) tour();
  if (hurried()) return;
  if (tapped(in_, view::AGAIN)) begin(mode_ == Mode::TRIP ? Mode::FIND : mode_);
  else if (tapped(in_, view::PASSPORT)) { page_ = 0; show(Screen::COVER); }
}

const char* Game::title() {
  const bool trip = mode_ == Mode::TRIP;
  for (const Stamp& s : stamps_) if (s.openedPack) {
    snprintf(said_, sizeof said_, "%d new places are open!", PACK_PLACES);
    return said_;
  }
  if (!trip || !named_ || named_ > STOPS) return trip ? "What a trip!" : "Well done!";
  snprintf(said_, sizeof said_, "%d. %s", named_, PLACES[round_->stop(named_ - 1).place].name);
  return said_;
}

void Game::tour() {
  const bool there = stop_ > STOPS || ms_ - since_ >= STOP_MS * (uint32_t)(stop_ - 1) + HOP_MS;
  const int here = there ? stop_ : stop_ - 1;   // the name comes once its place has
  if (stop_ && here != named_) { named_ = here; stale_ = 2; }
  if (stop_ > STOPS || ms_ - since_ < STOP_MS * (uint32_t)stop_) return;
  if (stop_ < STOPS && !in_.down && !globe_.dragged()) globe_.go(lookAt(round_->stop(stop_).place, 20), HOP_MS);
  stop_++;   // one past the last: the words change
  stale_ = 2;
}

void Game::turnPage() {
  if (screen_ == Screen::COVER) { if (tapped(in_, view::STAMPS)) show(Screen::PAGE); return; }
  if (page_ + 1 < view::BOOK_PAGES && tapped(in_, view::ONWARD)) { page_++; show(Screen::PAGE); }
  else if (tapped(in_, view::BEFORE)) {
    if (page_) { page_--; show(Screen::PAGE); } else show(Screen::COVER);
  } else openStamp();
}

void Game::openStamp() {
  for (int i = 0; i < view::BOOK_PAGE; i++) {
    const int p = page_ * view::BOOK_PAGE + i;
    if (p >= N_PLACES || !has(save_.found, p) || !tapped(in_, view::slot(i))) continue;
    place_ = p; fact_ = 0;
    globe_.go(lookAt(p, UP));
    show(Screen::PLACE);
    return;
  }
}

void Game::again() {
  if (screen_ == Screen::MORE) { if (tapped(in_, view::NEXT)) show(card_); return; }
  if (tapped(in_, view::BEFORE)) { more({(uint8_t)place_, fact_, false, false, false}); return; }
  if (!tapped(in_, view::ONWARD)) return;
  fact_ = !fact_;
  show(Screen::PLACE);   // afresh, or a hurried second tap turns it back
}

// ---- drawing

int Game::light(uint8_t* lit) const {
  if (screen_ == Screen::PLACE) { lit[PLACES[place_].map] = LIT; return 1; }
  if (screen_ != Screen::HUNT && screen_ != Screen::FOUND && screen_ != Screen::FACT) return 0;
  const Question& q = round_->now();
  const uint8_t shade = bright_ ? GLOW : LIT;
  constexpr uint8_t APART[3] = {LIT, GLOW, LIT3};   // two that touch are still two
  int n = 0;
  auto set = [&](int place, uint8_t s) { lit[PLACES[place].map] = s; n++; };
  if (screen_ == Screen::FOUND || screen_ == Screen::FACT) set(q.place, screen_ == Screen::FOUND ? shade : (uint8_t)LIT);
  else if (q.way == Way::FLAG_ON_MAP) for (int i = 0; i < 3; i++) set(q.choice[i], round_->dimmed(i) ? (uint8_t)OUT : APART[i]);
  else if (q.way == Way::FLAG_IN_BAND) set(q.place, LIT);
  else if (round_->glowing()) set(q.place, shade);
  return n;
}

void Game::drawGlobe() {
  uint8_t lit[sizeof TINT] = {};
  const int n = light(lit);
  ground::show(nullptr);
  globe_.earth().draw(n ? lit : nullptr, WHITE_EDGE);
}

void Game::drawTrip() {
  const int n = std::min(round_->at() + (screen_ == Screen::FACT || screen_ == Screen::FOUND), STOPS);
  const int pins = screen_ == Screen::DONE ? n : round_->at();   // none on the place just found: it would cover it
  for (int i = 1; i < n; i++) {
    const Place &a = PLACES[round_->stop(i - 1).place], &b = PLACES[round_->stop(i).place];
    const int dots = (int)(apart(a, b) / 5);   // one every five degrees
    for (int k = 1; k < dots; k++) {
      const auto at = between(a, b, (float)k / dots);
      const auto s = globe_.earth().spot(at.lon, at.lat);
      if (s.front) view::dot(s, 4);
    }
  }
  for (int i = 0; i < pins; i++) {
    const Place& p = PLACES[round_->stop(i).place];
    const auto s = globe_.earth().spot(p.lon, p.lat);
    if (!s.front || !gfx565::inCircle(s.x, s.y, 30)) continue;   // its number would run off the glass
    if (screen_ == Screen::HUNT) view::dot(s, 7); else view::stop(s, i + 1);   // small while a place beside it may be asked
  }
}

void Game::point(int place) {   // a ring round a country with less land than the ring holds
  constexpr int R = 28;
  const auto s = globe_.earth().spot(PLACES[place].lon, PLACES[place].lat);
  if (!s.front) return;
  for (auto [x, y] : {std::pair{R, 0}, {-R, 0}, {0, R}, {0, -R}}) {
    Near near[1];
    if (globe_.earth().near(s.x + x, s.y + y, 1, near, 1) && near[0].country == PLACES[place].map) continue;
    view::ring(s);
    return;
  }
}

void Game::drawArrow() {
  if (globe_.moving() || pulling()) return;
  // From the place's side of the glass inward, the way a finger brings it in.
  constexpr int FROM[4][2] = {{240, 166}, {452, 236}, {240, 318}, {28, 236}};
  const int x = FROM[(int)to_][0], y = FROM[(int)to_][1], length = to_ == Compass::EAST || to_ == Compass::WEST ? 130 : 96;
  const auto [dx, dy] = inward();
  const uint32_t t = ms_ - slideAt_;
  const float along = t < 2 * SLIDE_MS ? std::min(1.f, (t % SLIDE_MS) * 1.3f / SLIDE_MS) : 0.f;   // it waits a little at the end, and rests where a finger starts
  view::arrow(x, y, (float)dx, (float)dy, length);
  view::fingertip(x + (int)(dx * along * (length - 24)), y + (int)(dy * along * (length - 24)));
}

void Game::drawHunt() {
  const Question& q = round_->now();
  char text[64];
  asked_ = {};
  if (q.way == Way::FLAG_IN_BAND) {
    point(q.place);
    view::band(q, *round_, which(view::BAND, pressed, in_), *said_ ? said_ : "Which flag is mine?");
    view::dots(round_->at());
    return;
  }
  if (q.way == Way::FLAG_ON_MAP) {
    for (int i = 0; i < 3; i++) if (!round_->dimmed(i)) {
      const auto s = globe_.earth().spot(PLACES[q.choice[i]].lon, PLACES[q.choice[i]].lat);
      if (s.front) view::ring(s);   // all alike: the one without would seem no choice
    }
    if (!leaveAt_) { view::whoseFlag(q.place); asked_ = view::WHOSE; }
  } else if (q.way == Way::MYSTERY) view::clueKey(pressed(in_, view::CLUE_AGAIN));
  else if (!leaveAt_) {
    snprintf(text, sizeof text, "Find %s", PLACES[q.place].name);
    asked_ = view::pill(text, view::SUN, view::ASK);
  }
  if (lead_ == Lead::PULL) drawArrow(); else if (lead_ == Lead::RING) view::middle();
  if (*said_) told_ = view::pill(said_, view::CREAM, view::FOOT, view::WORDS_W);   // one thing at a time at the foot of the glass
  else view::dots(round_->at());
  if (q.way != Way::FLAG_ON_MAP) view::key(round_->zoomed(), pressed(in_, view::KEY));
}

void Game::draw() {
  drawGlobe();
  const bool round = screen_ == Screen::HUNT || screen_ == Screen::FOUND || screen_ == Screen::FACT || screen_ == Screen::DONE;
  if (round && mode_ == Mode::TRIP) drawTrip();
  if (screen_ >= Screen::COVER) drawBook(); else drawPlay();
  if (leaveAt_) asked_ = view::pill("Hold to leave", view::CREAM, view::ASK);   // right under the finger; at the foot it looked like a button
  ui::sign565(screen_ != Screen::MENU && screen_ != Screen::HOWTO, ui::pressingSign(in_), inRound() ? hold_.ring() : 0);
  ground::mark(240 - 48, 0, 96, 90);
}

// Which of two buttons is down, -1: neither.
int Game::two(const canvas::Box& a, const canvas::Box& b) const { return pressed(in_, a) ? 0 : pressed(in_, b) ? 1 : -1; }

Stamp Game::kept(int stop) const {   // as the passport has it: gold stays gold
  Stamp s = stamps_[stop];
  s.gold = has(save_.gold, s.place);
  return s;
}

void Game::drawPlay() {
  switch (screen_) {
    case Screen::MENU: view::menu(which(view::MENU, pressed, in_), day_ && save_.trip == day_); break;
    case Screen::HOWTO: {
      howto::Card card;
      card.begin(howto::TAP, true);
      ground::mark(0, 0, 480, 480);
      howto::draw(card, LINES, LOOK);
      view::key(false, false);
      break;
    }
    case Screen::HUNT: drawHunt(); break;
    case Screen::CLUES:
      view::clueCard(round_->now(), clue_, two(view::LEFT, view::RIGHT));
      if (!leaveAt_) view::pill("Mystery place", view::MINT, view::ASK);
      break;
    case Screen::FOUND: view::pill(said_, view::SUN, view::FOOT, view::WORDS_W); break;
    case Screen::FACT: view::factCard(kept(round_->at()), "Next", two(view::BEFORE, view::ONWARD)); break;
    default: {
      Stamp stamps[STOPS];
      for (int i = 0; i < STOPS; i++) stamps[i] = kept(i);
      view::done(title(), mode_ == Mode::TRIP, stamps, two(view::AGAIN, view::PASSPORT));
      break;
    }
  }
}

void Game::drawBook() {
  switch (screen_) {
    case Screen::COVER: view::cover(save_); view::button({"Stamps", view::CREAM}, view::STAMPS, pressed(in_, view::STAMPS)); break;
    case Screen::PAGE:
      view::bookPage(save_, page_);
      view::pages(page_ + 1 < view::BOOK_PAGES, two(view::BEFORE, view::ONWARD));
      break;
    case Screen::MORE: view::morePage(place_, fact_, pressed(in_, view::NEXT)); break;
    default: view::factCard({(uint8_t)place_, fact_, false, has(save_.gold, place_), false}, fact_ ? "Fact 1" : "Fact 2", two(view::BEFORE, view::ONWARD)); break;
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
  static const char* const N[] = {"where_menu", "where_howto", "where_hunt", "where_clues", "where_found", "where_fact", "where_done", "where_cover", "where_page", "where_place", "where_more"};
  return N[(int)screen_];
}
void Game::debugPrint() {
  printf("[whereabouts found=%d gold=%d", count(save_.found), count(save_.gold));
  if (round_) {
    const Question& q = round_->now();
    const auto s = globe_.earth().spot(PLACES[q.place].lon, PLACES[q.place].lat);
    printf(" stop=%d way=%d place=%s at=%d,%d%s misses=%d zoomed=%d", round_->at(), (int)q.way, PLACES[q.place].name, s.x / 3, s.y / 3, s.front ? "" : " behind", round_->misses(), round_->zoomed());
    for (int i = 0; isFlag(q.way) && i < 3; i++) if (q.choice[i] == q.place) printf(" flag=%d", i);
  }
  printf("]\nscreen=%s\n", screenName());
}
void Game::debugCmd(const char* cmd) {
  if (!strcmp(cmd, "show") && round_ && !round_->over()) globe_.go(lookAt(round_->now().place));
}
}  // namespace whereabouts
