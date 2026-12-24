#include "island_install.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace island {
namespace {
constexpr size_t blockBytes = 4096;
constexpr uint8_t digest[32] = {
    0xf4,0x0a,0x9b,0xbc,0x6a,0x3d,0x56,0x94,0xd0,0x66,0xbb,0xf1,0x52,0x92,0x84,0x60,
    0xfa,0xc5,0xe5,0x1f,0x36,0xe9,0x75,0xb3,0x3c,0x84,0xf8,0x59,0x2c,0xfc,0xd7,0x60};
using Path = char[256];

bool directory(Path& dst, const char* root) {
  if (!root || !*root) return false;
  int n = snprintf(dst, sizeof dst, "%s/porthole", root);
  return n > 0 && size_t(n) < sizeof dst;
}

bool filename(Path& dst, const char* dir, const char* ext) {
  int n = snprintf(dst, sizeof dst, "%s/island-%s.%s", dir, PACK_ID, ext);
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

FILE* cachedPack(const char* root, bool* manual) {
  Path dir, path;
  if (!directory(dir, root) || !filename(path, dir, "bin")) {
    errno = ENAMETOOLONG;
    return nullptr;
  }
  if (!manual || !*manual) {
    if (FILE* in = fopen(path, "rb")) return in;
    if (errno != ENOENT) return nullptr;  // Only absence, never a card error, can start a download.
  }
  if (manual) *manual = true;
  // Never write the manually copied pack, even on a failed install.
  int n = snprintf(path, sizeof path, "%s/island.bin", dir);
  return n > 0 && size_t(n) < sizeof path ? fopen(path, "rb") : nullptr;
}

Install::Install(const char* root) {
  if (!directory(dir_, root) || !filename(part_, dir_, "part")) part_[0] = 0;
}

Install::~Install() { discard(Media::Cancelled); }

Media Install::discard(Media result) {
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
  if (freeBytes < PACK_BYTES && reclaimed < PACK_BYTES - freeBytes) return Media::Space;
  out_ = fopen(part_, "wb");
  if (!out_) return writeError();
  staged_ = true;
  written_ = 0;
  return Media::Fetch;
}

Media Install::write(const uint8_t* data, size_t len) {
  if (!out_) return Media::Write;
  if (len > PACK_BYTES - written_) return discard(Media::Damaged);
  if (len && fwrite(data, 1, len, out_) != len) return discard(writeError());
  written_ += len;
  return Media::Fetch;
}

Media Install::startCheck() {
  if (!out_) return Media::Write;
  if (written_ != PACK_BYTES) return Media::Damaged;
  Media result = (fflush(out_) || fsync(fileno(out_))) ? writeError() : Media::Verify;
  if (fclose(out_)) result = writeError();
  out_ = nullptr;
  if (result != Media::Verify) return result;

  Path dest;
  filename(dest, dir_, "bin");
  struct stat info;
  cache_ = false;
  cacheBytes_ = 0;
  if (!inspect(dest, info)) {
    if (!S_ISREG(info.st_mode)) return Media::Write;
    cacheBytes_ = uint64_t(info.st_size) < PACK_BYTES ? uint32_t(info.st_size) : PACK_BYTES;
  } else if (errno != ENOENT) return Media::Write;
  buf_ = static_cast<uint8_t*>(malloc(blockBytes));
  in_ = fopen(part_, "rb");
  hash_ = {};
  checked_ = 0;
  return buf_ && in_ ? Media::Verify : Media::Write;
}

Media Install::readBlocks(bool (*cancelled)()) {
  for (int i = 0; i < 32 && checked_ < PACK_BYTES; ++i) {
    if (cancelled && cancelled()) return Media::Cancelled;
    const size_t left = PACK_BYTES - checked_;
    const size_t n = left < blockBytes ? left : blockBytes;
    if (fread(buf_, 1, n, in_) != n) return ferror(in_) ? Media::Write : Media::Damaged;
    hash_.add(buf_, n);
    checked_ += n;
  }
  if (checked_ < PACK_BYTES) return Media::Verify;
  if (fgetc(in_) != EOF) return Media::Damaged;
  if (ferror(in_)) return Media::Write;
  uint8_t actual[32];
  hash_.end(actual);
  return memcmp(actual, digest, sizeof digest) ? Media::Damaged : Media::Ready;
}

Media Install::check(unsigned& percent, bool (*cancelled)()) {
  if (!in_) {
    percent = 0;
    const Media start = startCheck();
    if (start != Media::Verify) return discard(start);
  }
  Media result = readBlocks(cancelled);
  const uint32_t done = checked_ + (cache_ ? PACK_BYTES : 0);
  percent = unsigned(uint64_t(done) * 100 / (PACK_BYTES + cacheBytes_));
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
  Path dest;
  filename(dest, dir_, "bin");
  if (cancelled && cancelled()) return Media::Cancelled;
  if (!cache_) {
    struct stat info;
    if (!inspect(dest, info)) {
      if (!S_ISREG(info.st_mode)) return Media::Write;
      in_ = fopen(dest, "rb");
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
  if (cache_ && unlink(dest)) return Media::Write;
  if (rename(part_, dest)) return Media::Write;
  staged_ = false;
  return Media::Ready;
}
}  // namespace island
