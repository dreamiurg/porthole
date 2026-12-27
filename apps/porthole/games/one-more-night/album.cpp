#include "album.h"
#include <algorithm>
#include <atomic>
#include "both.h"
#include "crc32.h"
#include "gfx565.h"
#include "ground.h"
#include "packed_image.h"
#include <cstring>
#include <new>

#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; highlights and motion draw every frame
#endif

namespace island {
namespace {
constexpr unsigned PIXELS = 480 * 480, STRIP = 480 * 48;
static_assert(LAYOUT == 529488638u, "Publish and pin matching Island art before changing the layout");
constexpr unsigned SCRATCH = 49 * 960;   // a strip's own or common spans, and the mask, unpacked
}  // namespace

void Album::bind(const pt_services* svc) {
  close();
  constexpr size_t needed = offsetof(pt_services, island_cancel) + sizeof(pt_services::island_cancel);
  svc_ = svc && svc->abi == PT_API && svc->size >= needed ? svc : nullptr;
}
PackStatus Album::status() const {
  if (!svc_) return {};
  uint32_t percent;
  auto state = Media(svc_->island_status(&percent));
  return {state, percent};
}
void Album::suspend() {
  current_ = nullptr;
  for (auto& mask : masks_) mask.id = 0;
  index_.reset();
  ahead_ = {};
  if (file_) svc_->island_close(file_);
  file_ = nullptr;
  manual_ = false;
}
void Album::close() {
  requested_ = false;
  release();
}
void Album::release() {
  suspend();
  both::stop();
  buffer_.reset();
  page_ = {};
  count_ = 0;
  late_ = false;
}
bool Album::fetch(uint32_t offset, void* dst, uint32_t bytes) {
  const int32_t got = svc_->island_read(file_, offset, dst, bytes);
  if (got < 0) late_ = true;
  return got == 1;
}
bool Album::motion(const Page& page, const Block& b) {
  count_ = 0;
  if (!b.words) return true;
  const uint16_t* moves = page.animation.get();
  count_ = moves[0]; interval_ = moves[1];
  if (count_ > 172 || !interval_) return damaged();
  unsigned pos = 2;
  for (unsigned i = 0; i < count_; ++i) {
    if (pos >= b.words) return damaged();
    frames_[i] = pos;
    pos += 1 + moves[pos] * 2;
    if (pos > b.words) return damaged();
  }
  return true;
}
void Album::resetPreviews() { memset(seen_, 0, sizeof seen_); }
uint32_t* Album::previewSlot(Card card, uint32_t id) {
  if (card >= Card::N_tart) return nullptr;
  if (!id || card == Card::Compare || card == Card::Paint) return nullptr;
  for (auto& art : seen_) {
    if (art == id) return nullptr;
    if (!art) return &art;
  }
  return nullptr;
}
Album::Layer Album::layer(Card card, const Entry& e, bool preview) {
  const uint32_t id = preview && e.extra[0].words ? os::crc32(e.extra, sizeof e.extra) : 0;
  uint32_t* slot = previewSlot(card, id);
  return {card == Card::Paint || card == Card::Compare || slot || (card >= Card::N_tart && e.extra[0].words), slot, id};
}
void Album::Plan::dropExtra() {
  count = own;
  done = std::min(done, own);
  page.extra.reset();
}

bool Album::sameArt(const Entry& e) const {
  return current_ && page_.extra && current_->card != Card::Paint && e.card != Card::Paint &&
         !memcmp(e.extra, current_->extra, sizeof e.extra);
}

// Only data from this open file can be shared. On suspend the descriptors expire.
bool Album::add(Plan& p, Piece piece, const Block* twin) {
  const Block& b = *piece.block;
  if (!piece.dst) return false;
  if (b.common && twin && twin->common == b.common) piece.like = piece.same;
  if (!twin || !(b == *twin)) piece.same = nullptr;
  if (piece.same == piece.dst) return true;
  if (!b.size || b.size > MAX_BLOCK || b.words != unsigned(piece.w * piece.h) ||
      b.offset > length_ || b.size > length_ - b.offset) return damaged();
  if (b.common && b.size + stream(b.common).size > MAX_BLOCK) return damaged();
  p.pieces[p.count++] = piece;
  return true;
}

// What it takes to turn the page on the glass into another one, over its own buffers (onto) or beside them.
bool Album::plan(Plan& p, const Entry& e, Page&& onto) {
  const auto *image = page_.image.get(), *taps = page_.targets.get(), *moves = page_.animation.get();
  p = {};
  p.entry = &e;
  p.page = std::move(onto);
  p.page.extra.reset();
  if (!p.page.image) p.page.image.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!p.page.targets) p.page.targets.reset(new (std::nothrow) uint16_t[12800]);
  if (!p.page.image) return false;
  for (unsigned i = 0; i < 10; ++i)
    if (!add(p, {e.image + i, p.page.image.get() + i * STRIP, image ? image + i * STRIP : nullptr, 480, 48, uint8_t(i)},
             current_ ? current_->image + i : nullptr)) return false;
  if (!add(p, {&e.targets, p.page.targets.get(), taps, 128, 100}, current_ ? &current_->targets : nullptr)) return false;
  if (!planMotion(p, e.animation, moves)) return false;
  p.own = p.count;
  return true;
}

