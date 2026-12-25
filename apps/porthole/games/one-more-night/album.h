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
  bool load(Card card, bool preview = true);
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
  const uint16_t* base() const { return image_.get(); }
  const uint16_t* extra() const { return extra_.get(); }
 private:
  static constexpr unsigned MAX_BLOCK = 96 * 1024;
  struct Block { uint32_t offset, size, words, common; };
  struct Entry { Block image[10], targets, extra[10], animation; Card card; };
  // Only the displayed page and the prediction need expanded descriptors.
  Entry pages_[2];
  std::unique_ptr<uint8_t[]> index_;
  uint32_t streams_ = 0;
  struct Mask { uint16_t id; uint8_t bits[180]; };
  Mask masks_[10]{};
  using Pixels = std::unique_ptr<uint16_t[]>;
  Pixels image_, targets_, extra_, animation_;
  struct Layer { Pixels pixels; unsigned rows = 0; };
  struct Ahead {
    const Entry* page = nullptr;
    Layer base, preview;
    bool extra = false, finished = false;
    uint32_t targets = 0, motion = 0;
  };
  Ahead ahead_;
  const Entry* current_ = nullptr;
  uint16_t area_[int(Command::Count)]{};
  std::unique_ptr<uint8_t[]> buffer_;
  const pt_services* svc_ = nullptr;
  void* file_ = nullptr;
  bool hints_ = false;
  bool manual_ = false, damaged_ = false, requested_ = false;
  bool late_ = false, streamed_ = false;   // streamed_: a read has been late, so check for a block before unpacking it
  Card filling_ = Card::Count;             // the late page, and which of its parts are in: a bit each
  uint16_t filled_ = 0;                    // ten rows, then the touch map
  static constexpr uint16_t TAPS = 1 << 10;
  uint32_t length_ = 0, frames_[172]{};
  uint32_t seen_[32]{};
  unsigned count_ = 0, interval_ = 0;
  void release();
  bool damaged() { damaged_ = true; return false; }
  bool readCard(Card, bool preview);
  bool fetch(uint32_t offset, void* dst, uint32_t bytes);
  bool here(const Block&);
  bool here(const Block* blocks, const Block* shared);
  bool fillRow(const Block* blocks, uint16_t* pixels, const Block* shared, unsigned row);
  bool extras(Card card, const Entry& e, bool first);
  bool readIndex();
  bool compactIndex(uint32_t crc);
  const Entry& entry(Card card);
  Block block(Card card, unsigned slot) const;
  bool sharedStrip(Block block, uint16_t* dst, Mask& mask, bool reuse);
  bool decode(const Block&, uint16_t*, int w, int h, const uint8_t* packed = nullptr);
  bool sameArt(const Entry& e) const;
  void prefetchControls();
  bool prefetchRows(Layer& layer, bool extra);
  bool needsArt(Card card, const Entry& e, bool first) const;
  bool layers(Card, const Entry&, bool preview);
  uint32_t* previewSlot(Card, uint32_t id);
  bool strip(const Block* blocks, uint16_t* dst, const Block* shared, const uint16_t* source, unsigned row);
  bool picture(const Block* blocks, Pixels& dst, Layer& ready, const Block* shared);
  bool targets(const Block& block);
  bool motion(const Block&);
};
}  // namespace island
