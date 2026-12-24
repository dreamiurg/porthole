// Self-check for Pets Club's two bookshelves (games/pets-club/books.h): every Ukrainian string measured in Andika with
// os/api/font.cpp in the box the reader draws it in, the shelf for a level, the paws, the skim check, and a book's answer
// weighed by its length in the skills engine (os/api/skills.h).
// Run: make test
#include "host/check.h"
#include <stdio.h>
#include <string.h>
#include "font.h"
#include "packed_image.h"
#include "games/pets-club/books.h"
#include "uk_fonts.h"

using namespace books;
static int checks = 0;

// Fits in w px and at most maxLines lines, with no word wider than the box.
static bool fits(const font::Font& f, const char* s, int w, int maxLines) {
  uint16_t st[16];
  return font::wrap(f, s, w, st, 16) <= maxLines && font::textWidth(f, s) > 0 && strlen(s) > 0 &&
         [&] { for (const char* p = s; *p;) {   // each word alone
                 char word[64]; int n = 0;
                 while (*p == ' ') p++;
                 while (*p && *p != ' ' && n < 63) word[n++] = *p++;
                 word[n] = 0;
                 if (n && font::textWidth(f, word) > w) return false;
               }
               return true; }();
}

// Every letter of s has a glyph in both Andika sizes.
static void glyphs(const char* s) {
  for (const char* c = s; *c; c++) {
    if ((uint8_t)*c < 0x80 || ((uint8_t)*c & 0xC0) == 0x80) continue;   // only a letter's lead byte
    uint32_t cp = ((uint8_t)c[0] & 0x1F) << 6 | ((uint8_t)c[1] & 0x3F);
    if (((uint8_t)*c & 0xF0) == 0xE0) cp = ((uint8_t)c[0] & 0x0F) << 12 | ((uint8_t)c[1] & 0x3F) << 6 | ((uint8_t)c[2] & 0x3F);
    CHECK(font::glyphIndex(ukfont::FONT24, cp) && font::glyphIndex(ukfont::FONT48, cp));
  }
}

static void ukrainianBook(const Book& b) {
  CHECK(b.level >= 1 && b.level <= LEVELS[UK] && pages(b) >= 3 && answers(b) >= 2 && b.correct < answers(b));
  CHECK(fits(ukfont::FONT24, b.title, ukbox::TITLE_W, 1) && fits(ukfont::FONT24, b.title, ukbox::COVER_W, ukbox::COVER_LINES));
  CHECK(fits(ukfont::FONT24, b.question, ukbox::QUESTION_W, ukbox::QUESTION_LINES));
  for (int a = 0; a < answers(b); a++) CHECK(fits(ukfont::FONT24, b.answers[a], ukbox::ANSWER_W, ukbox::ANSWER_LINES));
  for (int p = 0; p < pages(b); p++) {
    const bool ok = fits(ukbox::pageFont(b), b.pages[p], ukbox::PAGE_W, ukbox::pageLines(b));
    if (!ok) printf("too long: %s p%d\n", b.title, p + 1);
    CHECK(ok);
    glyphs(b.pages[p]);
  }
}

// Every level from lo to the language's top has books, so a shelf never waits for one.
static void everyLevel(Lang l, int lo) {
  for (int lv = lo; lv <= LEVELS[l]; lv++) { int n = 0; for (int i = 0; i < count(l); i++) n += at(l, i).level == lv; CHECK(n >= 1); }
}

static void ukrainianFits() {
  CHECK(NUM_UK_BOOKS >= 10);
  for (int i = 0; i < NUM_UK_BOOKS; i++) ukrainianBook(UK_BOOKS[i]);
  everyLevel(UK, 1); everyLevel(EN, 2);
}

// How many books a kid's shelf shows: all of them but the chapters still waiting for the one before.
static int shown(const Save& s, Lang l) {
  int n = 0; for (int i = 0; i < count(l); i++) n += !waiting(s, l, i);
  return n;
}

// A fresh kid at every level: an unread book just right first, no book twice.
static void shelfPerLevel() {
  Save s{};
  for (Lang l : {EN, UK}) {
    for (int t = 1; t <= LEVELS[l]; t++) {
      uint8_t out[SHELF_MAX]; const int n = shelf(s, l, t, out);
      CHECK(n >= 1 && n <= SHELF_MAX && !read(s, l, out[0]));
      bool any = false; for (int i = 0; i < count(l); i++) any |= at(l, i).level == t;
      if (any) CHECK(at(l, out[0]).level == t);   // just right is the level itself when it has an unread book
      for (int k = 0; k < n; k++) for (int j = k + 1; j < n; j++) CHECK(out[k] != out[j]);
      CHECK(n == shown(s, l));   // every book stays on the shelf: a kid's old favorites never leave it
    }
  }
}