bool Album::planMotion(Plan& p, const Block& a, const uint16_t* moves) {
  if (a.words > PIXELS || a.words % 480) return damaged();
  const Block* twin = current_ ? &current_->animation : nullptr;
  if (!a.words) p.page.animation.reset();
  else if (!twin || !(a == *twin) || !p.page.animation) {
    p.page.animation.reset();   // both at once may not fit
    p.page.animation.reset(new (std::nothrow) uint16_t[a.words]);
  }
  return !a.words || add(p, {&a, p.page.animation.get(), moves, 480, uint16_t(a.words / 480)}, twin);
}

bool Album::planExtra(Plan& p, Card card) {
  const Entry& e = *p.entry;
  if (card == Card::Paint) {
    p.page.extra.reset(new (std::nothrow) uint16_t[276 * 113]);
    return add(p, {e.extra, p.page.extra.get(), nullptr, 276, 113}, nullptr);
  }
  p.page.extra.reset(new (std::nothrow) uint16_t[PIXELS]);
  if (!p.page.extra) return false;
  for (unsigned i = 0; i < 10; ++i)
    if (!add(p, {e.extra + i, p.page.extra.get() + i * STRIP, p.page.image.get() + i * STRIP, 480, 48, uint8_t(i)}, e.image + i)) return false;
  return true;
}

// The card is read here only: the second core has a small stack and just unpacks what has arrived.
struct Album::Work {
  Album* album;
  Plan* plan;
  unsigned from, to;
  std::atomic<unsigned> ready, next;
  enum Fault { NONE, READ, MEMORY, DAMAGE };
  std::atomic<int> fault{NONE};

  // Damage found by one core outranks the other's failed read: only damage gets the pack repaired.
  void fail(Fault f) {
    int none = NONE;
    if (f == DAMAGE) fault = f;
    else fault.compare_exchange_strong(none, f);
  }

