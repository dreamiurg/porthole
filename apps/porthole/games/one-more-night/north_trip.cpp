#include "north_trip.h"
#include "north_cards.h"
#include <iterator>

namespace island {
using namespace north;
using C = Card;
static_assert(puzzles == sizeof(NorthSave::page));
static_assert(std::size(steps) < 256);

bool NorthSave::valid() const {
  if (at > far || far >= std::size(steps) || seen > 1 || active > 1 || harbour > 1 || post > 2) return false;
  if (solved >> puzzles || !maps.valid()) return false;
  for (const auto& s : steps)
    if (s.slot < puzzles && page[s.slot] >= s.count) return false;
  return true;
}
unsigned NorthSave::act() const {
  return steps[at].first < C::N_stop ? 0 : steps[at].first < C::N_harbour ? 1 : 2;
}
unsigned NorthSave::marks() const {
  const C c = steps[far].first;
  return (c >= C::N_flight) + (c >= C::N_captain) + (c >= C::N_portrait) +
         (c >= C::N_watch) + (c == C::N_end);
}
Card NorthSave::card(bool retry) const {
  const auto& s = steps[at];
  if (s.first == C::N_last && post) return post == 1 ? C::N_last_pair : C::N_last_whales;
  if (s.first == C::N_party && harbour) return C::N_party_port;
  if (s.slot == 255) return s.first;
  // Keep the early map pages directly available on the way back.
  if (!retry && s.first >= C::N_flight && (solved & (1u << s.slot))) return C::N_retry;
  return C(unsigned(s.first) + page[s.slot]);
}
// Predict from the same move table as a tap. Never advance the saved trip.
Card NorthSave::upcoming(bool retry) const {
  const auto& step = steps[at];
  if (step.count < 2 || card(retry) == C::N_retry) {
    auto n = *this;
    n.next();
    return n.card(false);
  }
  const auto choices = moves[step.moves + page[step.slot]][0];
  Card candidate = C::Count;
  bool ambiguous = false;
  for (unsigned i = 0; i < choices; ++i) {
    auto n = *this;
    if (n.choose(i)) continue;  // A hint leaves the board in place.
    const auto dest = n.card(retry);
    if (n.at != at) return n.card(false);
    if (dest == card(retry)) continue;
    if (candidate != C::Count && candidate != dest) ambiguous = true;
    candidate = dest;
  }
  return ambiguous ? C::Count : candidate;
}
Card NorthSave::photos() const {
  const C c = steps[far].first;
  if (c >= C::N_party) return harbour ? C::N_reverse : C::N_album4;
  if (c >= C::N_watch) return C::N_album3;
  if (c >= C::N_harbour) return C::N_album2;
  return c >= C::N_portrait ? C::N_album1 : C::N_album0;
}
const char* NorthSave::art() const {
  if (steps[at].first == C::N_last && post) return post == 1 ? "pair" : "whales";
  return steps[at].art;
}
const char* NorthSave::name(Card c) const {
  if (c < C::N_title || c == C::N_last_pair || c == C::N_last_whales || c == C::N_party_port) return steps[at].id;
  if (c <= C::N_resume) return "title";
  if (c <= C::N_menu2) return "menu";
  if (c == C::N_reset) return "reset";
  if (c <= C::N_reverse) return "album";
  return c == C::N_retry ? "retry" : "print";
}
void NorthSave::restart() {
  const auto& s = steps[at];
  if (s.slot >= puzzles) return;
  page[s.slot] = 0;
  if (s.first == C::N_ducks || s.first == C::N_road) maps.reset(s.first == C::N_ducks);
}
void NorthSave::next() {
  if (at + 1u < std::size(steps)) ++at;
  if (far < at) far = at;
}
void NorthSave::win(unsigned choice) {
  const auto& s = steps[at];
  if (s.slot < puzzles) solved |= 1u << s.slot;
  if (s.first == C::N_group) harbour = choice == 2;
  if (s.first == C::N_send) post = choice == 3 ? 1 : choice == 5 ? 2 : 0;
  next();
}
// A page is local to its puzzle. The compiler reserves 256..261 for winning
// choices and higher codes for hints that leave the current board in place.
const Hint* NorthSave::choose(unsigned index) {
  const auto& s = steps[at];
  if (s.count < 2 || s.slot >= puzzles) return nullptr;
  auto& n = page[s.slot];
  const auto& row = moves[s.moves + n];
  if (index >= row[0]) return nullptr;
  unsigned to = row[1 + index];
  if (to >= 262) return &hints[to - 262];
  if (to >= 256) win(to - 256);
  else n = to;
  return nullptr;
}
}  // namespace island