static void shelves() {
  shelfPerLevel();
  Save s{};
  // Ukrainian level 1 read through: the shelf moves on to an unread book and offers level 1 again to reread.
  for (int i = 0; i < NUM_UK_BOOKS; i++) if (UK_BOOKS[i].level == 1) markRead(s, UK, i);
  uint8_t out[SHELF_MAX]; int n = shelf(s, UK, 1, out);
  CHECK(!read(s, UK, out[0]) && UK_BOOKS[out[0]].level == 2);
  bool again = false; for (int k = 0; k < n; k++) again |= read(s, UK, out[k]) && UK_BOOKS[out[k]].level == 1;
  CHECK(again);
  // Everything read: still a shelf, of books to read again.
  for (int i = 0; i < NUM_UK_BOOKS; i++) markRead(s, UK, i);
  n = shelf(s, UK, 3, out); CHECK(n >= 1 && read(s, UK, out[0]));
  // A kid far above the first books still finds them, read or not: here a level 8 English reader.
  { Save k{}; markRead(k, EN, 0); const int m = shelf(k, EN, 8, out); bool first = false, second = false;
    for (int j = 0; j < m; j++) { first |= out[j] == 0; second |= out[j] == 1; }
    CHECK(m == shown(k, EN) && first && second); }
  CHECK(read(s, UK, 0) && !read(s, EN, 0));   // the languages keep their own marks
  CHECK(paws(2, 3) == 1 && paws(3, 3) == 2 && paws(4, 3) == 3);
}

// English books 64..127 keep their marks in booksEnMore, so the first 64 bytes' meaning never changes.
static void marksPastSixtyFour() {
  Save s{};
  markRead(s, EN, 63); CHECK(s.booksEn[7] == 0x80);
  markRead(s, EN, 64); markRead(s, EN, 127); CHECK(s.booksEnMore[0] == 0x01 && s.booksEnMore[7] == 0x80);
  CHECK(read(s, EN, 64) && read(s, EN, 127) && !read(s, EN, 65) && !s.reserved4[0]);
}

// The parts of one book stand side by side on the shelf, in order.
static void partsTogether(Lang l, const uint8_t* sh, int n) {
  for (int k = 0; k < n; k++) if (at(l, sh[k]).part > 1) CHECK(k > 0 && sh[k] == sh[k - 1] + 1);
}
// However the marks fall (each chapter book read to its own part), its parts stay together, no book is lost or doubled,
// and the shelf opens on a new book while there is one.
static void partsStayTogether() {
  uint32_t rng = 7;
  for (int round = 0; round < 200; round++) {
    Save s{};
    for (int i = 0; i < NUM_BOOKS; i++) { rng = rng * 1103515245u + 12345u; if (!waiting(s, EN, i) && (rng >> 16) % 3) markRead(s, EN, i); }
    uint8_t out[SHELF_MAX]; const int n = shelf(s, EN, 1 + round % LEVELS[EN], out), open = opensAt(s, EN, out, n);
    CHECK(n == shown(s, EN));
    for (int k = 0; k < n; k++) for (int j = k + 1; j < n; j++) CHECK(out[k] != out[j]);
    partsTogether(EN, out, n);
    bool unread = false; for (int k = 0; k < n; k++) unread |= !read(s, EN, out[k]);
    CHECK(open >= 0 && open < n && (!unread || !read(s, EN, out[open])));
  }
}
// The part after a book's part, for the end card: none after the last, none for a book of its own.
static void nextParts() {
  for (Lang l : {EN, UK}) for (int i = 0; i < count(l); i++) {
    const int next = nextPart(l, i);
    if (!at(l, i).part || at(l, i).part == parts(l, i)) CHECK(next == -1);
    else CHECK(next == i + 1 && at(l, next).part == at(l, i).part + 1 && !strcmp(at(l, next).title, at(l, i).title));
  }
}

