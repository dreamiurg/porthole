#include "asset_pack.h"
#include <new>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace assets {
namespace {
constexpr size_t blockBytes = 4096;
using Path = char[256];

bool directory(Path& dst, const char* root) {
  if (!root || !*root) return false;
  int n = snprintf(dst, sizeof dst, "%s/porthole", root);
  return n > 0 && size_t(n) < sizeof dst;
}

bool filename(Path& dst, const char* dir, const char* game, const char* id, const char* ext) {
  int n = snprintf(dst, sizeof dst, "%s/%s-%s.%s", dir, game, id, ext);
  return n > 0 && size_t(n) < sizeof dst;
}

int inspect(const char* path, struct stat& info) {
#ifdef HOST_BUILD
  return lstat(path, &info);  // Never follow links when staging or replacing files.
#else
  return stat(path, &info);   // FAT has no links.
#endif
}

Media writeError() {
  return errno == ENOSPC ? Media::Space : Media::Write;
}

}  // namespace

FILE* openBlob(const char* root, const char* game, const char* id) {
  Path dir, path;
  if (!directory(dir, root) || !filename(path, dir, game, id, "bin")) {
    errno = ENAMETOOLONG;
    return nullptr;
  }
  struct stat info;
  if (inspect(path, info)) return nullptr;
  if (!S_ISREG(info.st_mode)) { errno = EINVAL; return nullptr; }
  return fopen(path, "rb");
}

Install::Install(const char* root, const char* game, const Blob& blob) : game_(game), blob_(blob) {
  if (!directory(dir_, root) || !filename(part_, dir_, game, blob.id, "part") ||
      !filename(dest_, dir_, game, blob.id, "bin")) part_[0] = 0;
}

Install::~Install() { discard(Media::Cancelled); }

Media Install::discard(Media result) {
  if (base_) fclose(base_);
  base_ = nullptr;
  if (in_) fclose(in_);
  in_ = nullptr;
  free(buf_);
  buf_ = nullptr;
  if (out_) fclose(out_);
  out_ = nullptr;
  if (staged_) unlink(part_);
  staged_ = false;
  return result;
}

Media Install::begin(uint64_t freeBytes) {
  if (!part_[0] || staged_) return Media::Write;
  struct stat info;
  if (inspect(dir_, info)) {
    if (errno != ENOENT || mkdir(dir_, 0755)) return writeError();
  } else if (!S_ISDIR(info.st_mode)) return Media::Write;

  uint64_t reclaimed = 0;
  if (!inspect(part_, info)) {
    if (!S_ISREG(info.st_mode) || unlink(part_)) return Media::Write;
    reclaimed = info.st_size;
  } else if (errno != ENOENT) return Media::Write;
  if (freeBytes < blob_.bytes && reclaimed < blob_.bytes - freeBytes) return Media::Space;
  out_ = fopen(part_, "wb");
  if (!out_) return writeError();
  staged_ = true;
  written_ = run_ = offset_ = 0;
  return Media::Fetch;
}

Media Install::write(const uint8_t* data, size_t len) {
  if (!out_) return Media::Write;
  if (len > blob_.bytes - written_) return discard(Media::Damaged);
  if (len && fwrite(data, 1, len, out_) != len) return discard(writeError());
  written_ += len;
  return Media::Fetch;
}

Media Install::startCheck() {
  if (!out_) return Media::Write;
  if (written_ != blob_.bytes) return Media::Damaged;
  Media result = (fflush(out_) || fsync(fileno(out_))) ? writeError() : Media::Verify;
  if (fclose(out_)) result = writeError();
  out_ = nullptr;
  if (result != Media::Verify) return result;

  struct stat info;
  cache_ = false;
  cacheBytes_ = 0;
  if (!inspect(dest_, info)) {
    if (!S_ISREG(info.st_mode)) return Media::Write;
    cacheBytes_ = uint64_t(info.st_size) < blob_.bytes ? uint32_t(info.st_size) : blob_.bytes;
  } else if (errno != ENOENT) return Media::Write;
  if (!buf_) buf_ = static_cast<uint8_t*>(malloc(blockBytes));
  in_ = fopen(part_, "rb");
  hash_ = {};
  checked_ = 0;
  return buf_ && in_ ? Media::Verify : Media::Write;
}

