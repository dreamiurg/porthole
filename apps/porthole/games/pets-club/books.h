// Pets Club's two bookshelves (the design page "Книжная полка на двух языках", approved 2026-11-22): English books
// (content.h BOOKS, levels 2..10) and Ukrainian ones (content_books_uk.h UK_BOOKS, levels 1..5), each language's own
// shelf picked for the kid's reading level in the shared skills engine (os/api/skills.h: READ_EN, which Little reads also
// move, and READ_UK). The question at a book's end is one answer to the engine, weighted by the book's length; a book
// paged through faster than anyone reads counts as read but rates nothing. Pure logic, no rendering;
// host/test_pets_books.cpp exercises it.
#pragma once
#include <initializer_list>
#include <stdint.h>
#include <string.h>
#include "content.h"
#include "content_books_uk.h"
#include "covers.h"
#include "font.h"
#include "generated/pictures.h"
#include "pet.h"
#include "skills.h"
#include "uk_fonts.h"

static const int NUM_UK_BOOKS = (int)(sizeof(UK_BOOKS) / sizeof(UK_BOOKS[0]));
static_assert(NUM_BOOKS <= 128 && NUM_UK_BOOKS <= 64, "Save::booksEn+booksEnMore are 128 bits, booksUk 64: widen before adding more books");