  bool fetch(uint32_t offset, uint8_t* into, uint32_t size) {
    const int32_t got = album->svc_->island_read(album->file_, offset, into, size);
    if (!got) fail(READ);
    return got == 1;
  }
  uint32_t read(unsigned i, uint8_t* into) {   // how much of the buffer it took
    Piece& p = plan->pieces[i];
    if (p.same || p.packed) return 0;
    const Block &own = *p.block, common = album->missing(p);
    const uint8_t *packed = into, *shared = nullptr;
    if (!common.size) {
      if (!fetch(own.offset, into, own.size)) return 0;
    } else if (own.offset + own.size == common.offset) {   // neighbours on the card cost one seek
      shared = into + own.size;
      if (!fetch(own.offset, into, own.size + common.size)) return 0;
    } else {
      shared = into;
      packed = into + common.size;
      const bool next = common.offset + common.size == own.offset;
      const bool first = fetch(common.offset, into, common.size + (next ? own.size : 0));
      if (!next && !fetch(own.offset, into + common.size, own.size)) return 0;   // late halves travel together
      if (!first) return 0;
    }
    p.packed = packed;
    p.common = shared;
    return own.size + common.size;
  }
  void unpack(unsigned i, int part) {
    const Piece& p = plan->pieces[i];
    bool oom = false;
    if (p.same) memcpy(p.dst, p.same, p.block->words * 2);
    else if (p.block->common) {
      auto* scratch = reinterpret_cast<uint16_t*>(album->buffer_.get() + 2 * MAX_BLOCK + part * SCRATCH);
      if (!album->splice(p, scratch, &oom)) fail(oom ? MEMORY : DAMAGE);
    } else if (!packed565::decode({p.w, p.h, p.packed, p.block->size}, p.dst, &oom)) fail(oom ? MEMORY : DAMAGE);
  }
  // A piece that prefetch() has read already sits in one half. Read into the other.
  uint8_t* room() const {
    uint8_t* half = album->buffer_.get();
    const uint8_t* held = plan->pieces[from].packed;
    return held && held < half + MAX_BLOCK ? half + MAX_BLOCK : half;
  }
  void readAll() {
    uint8_t* into = room();
    for (unsigned i = from; i < to && !fault; ++i) {
      Piece& p = plan->pieces[i];
      // What is asked for last comes first, so a late page does not ask for its motion after its touch map.
      if (!plan->late || p.dst != plan->page.animation.get()) into += read(i, into);
      if (!p.same && !p.packed && !fault) p.late = plan->late = true;
      ready = i + 1;
    }
  }
  static void run(void* ctx, int part) {
    auto& w = *static_cast<Work*>(ctx);
    if (!part) w.readAll();
    for (unsigned i; (i = w.next++) < w.to;) {
      while (w.ready <= i && !w.fault) {}
      if (w.fault) return;
      if (!w.plan->pieces[i].late) w.unpack(i, part);
    }
  }
  bool good() const {
    if (fault == DAMAGE) album->damaged_ = true;
    return !fault;
  }
};

bool Album::unpack(Plan& p, unsigned to) {
  while (p.done < to) {
    // As many pieces as the buffer holds at once, beside the half that may be taken.
    const bool held = p.pieces[p.done].packed;
    size_t room = held ? MAX_BLOCK : 2 * MAX_BLOCK;
    unsigned end = p.done + held;
    for (; end < to; ++end) {
      const Piece& next = p.pieces[end];
      const size_t size = next.same ? 0 : next.block->size + missing(next).size;
      if (size > room) break;
      room -= size;
    }
    Work work{this, &p, p.done, end, p.done, p.done};
    both::run(svc_, Work::run, &work);
    if (!work.good()) return false;
    p.done = end;
  }
  return true;
}

void Album::anticipate(Card card) {
  if (!current_ || (ahead_.entry && ahead_.entry->card == card)) return;
  ahead_ = {};
  if (card >= Card::Count) return;
  const Entry& e = entry(card);
  if (current_ == &e) return;
  if (!plan(ahead_, e, {})) ahead_ = {};
  else if (!sameArt(e) && layer(card, e, true).shown && !planExtra(ahead_, card)) ahead_.dropExtra();
}

// Each idle frame unpacks the piece the last one read, on one core, while the other reads the next.
// Copies in RAM are cheap, so a frame gets through up to three pieces with them.
// Speculation never consumes a preview or triggers repair.
void Album::prefetch() {
  Plan& p = ahead_;
  if (!current_ || !p.entry || p.done == p.count) return;
  const uint8_t* held = p.pieces[p.done].packed;
  unsigned end = p.done + (held != nullptr);
  while (end < p.count && end < p.done + 3 && p.pieces[end].same) ++end;
  Work work{this, &p, p.done, end, 0, 0};
  both::run(svc_, [](void* ctx, int part) {
    auto& w = *static_cast<Work*>(ctx);
    if (part) {
      for (unsigned i = w.from; i < w.to && !w.fault; ++i) w.unpack(i, part);
    } else if (w.to < w.plan->count) w.read(w.to, w.room());
  }, &work);
  if (work.good()) { p.done = work.to; return; }
  // Trouble in the extra layer leaves the picture itself worth keeping.
  if ((work.fault == Work::READ ? work.to : work.from) < p.own) { p = {}; return; }
  p.dropExtra();
}

