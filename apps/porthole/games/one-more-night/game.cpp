#include "game.h"
#include "gfx565.h"
#include "ground.h"
#include "ui.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace island {
using K = Command;
using C = Card;
using S = Scene;
static constexpr Save fresh{};

static constexpr ui::Button retryButton{{50,100,60,24}, "Retry", nullptr, C_GOLD};

static constexpr uint8_t postcard(int x, int y) {
  int dx = x - 28, dy = y - 8, peak = x > 14 ? x - 14 : 14 - x;
  if (y >= 16 && y <= 19 && x <= 24 + (y - 16) * 2) return y == 19 ? C_CREAM : C_LEAF;
  if (y >= peak + 6 && y < 19) return y < 9 ? C_WHITE : x < 14 ? C_SLATE : C_NAVY;
  if (dx * dx + dy * dy < 22) return C_GOLD;
  if (y > 19 && y % 3 == 0) return (x + y) % 11 < 5 ? C_WHITE : C_BLUE;
  return y < 18 ? C_SKY : C_WATER;
}
const gfx::Sprite& Game::icon() const {
  static constexpr auto pixels = [] {
    std::array<uint8_t,38*28> p{};
    for (int y = 0; y < 28; y++) for (int x = 0; x < 38; x++) {
      auto& c = p[y * 38 + x];
      c = postcard(x, y);
      if (x < 2 || y < 2 || x >= 36 || y >= 26) c = C_CREAM;
      if (!x || !y || x == 37 || y == 27) c = C_NAVY;
    }
    return p;
  }();
  static const gfx::Sprite sprite{38,28,pixels.data()};
  return sprite;
}

static Puzzles::Kind puzzle(Card c) {
  switch (c) {
    case C::Tiles: return Puzzles::TILES;
    case C::Paint: return Puzzles::PAINT;
    case C::Sea: return Puzzles::BOAT;
    case C::Dawn: return Puzzles::BALCONY;
    default: return Puzzles::COMPARE;
  }
}
static bool interactive(Card c) {
  return c == C::Tiles || c == C::Paint || c == C::Sea || c == C::Dawn || c == C::Compare;
}

