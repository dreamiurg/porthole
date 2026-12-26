#include "game.h"
#include <algorithm>
#include <cstring>

namespace island {
using S = Scene;
using C = Card;
static Card plus(Card first, int n) { return Card(int(first) + n); }

bool Position::valid() const {
  if (scene >= S::Count || (place != S::Lisbon && place != S::Madalena && place != S::Horta)) return false;
  return page <= (scene == S::Arrival ? 5 : 1);
}
bool Trip::valid() const {
  if (!at.valid() || depth > LIMIT || visited > 3 || clues > 255 || detail > 2) return false;
  if (!progress.valid() || (shot != S::Boat && shot != S::Balcony)) return false;
  for (int i = 0; i < depth; ++i) if (!trail[i].valid()) return false;
  return has(TILE) == progress.aligned() && has(WALL) == (progress.paint == 511);
}
unsigned Trip::marks() const {
  return has(LETTER) + has(TILE) + (has(WHALE) || has(SUN)) + has(WALL) + has(GIFT);
}
static bool overStory(Scene s) {
  return s == S::Menu || s == S::Journal || s == S::Globe || s == S::Atlantic || s == S::Islands;
}
// A page of the opening past the title, not a map or the bag over it.
static bool opened(const Position& p) {
  return p.place == S::Lisbon && !overStory(p.scene) && (p.scene != S::Arrival || p.page);
}
// Before the tile the islands are a detour. They say where the story is: not begun, left in the opening, or at the shop.
Card Trip::detour(Card early) const {
  return plus(early, has(LETTER) ? 2 : std::any_of(trail, trail + depth, opened));
}
bool Trip::contains(Scene s) const {
  if (at.scene == s) return true;
  for (int i = depth - 1; i >= 0 && trail[i].place == at.place; --i)
    if (trail[i].scene == s) return true;
  return false;
}
unsigned Trip::introduction() const {
  if (at.place != S::Lisbon) return 3;
  if (contains(S::Letter)) return 2;
  if (at.scene == S::Arrival) return at.page == 5 ? 1 : 0;
  for (int i = depth - 1; i >= 0; --i)
    if (trail[i].scene == S::Arrival) return trail[i].page == 5 ? 1 : 0;
  return 0;
}
unsigned Trip::goal() const {
  if (has(GIFT)) return 15;
  if (!has(LETTER)) return introduction();
  if (!has(TILE)) return at.place == S::Lisbon ? 4 : 5;
  if (has(WALL)) return at.place == S::Lisbon ? 14 : 13;
  if (has(SUN) || has(WHALE)) return at.place == S::Horta ? (has(SUN) ? 11 : 10) : 12;
  if (contains(S::Ferry)) return 8;
  if (at.place == S::Madalena) return 7;
  return at.place == S::Horta ? 9 : 6;
}

Card Trip::menu(bool replay) const {
  return replay ? C::ReplayMenu : has(LETTER) ? C::Menu : C::MenuEarly;
}
Card Trip::album(bool replay) const {
  if (at.scene == S::Menu) return menu(replay);
  if (at.scene == S::Reset) return C::Reset;
  if (!at.page) {
    unsigned lead = goal();
    if (lead == 8 && has(FLAG)) lead = 16;
    if (lead == 15 && replay) lead = 17;
    return plus(C::Book0_0, int(lead * 4 + visited));
  }
  if (has(GIFT)) return C::Collection6;
  if (has(WALL)) return C::Collection5;
  if (has(WHALE) || has(SUN)) return C::Collection3;
  if (has(TILE)) return C::Collection2;
  return has(PRINT) ? C::WithPrint : C::Collection1;
}
Card Trip::street() const {
  const bool strolling = has(GIFT) || (has(TILE) && !has(WALL));
  return plus(C::StreetGuide, 3 * at.page + (strolling ? 2 : has(WALL)));
}
Card Trip::town() const {
  switch (at.scene) {
    case S::Lisbon: return street();
    case S::Cafe: return has(WALL) ? C::CafeReturn : C::Cafe;
    case S::Tram: return has(TILE) ? C::TramMap : C::Tram;
    case S::Madalena:
      if (!has(TILE)) return detour(C::PicoEarly);
      return plus(C::Pico, at.page ? 2 : has(GIFT));
    case S::Deckhand: return plus(C::Crew, has(GIFT));
    default: break;
  }
  if (!has(TILE)) return detour(C::HortaEarly);
  const auto base = has(WALL) ? C::HortaDone : has(SUN) ? C::HortaWall : has(WHALE) ? C::HortaWindow : C::Horta;
  return plus(base, at.page);
}
static Card skipper(const Trip& t) {
  return t.has(Trip::WHALE) ? C::BoatAgain : t.has(Trip::FLAG) ? C::BoatFlag : C::Boat;
}
Card Trip::photos() const {
  switch (at.scene) {
    case S::Caught:
      return plus(shot == S::Boat ? C::Whale : C::Sunrise, !at.page ? 0 : has(WALL) ? 3 : has(SUN) ? 2 : 1);
    case S::Keepsake:
      return plus(shot == S::Boat ? C::PrintWhale : C::PrintSunrise, !at.page ? 0 : has(WHALE) && has(SUN) ? 2 : 1);
    case S::Boat: return at.page ? C::Sea : skipper(*this);
    default: return at.page ? C::Dawn : C::Balcony;
  }
}
// The pages that ask which view matches the photo. Only from them does Inês hear the answer for the first time.
static bool matching(Scene s) { return s == S::Report || s == S::Rethink || s == S::Compare; }
static Card wall(const Trip& t) {
  if (!t.has(Trip::WALL)) return t.has(Trip::SUN) ? C::Wall : t.has(Trip::TILE) ? C::WallWait : C::WallEarly;
  return !t.at.page ? C::Mural : t.has(Trip::GIFT) ? C::SendAgain : C::Send;
}
Card Trip::reward() const {
  switch (at.scene) {
    case S::Harbour: return wall(*this);
    case S::Paint: return C::Paint;
    case S::Report: return C::Report;
    case S::Rethink: return C::Rethink;
    case S::Compare: return C::Compare;
    case S::Ending: return depth && matching(trail[depth - 1].scene) ? C::Ending : C::EndingAgain;
    case S::Gift: return plus(C::Gift, at.page);
    case S::North: return plus(C::North, at.page);
    case S::Pattern: return plus(C::Pattern, at.page);
    case S::Postcard: return plus(C::Postcard, at.page);
    default: return photos();
  }
}
static Card chart(const Trip& t) {
  if (t.at.scene == S::Globe) {
    if (!t.at.page) return C::Globe;
    return t.depth && t.trail[0].scene == S::Arrival && !t.trail[0].page && !t.has(Trip::LETTER)
      ? C::TitleNotes : C::GlobeNotes;
  }
  if (t.at.scene == S::Atlantic) return t.at.page ? C::AtlanticNotes : plus(C::Atlantic0, t.visited);
  if (t.at.page) return t.has(Trip::TILE) ? C::IslandsNotes : C::FreeNotes;
  return plus(C::Islands0, t.visited);
}
Card Trip::opening(bool replay) const {
  switch (at.scene) {
    case S::Arrival: return replay && !at.page ? C::ReplayTitle : plus(C::Cover, at.page);
    case S::Letter: return C::Letter;
    case S::Favor: return C::Favor;
    case S::Studio: return has(TILE) ? C::StudioAgain : C::Studio;
    case S::Photo: return plus(has(TILE) ? C::PhotoAgain : C::Photo, detail);
    case S::Diary: return has(TILE) ? C::DiaryAgain : C::Diary;
    case S::Pieces: return C::Pieces;
    default: return has(TILE) ? plus(C::Solved, at.page) : C::Tiles;
  }
}
Card Trip::card(bool replay) const {
  const auto s = at.scene;
  if (s == S::Menu || s == S::Journal || s == S::Reset) return album(replay);
  if (s == S::Globe || s == S::Atlantic || s == S::Islands) return chart(*this);
  if (s == S::Ferry) return C::Ferry;
  if (s == S::Lisbon || s == S::Cafe || s == S::Tram || s == S::Horta || s == S::Madalena || s == S::Deckhand) return town();
  return s <= S::Tiles ? opening(replay) : reward();
}
void Trip::push() {
  if (depth == LIMIT) {
    memmove(trail, trail + 1, sizeof(Position) * (LIMIT - 1));
    depth--;
  }
  trail[depth++] = at;
}
void Trip::next() {
  if (at.page < (at.scene == S::Arrival ? 5 : 1)) ++at.page;
}
void Trip::resume() {
  do at = depth ? trail[--depth] : Position{at.place, at.place, 0};
  while (overStory(at.scene));
}
// The second page of the letter hands over the favour, so a map must not lead past it to the street.
// Its own button goes on, and once the tiles are done the letter is only read again.
bool Trip::midLetter() const {
  if (has(TILE) || at.scene == S::Favor || opened(at)) return false;
  for (int i = depth - 1; i >= 0; --i) if (opened(trail[i])) return trail[i].scene == S::Favor;
  return false;
}
// Until the letter is read, Lisbon is the page the player left there. From the title it is the page after Begin.
void Trip::returnToLisbon() {
  detail = 0;
  while (depth && !opened(at)) at = trail[--depth];
  if (opened(at)) return;
  at = {S::Arrival, S::Lisbon, 1};
  depth = 0;
}
void Trip::oneMadalena() {
  if (at.scene == S::Madalena) at.page = 0;
  for (int i = 0; i < depth; ++i) if (trail[i].scene == S::Madalena) trail[i].page = 0;
}
void Trip::back() {
  detail = 0;
  const auto prior = depth ? trail[depth - 1] : Position{};
  const bool samePort = at.scene == at.place && prior.place == at.place;
  if (samePort && (prior.scene == S::Atlantic || prior.scene == S::Islands)) at = trail[--depth];
  else if (at.page) --at.page;
  else if (depth) at = trail[--depth];
  else if (at.scene == S::Menu) at = {};
  else go(S::Menu);
}
void Trip::travel(Scene place) {
  if (place == S::Madalena) visited |= 1;
  if (place == S::Horta) visited |= 2;
  if (place == S::Lisbon && (!has(LETTER) || midLetter())) return returnToLisbon();
  Position last = at;
  for (int i = depth - 1; i >= 0 && last.place == place && last.scene != place; --i) last = trail[i];
  const bool street = last.place == place && last.scene == place && last.page;
  push();
  at = {place, place, uint8_t(street)};
  detail = 0;
}
bool Trip::revisit(Scene to) {
  // A new photo and a collected clue both need their own route back.
  if (to == S::Caught || (at.scene == S::Journal && to != S::Menu)) return false;
  // A button must not jump into an earlier stay in town, which began at its street, or an earlier visit to Inês.
  const auto starts = [&](Scene s) { return s == at.place || s == S::Ending; };
  if (starts(at.scene)) return false;
  for (int i = depth - 1; i >= 0 && trail[i].place == at.place && !starts(trail[i].scene); --i) {
    if (trail[i].scene != to) continue;
    depth = i; at = trail[i];
    if (to == S::Journal) at.page = 0;
    return true;
  }
  return false;
}
void Trip::go(Scene to) {
  // Cross-map links close the notes, so a later visit returns to the chart.
  if ((at.scene == S::Atlantic && to == S::Globe) || (at.scene == S::Islands && to == S::Atlantic)) at.page = 0;
  if (at.scene == S::Deckhand && to == S::Ferry) clues |= FLAG;
  if (to == S::Favor) clues |= LETTER;
  if (to == S::Photo) clues |= PRINT;
  if (to == S::Ending) clues |= GIFT;
  detail = 0;
  if (revisit(to)) return;
  if (at.scene != to) push();
  at = {to, at.place, 0};
}
void Trip::solved() {
  if (at.scene == S::Tiles) { clues |= TILE; at.page = 0; }
  else if (at.scene == S::Paint) {
    clues |= WALL;
    go(S::Harbour);
    at.page = 0;
  } else {
    shot = at.scene;
    clues |= shot == S::Boat ? WHALE : SUN;
    go(S::Caught);
  }
}
}  // namespace island