// A chapter book: chapter k waits off the shelf until chapter k-1 is read, then the shelf opens on it, beside k-1.
static void chapters() {
  int c1 = -1; for (int i = 0; i < NUM_BOOKS && c1 < 0; i++) if (BOOKS[i].part == 1) c1 = i;
  CHECK(c1 >= 0 && parts(EN, c1) >= 2 && BOOKS[c1 + 1].part == 2 && !strcmp(BOOKS[c1].title, BOOKS[c1 + 1].title));
  Save s{}; uint8_t out[SHELF_MAX];
  int n = shelf(s, EN, BOOKS[c1].level, out);
  for (int k = 0; k < n; k++) CHECK(BOOKS[out[k]].part <= 1);   // no later chapter before the first is read
  markRead(s, EN, c1);
  n = shelf(s, EN, 2, out);   // even a kid at another level gets the book's next chapter first
  CHECK(out[0] == c1 && out[1] == c1 + 1 && opensAt(s, EN, out, n) == 1);
  for (int k = 0; k < n; k++) CHECK(out[k] != c1 + 2);
}

static int expectedWeight(const Book& b) {
  const int w = words(b) / WORDS_PER_ITEM;
  return w > MAX_WEIGHT ? MAX_WEIGHT : w < 1 ? 1 : w;
}

// Reading pace: a guess by age until the kid's own, a third of it is the skim line (never under MS_PER_WORD), a page
// waits for its words at that line, and a first read answered right moves the pace a quarter of the way.
static void readingPace() {
  Save s{}; s.kidAge = 6;
  CHECK(carefulMs(s, EN) == 600 && skimMs(s, EN) == 200 && carefulMs(s, UK) == 1200);
  s.kidAge = 9; CHECK(skimMs(s, EN) == 150);   // 240 / 3 is under the old line: the old line holds
  s.kidAge = 6;
  const Book& b = BOOKS[0]; const char* p = b.pages[0]; const uint32_t w = (uint32_t)pageWords(p);
  CHECK(w > 0 && pageTooSoon(s, EN, p, w * 200 - 1) && !pageTooSoon(s, EN, p, w * 200));
  const uint32_t all = (uint32_t)words(b);
  CHECK(skimmed(b, all * 200 - 1, skimMs(s, EN)) && !skimmed(b, all * 200, skimMs(s, EN)));
  learnPace(s, EN, b, all * 1000); CHECK(s.readPace[EN] == (600 * 3 + 1000) / 4 && s.readPace[UK] == 0);
  learnPace(s, EN, b, all * 100000); CHECK(s.readPace[EN] == (700 * 3 + 2400) / 4);   // clipped to four times the guess
  learnPace(s, EN, b, 0); CHECK(s.readPace[EN] == (1125 * 3 + 300) / 4);              // and to half of it
}

// The longest Ukrainian book: the skim check and its answer's item.
static void bookItem() {
  int longest = 0; for (int i = 1; i < NUM_UK_BOOKS; i++) if (words(UK_BOOKS[i]) > words(UK_BOOKS[longest])) longest = i;
  const Book& b = UK_BOOKS[longest];
  CHECK(words(b) >= 200 && skimmed(b, 1000) && !skimmed(b, words(b) * MS_PER_WORD));
  const skills::Item it = item(UK, longest);
  CHECK(it.skill == skills::READ_UK && it.beta == (b.level - 1) * skills::LEVEL && it.weight == expectedWeight(b));
  CHECK(item(UK, 0).weight == 1 && item(UK, 0).key == (1 << 8 | 0) && item(EN, 3).key == 3);
}

static void answers() {
  bookItem();
  // A weight of three pays three answers' points and counts three answers' time.
  skills::Book k1{}, k3{}; skills::forgetRepeats();
  skills::seed(k1, skills::READ_UK, 2, true); skills::seed(k3, skills::READ_UK, 2, true);
  skills::Round r1 = skills::start(k1, 20000 * 86400u), r3 = skills::start(k3, 20000 * 86400u);
  skills::Item one = {skills::READ_UK, 2 * skills::LEVEL, 3, 0, 1}, three = one; three.weight = 3;
  skills::answer(k1, r1, one, true, 100000); skills::answer(k3, r3, three, true, 100000);
  CHECK(r1.points > 0 && r3.points >= 3 * r1.points - 2 && r3.points <= 3 * r1.points + 2);   // rounding
  CHECK(r1.ms == 30000 && r3.ms == 90000);
  CHECK(skills::get(k1, skills::READ_UK).theta == skills::get(k3, skills::READ_UK).theta);   // one answer, one rating step
  // Ukrainian starts calibrating from the first level; English starts where Little reads stand.
  skills::Book kb{}; Save s{}; s.readLevel = 4;
  CHECK(target(kb, s, UK) == 1 && skills::calibrating(kb, skills::READ_UK) && target(kb, s, EN) >= 3);
}