const char* Game::screenName() const {
  if (!failed_ && free_.page) return free_.view(save_.passport).scene;
  if (!failed_) return labels_[label_];
  if (media_.busy() || album_.late()) return "card.1";
  switch (media_.state) {
    case Media::Wifi: return "card.2";
    case Media::Space: return "card.3";
    case Media::Write: return "card.4";
    case Media::Damaged: return "card.5";
    default: return "card.0";
  }
}
View Game::view() const {
  if (!failed_ && free_.page) return free_.view(save_.passport);
  if (save_.north.active) {
    constexpr const char* goals[] = {"iceland", "falls", "passengers"};
    return {screenName(), goals[save_.north.act()], mode_, save_.north.marks()};
  }
  return {screenName(), LEADS[t().goal()], replay_ ? "replay" : mode_, t().marks()};
}
void Game::debugPrint() {
  printf("Island %s goal=%s stamps=%u%s\n", screenName(), view().goal, view().marks, album_.late() ? " loading" : "");
}
void Game::load(bool forward) {
  pressed_ = aim_ = K::None;
  if (!album_.late()) asked_ = ms_;
  if (free_.page) return loadExplore();
  if (save_.north.active) return loadNorth(forward);
  forward_ = forward;
  const Position& p = t().at;
  label_ ^= 1;
  snprintf(labels_[label_], sizeof labels_[0], "%s.%u", SCENES[int(p.scene)], unsigned(p.page));
  opened_ = ms_;
  hint_ = ms_ - 1000;
  card_ = t().card(replay_);
  globe_.close();
  failed_ = !album_.load(card_, forward) || (card_ == C::Globe && !globe_.reset(svc_));
  if (failed_) media_ = album_.status();
  else anticipate();
  preview_ = !failed_ && !album_.late() && album_.extra() && !interactive(card_);
  if (interactive(card_)) puzzles_.reset(puzzle(card_));
}
// In a browser the pictures arrive while the game runs. A page that is nearly here opens as usual after a short blank.
// Otherwise its text and buttons come first and the picture fills in, without the picture alone covering them again.
// False while there is nothing to touch yet.
bool Game::fill() {
  if (blank()) {
    load(forward_);
    return !failed_ && !album_.late();
  }
  failed_ = !album_.load(card_, false);
  if (failed_) media_ = album_.status();
  else if (!album_.late()) { aim_ = K::None; anticipate(); }   // a held button is read next
  return !failed_;
}
void Game::enter(const AppEnter& e) {
  // The simulator can power-cycle without leave(). The previous player no longer owns the queue.
  if (active_) { album_.cancel(); album_.close(); stats_ = TripStats{}; }
  svc_ = e.svc;
  album_.bind(e.svc);
  ms_ = e.ms;
  save_ = fresh;
  free_ = {};
  news_ = e.news;
  entryDown_ = false;
  mode_ = "new";
  teach_ = e.teach;
  replay_ = home_ = dirty_ = urgent_ = block_ = false;
  tapX_ = endX_ = -100;
  album_.resetPreviews();
  for (int i = 0; e.who && e.all && e.saves && i < e.n; ++i) {
    if (e.all[i].id != e.who->id) continue;
    const auto& slot = e.saves[i];
    os::save::Head head;
    if (!os::save::mine(slot.data, slot.len, MAGIC, 3, &head)) break;
    constexpr size_t lengths[] = {0, SAVE_V1_SIZE, SAVE_V2_SIZE, sizeof(Save)};
    if (slot.len != lengths[head.version]) break;
    memcpy(static_cast<void*>(&save_), slot.data, slot.len - sizeof save_.crc);
    save_.passport.repair();
    if (!save_.north.valid()) save_.north = {};
    if (save_.trip.valid()) mode_ = "resume";
    else save_ = fresh;
    // Older saves could rest on a second page here that a new player no longer has.
    if (!save_.trip.has(Trip::TILE)) save_.trip.oneMadalena();
    break;
  }
  overlay_ = Card::Count;
  full_ = retrying_ = false;
  load(false);
  active_ = true;
  if (!e.demo) stats_.open(e.svc, album_.runId(), ms_, view());
}
void Game::leaveAt(uint32_t ms, const char* why) {
  if (!active_) return;
  stats_.close(ms, why);
  active_ = false;
  album_.cancel();
  album_.close();
  globe_.close();
  failed_ = true;
}
void Game::leave() { leaveAt(ms_, "home"); }
bool Game::wantsHome() {
  if (home_ && media_.busy() && !album_.cancel()) return false;
  const bool home = home_;
  home_ = false;
  return home;
}
bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!dirty_ || !allowed) return false;
  seal(save_);
  *data = &save_;
  *len = sizeof save_;
  dirty_ = urgent_ = false;
  return true;
}

