// Native simulator: a directory stands in for microSD and a local release directory supplies the HTTPS response.
#include "island_card.h"
#ifndef ESP_PLATFORM
#include "island_install.h"
#ifdef __EMSCRIPTEN__
#include "island_stream.h"
#endif
#include <errno.h>
#include <memory>
#include <stdlib.h>
#include <sys/stat.h>

namespace island {
namespace {
PackStatus status;
std::unique_ptr<assets::Update> install;
FILE* source = nullptr;
uint32_t remaining = 0;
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
  install.reset(new assets::Update(root(), bundle));
  status = install->status();
}

// Accept a directory of release assets or slice the local development build.
bool openSource(assets::Request request) {
  const char* path = getenv("PORTHOLE_ISLAND_SOURCE");
  struct stat info;
  if (!path || stat(path, &info)) return false;
  remaining = request.bytes;
  if (S_ISDIR(info.st_mode)) {
    char file[512];
    int n = snprintf(file, sizeof file, "%s/%s.bin", path, request.id);
    if (n <= 0 || size_t(n) >= sizeof file) return false;
    source = fopen(file, "rb");
    return source && !fstat(fileno(source), &info) && info.st_size == remaining;
  }
  if (info.st_size != PACK_BYTES) return false;
  long offset = 0;
  for (const auto& part : parts) {
    if (request.id == part.blob.id) {
      source = fopen(path, "rb");
      return source && !fseek(source, offset, SEEK_SET);
    }
    offset += part.blob.bytes;
  }
  return false;
}

void pollPack() {
  if (!install) return;
  status = install->poll(UINT64_MAX);
  if (!status.busy()) return finish(status.state);
  const auto request = install->request();
  if (!request.id) return;
  if (!source && !openSource(request)) {
    if (source) fclose(source);
    source = nullptr;
    if (install->unavailable() == Media::Wifi) finish(Media::Wifi);
    return;
  }
  uint8_t buf[4096];
  for (int i = 0; i < 16 && remaining; ++i) {
    size_t n = remaining < sizeof buf ? remaining : sizeof buf;
    if (fread(buf, 1, n, source) != n) return finish(Media::Wifi);
    install->write(buf, n);
    status = install->status();
    if (!status.busy()) return finish(status.state);
    remaining -= n;
  }
  if (!remaining) {
    fclose(source);
    source = nullptr;
  }
}

assets::Reader* openPack(bool& manual) {
  if (status.busy()) return nullptr;
  status = {};
  if (const char* sd = root()) {
    struct stat info;
    if (stat(sd, &info) || !S_ISDIR(info.st_mode)) return nullptr;
    auto* pack = openCard(sd, manual);
    status.state = pack || errno == ENOENT ? Media::Damaged : Media::Write;
    return pack;
  }
  manual = true;
#ifdef __EMSCRIPTEN__
  static assets::Reader none;   // the service reads the stream instead
  if (web::on()) { status.state = Media::Damaged; return &none; }
#endif
  const char* path = getenv("PORTHOLE_ISLAND_PACK");
  static assets::Reader reader;
  return reader.open(fopen(path ? path : "build/host/island.bin", "rb")) ? &reader : nullptr;
}
void closePack(assets::Reader* pack) { if (pack) pack->close(); }
}  // namespace island
#endif
