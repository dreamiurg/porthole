#include "game.h"
#include <stdio.h>
#include <string.h>
#include "scope.h"

namespace radar {
using namespace paint;
namespace {
bool within(int x, int y, int cx, int cy, int r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; }
bool onSign(int x, int y) { return within(x, y, ui::SIGN_CX, ui::SIGN_CY, ui::SIGN_HIT_R); }
}  // namespace

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  news_ = e.news;
  in_ = Input{};
  home_ = dirty_ = false;
  snap_ = air::Snapshot{};
  save_ = Save{};
  save_.range = START_RANGE;
  for (int i = 0; i < e.n; i++)   // only this kid's save; a bad one keeps the defaults
    if (e.all[i].id == e.who->id && e.saves[i].len) loadBlob(e.saves[i].data, e.saves[i].len, save_);
  if (save_.range >= RANGES) save_.range = START_RANGE;
  save_.up %= 4;
  ms_ = fetchMs_ = e.ms;
  gen_ = 0;   // whatever the feed holds counts as just fetched: no glide from a visit ago
  teach_ = e.teach;
  card_.begin(howto::TAP, true);
  go(!teach_ || teach_->due() ? P_CARD : P_SCOPE);
  setRange(save_.range);
}

void Game::go(Page p) {
  page_ = p;
  double lat = 0, lon = 0;   // home can't change while the menu is open: its words once, on the way in
  if (p == P_MENU && svc_) spotText(svc_->air_spot(&lat, &lon), lat, lon, spot_, sizeof spot_);
  frames_.reset();
  gate_.shown(ms_);
}

void Game::setRange(int r) {
  if (r != save_.range) dirty_ = true;
  save_.range = (uint8_t)r;
  if (svc_) svc_->air_start(fetchKm(r, save_.metric));
}

void Game::leave() { if (svc_) svc_->air_stop(); }

bool Game::clicked(const ui::Box& b) const { return ui::clicked(in_, b); }

// Home, the menu, or anywhere else on the glass for the next range (the rim dots and N/E/S/W invite a poke).
void Game::scope() {
  if (ui::onSign(in_)) { home_ = true; return; }
  UiAudit::add(MENU_CX - MENU_HIT, MENU_CY - MENU_HIT, 2 * MENU_HIT, 2 * MENU_HIT);
  if (!in_.released) return;
  const bool onMenu = within(in_.downX, in_.downY, MENU_CX, MENU_CY, MENU_HIT);
  if (onMenu && within(in_.x, in_.y, MENU_CX, MENU_CY, MENU_HIT)) { go(P_MENU); return; }
  const int dx = in_.x - in_.downX, dy = in_.y - in_.downY;
  if (!onMenu && !onSign(in_.downX, in_.downY) && dx * dx + dy * dy <= 36) setRange((save_.range + RANGES - 1) % RANGES);
}

// The how-to card over the scope: a tap anywhere but the sign shows the planes, and the card is learned.
void Game::card() {
  if (ui::onSign(in_)) { home_ = true; return; }
  card_.step({in_.gx, in_.gy, in_.gz}, ms_, in_.tap && !onSign(in_.downX, in_.downY));
  if (!card_.go()) return;
  if (teach_) teach_->done();
  go(P_SCOPE);
}

void Game::menu() {
  if (ui::onSign(in_)) { go(P_SCOPE); return; }
  for (int i = 0; i < 4; i++)
    if (clicked(upBox(i)) && save_.up != i) { save_.up = (uint8_t)i; dirty_ = true; }
  for (int i = 0; i < RANGES; i++)
    if (clicked(rangeBox(i))) setRange(i);
  for (int i = 0; i < 2; i++)
    if (clicked(unitBox(i)) && save_.metric != i) { save_.metric = (uint8_t)i; dirty_ = true; setRange(save_.range); }
  uint8_t* hide[SHOWS] = {&save_.hideCall, &save_.hideRoute, &save_.hideAlt};
  for (int i = 0; i < SHOWS; i++)
    if (clicked(showBox(i))) { *hide[i] = !*hide[i]; dirty_ = true; }
  if (clicked(PAGE_BOX)) {
    if (news_) news_->seen("colors");
    go(P_COLORS);
  }
}

