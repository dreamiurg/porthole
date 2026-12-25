#include "island_stream.h"
#include <algorithm>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include "island_install.h"
#include <stdio.h>
#include <stdlib.h>
#endif

namespace island {
void Stream::open(uint32_t bytes, Get get) {
  bytes_ = bytes;
  get_ = get;
  pieces_.clear();
  pieces_.resize((bytes + PIECE - 1) / PIECE);
  last_ = pieces_.size();   // nothing is ahead of a page that never came
}

uint32_t Stream::length(uint32_t piece) const { return std::min(PIECE, bytes_ - piece * PIECE); }

int32_t Stream::read(uint32_t offset, void* dst, uint32_t bytes) {
  if (!bytes || offset > bytes_ || bytes > bytes_ - offset) return 0;
  const uint32_t first = offset / PIECE, last = (offset + bytes - 1) / PIECE;
  bool here = true;
  for (uint32_t i = first; i <= last; ++i) {
    if (pieces_[i].data) continue;
    here = false;
    wanted_.push_back(i);
  }
  if (!here) return -1;
  last_ = read_ ? std::max(last_, last) : last;
  read_ = true;
  auto* out = static_cast<uint8_t*>(dst);
  while (bytes) {
    const uint32_t at = offset % PIECE, n = std::min(bytes, PIECE - at);
    memcpy(out, pieces_[offset / PIECE].data.get() + at, n);
    out += n;
    offset += n;
    bytes -= n;
  }
  return 1;
}

void Stream::ask(uint32_t i) {
  auto& piece = pieces_[i];
  if (piece.data || piece.asked) return;
  piece.asked = true;
  ++active_;
  get_(i);
}

// A page asks for its touch map after its picture, top to bottom, and the text and buttons are near the bottom. So the
// latest wishes go first, two at a time and nothing beside them: on a slow line they are here long before the rest.
void Stream::pump() {
  unsigned waiting = 0;
  uint32_t first = 0;
  for (size_t i = wanted_.size(); i && waiting < 2; --i) {
    const uint32_t piece = wanted_[i - 1];
    if (waiting && piece == first) continue;
    ask(first = piece);
    ++waiting;
  }
  const uint32_t end = std::min<uint32_t>(last_ + AHEAD, pieces_.size());
  for (uint32_t i = last_; !waiting && i < end && active_ < AT_ONCE; ++i) ask(i);
  wanted_.clear();
  read_ = false;
}

uint8_t* Stream::arrive(uint32_t i, uint32_t bytes) {
  if (i >= pieces_.size() || !pieces_[i].asked || bytes != length(i)) return nullptr;
  pieces_[i].asked = false;
  --active_;
  pieces_[i].data.reset(new uint8_t[bytes]);
  return pieces_[i].data.get();
}

void Stream::lost(uint32_t i) {
  if (i >= pieces_.size() || !pieces_[i].asked) return;
  pieces_[i].asked = false;
  --active_;
}

#ifdef __EMSCRIPTEN__
extern "C" void island_fetch(const char* path, uint32_t piece);   // the page's own fetch, in host/sim.cpp
namespace web {
namespace {
Stream stream;

const char* folder() { return getenv("PORTHOLE_ISLAND_ART"); }

void get(uint32_t piece) {
  char path[256];
  const int n = snprintf(path, sizeof path, "%s/%s/%u.bin", folder(), PACK_ID, unsigned(piece));
  if (n > 0 && size_t(n) < sizeof path) island_fetch(path, piece);
}
}  // namespace

bool on() { return folder() != nullptr; }
int32_t size() {
  if (!stream.size()) stream.open(PACK_BYTES, get);
  return int32_t(stream.size());
}
int32_t read(uint32_t offset, void* dst, uint32_t bytes) { return stream.read(offset, dst, bytes); }
void pump() { stream.pump(); }
extern "C" __attribute__((used)) uint8_t* island_arrive(uint32_t piece, uint32_t bytes) { return stream.arrive(piece, bytes); }
extern "C" __attribute__((used)) void island_lost(uint32_t piece) { stream.lost(piece); }
}  // namespace web
#endif
}  // namespace island
