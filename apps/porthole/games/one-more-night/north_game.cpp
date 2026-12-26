#include "game.h"
#include "north_weather.h"
#include "north_cards.h"
#include "gfx565.h"
#include "ground.h"
#include "uk_fonts.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace island {
using C = Card;
using K = Command;

// Both backs have disappeared by frame 110. Leave a glimpse of open water before cutting away.
constexpr uint32_t DIVE_MS = 116 * 55, DIVE_SPEED = 10;

void Game::loadNorth(bool forward) {
  auto& n = save_.north;
  const bool fromStory = card_ >= C::N_tart && card_ < C::N_end && album_.extra();
  const C last = card_;
  card_ = overlay_ == C::Count ? n.card(retrying_) : overlay_;
  char name[sizeof labels_[0]];
  snprintf(name, sizeof name, "n%s.0", n.name(card_));
  if (strcmp(labels_[label_], name)) {
    label_ ^= 1;
    strcpy(labels_[label_], name);
  }
  if (forward && fromStory && n.at) {
    auto prior = n;
    --prior.at;
    if (prior.card(false) == last && !strcmp(prior.art(), n.art())) forward = false;
  }
  forward_ = forward;
  message_ = nullptr;
  opened_ = arrives_ = ms_;
  skips_ = false;
  hint_ = ms_ - 1000;
  globe_.close();
  failed_ = !album_.load(card_) || (card_ == C::N_globe && !globe_.reset(svc_, true, n.far > n.at));
  if (failed_) { media_ = album_.status(); return; }
  full_ = false;
  preview_ = forward && !album_.late() && album_.extra();
  anticipate();
}

Card Game::northOpens(Command k) const {
  auto n = save_.north;
  if (k == K::Menu) return C(unsigned(C::N_menu0) + n.act());
  if (k == K::Album) return n.photos();
  if (k == K::Resume) return n.card(retrying_);
  if (k == K::Back && overlay_ == C::Count && n.at) { --n.at; return n.card(false); }
  if (k < K::Choice0) return C::Count;
  const unsigned index = unsigned(k) - unsigned(K::Choice0);
  if (overlay_ != C::Count)
    return overlay_ == n.photos() && index < 4 ? C(unsigned(C::N_print_pair) + index) : C::Count;
  n.choose(index);
  return n.card(retrying_ && n.at == save_.north.at);
}

Card Game::northPrediction() const {
  const auto& n = save_.north;
  if (card_ == C::N_end || (overlay_ >= C::N_print_pair && overlay_ <= C::N_print_trio)) return n.photos();
  if (overlay_ == C::Count) return n.upcoming(retrying_);
  if (overlay_ <= C::N_menu2) return n.card(retrying_);
  return C::Count;
}

void Game::showNorth(Card overlay, const char* via) {
  overlay_ = overlay;
  if (!strcmp(via, "solved") || !strcmp(via, "reset")) urgent_ = true;
  transition(via);
}

void Game::northChoice(unsigned index) {
  auto& n = save_.north;
  if (overlay_ != C::Count) {
    if (overlay_ == n.photos() && index < 4) showNorth(C(unsigned(C::N_print_pair) + index), "choose");
    return;
  }
  const auto at = n.at;
  message_ = n.choose(index);
  if (message_) {
    messageAt_ = ms_;
    stats_.note(Action::Miss);
    return;
  }
  stats_.note(Action::Inspect);
  if (n.at != at) {
    retrying_ = false;
    showNorth(C::Count, "solved");
  } else {
    dirty_ = true;
    guard_ = NEW_PAGE;   // The next step's choice can sit in the same place, and a toggle must not undo itself.
    loadNorth(false);
    if (failed_) stats_.show(ms_, view(), "choose");
  }
}

void Game::northTap(Command k) {
  auto& n = save_.north;
  if (k >= K::Choice0) return northChoice(unsigned(k) - unsigned(K::Choice0));
  if (k == K::Home) { home_ = true; return; }
  if (k == K::Menu) return showNorth(C(unsigned(C::N_menu0) + n.act()), "choose");
  if (k == K::Album) {
    if (overlay_ == C::Count || overlay_ <= C::N_menu2) albumFromEnd_ = card_ == C::N_end;
    return showNorth(n.photos(), "choose");
  }
  if (k == K::Reset) return showNorth(C::N_reset, "choose");
  if (k == K::Resume) return showNorth(C::Count, overlay_ == C::N_title ? "page" : "restore");
  if (k == K::Back && overlay_ != C::Count)
    return northTap(overlay_ <= C::N_menu2 || (overlay_ == n.photos() && albumFromEnd_) ? K::Resume : K::Menu);
  northNavigate(k);
}