// Every book has a generated cover (tools/covers.py), and the close-up shelf under it holds the chosen book, stays on
// the plank, finds each spine under a finger and gives no two neighbours one color when the covers allow another.
static void shelfAt(Lang l, const uint8_t* sh, int n, int sel) {
  const shelfview::Window w = shelfview::window(l, sh, n, sel);
  CHECK(w.lo <= sel && sel <= w.hi && w.hi - w.lo >= 6 && w.x >= shelfview::X0);
  int x = w.x; uint8_t prev = 255;
  for (int i = w.lo; i <= w.hi; i++) {
    const int sw = shelfview::width(at(l, sh[i])) + (i == sel ? 2 : 0);
    CHECK(shelfview::spineAt(l, sh, n, sel, x + sw / 2) == i);
    const uint8_t c = shelfview::color(l, sh, w.lo, i);
    const covers::Cover* cv = coverOf(l, at(l, sh[i]));
    const bool sameBook = i > w.lo && !strcmp(at(l, sh[i]).title, at(l, sh[i - 1]).title);
    if (i > w.lo && !sameBook && (cv->spine[1] != prev || cv->spine[2] != prev)) CHECK(c != prev);
    prev = c; x += sw + 1;
  }
  CHECK(x - 1 <= shelfview::X0 + shelfview::W);
  CHECK(shelfview::spineAt(l, sh, n, sel, 2) == -1);
}
static void coversAndShelf() {
  for (int l = 0; l < 2; l++) for (int i = 0; i < count((Lang)l); i++) {
    const Book& b = at((Lang)l, i);
    if (!coverOf((Lang)l, b)) printf("no cover: %s %s (generate one, games/pets-club/tools/covers.py)\n", l ? "uk" : "en", b.title);
    CHECK(coverOf((Lang)l, b));
  }
  for (int l = 0; l < 2; l++) {
    Save s{}; uint8_t sh[SHELF_MAX]; const int n = shelf(s, (Lang)l, 3, sh);
    CHECK(n >= 20);
    for (int sel = 0; sel < n; sel++) shelfAt((Lang)l, sh, n, sel);
  }
}

// Book pictures (tools/pictures.py): each belongs to a book and follows one of its text pages (one a page at most, so
// never two in a row: the manifest check refuses two after one page); a book with pictures has as many as its shelf asks (books::picturesWanted),
// and each inflates to a whole 96x64 picture in the palette. A book with none yet is listed, until every book has its.
constexpr bool ALL_BOOKS_PICTURED = true;
static void bookPictures() {
  int missing = 0, found = 0;
  for (int k = 0; k < pictures::COUNT; k++) {
    const pictures::Picture& p = pictures::ALL[k]; bool book = false;
    for (int i = 0; i < count((Lang)p.lang); i++) {
      const Book& b = at((Lang)p.lang, i);
      if (b.part == p.part && !strcmp(b.title, p.title)) { book = true; CHECK(p.after >= 1 && p.after <= pages(b)); }
    }
    if (!book) printf("picture for no book: %s part %d\n", p.title, p.part);
    CHECK(book);
    static uint16_t px[pictures::W * pictures::H / 2];
    CHECK(packed565::decode({pictures::W / 2, pictures::H, p.data, p.size}, px));
    for (int i = 0; i < pictures::W * pictures::H; i++) CHECK(((const uint8_t*)px)[i] < 32);
  }
  for (int l = 0; l < 2; l++) for (int i = 0; i < count((Lang)l); i++) {
    const Book& b = at((Lang)l, i); const int n = pictureCount((Lang)l, b);
    if (!n) { missing++; continue; }
    found++;
    if (n != picturesWanted((Lang)l, b)) printf("%s '%s': %d pictures, its shelf wants %d\n", l ? "uk" : "en", b.title, n, picturesWanted((Lang)l, b));
    CHECK(n == picturesWanted((Lang)l, b));
  }
  if (missing) printf("book pictures: %d books have theirs, %d still to come (tools/pictures.py)\n", found, missing);
  CHECK(!ALL_BOOKS_PICTURED || !missing);
}

int main() {
  coversAndShelf();
  bookPictures();
  ukrainianFits();
  shelves();
  marksPastSixtyFour();
  chapters();
  partsStayTogether();
  nextParts();
  answers();
  readingPace();
  printf("pets books: %d English, %d Ukrainian; %d checks\n", NUM_BOOKS, NUM_UK_BOOKS, checks);
  return 0;
}
