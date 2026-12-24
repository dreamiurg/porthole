// Maths for per-pixel and per-body loops on a board with no divide or square root in hardware.
#pragma once
#include <stdint.h>

namespace fastmath {
// Always inlined: the board builds -Os, which would make each a call, once a pixel, from a file that is -O2.
// 1 / sqrt(x) for x > 0 with no library call: the board's sqrtf and divide are each a ~100-cycle call, too slow per
// body, grain or cell. The classic bit trick and two Newton steps: within 5e-6 of the true value. At 0 it is finite,
// so v2 * invSqrt(v2) (a length) is 0 there too.
[[gnu::always_inline]] inline float invSqrt(float x) {
  union { float f; uint32_t i; } u = {x};   // GCC and clang define reading the other member; the board's memcpy is a call
  u.i = 0x5f3759df - (u.i >> 1);
  float y = u.f;
  y *= 1.5f - 0.5f * x * y * y;
  return y * (1.5f - 0.5f * x * y * y);
}
// sqrt(x), 0 at 0 and below.
[[gnu::always_inline]] inline float root(float x) { return x > 1e-6f ? x * invSqrt(x) : 0; }
}  // namespace fastmath
