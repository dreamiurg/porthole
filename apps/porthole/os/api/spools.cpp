#include "spools.h"
#include <stdio.h>

namespace spool {
// The tag's "2022_10_15_09_36" as "2022-10-15T09:36"; anything else as it is.
void madeText(const char (&made)[16], char out[32]) {
  char m[17] = {};
  memcpy(m, made, sizeof made);
  int y, mo, d, h, mi;
  if (sscanf(m, "%4d_%2d_%2d_%2d_%2d", &y, &mo, &d, &h, &mi) == 5) snprintf(out, 32, "%04d-%02d-%02dT%02d:%02d", y, mo, d, h, mi);
  else memcpy(out, m, 17);
}

void hex(const uint8_t* p, int n, char* out) {
  static const char D[] = "0123456789ABCDEF";
  for (int i = 0; i < n; i++) { out[2 * i] = D[p[i] >> 4]; out[2 * i + 1] = D[p[i] & 15]; }
  out[2 * n] = 0;
}
}  // namespace spool