bool Album::targets(const Page& page) {
  memset(area_, 0, sizeof area_);
  hints_ = false;
  const auto* cells = reinterpret_cast<const uint8_t*>(page.targets.get());
  for (int i = 0; i < 160 * 160; i++) {
    if ((cells[i] & 127) >= int(Command::Count)) return damaged();
    if (cells[i] & 127) ++area_[cells[i] & 127];
    if (cells[i] & 128) hints_ = true;
  }
  return true;
}
Command Album::primary() const {
  // Prefer the largest forward target. Navigation controls stay available on demand.
  using K = Command;
  K best = K::None;
  for (int i = 1; i < int(K::Count); ++i) {
    const auto k = K(i);
    if (k == K::Menu || k == K::Back || k == K::Home || k == K::Replay ||
        k == K::Erase || k == K::Stripes || k == K::Mountain) continue;
    if (area_[i] > area_[int(best)]) best = k;
  }
  return best;
}
bool Album::openPack() {
  if (!file_) {
    int32_t manual = manual_;
    file_ = svc_->island_open(&manual);
    manual_ = manual;
    if (!file_) {
      damaged_ = status().state == Media::Damaged;  // Blank card or absent fallback.
      return false;
    }
    if (!buffer_) buffer_.reset(new (std::nothrow) uint8_t[2 * MAX_BLOCK + 2 * SCRATCH]);   // read ahead, and one scratch a core
    if (!buffer_) return false;
  }
  if (index_ || readIndex()) return true;
  index_.reset();
  return false;
}
// What is worked out from a page's blocks, unless they are the ones already on the glass.
bool Album::settle(const Page& page, const Entry& e) {
  return ((current_ && current_->targets == e.targets) || targets(page)) &&
         ((current_ && current_->animation == e.animation) || motion(page, e.animation));
}
// Shows what has come of a page, with blank rows for the rest, and keeps the missing pieces to ask for again.
// False while there is nothing to touch, or a puzzle lacks its second layer.
bool Album::wait(Plan p, Card card) {
  bool taps = true;
  unsigned own = 0, count = 0;
  for (unsigned i = 0; i < p.count; ++i) {
    Piece piece = p.pieces[i];
    if (!piece.late) continue;
    piece.late = false;
    if (i < p.own) {
      ++own;
      piece.like = nullptr;   // the page before, now gone
      if (piece.dst == p.page.targets.get()) taps = false;
      else if (piece.dst != p.page.animation.get()) std::fill_n(piece.dst, STRIP, BLANK);
    }
    p.pieces[count++] = piece;
  }
  const bool extra = count > own;
  p.own = own;
  p.count = count;
  p.done = 0;
  p.late = false;
  page_ = std::move(p.page);
  if (extra) p.page.extra = std::move(page_.extra);
  ahead_ = std::move(p);
  current_ = nullptr;
  count_ = 0;
  late_ = true;
  return taps && targets(page_) && (page_.extra || (card != Card::Paint && card != Card::Compare));
}
// The plan for a page: the one made ahead, what is left of a late one, or a new one.
bool Album::begin(Plan& p, const Entry& e) {
  if (ahead_.entry == &e) {
    p = std::move(ahead_);
    if (!current_) {   // late, and its picture is on the glass
      Pixels extra = std::move(p.page.extra);
      p.page = std::move(page_);
      p.page.extra = std::move(extra);
    }
  }
  ahead_ = {};   // a wrong guess goes before the right page needs its memory
  return p.entry || plan(p, e, std::move(page_));
}
// The extra layer may copy strips of the picture, so that one is whole first.
bool Album::fill(Plan& p, Card card) {
  if (!unpack(p, p.own)) return false;
  if (p.late && card != Card::Paint) p.dropExtra();   // text and buttons before the picture alone
  return unpack(p, p.count);
}
bool Album::readCard(Card card, bool preview, bool scenic) {
  damaged_ = late_ = false;
  ground::forget();
  if (!openPack()) return false;
  const Entry& e = entry(card);
  Pixels art = sameArt(e) ? std::move(page_.extra) : nullptr;
  Plan p;
  if (!begin(p, e)) return false;
  const Layer extra = scenic ? Layer{true, nullptr, 0} : layer(card, e, preview);
  if (!extra.shown || art) {
    p.dropExtra();
    if (extra.shown) p.page.extra = std::move(art);
  } else if (p.count == p.own) {
    page_.extra.reset();   // both at once may not fit
    if (!planExtra(p, card)) return false;
  }
  if (!fill(p, card)) return false;
  if (p.late) return wait(std::move(p), card);
  if (!settle(p.page, e)) return false;
  if (extra.slot) *extra.slot = extra.id;  // Only a successfully opened page owns this preview.
  page_ = std::move(p.page);
  current_ = &e;
  return true;
}
bool Album::load(Card card, bool preview, bool scenic) {
  if (!svc_ || card >= Card::Count) { close(); return false; }
  bool ok = readCard(card, preview, scenic);
  if (!ok && damaged_ && file_ && !manual_) {
    suspend();
    manual_ = true;
    ok = readCard(card, preview, scenic);
  }
  if (late_ && !damaged_) return ok;
  if (ok) { requested_ = false; return true; }
  release();
  // Only proven damage or a missing file warrants a transfer. A failed automatic reload
  // waits for an explicit retry (close) rather than scheduling another download.
  if (damaged_ && !requested_) {
    requested_ = true;
    svc_->island_repair();
  }
  return false;
}
Command Album::command(int x, int y) const {
  if (!page_.targets || unsigned(x) >= 160 || unsigned(y) >= 160) return Command::None;
  return Command(reinterpret_cast<const uint8_t*>(page_.targets.get())[y * 160 + x] & 127);
}