Media Install::readBlocks(bool (*cancelled)()) {
  for (int i = 0; i < 32 && checked_ < blob_.bytes; ++i) {
    if (cancelled && cancelled()) return Media::Cancelled;
    const size_t left = blob_.bytes - checked_;
    const size_t n = left < blockBytes ? left : blockBytes;
    if (fread(buf_, 1, n, in_) != n) return ferror(in_) ? Media::Write : Media::Damaged;
    hash_.add(buf_, n);
    checked_ += n;
  }
  if (checked_ < blob_.bytes) return Media::Verify;
  if (fgetc(in_) != EOF) return Media::Damaged;
  if (ferror(in_)) return Media::Write;
  uint8_t actual[32];
  hash_.end(actual);
  return memcmp(actual, blob_.digest, sizeof actual) ? Media::Damaged : Media::Ready;
}

Media Install::check(unsigned& percent, bool (*cancelled)()) {
  if (!in_) {
    percent = 0;
    const Media start = startCheck();
    if (start != Media::Verify) return discard(start);
  }
  Media result = readBlocks(cancelled);
  const uint32_t done = checked_ + (cache_ ? blob_.bytes : 0);
  percent = unsigned(uint64_t(done) * 100 / (blob_.bytes + cacheBytes_));
  if (percent >= 100) percent = 99;  // Only publication completes the check.
  if (result == Media::Verify) return result;
  if (fclose(in_)) result = Media::Write;
  in_ = nullptr;
  if ((!cache_ && result == Media::Ready) || (cache_ && result == Media::Damaged))
    result = publish(cancelled);
  if (result == Media::Verify) return result;
  if (result == Media::Ready) percent = 100;
  return discard(result);
}

Media Install::publish(bool (*cancelled)()) {
  if (cancelled && cancelled()) return Media::Cancelled;
  if (!cache_) {
    struct stat info;
    if (!inspect(dest_, info)) {
      if (!S_ISREG(info.st_mode)) return Media::Write;
      in_ = fopen(dest_, "rb");
      if (!in_) return Media::Write;
      hash_ = {};
      checked_ = 0;
      cache_ = true;
      return Media::Verify;
    }
    if (errno != ENOENT) return Media::Write;
  }
  // FAT cannot replace in place. Only a verified bad cache can be removed.
  // A power cut in the gap leaves the manual pack intact and permits a fresh install.
  if (cache_ && unlink(dest_)) return Media::Write;
  if (rename(part_, dest_)) return Media::Write;
  staged_ = false;
  return Media::Ready;
}

// During repair, verify existing files before deciding what to fetch. Normal
// launches use Reader directly and only pay the game's on-demand checks.
Media Install::existing(Stop stop) {
  if (!part_[0]) return Media::Write;
  if (!in_) {
    struct stat info;
    if (inspect(dest_, info)) return errno == ENOENT ? Media::Damaged : Media::Write;
    if (!S_ISREG(info.st_mode)) return Media::Write;
    if (info.st_size != blob_.bytes) return Media::Damaged;
    in_ = fopen(dest_, "rb");
    buf_ = static_cast<uint8_t*>(malloc(blockBytes));
    if (!in_ || !buf_) return discard(Media::Write);
  }
  Media result = readBlocks(stop);
  return result == Media::Verify ? result : discard(result);
}

// Seed the staging file before opening HTTPS. Slow local copies must not
// leave an active network transfer waiting on a multi-megabyte SD read.
Media Install::openBase(const char* id) {
  Path path;
  if (!filename(path, dir_, game_, id, "bin")) return Media::Write;
  base_ = fopen(path, "rb");
  if (!base_) return Media::Damaged;
  buf_ = static_cast<uint8_t*>(malloc(blockBytes));
  return buf_ ? Media::Ready : Media::Write;
}

Media Install::copy(const Delta& delta, Stop stop) {
  if (!base_) {
    auto result = openBase(delta.base);
    if (result != Media::Ready) return result;
  }
  for (int i = 0; i < 16; ++i) {
    if (run_ == delta.count) break;
    if (stop && stop()) return Media::Cancelled;
    const auto& span = delta.copies[run_];
    if (!offset_ && (fseek(base_, span.source, SEEK_SET) || fseek(out_, span.dest, SEEK_SET)))
      return Media::Write;
    const size_t left = span.bytes - offset_;
    const size_t n = left < blockBytes ? left : blockBytes;
    if (fread(buf_, 1, n, base_) != n) return Media::Damaged;
    Media result = write(buf_, n);
    if (result != Media::Fetch) return result;
    offset_ += n;
    if (offset_ == span.bytes) { ++run_; offset_ = 0; }
  }
  if (run_ < delta.count) return Media::Fetch;
  fclose(base_);
  base_ = nullptr;
  run_ = 0;
  return Media::Ready;
}