namespace books {
enum Lang : uint8_t { EN = 0, UK = 1 };
constexpr int SHELF_MAX = 128;          // covers on one shelf: every book of the language (Save keeps 128 English marks)
constexpr int LEVELS[2] = {10, 5};      // English 1..10 (Little reads are 1..5), Ukrainian 1..5
constexpr uint32_t MS_PER_WORD = 150;   // 400 words a minute: paging faster is not reading
constexpr int WORDS_PER_ITEM = 50;      // a book's answer pays one Little read's worth per 50 words, up to MAX_WEIGHT
constexpr int MAX_WEIGHT = 6;

inline int count(Lang l) { return l == EN ? NUM_BOOKS : NUM_UK_BOOKS; }
inline const Book& at(Lang l, int i) { return l == EN ? BOOKS[i] : UK_BOOKS[i]; }
inline skills::Skill skill(Lang l) { return l == EN ? skills::READ_EN : skills::READ_UK; }
// Book i's read marks: English 0..63 in booksEn, 64..127 in booksEnMore (bit i & 63); Ukrainian in booksUk.
inline uint8_t* marks(Save& s, Lang l, int i) { return l == UK ? s.booksUk : i < 64 ? s.booksEn : s.booksEnMore; }
inline bool read(const Save& s, Lang l, int i) { return marks(const_cast<Save&>(s), l, i)[(i & 63) >> 3] >> (i & 7) & 1; }
inline void markRead(Save& s, Lang l, int i) { uint8_t& m = marks(s, l, i)[(i & 63) >> 3]; m = (uint8_t)(m | 1u << (i & 7)); }
inline int pages(const Book& b) { int n = 0; while (n < 11 && b.pages[n]) n++; return n; }
inline int answers(const Book& b) { int n = 0; while (n < 3 && b.answers[n]) n++; return n; }
// Words: runs of non-space bytes holding a letter (any byte >= 0x80 is part of a Ukrainian letter).
inline int pageWords(const char* c) {
  int n = 0; bool in = false, letter = false;
  for (;; c++) {
    if (!*c || *c == ' ') { n += in && letter; in = letter = false; if (!*c) break; continue; }
    in = true;
    letter |= (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (uint8_t)*c >= 0x80;
  }
  return n;
}
inline int words(const Book& b) { int n = 0; for (int p = 0; p < pages(b); p++) n += pageWords(b.pages[p]); return n; }

// Reading pace, in ms a word. A kid's careful pace is their own (Save::readPace, learned from first reads answered
// right), until then a guess by age, twice as slow in Ukrainian. Paging faster than a third of it is not reading: a page
// of a book not read yet turns only after its words at that pace (the reader's next arrow waits), and a book paged
// through faster rates and pays nothing. Never under MS_PER_WORD (400 words a minute), the line for every kid before.
inline uint32_t pacePrior(int age, Lang l) {
  const uint32_t en = age && age <= 6 ? 600 : age == 7 || !age ? 400 : age == 8 ? 300 : 240;   // 100, 150, 200, 250 wpm
  return l == UK ? en * 2 : en;
}
inline uint32_t carefulMs(const Save& s, Lang l) { return s.readPace[l] ? s.readPace[l] : pacePrior(s.kidAge, l); }
// A third, not half: at half, a kid who reads well waited on pages already read (2026-11-30).
inline uint32_t skimMs(const Save& s, Lang l) { const uint32_t m = carefulMs(s, l) / 3; return m < MS_PER_WORD ? MS_PER_WORD : m; }
// A first read answered right moves the kid's pace a quarter of the way to this book's, kept within a half to four
// times the guess by age, so one slow or quick book can't run away with it.
inline void learnPace(Save& s, Lang l, const Book& b, uint32_t pagesMs) {
  const int w = words(b); if (w <= 0) return;
  const uint32_t prior = pacePrior(s.kidAge, l), lo = prior / 2, hi = prior * 4;
  uint32_t m = pagesMs / (uint32_t)w; m = m < lo ? lo : m > hi ? hi : m;
  const uint32_t was = s.readPace[l] ? s.readPace[l] : prior;
  s.readPace[l] = (uint16_t)((was * 3 + m) / 4);
}

// The engine's reading level for this kid in l, 1..LEVELS[l]: about TARGET of the questions at it come out right.
// Seeds the skill first: English where Little reads stand (known), Ukrainian from the first level (calibrating).
inline int target(skills::Book& b, const Save& s, Lang l) {
  if (l == EN) skills::seed(b, skills::READ_EN, pet::readLevel(s) - 1, true);
  else skills::seed(b, skills::READ_UK, 0, false);
  return skills::target(b, skill(l), LEVELS[l], 3) + 1;
}
// How hard a book is for this kid, as paws on its cover: 1 easy, 2 just right, 3 a stretch.
inline int paws(int level, int t) { return level < t ? 1 : level == t ? 2 : 3; }

// A chapter book is its chapters in a row, part 1, 2, 3...: chapter k waits off the shelf until chapter k-1, the entry
// just before it, is read. parts: how many chapters the book of chapter i has (0 for a book of its own).
inline bool waiting(const Save& s, Lang l, int i) { return at(l, i).part > 1 && !read(s, l, i - 1); }
inline int parts(Lang l, int i) {
  if (!at(l, i).part) return 0;
  int last = i; while (last + 1 < count(l) && at(l, last + 1).part == at(l, last).part + 1) last++;
  return at(l, last).part;
}
// The part that follows book i's, or -1: after the last part, and for a book of its own.
inline int nextPart(Lang l, int i) { return at(l, i).part < parts(l, i) ? i + 1 : -1; }

namespace detail {
inline bool has(const uint8_t* out, int n, int i) { for (int k = 0; k < n; k++) if (out[k] == i) return true; return false; }
// The first unread book at level, not on the shelf yet; -1 when there is none.
inline int firstUnread(const Save& s, Lang l, int level, const uint8_t* out, int n) {
  for (int i = 0; i < count(l); i++) if (at(l, i).level == level && !read(s, l, i) && !waiting(s, l, i) && !has(out, n, i)) return i;
  return -1;
}
// Books already read, from one level above t to two below, the newest first, until the shelf is full.
inline int addRereads(const Save& s, Lang l, int t, uint8_t* out, int n) {
  for (int level = t + 1; level >= t - 2 && n < SHELF_MAX; level--)
    for (int i = count(l) - 1; i >= 0 && n < SHELF_MAX; i--)
      if (at(l, i).level == level && read(s, l, i) && !has(out, n, i)) out[n++] = (uint8_t)i;
  return n;
}
// Every book not on the shelf yet: the read ones, newest first, then the unread ones, nearest level t first.
inline int addRest(const Save& s, Lang l, int t, uint8_t* out, int n) {
  for (int i = count(l) - 1; i >= 0; i--) if (read(s, l, i) && !has(out, n, i)) out[n++] = (uint8_t)i;
  for (int d = 0; d < LEVELS[l]; d++)
    for (int level : {t - d, t + d}) {
      if (d == 0 && level != t) continue;
      for (int i = 0; i < count(l); i++) if (at(l, i).level == level && !waiting(s, l, i) && !has(out, n, i)) out[n++] = (uint8_t)i;
    }
  return n;
}
// The next chapter of a chapter book the kid has begun (its chapter before read, this one not), or -1.
inline int nextChapter(const Save& s, Lang l) {
  for (int i = 0; i < count(l); i++) if (at(l, i).part > 1 && !read(s, l, i) && read(s, l, i - 1)) return i;
  return -1;
}
// The parts of one book side by side, in order, where the first of them stood.
inline void joinParts(Lang l, uint8_t* out, int n) {
  uint8_t in[SHELF_MAX]; memcpy(in, out, (size_t)n);
  for (int k = 0, m = 0; k < n; k++) {
    if (has(out, m, in[k])) continue;   // came with its book's first part to stand here
    const int part = at(l, in[k]).part, first = part ? in[k] - (part - 1) : in[k], end = first + (part ? parts(l, in[k]) : 1);
    for (int i = first; i < end; i++) if (has(in, n, i)) out[m++] = (uint8_t)i;
  }
}
}  // namespace detail

// The shelf for level t: the next unread book just right (or the nearest unread level, above first), one unread a
// stretch above it and one unread easier, then books already read from two below to one above, to read again, then
// every other book, so no book ever leaves the shelf (a kid's old favorites must stay): the rest
// already read, newest first, then the rest unread, nearest the level first. Returns how many indices went into out,
// the new ones first: every book of the language but the chapters still waiting for the one before (waiting). The parts
// of one book stand together, so a read part may come before the new one: opensAt says where the shelf opens.
inline int shelf(const Save& s, Lang l, int t, uint8_t* out) {
  int n = 0;
  const int next = detail::nextChapter(s, l);   // a chapter book under way: its next chapter comes first
  if (next >= 0) out[n++] = (uint8_t)next;
  int right = detail::firstUnread(s, l, t, out, n);
  for (int d = 1; right < 0 && d < LEVELS[l]; d++) {
    right = detail::firstUnread(s, l, t + d, out, n);
    if (right < 0) right = detail::firstUnread(s, l, t - d, out, n);
  }
  if (right >= 0) out[n++] = (uint8_t)right;
  const int lv = right >= 0 ? at(l, right).level : t;
  for (int level : {lv + 1, lv - 1}) { const int i = detail::firstUnread(s, l, level, out, n); if (i >= 0) out[n++] = (uint8_t)i; }
  n = detail::addRereads(s, l, t, out, n);
  n = detail::addRest(s, l, t, out, n);
  detail::joinParts(l, out, n);
  return n;
}
// Where a shelf opens: on its first unread book, or its first when all are read.
inline int opensAt(const Save& s, Lang l, const uint8_t* sh, int n) {
  for (int k = 0; k < n; k++) if (!read(s, l, sh[k])) return k;
  return 0;
}

// Paged through in ms (from its first page to its question): fast enough, at perWord (skimMs), that it was not read.
inline bool skimmed(const Book& b, uint32_t ms, uint32_t perWord = MS_PER_WORD) { return ms < (uint32_t)words(b) * perWord; }
// A page of a book not read yet, open for ms: too soon to turn (its words at skimMs).
inline bool pageTooSoon(const Save& s, Lang l, const char* page, uint32_t ms) { return ms < (uint32_t)pageWords(page) * skimMs(s, l); }
// The question's answer, for skills::answer: the book's level, its answers to guess from, its length as weight; the
// skim check is the reader's, so no read time here. key: which book (a reread the same day pays less).
inline skills::Item item(Lang l, int i) {
  const Book& b = at(l, i);
  int w = words(b) / WORDS_PER_ITEM; w = w < 1 ? 1 : w > MAX_WEIGHT ? MAX_WEIGHT : w;
  return {skill(l), (b.level - 1) * skills::LEVEL, answers(b), 0, (uint16_t)(l << 8 | i), skills::QUICK, (uint8_t)w};
}

// A book's cover picture (covers.h, made by tools/covers.py from a generated image); chapters share their title's.
inline const covers::Cover* coverOf(Lang l, const Book& b) {
  for (const covers::Cover& c : covers::ALL) if (c.lang == l && !strcmp(c.title, b.title)) return &c;
  return nullptr;
}

// A book's pictures (generated/pictures.h, made by tools/pictures.py): each is a page of its own after a text page,
// a rest from reading. after counts text pages from 1; a chapter is found by its title and part.
inline const pictures::Picture* pictureAfter(Lang l, const Book& b, int after) {
  for (int i = 0; i < pictures::COUNT; i++) {
    const pictures::Picture& p = pictures::ALL[i];
    if (p.lang == l && p.after == after && p.part == b.part && !strcmp(p.title, b.title)) return &p;
  }
  return nullptr;
}
inline int pictureCount(Lang l, const Book& b) {
  int n = 0;
  for (int i = 0; i < pictures::COUNT; i++) n += pictures::ALL[i].lang == l && pictures::ALL[i].part == b.part && !strcmp(pictures::ALL[i].title, b.title);
  return n;
}
// How many pictures a book must have (game design, 2026-12-09): one every step text pages, step 2 on the starter
// shelf (English levels 2-4, Ukrainian 1-2), 3 in the middle (5-7, 3), 4 for strong readers (8-10, 4-5); at least 2.
inline int picturesWanted(Lang l, const Book& b) {
  const int step = l == EN ? (b.level <= 4 ? 2 : b.level <= 7 ? 3 : 4) : (b.level <= 2 ? 2 : b.level == 3 ? 3 : 4);
  const int n = pages(b) / step;
  return n < 2 ? 2 : n;
}

// The close-up shelf under the cover (design page "Bookshelf navigation", variant D, approved 2026-11-30): about a
// dozen spines around the chosen book, each its own height (from its title) and width (from its pages), its color
// from its cover; the plank under them lights the stretch shown, as a map of the whole shelf.
namespace shelfview {
constexpr int X0 = 15, W = 130, BASE = 117, TOP = 100, SEL_GROW = 2;
inline int height(const Book& b) { uint32_t h = 5381; for (const char* q = b.title; *q; q++) h = h * 33 + (uint8_t)*q; return 8 + (int)(h % 6); }
inline int width(const Book& b) { return 5 + pages(b) * 2 / 3; }
struct Window { int lo, hi, x; };   // spines lo..hi of the shelf are drawn, the first at x
inline int spineW(Lang l, const uint8_t* sh, int sel, int i) { return width(at(l, sh[i])) + (i == sel ? SEL_GROW : 0); }
// Grows one book at a time on each side of sel while the spines (and a pixel between each two) fit in W, centred.
inline Window window(Lang l, const uint8_t* sh, int n, int sel) {
  int lo = sel, hi = sel, used = spineW(l, sh, sel, sel);
  for (bool grew = true; grew;) {
    grew = false;
    if (lo > 0 && used + spineW(l, sh, sel, lo - 1) + 1 <= W) { used += spineW(l, sh, sel, --lo) + 1; grew = true; }
    if (hi < n - 1 && used + spineW(l, sh, sel, hi + 1) + 1 <= W) { used += spineW(l, sh, sel, ++hi) + 1; grew = true; }
  }
  return {lo, hi, X0 + (W - used) / 2};
}
// The shelf index of the spine under x, or -1.
inline int spineAt(Lang l, const uint8_t* sh, int n, int sel, int x) {
  const Window w = window(l, sh, n, sel);
  for (int i = w.lo, xa = w.x; i <= w.hi; xa += spineW(l, sh, sel, i++) + 1) if (x >= xa && x <= xa + spineW(l, sh, sel, i)) return i;
  return -1;
}
// Spine i's color: its cover's first spine color, or the next one when the book on its left (drawn from lo) has it;
// a chapter book's chapters keep one color.
inline uint8_t color(Lang l, const uint8_t* sh, int lo, int i) {
  uint8_t prev = 255;
  for (int k = lo; k <= i; k++) {
    const covers::Cover* c = coverOf(l, at(l, sh[k]));
    const bool sameBook = k > lo && !strcmp(at(l, sh[k]).title, at(l, sh[k - 1]).title);
    if (!c) prev = at(l, sh[k]).cover;
    else if (!sameBook) prev = c->spine[0] != prev ? c->spine[0] : c->spine[1] != prev ? c->spine[1] : c->spine[2];
  }
  return prev;
}
}  // namespace shelfview

// A Ukrainian book is drawn in Andika (os/api/uk_fonts.h) at native size: its boxes, in physical px. The reader
// (game.cpp, ukrainian.cpp) lays out by these, tools/check_books_uk.py holds the stories to them and
// host/test_pets_books.cpp measures every string against them with os/api/font.cpp.
namespace ukbox {
constexpr int PAGE_W = 366, TITLE_W = 324, COVER_W = 330, QUESTION_W = 348, ANSWER_W = 306;
constexpr int COVER_LINES = 2, QUESTION_LINES = 3, ANSWER_LINES = 2;
inline const font::Font& pageFont(const Book& b) { return b.level <= 2 ? ukfont::FONT48 : ukfont::FONT24; }
inline int pageLines(const Book& b) { return b.level <= 2 ? 4 : 8; }
inline int lines(const font::Font& f, const char* s, int w) { uint16_t st[16]; return font::wrap(f, s, w, st, 16); }
}  // namespace ukbox
}  // namespace books