// The last tap began or ended here.
bool Game::beside(const Input& in) const {
  const int apart = std::min(abs(in.x - tapX_) + abs(in.y - tapY_), abs(in.x - endX_) + abs(in.y - endY_));
  return apart < (guard_ == PHOTO ? 40 : 10);
}
// The second tap of a double tap must not press what has just appeared under it. Back, Back is deliberate.
// A third tap in the same burst belongs to it too. A fourth gets through, so steady tapping turns pages.
// Home leaves the game and Reveal takes the words off the picture, so for those only a pause ends the burst.
bool Game::repeated(const Input& in, K k) {
  const bool back = k == K::Back && lastKey_ == K::Back;
  const bool calm = k == K::Home || (k == K::Reveal && !full_ && !preview_);
  if (ms_ - lastTap_ >= (back ? SAME_PAGE : calm ? CALM : guard_) || !beside(in)) return false;
  if (in.tap && !back && (calm || !echoed_)) { lastTap_ = ms_; echoed_ = true; }
  return true;
}
void Game::remember(const Input& in, K k, uint32_t wait) {
  tapX_ = in.x; tapY_ = in.y; lastTap_ = ms_;
  endX_ = in.down ? in.x : in.px; endY_ = in.down ? in.y : in.py;
  guard_ = wait; lastKey_ = k; echoed_ = false;
}
void Game::transition(const char* via) {
  guard_ = NEW_PAGE;
  load(strcmp(via, "back") && strcmp(via, "restore"));
  if (!replay_) dirty_ = true;
  stats_.show(ms_, view(), via);
}
static const char* travel(Trip& t, K k) {
  if (k == K::PortIslands || k == K::PinIslands) t.go(S::Islands);
  else if (k == K::TravelLisbon || k == K::PortLisbon || k == K::PinLisbon) t.travel(S::Lisbon);
  else if (k == K::TravelHorta || k == K::PortHorta || k == K::PinHorta || k == K::IslandHorta) t.travel(S::Horta);
  else t.travel(S::Madalena);
  if (k >= K::IslandMadalena) return "island";
  if (k >= K::PinLisbon) return "pin";
  return k >= K::PortLisbon ? "port" : "travel";
}
static bool journalLead(const Trip& t, K k) {
  if (t.at.scene != S::Journal || t.at.page) return false;
  return k == K::Favor || k == K::Studio || k == K::Atlantic || k == K::Ferry ||
         k == K::Balcony || k == K::Harbour || k == K::Islands || k == K::Report ||
         (k == K::Letter && !t.has(Trip::LETTER));
}
static const char* navigate(Trip& t, K k) {
  if (k == K::Back) { t.back(); return "back"; }
  if (k == K::Next) { t.next(); return "page"; }
  if (k == K::Resume) { t.resume(); return "choose"; }
  if (k == K::Swap) {
    t.shot = t.shot == S::Boat ? S::Balcony : S::Boat;
    t.at.page = 0;
    return "page";
  }
  if (k >= K::TravelLisbon) return travel(t, k);
  if (journalLead(t, k)) t.resume();
  t.go(S(int(k) - 1));
  return "choose";
}
static K destination(const Trip& t, K k) {
  // The shop in the street, cafe and tram artwork is one destination throughout the trip.
  if (k == K::Studio && (t.at.scene == S::Tram || t.at.scene == S::Lisbon) && t.has(Trip::WALL)) k = K::Report;
  if (k == K::Report && t.at.scene != S::Compare && t.has(Trip::GIFT)) k = K::Ending;
  return k;
}
// The largest target can be a detour, particularly on streets and town maps.
static K likelyChoice(C card, K largest) {
  switch (card) {
    case C::Cover: case C::ReplayTitle: return K::Next;
    case C::Street: return K::Studio;
    case C::Report: return K::Ending;
    case C::ReturnStreet: return K::Report;
    case C::Stroll: return K::Tram;
    case C::Port: return K::Ferry;
    case C::Quay: return K::Boat;
    case C::Star: return K::Atlantic;
    case C::Rethink: return K::Ending;
    default: return largest;
  }
}
// The page a button opens, or Count when that is not known ahead.
Card Game::opens(K k) const {
  if (save_.north.active) return northOpens(k);
  if (k == K::None || k == K::Home || k == K::Replay || k == K::Erase || k >= K::Iceland) return C::Count;
  Trip next = t();
  if (k == K::Stripes || k == K::Mountain) next.detail = k == K::Stripes ? 1 : 2;
  else navigate(next, destination(next, k));
  return next.card(replay_);
}
// A press settles the guess. Its first frame lights the button, and the next ones read the page it opens.
void Game::aim(const Input& in) {
  if (aim_ == pressed_) {
    // Work the page needs anyway, so it need not wait for the screen between strips.
    for (int i = 0; i < 3 && aim_ != K::None; ++i) album_.prefetch();
    return;
  }
  aim_ = pressed_;
  const C next = opens(aim_);
  if (next != C::Count && next != card_) album_.anticipate(next);
  else if (!in.tap) anticipate();   // slid off, or a button with no page of its own
}
void Game::anticipate() {
  if (save_.north.active) return album_.anticipate(northPrediction());
  const auto scene = t().at.scene;
  if (scene == S::Journal) return;
  Trip next = t();
  if (scene == S::Menu) next.back();
  else if (scene == S::Globe) next.go(S::Atlantic);
  else if (scene == S::Islands) next.travel(S::Horta);
  else if (interactive(card_) && card_ != C::Compare) next.solved();
  else {
    const C choice = opens(likelyChoice(card_, album_.primary()));
    if (choice != C::Count) album_.anticipate(choice);
    return;
  }
  album_.anticipate(next.card(replay_));
}

