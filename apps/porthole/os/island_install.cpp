#include "island_install.h"
#include <errno.h>

namespace island {
// Prefer independently verified parts. Keep the previous combined download and
// the manually installed file usable offline, including after a failed repair.
assets::Reader* openCard(const char* root, bool& manual) {
  static assets::Reader reader;
  if (!manual) {
    if (reader.open(root, bundle)) return &reader;
    if (errno != ENOENT && errno != EINVAL) return nullptr;
    if (FILE* old = assets::openBlob(root, bundle.game, PACK_ID))
      return reader.open(old) ? &reader : nullptr;
    if (errno != ENOENT) return nullptr;
    manual = true;
  }
  char path[256];
  const int n = snprintf(path, sizeof path, "%s/porthole/island.bin", root);
  if (n < 0 || size_t(n) >= sizeof path) { errno = ENAMETOOLONG; return nullptr; }
  FILE* file = fopen(path, "rb");
  return file && reader.open(file) ? &reader : nullptr;
}
}  // namespace island
