#include "game.h"
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "day.h"
#include "launcher_icon.h"
#include "lines.h"
#include "skills.h"
#include "telemetry.h"
#include "generated/words.h"
#include "tiles.h"

namespace kiwi {
const gfx::Sprite& Game::icon() const { return LAUNCHER_ICON; }

void Game::enter(const AppEnter& e) {
  ms_ = e.ms; nowSec_ = e.nowSec;
  stars_ = e.stars; book_ = e.book; player_ = e.who ? e.who->id : 0;
  in_ = Input{}; home_ = false;
  line_[0] = 0;
  frames_.reset();
  restart();
}
void Game::restart() { who_ = doing_ = -1; tilePage_ = 0; recent_ = {}; go(paint::Page::Who); }
void Game::leave() { lines::cancel(); }

void Game::go(paint::Page p) {
  if (page_ == paint::Page::Think && p != paint::Page::Think) lines::cancel();
  page_ = p;
  gate_.shown(ms_);
}
int Game::tiles() const { return page_ == paint::Page::Doing ? N_DOING : N_WHO; }

void Game::pick(int i) {
  const int idx = tilePage_ * paint::PER_PAGE + i;
  if (idx >= tiles()) return;
  tilePage_ = 0;
  if (page_ == paint::Page::Who) { who_ = idx; go(paint::Page::Doing); }
  else { doing_ = idx; go(paint::Page::Ready); }
}

void Game::ask() {   // a new ending of this start: the next seed
  seed_ = ms_ * 2654435761u ^ ++asked_;
  tries_ = repeats_ = 0;
  spare_ = false;
  askedMs_ = ms_;
  go(paint::Page::Think);
  pending_ = true;
}

void Game::stock() {   // nothing made: no telemetry, no line counted for the star
  snprintf(line_, sizeof line_, "%s", STOCK_LINE);
  sayFrom_ = ms_;
  go(paint::Page::Say);
}

void Game::think() {   // the line is written on the engine's task; it shows only once it is done and usable
  if (ms_ - askedMs_ > GIVE_UP_MS) {   // no memory for the engine, say
    lines::cancel();
    if (spare_) said(); else stock();
    return;
  }
  if (pending_) {   // the engine takes it once the last line has wound down
    lines::Ask a;
    char start[48];
    startOf(who_, doing_, start, sizeof start);
    a.start = start; a.seed = seed_ ? seed_ : 1; a.words = WORDS; a.nWords = N_WORDS;
    if (lines::ask(a)) pending_ = false;
    return;
  }
  switch (lines::state()) {
    case lines::WORKING: return;
    case lines::IDLE: pending_ = true; return;   // a sleep stopped it: the same seed again
    case lines::FAILED: stock(); return;          // no memory for the model
    case lines::READY: break;
  }
  if (ms_ - askedMs_ < THINK_MS) return;   // Kiwi always thinks a moment, however fast the line came
  const char* e = lines::line();
  while (*e == ' ') e++;
  judge(e);
}

void Game::judge(const char* e) {   // a whole line from the engine: say it, or ask with the next seed
  if (usable(e, doing_)) {
    const uint32_t topic = topicOf(e);
    snprintf(line_, sizeof line_, "%s", e);
    if (!recent_.has(topic) || ++repeats_ > REPEAT_TRIES) { recent_.add(topic); said(); return; }
    spare_ = true;   // on a topic just said: one more seed, this one kept in case
  } else if (++tries_ >= MAX_TRIES) {
    if (spare_) said(); else stock();
    return;
  }
  seed_ = seed_ * 2654435761u + 1;   // the next seed of this line
  pending_ = true;
}

void Game::said() {
  sayFrom_ = ms_;
  go(paint::Page::Say);
  telemetry::emit("line_made", {telemetry::P("game", name()), telemetry::P("who", (long)who_),
                                telemetry::P("doing", (long)doing_), telemetry::P("seed", (long)(seed_ & 0x7fffffff)),
                                telemetry::P("chars", (long)strlen(line_)), telemetry::P("tries", (long)tries_ + 1),
                                telemetry::P("ms", (long)(ms_ - askedMs_))});
  Day* d = nullptr;   // this kid's day, else a free slot, else the first
  for (Day& x : days_) if (x.lines && x.id == player_) d = &x;
  for (Day& x : days_) if (!d && !x.lines) d = &x;
  if (!d) d = &days_[0];
  const uint32_t today = os::dayOf(nowSec_);
  if (d->id != player_ || os::newDay(today, d->day)) *d = {player_, today, 0};
  if (++d->lines == STAR_LINES) skills::earnForPlay(book_, stars_, nowSec_, 1);
}

void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  ms_ = ms; nowSec_ = nowSec;
  in_ = in;
  gate_.filter(in_, ms_);
  if (ui::clicked(in_, paint::HOME)) { lines::cancel(); home_ = true; return; }
  if (page_ != paint::Page::Who && ui::clicked(in_, paint::RESTART)) { restart(); return; }
  switch (page_) {
    case paint::Page::Who:
    case paint::Page::Doing: tileTaps(); break;
    case paint::Page::Ready:
      if (ui::clicked(in_, paint::GO) || ui::clicked(in_, paint::KIWI)) ask();
      break;
    case paint::Page::Think: think(); break;
    case paint::Page::Say: sayTaps(); break;
  }
}