void Game::switchTrip(Command k) {
  if (k == K::Replay) {
    if (!replay_) { t().back(); replayTrip_ = fresh.trip; dirty_ = true; }
    replay_ = !replay_;
    album_.resetPreviews();
    transition(replay_ ? "replay" : "restore");
    return;
  }
  if (replay_ || t().at.scene != S::Reset || !t().has(Trip::GIFT)) return;
  save_.trip = fresh.trip;
  urgent_ = true;
  album_.resetPreviews();
  transition("reset");
}
void Game::perform(Command k) {
  if (k >= K::Iceland) {
    if (k == K::Iceland) {
      replay_ = false;
      if (t().at.scene == S::Menu) t().back();
      save_.north.active = 1;
      showNorth(save_.north.far ? C::N_resume : C::N_title, "choose");
    }
    return;
  }
  performTrip(k);
}

void Game::performTrip(Command k) {
  if (k == K::Home) {
    if (!replay_ && t().at.scene == S::Menu) { t().back(); dirty_ = true; }
    home_ = true;
    return;
  }
  if (k == K::Replay || k == K::Erase) return switchTrip(k);
  if (k == K::Stripes || k == K::Mountain) {
    stats_.note(Action::Inspect);
    t().detail = k == K::Stripes ? 1 : 2;
    card_ = t().card(replay_);
    forward_ = false;
    asked_ = ms_;
    if (album_.load(card_, false)) anticipate();
    else { failed_ = true; media_ = album_.status(); stats_.show(ms_, view(), "choose"); }
    return;
  }
  if (k == K::Rethink) stats_.note(Action::Retry);
  const auto before = t().marks();
  const char* via = navigate(t(), destination(t(), k));
  if (!replay_ && before != t().marks()) {
    urgent_ = true;
    if (k == K::Ending && teach_) teach_->done();
  }
  transition(via);
}
void Game::miss() {
  stats_.note(Action::Miss);
  if (album_.hasHints()) { stats_.note(Action::Hint); hint_ = ms_; }
}
// The goal button turned the globe and now names the place: a double tap must not press that too.
void Game::globeSpun(const Input& in) {
  stats_.note(Action::Spin);
  if (in.tap) remember(in, K::None, NEW_PAGE);
}
void Game::spin(const Input& in) {
  switch (globe_.update(in, ms_)) {
    case Globe::PORTUGAL: t().go(S::Atlantic); transition("choose"); break;
    case Globe::INSPECT: stats_.note(Action::Inspect); break;
    case Globe::SPIN: globeSpun(in); break;
    case Globe::MISS: miss(); break;
    default: break;
  }
}
void Game::play(const Input& in) {
  const auto result = puzzles_.update(in, t().progress, stats_);
  if (result == Puzzles::IDLE) return;
  if (!replay_) dirty_ = true;
  if (result != Puzzles::SOLVED) return;
  if (!replay_) urgent_ = true;
  const bool photo = card_ == C::Sea || card_ == C::Dawn;
  t().solved();
  block_ = in.down;
  remember(in, K::None);
  transition(photo ? "choose" : "solved");
  if (photo) guard_ = PHOTO;
}
// A finger from before the page came cannot press what it did not see.
void Game::hold(const Input& in) { block_ = !failed_ && in.down; }
void Game::drawEntry() const {
  if (int y = Explore::entry(card_)) Explore::button(y,entryDown_,news_ && news_->isNew("explore"));
}
bool Game::exploreTap(const Input& in) {
  if (free_.page) { excursion(in); return true; }
  entryDown_ = false;
  const int y = Explore::entry(card_);
  if (!y || (!in.down && !in.released)) return false;
  auto inside = [y](int x, int row) { return abs(x*3+1-240)<89 && abs(row*3+1-y)<34; };
  if (!inside(in.downX,in.downY)) return false;
  if (!inside(in.x,in.y) || repeated(in,K::None)) return true;
  entryDown_ = in.down;
  if (in.released) {
    if (news_) news_->seen("explore");
    remember(in,K::None,NEW_PAGE);
    free_.page = Explore::WORLD;
    load(false);
    stats_.show(ms_,view(),"choose");
  }
  return true;
}
void Game::loadExplore() {
  opened_ = ms_;
  if (free_.page == Explore::WORLD) {
    album_.anticipate(C::Count);
    failed_ = !globe_.explore(svc_);
  } else {
    globe_.close();
    // The clean art is the puzzle. Don't let a browser tap through missing strips.
    failed_ = !album_.load(free_.art(),false,true) || album_.late() || !album_.extra();
  }
  if (failed_) media_ = album_.status();
}
void Game::excursion(const Input& in) {
  const auto from = free_.page;
  const bool hadArt = free_.scenic();
  if (in.pressed && repeated(in,K::None)) { block_ = true; return; }
  bool back;
  if (from == Explore::WORLD) {
    auto result = globe_.update(in,ms_);
    back = result == Globe::BACK;
    free_.world(result,stats_);
  } else {
    auto move = free_.input(in,save_.passport,stats_,ms_);
    if (move == Explore::WRITE) dirty_ = true;
    back = move == Explore::RETURN;
  }
  if (free_.page == from) return;
  remember(in,K::None,NEW_PAGE);
  bool solved = free_.page == Explore::FOUND || free_.page == Explore::FIXED;
  if (solved) urgent_ = true;
  if (free_.page <= Explore::WORLD || (free_.scenic() && !hadArt)) load(false);
  stats_.show(ms_,view(),solved ? "solved" : back ? "back" : "choose");
}

