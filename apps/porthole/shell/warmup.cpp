// The warm-up: a grown-up's switch on Device 1/3 ("Math quiz", off by default; a parent decision of 2026-11-30). While
// it is on, after a game's round, race, match or level ends (telemetry::roundFinished, the one hook every game
// already calls) and the kid moves on from its result, they answer a times-table card from their own Times Cards deck:
// the same cards, grading and spacing as in Times Cards (games/times-cards/deck.h), kept in the same save, so what
// is practised here counts there and the other way round. The game waits underneath, not updated, its clock stopped,
// and carries on where it was once the card is answered right, with the tap that brought the card: a miss shows the answer and asks again. The house leaves
// for the launcher, and the card stays owed (as it does when the kid leaves before it shows): the next game this kid
// opens starts with it, until it is answered. Times Cards itself opens as ever, and answers nothing owed.
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "save.h"
#include "shell.h"
#include "telemetry.h"

namespace {
constexpr uint8_t WARMUP_CARDS = 1;      // one question between rounds
constexpr uint32_t SHOW_MS = 1500;       // the round's result stays up at least this long before a tap moves on
}

// Whether the open game may have a warm-up at all.
bool Shell::warmupFits() const {
  int on[MAX_APPS]; const int m = games(on);
  bool shown = false;   // a grown-up's Games switch hides the quiz between rounds too
  for (int i = 0; i < m; i++) shown |= apps_[on[i]] == quiz_;
  return warmupOn_ && !demo_ && quiz_ && app_ != quiz_ && !app_->addon() && shown;
}

// After the game's update: a round's end makes the warm-up due (once, whatever happens: a count that moved while the
// switch was off must not start one later), remembering the screen it was played on. `before` is that screen's name.
void Shell::noteRound(const char* before) {
  const uint32_t n = telemetry::roundsEnded();
  if (n == rounds_) return;
  rounds_ = n;
  if (!warmupFits()) return;
  owed_ |= (uint8_t)(1 << active_);
  due_ = true; left_ = false; dueMs_ = ms_;
  snprintf(playScreen_, sizeof playScreen_, "%s", before);
}

// The warm-up comes between rounds, never over the round's result: when the kid taps to move on from it (on any page
// but the one the round was played on, once SHOW_MS have passed), or when the game moves on by itself and play starts
// again (Marble Kick's next level). A game that never leaves its play screen gets none
// until the next game is opened (owed_).
bool Shell::warmupNow(bool beforeUpdate) {
  if (!due_) return false;   // nor while one is up: a round ends only in the game
  const bool playing = !strcmp(app_->screenName(), playScreen_);
  if (!playing) left_ = true;
  const bool go = beforeUpdate ? in_.pressed && !playing && ms_ - dueMs_ >= SHOW_MS : left_ && playing;
  if (go) due_ = false;
  return go;
}

void Shell::startWarmup() {
  const Profile me = shell::toProfile(prof_, active_);
  quizLen_ = shell::loadRetry(*st_, quiz_->store(), shell::key('s', active_), quizBlob_, shell::BLOB_MAX);
  quizUnread_ = st_->failed();
  const SaveSlot save = {quizBlob_, quizLen_};
  AppEnter e{&me, &me, &save, 1, now_, ms_, light_ != shell::LIGHT_AUTO, &wallet_, nullptr, 0, &rec().book};
  e.warmup = WARMUP_CARDS;
  quiz_->enter(e);
  warm_ = true; warmStars_ = wallet_;
  gate_.shown(ms_);   // the finger that moved on does not answer the first card
}

// The tap that brought the card is the kid's "Try again": the game gets it when the card is answered, as a press and
// then its release, where it was. Leaving by the house drops it (openIdx).
void Shell::keepTap() { tapLeft_ = 2; tapX_ = in_.x; tapY_ = in_.y; tap_ = InputTracker{}; }
void Shell::giveTap() {
  Input t = tap_.step(tapLeft_-- == 2, tapX_, tapY_, ms_);
  t.gx = in_.gx; t.gy = in_.gy; t.gz = in_.gz;
  in_ = t;
}

void Shell::updateWarmup() {
  quiz_->update(now_, ms_, in_);
  flushQuiz();   // each answer is stored as it is picked: the stars it pays are saved after it, with the game's save (budgetTick)
  const App::QuizState state = quiz_->quizState();
  if (state != App::QUIZ_ASKING) owed_ &= (uint8_t)~(1 << active_);   // at once: time may run out while the green shows
  if (state == App::QUIZ_OVER) { endWarmup(); news_.open(app_->store(), now_); }
}

void Shell::endWarmup() {
  quiz_->leave();
  flushQuiz();
  warm_ = false;
  heldMs_ += ms_ - warmFrom_;   // the game carries on from where its clock stopped: no timer ran out under the cards
  rounds_ = telemetry::roundsEnded();
  canvas::overdrawn()++;   // a game that repaints only what moved repaints whole: the cards were on its buffers
  gate_.shown(ms_);        // the finger on the last answer does not tap the game
}

// Like flushApp, without its retries: shortcut: a failed write loses that answer's grading (the stars stay), fine for
// a card; give it flushApp's retry copy if writes ever fail in practice.
void Shell::flushQuiz() {
  const void* data; size_t len;
  if (!quiz_->takeSave(&data, &len, true) || !len || len > shell::BLOB_MAX) return;
  // a newer build's deck (or one it could not read) is not this build's to replace; the stars its answers paid go back
  if (quizUnread_ || os::save::newer(quizBlob_, quizLen_, data, len)) { wallet_ = warmStars_; return; }
  if (len == quizLen_ && !memcmp(data, quizBlob_, len)) return;
  memcpy(quizBlob_, data, len); quizLen_ = len;
  st_->save(quiz_->store(), shell::key('s', active_), quizBlob_, quizLen_);
}

void Shell::debugWarmup() {   // its cards print after the game's, so their keys win
  if (warm_) quiz_->debugPrint();
  printf("[warmup warmup_on=%d warm=%d]\n", warmupOn_ ? 1 : 0, warm_ ? 1 : 0);
}

// Read back, like the sound: a failed flash write must not claim the switch changed.
bool Shell::saveWarmup(bool on) {
  const uint8_t v = on ? 1 : 0;
  st_->save("sys", "warmup", &v, 1);
  uint8_t saved = 2;
  if (st_->load("sys", "warmup", &saved, 1) != 1 || saved != v) return false;
  warmupOn_ = on;
  if (!on) owed_ = 0;
  return true;
}