Media Install::literals(const Delta& delta, const uint8_t* data, size_t len) {
  while (len) {
    const uint32_t previous = offset_;
    while (run_ < delta.count && offset_ == delta.copies[run_].dest)
      offset_ += delta.copies[run_++].bytes;
    const uint32_t next = run_ < delta.count ? delta.copies[run_].dest : blob_.bytes;
    if (next <= offset_) return Media::Damaged;
    const size_t gap = next - offset_;
    const size_t n = len < gap ? len : gap;
    if ((!previous || previous != offset_) && fseek(out_, offset_, SEEK_SET)) return Media::Write;
    Media result = write(data, n);
    if (result != Media::Fetch) return result;
    offset_ += n;
    data += n;
    len -= n;
  }
  return Media::Fetch;
}

static const Delta* choose(const char* root, const char* game, const Part& part) {
  Path dir, path;
  if (!directory(dir, root)) return nullptr;
  const Delta* best = nullptr;
  for (uint32_t i = 0; i < part.count; ++i) {
    const auto& d = part.deltas[i];
    if (best && best->bytes <= d.bytes) continue;
    struct stat info;
    if (filename(path, dir, game, d.base, "bin") && !inspect(path, info) &&
        S_ISREG(info.st_mode) && info.st_size == d.baseBytes) best = &d;
  }
  return best;
}

Update::Update(const char* root, const Bundle& bundle) : root_(root), bundle_(bundle) {
  for (uint32_t i = 0; i < bundle.count; ++i) total_ += bundle.parts[i].blob.bytes;
  if (!total_) status_.state = Media::Damaged;
}

void Update::progress(uint32_t bytes, unsigned verified) {
  const uint64_t weight = uint64_t(bundle_.parts[index_].blob.bytes) * verified;
  const unsigned pct = unsigned(((done_ * 2 + bytes) * 100 + weight) / (2 * total_));
  if (pct > status_.percent) status_.percent = pct < 100 ? pct : 99;
}

Media Update::advance(Media result) {
  if (result == Media::Ready) {
    done_ += bundle_.parts[index_++].blob.bytes;
    status_.percent = unsigned(done_ * 100 / total_);
    full_ = false;
    checkingCache_ = true;
    if (index_ != bundle_.count) result = Media::Fetch;
  } else if (result == Media::Damaged && delta_) {
    full_ = true; // The local source or its delta failed. Fetch this part once.
    result = Media::Fetch;
  }
  install_.reset();
  request_ = {};
  delta_ = nullptr;
  received_ = 0;
  return status_.state = result;
}

Media Update::start(uint64_t freeBytes, Stop stop) {
  const Part& part = bundle_.parts[index_];
  if (!install_) install_.reset(new (std::nothrow) Install(root_, bundle_.game, part.blob));
  if (!install_) return advance(Media::Write);
  if (checkingCache_) {
    const Media cached = install_->existing(stop);
    if (cached == Media::Verify) {
      progress(install_->checked(), 0);
      return Media::Verify;
    }
    if (cached != Media::Damaged) return advance(cached);
    checkingCache_ = false;
  }
  if (!delta_) {
    const Media result = install_->begin(freeBytes);
    if (result != Media::Fetch) return advance(result);
    if (!full_) delta_ = choose(root_, bundle_.game, part);
  }
  if (delta_) {
    const Media result = install_->copy(*delta_, stop);
    progress(install_->written(), 0);
    if (result == Media::Fetch) return result;
    if (result != Media::Ready) return advance(result);
    if (!delta_->bytes) return Media::Verify;
    request_ = {delta_->id, delta_->bytes};
  } else request_ = {part.blob.id, part.blob.bytes};
  return Media::Fetch;
}

Status Update::poll(uint64_t freeBytes, Stop stop) {
  if (!status_.busy()) return status_;
  if (stop && stop()) advance(Media::Cancelled);
  else if (request_.id) return status_;
  else if (status_.state == Media::Verify && !checkingCache_) {
    unsigned pct = 0;
    const auto result = install_->check(pct, stop);
    progress(install_->written(), pct);
    if (result != Media::Verify) advance(result);
  } else status_.state = start(freeBytes, stop);
  return status_;
}

Media Update::write(const uint8_t* data, size_t len) {
  if (!request_.id || len > request_.bytes - received_) return advance(Media::Damaged);
  const auto result = delta_ ? install_->literals(*delta_, data, len) : install_->write(data, len);
  if (result != Media::Fetch) return advance(result);
  received_ += len;
  progress(install_->written(), 0);
  if (received_ == request_.bytes) {
    request_ = {};
    status_.state = Media::Verify;
  }
  return status_.state;
}

Media Update::unavailable() {
  return advance(delta_ ? Media::Damaged : Media::Wifi);
}
}  // namespace assets
