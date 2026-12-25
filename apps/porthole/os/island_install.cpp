#include "island_install.h"
#include <errno.h>

namespace island {
static bool openEdition(assets::Reader& reader, const char* root, const assets::Bundle& art, const char* id) {
  if (reader.open(root, art)) return true;
  if (errno != ENOENT && errno != EINVAL) return false;
  FILE* combined = assets::openBlob(root, art.game, id);
  return combined && reader.open(combined);
}

// Prefer independently verified parts. Keep the previous combined download and
// the manually installed file usable offline, including after a failed repair.
assets::Reader* openCard(const char* root, bool& manual) {
  static assets::Reader reader;
  const bool retry = manual;
  if (!manual) {
    if (openEdition(reader, root, bundle, PACK_ID)) return &reader;
    if (errno != ENOENT) return nullptr;
    if (prior.count && openEdition(reader, root, prior, PRIOR_ID)) return &reader;
    if (errno != ENOENT) return nullptr;
    manual = true;
  }
  char path[256];
  const int n = snprintf(path, sizeof path, "%s/porthole/island.bin", root);
  if (n < 0 || size_t(n) >= sizeof path) { errno = ENAMETOOLONG; return nullptr; }
  FILE* file = fopen(path, "rb");
  if (file) return reader.open(file) ? &reader : nullptr;
  // The first edition may have passed its size check but failed during decode.
  if (retry && errno == ENOENT && prior.count && openEdition(reader, root, prior, PRIOR_ID)) return &reader;
  return nullptr;
}
}  // namespace island