void Album::animate(uint32_t elapsed) const {
  if (!count_) return;
  const auto* p = page_.animation.get() + frames_[elapsed / interval_ % count_];
  for (int n = *p++; n; --n, p += 2) {
    unsigned pos = p[0];
    if (pos >= 240 * 240) continue;
    ground::mark(pos % 240 * 2, pos / 240 * 2, 2, 2);
    auto* q = gfx565::fb + (pos / 240 * 480 + pos % 240) * 2;
    q[0] = q[1] = q[480] = q[481] = p[1];
  }
}
static uint16_t lit(uint16_t px, bool pressed) {
  // Deepen the pressed target without putting a rectangle around the painted object.
  if (pressed) return uint16_t(((px & 0xf7de) >> 1) + ((px & 0xe79c) >> 2));
  const unsigned r = ((px >> 11) * 3 + 31) / 4;
  const unsigned g = (((px >> 5) & 63) * 3 + 54) / 4;
  return uint16_t((r << 11) | (g << 5) | ((px & 31) * 3 + 10) / 4);
}
void Album::highlight(Command pressed) const {
  const auto* mask = reinterpret_cast<const uint8_t*>(page_.targets.get());
  for (int y = 0; y < 160; y++) for (int x = 0; x < 160; x++) {
    const unsigned cell = mask[y * 160 + x];
    if (pressed == Command::None ? !(cell & 128) : (cell & 127) != unsigned(pressed)) continue;
    ground::mark(x * 3, y * 3, 3, 3);
    auto* dst = gfx565::fb + y * 3 * 480 + x * 3;
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) {
      auto& px = dst[r * 480 + i];
      px = lit(px, pressed != Command::None);
    }
  }
}
}  // namespace island
