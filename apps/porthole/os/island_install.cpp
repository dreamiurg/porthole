#include "island_install.h"
#include "sha256.h"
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

Media hashFile(FILE* in, uint8_t* buf, bool (*cancelled)()) {
  sha::Sha256 hash;
  uint32_t left = PACK_BYTES;
  while (left) {
    if (cancelled && cancelled()) return Media::Cancelled;
    size_t n = left < blockBytes ? left : blockBytes;
    if (fread(buf, 1, n, in) != n) return ferror(in) ? Media::Write : Media::Damaged;
    hash.add(buf, n);
    left -= n;
  }
  if (fgetc(in) != EOF) return Media::Damaged;
  if (ferror(in)) return Media::Write;
  uint8_t actual[32];
  hash.end(actual);
  return memcmp(actual, digest, sizeof digest) ? Media::Damaged : Media::Ready;
}

Media verify(const char* path, bool (*cancelled)()) {
  FILE* in = fopen(path, "rb");
  if (!in) return Media::Write;
  auto* buf = static_cast<uint8_t*>(malloc(blockBytes));
  Media result = buf ? hashFile(in, buf, cancelled) : Media::Write;
  free(buf);
  return fclose(in) ? Media::Write : result;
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

Media Install::finish(bool (*cancelled)()) {
  if (!out_) return Media::Write;
  if (written_ != PACK_BYTES) return discard(Media::Damaged);
  Media result = (fflush(out_) || fsync(fileno(out_))) ? writeError() : Media::Ready;
  if (fclose(out_)) result = writeError();
  out_ = nullptr;
  if (result == Media::Ready) result = verify(part_, cancelled);
  if (result == Media::Ready) result = publish(cancelled);
  return discard(result);
}

Media Install::publish(bool (*cancelled)()) {
  Path dest, old;
  // Both names are shorter than the staging path checked by the constructor.
  filename(dest, dir_, "bin");
  filename(old, dir_, "old");
  struct stat info;
  bool replace = !inspect(dest, info);
  if (!replace && errno != ENOENT) return Media::Write;
  if (replace) {
    if (!S_ISREG(info.st_mode)) return Media::Write;
    Media existing = verify(dest, cancelled);
    if (existing != Media::Damaged) return existing;
    if (!inspect(old, info) || errno != ENOENT) return Media::Write;
  }
  if (cancelled && cancelled()) return Media::Cancelled;
  // FAT cannot rename over an existing file. Keep even a damaged copy until publication succeeds.
  if (replace && rename(dest, old)) return Media::Write;
  if (rename(part_, dest)) {
    if (replace) rename(old, dest);
    return Media::Write;
  }
  staged_ = false;
  if (replace) unlink(old);
  return Media::Ready;
}
}  // namespace island