void Game::retry(const Input& in) {
  if (home_ || ui::home(in)) { home_ = true; return; }
  if (album_.late()) {
    load(forward_);
    if (free_.page && !failed_) stats_.show(ms_,view(),"download");
    return hold(in);
  }
  const auto& r = retryButton.box;
  if (!media_.busy() && in.tapIn(r.x, r.y, r.w, r.h)) {
    stats_.note(Action::Retry);
    album_.close();
    load(false);
    stats_.show(ms_, view(), "retry");
    return;
  }
  // Pick up a newly inserted card, or return to the saved page as soon as the worker releases it.
  if (media_.state == Media::Card) {
    if (in.down || ms_ - opened_ < 5000) return;
    load(false);
    if (!failed_ || media_.state != Media::Card) stats_.show(ms_, view(), "insert");
    return;
  }
  if (media_.busy()) pollPack(in);
}
void Game::pollPack(const Input& in) {
  album_.poll();
  media_ = album_.status();
  if (media_.busy()) return;
  if (media_.state == Media::Ready || media_.state == Media::Cancelled) load(false);
  block_ = in.down;
  stats_.show(ms_, view(), "download");
}
// A button that is lit when the finger lifts opens, however far the finger slid on it.
Input Game::lift(Input in, K lit) const {
  if (in.tap || !in.released || lit == K::None || lit != album_.command(in.x, in.y)) return in;
  in.tap = true;
  in.x = in.downX; in.y = in.downY;   // px, py keep the lift: a double tap can land by either end
  return in;
}
void Game::update(uint32_t, uint32_t ms, const Input& in) {
  ms_ = ms;
  stats_.checkpoint(ms_);
  const K lit = pressed_;
  pressed_ = K::None;
  if (block_) { block_ = in.down; return; }
  if (failed_) return retry(in);
  if (album_.late()) {
    const bool unseen = blank();
    if (!fill() || unseen) return hold(in);
  }
  if (exploreTap(in)) return;
  if (!in.down && !in.released && !globe_.gliding()) album_.prefetch();   // nothing holds up the glide
  const Input touch = lift(in, lit);
  if (save_.north.active) return northInput(touch);
  portugalInput(in,touch);
}
void Game::portugalInput(const Input& in,const Input& touch) {
  if (preview_ && ms_ - opened_ >= 1250) preview_ = false;
  if (preview_) {
    if (in.pressed || in.tap) {
      preview_ = false;
      block_ = in.down;
      remember(in, K::None, NEW_PAGE);
      stats_.note(Action::Reveal);
    }
    return;
  }
  controls(touch);
}
// Lights the button under the finger. On a globe a drag turns it, and the light goes out.
void Game::light(const Input& in, K key) {
  if (in.pressed) dragged_ = false;
  const int dx = in.x - in.downX, dy = in.y - in.downY;
  if (dx * dx + dy * dy > InputTracker::TAP_PX * InputTracker::TAP_PX) dragged_ = true;
  if (dragged_ && (card_ == C::Globe || card_ == C::N_globe)) return;
  if (in.down && !skips_ && key == album_.command(in.downX, in.downY)) pressed_ = key;
}
void Game::controls(const Input& in) {
  const K key = in.down || in.tap ? album_.command(in.x, in.y) : K::None;
  light(in, key);
  aim(in);
  if (in.tap && repeated(in, key)) return anticipate();
  if (in.tap && key != K::None) {
    remember(in, key);
    perform(key);
  } else if (card_ == C::Globe) spin(in);
  else if (interactive(card_)) play(in);
  else if (in.tap) miss();
}