void Game::tileTaps() {
  for (int i = 0; i < paint::PER_PAGE; i++) if (ui::clicked(in_, paint::TILE[i])) { pick(i); return; }
  if (ui::clicked(in_, paint::KIWI)) hopFrom_ = ms_;   // Kiwi hops: words first
  if (ui::clicked(in_, paint::MORE)) {
    const int pages = (tiles() + paint::PER_PAGE - 1) / paint::PER_PAGE;
    tilePage_ = (tilePage_ + 1) % pages;
    gate_.shown(ms_);
  }
}

void Game::sayTaps() {
  if (ui::clicked(in_, paint::AGAIN) || ui::clicked(in_, paint::KIWI)) ask();
  else if (ui::clicked(in_, paint::NEW)) restart();
  else if (ui::clicked(in_, paint::BUBBLE)) sayFrom_ = ms_;   // again, from the first word
}

void Game::render() {
  char start[48], typed[96];
  startOf(who_, doing_, start, sizeof start);
  const int words = (int)((ms_ - sayFrom_) / WORD_MS) + 1;
  const size_t n = wordsPrefix(line_, words);
  snprintf(typed, sizeof typed, "%.*s", (int)n, line_);
  paint::View v;
  v.page = page_; v.ms = ms_; v.start = start; v.said = typed; v.in = &in_;
  v.talking = page_ == paint::Page::Say && line_[n] != 0;
  v.hop = ms_ - hopFrom_ < HOP_MS;
  for (int i = 0; i < paint::PER_PAGE; i++) {
    const int idx = tilePage_ * paint::PER_PAGE + i;
    v.tiles[i] = idx < tiles() ? (page_ == paint::Page::Doing ? DOING[idx] : WHO[idx]) : nullptr;
  }
  // Everything the picture shows: a page that has not changed is not drawn again.
  const struct {
    uint8_t page, tilePage; int8_t who, doing; uint16_t typed; uint8_t beat, down, hop; int16_t x, y;
  } look = {(uint8_t)page_, (uint8_t)tilePage_, (int8_t)who_, (int8_t)doing_, (uint16_t)n,
            (uint8_t)(page_ == paint::Page::Think ? ms_ / 20 % 60 : v.talking ? ms_ / 140 % 2 : 0), in_.down, v.hop,
            (int16_t)(in_.down ? in_.x : 0), (int16_t)(in_.down ? in_.y : 0)};
  frames_.render(nullptr, 0, os::crc32(&look, sizeof look), [&] { paint::draw(v); });
}

const char* Game::screenName() const {
  static const char* const N[] = {"kiwi_who", "kiwi_doing", "kiwi_ready", "kiwi_think", "kiwi_say"};
  return N[(unsigned)page_];
}
void Game::debugPrint() {
  printf("[kiwi page=%s who=%d doing=%d seed=%lu tries=%d chars=%d line=\"%s\"]\n", screenName(), who_, doing_,
         (unsigned long)seed_, tries_, (int)strlen(line_), line_);
}
void Game::debugCmd(const char* cmd) {
  unsigned long s;
  if (sscanf(cmd, "line %lu", &s) == 1 && who_ >= 0 && doing_ >= 0) { ask(); seed_ = (uint32_t)s; }
}
}  // namespace kiwi
