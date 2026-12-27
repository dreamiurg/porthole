#pragma once
#include <memory>
#include "island.h"
#include "services.h"
#include "cards.h"

namespace island {
// One panel, its 160x160 touch map, and (where needed) a second layer and sparse animation.
class Album {
 public:
  static constexpr uint16_t BLANK = 0x1106;   // a row that is still on its way
  ~Album() { suspend(); }
  void bind(const pt_services* svc);
  PackStatus status() const;
  uint32_t runId() const { return svc_ ? svc_->island_run() : 0; }
  void poll() const { if (svc_) svc_->island_poll(); }
  bool cancel() const { return !svc_ || svc_->island_cancel(); }
  bool load(Card card, bool preview = true, bool scenic = false);
  // Part of the page asked for last is still on its way (browser only). Ask for the same page again next frame.
  bool late() const { return late_; }
  Command primary() const;
  void anticipate(Card);
  void prefetch();
  void suspend();
  void close();
  Command command(int x, int y) const;
  bool hasHints() const { return hints_; }
  void resetPreviews();
  void highlight(Command pressed = Command::None) const;
  void animate(uint32_t elapsed) const;
  const uint16_t* base() const { return page_.image.get(); }
  const uint16_t* extra() const { return page_.extra.get(); }
 private:
  static constexpr unsigned MAX_BLOCK = 96 * 1024;
  struct Block {
    uint32_t offset, size, words, common;
    bool operator==(const Block& b) const { return offset == b.offset && size == b.size && words == b.words; }
  };
  struct Entry { Block image[10], targets, extra[10], animation; Card card; };
  // Only the displayed page and the prediction need expanded descriptors.
  Entry pages_[2];
  std::unique_ptr<uint8_t[]> index_;
  uint32_t streams_ = 0;
  struct Mask { uint16_t id; uint8_t bits[180]; };
  Mask masks_[10]{};   // by row: where the last shared stream unpacked there puts its spans
  using Pixels = std::unique_ptr<uint16_t[]>;
  struct Page { Pixels image, targets, extra, animation; };
  // One block to unpack, or to copy from where the same block already is.
  struct Piece {
    const Block* block;
    uint16_t* dst;
    const uint16_t* same;                             // the whole block, unpacked
    uint16_t w, h;
    uint8_t row = 0;
    const uint16_t* like = nullptr;                   // another strip built on the same common stream
    const uint8_t *packed = nullptr, *common = nullptr;   // as read from the card
    bool late = false;                                // not here yet (browser only)
  };
  // A page on its way in, a piece at a time. The extra layer comes last: it may repeat strips of its own picture.
  struct Plan {
    const Entry* entry = nullptr;
    Page page;
    Piece pieces[22];
    unsigned count = 0, own = 0, done = 0;   // own: the pieces before the extra layer
    bool late = false;                       // some piece is
    void dropExtra();
  };
  struct Work;
  Page page_;
  Plan ahead_;   // the next page, or with no current_, what is still to come of the one on the glass
  const Entry* current_ = nullptr;
  uint16_t area_[int(Command::Count)]{};
  std::unique_ptr<uint8_t[]> buffer_;
  const pt_services* svc_ = nullptr;
  void* file_ = nullptr;
  bool hints_ = false;
  bool manual_ = false, damaged_ = false, requested_ = false, late_ = false;
  uint32_t length_ = 0, frames_[172]{};
  uint32_t seen_[32]{};
  unsigned count_ = 0, interval_ = 0;
  void release();
  bool damaged() { damaged_ = true; return false; }
  bool readCard(Card, bool preview, bool scenic);
  bool openPack();
  bool fetch(uint32_t offset, void* dst, uint32_t bytes);
  bool begin(Plan&, const Entry&);
  bool fill(Plan&, Card);
  bool wait(Plan, Card);
  bool readIndex();
  bool compactIndex(uint32_t crc);
  const Entry& entry(Card card);
  Block block(Card card, unsigned slot) const;
  Block stream(unsigned id) const;
  Block missing(const Piece&) const;   // the common stream a piece still needs from the card, or an empty block
  bool splice(const Piece&, uint16_t* scratch, bool* oom);
  bool sameArt(const Entry& e) const;
  struct Layer { bool shown; uint32_t* slot; uint32_t id; };   // slot: where to note a preview once it was shown
  Layer layer(Card, const Entry&, bool preview);
  uint32_t* previewSlot(Card, uint32_t id);
  bool add(Plan&, Piece, const Block* twin);   // its same: where a twin of the block is unpacked already
  bool plan(Plan&, const Entry&, Page&& onto);
  bool planMotion(Plan&, const Block&, const uint16_t* moves);
  bool planExtra(Plan&, Card);
  bool unpack(Plan&, unsigned to);
  bool settle(const Page&, const Entry&);
  bool targets(const Page&);
  bool motion(const Page&, const Block&);
};
}  // namespace island