// Same quadratic route as atlasFlight, in half-resolution map coordinates.
static void plane(uint32_t ms) {
  int t = 28 + int(ms % 3200) * 44 / 3200, u = 100 - t;
  int x = (177*u*u + 240*u*t + 49*t*t) / 5000;
  int y = (119*u*u + 136*u*t + 121*t*t) / 5000;
  ground::mark(x-28, y-20, 56, 43);
  gfx565::rect(x-28, y, 56, 8, 0x0928);
  gfx565::rect(x-28, y-4, 56, 8, 0xff99);
  gfx565::rect(x+22, y-14, 6, 12, 0xf226);
  gfx565::rect(x-24, y+3, 46, 4, 0xf226);
  for (int i = 0; i < 4; i++) {
    gfx565::rect(x-3*i, y-8-4*i, 12, 4, i == 3 ? 0xf226 : 0xff99);
    gfx565::rect(x-3*i, y+7+4*i, 12, 4, i == 3 ? 0xf226 : 0xff99);
  }
  for (int i = -20; i < 20; i += 8) gfx565::rect(x+i, y-3, 4, 4, 0x0928);
}
void Game::drawCard() const {
  gfx::clear(C_NAVY);
  if (blank()) return;
  ui::drawHome();
  gfx::blit(icon(), 61, 29);
  gfx::textCentered(80, 63, "The Wrong Island", C_GOLD);
  if (home_) { gfx::textCentered(80, 81, "Closing card", C_CREAM); return; }
  if (media_.busy() || album_.late()) {
    const unsigned pct = media_.percent;
    const bool checking = media_.state == Media::Verify;
    const char* title = album_.late() ? ms_ - asked_ < 10000 ? "Loading pictures" : "No internet yet" : checking ? "Checking pictures" :
                        pct ? "Saving pictures" : "Connecting to Wi-Fi";
    gfx::textCentered(80, 80, title, C_CREAM);
    gfx::roundRect(23, 96, 114, 10, C_SKY);
    gfx::rect(25, 98, 110, 6, C_NIGHT);
    if (pct) gfx::rect(25, 98, pct * 110 / 100, 6, C_GOLD);
    else gfx::rect(25 + (ms_ / 60) % 101, 98, 10, 6, C_GOLD);
    if (album_.late()) return;
    char label[12];
    snprintf(label, sizeof label, "%u%%", pct);
    gfx::textCentered(80, 113, label, C_SKY);
    return;
  }
  const char* message = "Insert a microSD card";
  switch (media_.state) {
    case Media::Wifi: message = "Check Wi-Fi"; break;
    case Media::Space: message = "Need 31 MB free on SD"; break;
    case Media::Write: message = "Can't write to SD"; break;
    case Media::Damaged: message = "Can't read pictures"; break;
    default: break;
  }
  gfx::textCentered(80, 81, message, C_CREAM);
  ui::drawButton(retryButton, false);
}
void Game::render() {
  if (failed_) return drawCard();
  if (blank()) return gfx565::clear(Album::BLANK);
  if (free_.page) {
    if (free_.page != Explore::WORLD) return free_.draw(save_.passport,album_.extra(),ms_);
    ground::show(nullptr);
    return globe_.draw(ms_);
  }
  if (save_.north.active) { drawNorth(); return drawEntry(); }
  drawPortugal();
}
void Game::drawPortugal() const {
  if (!preview_ && card_ == C::Globe && globe_.isOpen()) {   // it covers the picture, and its buttons sink
    ground::show(nullptr);
    return globe_.draw(ms_);
  }
  ground::show(preview_ ? album_.extra() : album_.base());
  if (preview_) return;
  album_.animate(ms_ - opened_);
  if (pressed_ != K::None) album_.highlight(pressed_);
  else if (ms_ - hint_ < 940) album_.highlight();
  if (card_ >= C::Atlantic0 && card_ <= C::Atlantic3) plane(ms_ - opened_);
  drawEntry();
  if (interactive(card_)) puzzles_.draw(t().progress, album_.base(), ms_, album_.extra());
}
}  // namespace island