void Game::northNavigate(Command k) {
  auto& n = save_.north;
  retrying_ = false;
  if (k == K::Portugal) {
    n.active = 0;
    auto& trip = save_.trip;
    if (trip.at.scene == Scene::Journal) trip.resume();   // Portugal is the story, not the bag left open over it
    if (trip.at.scene == Scene::North) trip.travel(Scene::Lisbon);   // and not the mail from Iceland
    return showNorth(C::Count, "restore");
  }
  if (k == K::Title || (k == K::Back && !n.at))
    return showNorth(n.far ? C::N_resume : C::N_title, "back");
  if (k == K::Back) { --n.at; return showNorth(C::Count, "back"); }
  if (k == K::Next) {
    if (card_ == C::N_quiet) n.win();
    else n.next();
    return showNorth(C::Count, "page");
  }
  if (k == K::Again && card_ == C::N_retry) {
    retrying_ = true;
    n.restart();
    stats_.note(Action::Retry);
    return showNorth(C::Count, "retry");
  }
  if (k == K::Erase && overlay_ == C::N_reset) {
    n = {};
    n.active = 1;
    showNorth(C::Count, "reset");
  }
}

// A finger on Back or Journal owns the tap even if the nest timer expires.
static bool holdsNavigation(const Input& in, const Album& album) {
  if (!in.down && !in.released) return false;
  const auto button = album.command(in.downX, in.downY);
  return button == K::Back || button == K::Menu;
}

// The save already holds the end of the lane, so the swim and the rest in the nest are only a show.
// A touch skips either one and does nothing else. A quick swipe also makes its move.
bool Game::duckShow(const Input& in) {
  constexpr uint32_t REST = 2500, SEEN = 400;   // a tap meant for the swim can land just after it
  const auto& maps = save_.north.maps;
  if (card_ != C::N_ducks || holdsNavigation(in, album_)) return false;
  const bool hurry = in.pressed && !repeated(in, K::None);
  if (in.pressed) skips_ = swimLeft();
  if (swimLeft()) {
    if (hurry) arrives_ = ms_;
  } else if (ducksHome(maps) && ms_ - arrives_ >= (hurry ? SEEN : REST)) {
    turnPage(in);
    block_ = in.down;
    return true;
  }
  const bool skip = in.tap && skips_, rests = ducksHome(maps);
  if (in.tap && (skip || rests) && !repeated(in, K::None)) remember(in, K::None);
  return skip || rests;
}

// True when this touch finishes the road.
bool Game::northMap(const Input& in) {
  auto& maps = save_.north.maps;
  const bool ducks = card_ == C::N_ducks;
  MapMove move;
  if (in.tap) move = northMapTap(maps, ducks, in.x*3+1, in.y*3+1, stats_);
  else if (ducks && in.released && album_.command(in.downX, in.downY) == K::None)
    move = duckSwipe(maps, in, stats_);
  else return false;
  if (move == MapMove::Stuck) stats_.note(Action::Hint);
  else dirty_ = true;
  hint_ = move == MapMove::Stuck ? ms_ : ms_ - 1000;
  if (move == MapMove::Swam) {
    arrives_ = ms_ + duckSwimMs(maps);
    if (ducksHome(maps)) urgent_ = true;
    if (in.tap) remember(in, K::None);
  }
  return move == MapMove::Won;
}

void Game::northPlay(const Input& in) {
  if (card_ == C::N_globe) {
    const auto event = globe_.update(in, ms_);
    if (event == Globe::SPIN) globeSpun(in);
    if (event == Globe::INSPECT) stats_.note(Action::Inspect);
    if (event == Globe::MISS) miss();
    if (event != Globe::ICELAND) return;
  } else if (card_ == C::N_road || card_ == C::N_ducks) {
    if (!northMap(in)) return;
  } else if (in.tap) return miss();
  else return;
  turnPage(in);
}

void Game::turnPage(const Input& in) {
  save_.north.win();
  retrying_ = false;
  if (in.pressed || in.tap) remember(in, K::None);
  showNorth(C::Count, "solved");
}