void Game::colors() {
  if (ui::onSign(in_)) go(P_SCOPE);
  else if (clicked(PAGE_BOX)) go(P_MENU);
}

void Game::update(uint32_t, uint32_t ms, const Input& in) {
  ms_ = ms;
  in_ = in;
  gate_.filter(in_, ms);
  if (svc_) svc_->air_read(reinterpret_cast<pt_sky*>(&snap_));   // the same bytes: os/services.cpp checks it
  if (snap_.gen != gen_) { gen_ = snap_.gen; fetchMs_ = ms; }
  switch (page_) {
    case P_SCOPE: scope(); break;
    case P_MENU: menu(); break;
    case P_CARD: card(); break;
    case P_COLORS: colors(); break;
  }
}

void Game::render() {
  const bool signDown = ui::pressingSign(in_);
  // Repaint only when what a page shows changed: the settings on the menu pages; on the scope the state, new planes and,
  // while there are planes to glide, each second.
  struct Look { uint8_t page, range, up, call, route, alt, signDown, state, age, metric, newColors, pad; uint32_t gen; };
  static_assert(sizeof(Look) == 16, "hashed as bytes: no padding the compiler may leave unset");
  const bool newColors = news_ && news_->isNew("colors");
  Look look = {page_, save_.range, save_.up, save_.hideCall, save_.hideRoute, save_.hideAlt, signDown, 0, 0,
               save_.metric, newColors, 0, 0};
  if (page_ == P_SCOPE || page_ == P_CARD) {
    look.state = snap_.state;
    look.gen = snap_.gen;
    look.age = snap_.state == air::S_LIVE && snap_.n ? (uint8_t)ageSec() : 0;
  }
  const View v = {page_, &snap_, save_.range, save_.up, save_.metric != 0,
                  {!save_.hideCall, !save_.hideRoute, !save_.hideAlt}, newColors, signDown, ageSec(), spot_, &mem_, &card_};
  frames_.render(nullptr, 0, os::crc32(&look, sizeof look), [&] { paint::draw(v); });
}

// Capped at the feed's stale time: past it the feed reports lost, and a plane never flies far off its last fix.
int Game::ageSec() const {
  const uint32_t s = (ms_ - fetchMs_) / 1000;
  return (int)(s < air::STALE_MS / 1000 ? s : air::STALE_MS / 1000);
}

bool Game::takeSave(const void** data, size_t* len, bool allowed) {
  if (!allowed || !dirty_) return false;
  seal(save_);
  *data = &save_; *len = sizeof save_;   // the shell copies it out before the next update
  dirty_ = false;
  return true;
}

const char* Game::screenName() const {
  static const char* const N[] = {"radar_off", "radar_nospot", "radar_nowifi", "radar_joining", "radar_live", "radar_lost",
                            "radar_menu", "radar_card", "radar_colors"};   // a name per air::State, then per other Page
  static_assert(sizeof N / sizeof N[0] == (int)air::S_COUNT + (int)P_COLORS, "a name per state, then per other page");
  if (page_ != P_SCOPE) return N[(int)air::S_COUNT + (int)page_ - (int)P_MENU];
  return N[snap_.state < air::S_COUNT ? snap_.state : air::S_OFF];
}

void Game::debugPrint() {
  printf("[radar state=%d planes=%d range=%d up=%d call=%d route=%d alt=%d metric=%d gen=%lu age=%d]\n", (int)snap_.state,
         snap_.n, save_.range, save_.up, !save_.hideCall, !save_.hideRoute, !save_.hideAlt, save_.metric, (unsigned long)snap_.gen,
         ageSec());
  printf("screen=%s\n", screenName());
}

}  // namespace radar
