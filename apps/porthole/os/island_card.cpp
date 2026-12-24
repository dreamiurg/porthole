// Native simulator: a directory stands in for microSD and a local file supplies the HTTPS response.
#include "island_card.h"
#ifndef ESP_PLATFORM
#include "island_install.h"
#include <errno.h>
#include <memory>
#include <stdlib.h>
#include <sys/stat.h>

namespace island {
namespace {
PackStatus status;
std::unique_ptr<Install> install;
FILE* source = nullptr;
uint32_t received = 0;
const char* root() { return getenv("PORTHOLE_ISLAND_SD"); }

void finish(Media state) {
  if (source) fclose(source);
  source = nullptr;
  install.reset();
  status.state = state;
}
}  // namespace

uint32_t runId() { static uint32_t run; return ++run; }
PackStatus packStatus() { return status; }
bool cancelPack() { finish(Media::Cancelled); return true; }

void repairPack() {
  if (!root() || status.busy()) return;
  install.reset(new Install(root()));
  received = 0;
  status = {install->begin(UINT64_MAX), 0};
  if (!status.busy()) finish(status.state);
}

void pollPack() {
  if (!install) return;
  if (status.state == Media::Verify) {
    Media result = install->check(status.percent);
    if (result != Media::Verify) finish(result);
    return;
  }
  if (!source) {
    const char* path = getenv("PORTHOLE_ISLAND_SOURCE");
    if (!path || !(source = fopen(path, "rb"))) return finish(Media::Wifi);
  }
  uint8_t buf[4096];
  for (int i = 0; i < 16; ++i) {
    size_t n = fread(buf, 1, sizeof buf, source);
    if (!n) {
      if (ferror(source) || received != PACK_BYTES) return finish(Media::Wifi);
      status = {Media::Verify, 0};
      return;
    }
    Media result = install->write(buf, n);
    if (result != Media::Fetch) return finish(result);
    received += n;
    status.percent = 100 * received / PACK_BYTES;
  }
}

FILE* openPack(bool& manual) {
  if (status.busy()) return nullptr;
  status = {};
#ifdef __EMSCRIPTEN__
  return nullptr;
#else
  if (const char* sd = root()) {
    struct stat info;
    if (stat(sd, &info) || !S_ISDIR(info.st_mode)) return nullptr;
    FILE* pack = cachedPack(sd, &manual);
    status.state = pack || errno == ENOENT ? Media::Damaged : Media::Write;
    return pack;
  }
  manual = true;
  const char* path = getenv("PORTHOLE_ISLAND_PACK");
  return fopen(path ? path : "build/host/island.bin", "rb");
#endif
}
void closePack(FILE* pack) { if (pack) fclose(pack); }
}  // namespace island
#endif