void Game::northInput(const Input& in) {
  if (preview_ && ms_ - opened_ >= 990) preview_ = false;
  if (duckShow(in)) return;
  const K k = album_.command(in.x, in.y);
  if (in.tap && repeated(in, k)) return anticipate();
  if (preview_ || full_ || (k == K::Reveal && album_.extra())) {
    aim(in);   // slid off a button onto the picture
    if (in.tap) {
      remember(in, k, NEW_PAGE);
      if (!preview_ && !full_) { save_.north.seen = 1; dirty_ = true; stats_.note(Action::Reveal); }
      full_ = !preview_ && !full_;
      preview_ = false;
    }
    return;
  }
  northPress(in, k);
}

// Finish the first dive on an early tap. Back and the journal can still interrupt it.
bool Game::diveShow(const Input& in, Command k) {
  if (card_ != C::N_quiet) return false;
  const bool hurry = in.tap && k == K::Next;
  if (arrives_ != opened_) {
    if (in.down || in.released || swimLeft()) return hurry;
    lastTap_ = ms_;   // Guard the next page from a second tap in the same spot.
    northNavigate(K::Next);
    return true;
  }
  const auto elapsed = ms_ - opened_;
  if (!hurry || elapsed >= DIVE_MS) return false;
  remember(in, k);
  arrives_ = ms_ + (DIVE_MS - elapsed) / DIVE_SPEED;
  return true;
}

void Game::northPress(const Input& in, Command k) {
  if (diveShow(in, k)) return;
  light(in, k);
  aim(in);
  if (!in.tap || k == K::None) return northPlay(in);
  remember(in, k);
  northTap(k);
}

static void message(const char* text, int middle, int limit) {
  const auto& f = ukfont::FONT24;
  const int w = std::min(font::textWidth(f, text), limit), h = font::textHeight(f, text, w, -2);
  const int y = middle - h/2;
  ground::mark(230-w/2, y-4, w+20, h+8);
  gfx565::roundRect({230-w/2, y-4, w+20, h+8}, 10, 0x08c6);
  font::textBox({&f, int16_t(w), int16_t(h), -2, font::Align::CENTER}, text, 240-w/2, y, 0xffd8);
}

static void dissolve(const uint16_t* from, unsigned elapsed) {
  // Reveal the caption in five dithered steps. Never rescale the picture.
  const int stage = 1 + (elapsed-750)/48;
  ground::mark(0, 0, 480, 480);
  for (int y = 0; y < 480; y+=3) for (int x = 0; x < 480; x+=3) {
    if ((x+2*y)%5 < stage) continue;
    for (int r = 0; r < 3; ++r) {
      const int pos = (y+r)*480+x;
      memcpy(gfx565::fb + pos, from + pos, 6);
    }
  }
}

void Game::drawNorthPlay(uint32_t elapsed) const {
  if (card_ == C::N_globe) globe_.draw(ms_);
  if (card_ == C::N_ducks || card_ == C::N_road)
    drawNorthMap(save_.north.maps, card_ == C::N_ducks, elapsed, ms_ - hint_ < 940, swimLeft());
}

void Game::drawNorth() const {
  uint32_t elapsed = ms_ - opened_;
  const bool clean = full_ || (preview_ && elapsed < 750);
  const bool globe = card_ == C::N_globe && globe_.isOpen();   // it covers the picture
  ground::show(clean ? album_.extra() : globe ? nullptr : album_.base());
  if (preview_ && !clean) dissolve(album_.extra(), elapsed);
  drawNorthPlay(elapsed);
  if (album_.extra()) northWeather(save_.north.art(), elapsed, clean ? 480 : 281);
  if (card_ == C::N_quiet)
    northWeather("quiet", arrives_ == opened_ ? elapsed : DIVE_MS - swimLeft() * DIVE_SPEED, 480);
  if (card_ == C::N_title || card_ == C::N_resume) northWeather("title", elapsed, 480);
  if (!clean) drawNorthHints();
}

void Game::drawNorthHints() const {
  if (album_.extra() && !save_.north.seen) message("Tap for full picture", 50, 224);
  if (message_ && ms_ - messageAt_ < 1750)
    message(message_->text, message_->y, message_->y < 150 ? 236 : 390);  // Between the round buttons, or below them.
  if (card_ == C::N_globe) return;   // its buttons sink
  if (pressed_ != K::None) album_.highlight(pressed_);
  else if (ms_ - hint_ < 940) album_.highlight();
}
}  // namespace island
