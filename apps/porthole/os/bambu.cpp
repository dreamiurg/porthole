#include "bambu.h"
#include <string.h>

namespace bambu {
namespace {
constexpr uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
    0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
    0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
inline uint32_t ror(uint32_t x, int n) { return x >> n | x << (32 - n); }

struct Sha {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  uint8_t buf[64];
  size_t len = 0;   // bytes taken so far
  void block(const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
      const uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3;
      const uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10;
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t v[8];
    memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
      const uint32_t t1 = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
      const uint32_t t2 = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
      memmove(v + 1, v, 7 * sizeof *v);
      v[4] += t1;
      v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
  }
  void add(const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; i++) {
      buf[len++ % 64] = p[i];
      if (len % 64 == 0) block(buf);
    }
  }
  void end(uint8_t out[32]) {
    const uint64_t bits = (uint64_t)len * 8;
    const uint8_t one = 0x80, zero = 0;
    add(&one, 1);
    while (len % 64 != 56) add(&zero, 1);
    for (int i = 7; i >= 0; i--) { const uint8_t b = (uint8_t)(bits >> (8 * i)); add(&b, 1); }
    for (int i = 0; i < 32; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
  }
};

// The tag's text, cut at the first NUL; anything outside printable ASCII becomes '?', so it is safe in JSON, CSV and
// the screen's font.
void text(const uint8_t* p, size_t n, char* out) {
  size_t i = 0;
  for (; i < n && p[i]; i++) out[i] = p[i] >= 32 && p[i] < 127 && p[i] != '"' && p[i] != ',' && p[i] != '\\' ? (char)p[i] : '?';
  out[i] = 0;
}
uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }
float f32(const uint8_t* p) {
  const uint32_t u = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
  float f;
  memcpy(&f, &u, sizeof f);
  return f;
}
}  // namespace

void sha256(const uint8_t* data, size_t n, uint8_t out[32]) {
  Sha s;
  s.add(data, n);
  s.end(out);
}

void hmac(const uint8_t* key, size_t keyLen, const uint8_t* data, size_t n, uint8_t out[32]) {
  uint8_t k[64] = {}, pad[64], inner[32];
  if (keyLen > 64) sha256(key, keyLen, k);
  else memcpy(k, key, keyLen);
  Sha a, b;
  for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x36;
  a.add(pad, 64);
  a.add(data, n);
  a.end(inner);
  for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x5c;
  b.add(pad, 64);
  b.add(inner, 32);
  b.end(out);
}

bool hkdf(const uint8_t* salt, size_t saltLen, const uint8_t* ikm, size_t ikmLen, const uint8_t* info, size_t infoLen,
          uint8_t* out, size_t outLen) {
  if (outLen > 255 * 32 || infoLen > 64) return false;
  uint8_t prk[32], t[32 + 64 + 1], block[32];
  hmac(salt, saltLen, ikm, ikmLen, prk);
  size_t prev = 0;
  for (uint8_t i = 1; outLen; i++) {
    // T(i) = HMAC(PRK, T(i-1) | info | i); T(i-1) is already at the front of t
    memcpy(t + prev, info, infoLen);
    t[prev + infoLen] = i;
    hmac(prk, 32, t, prev + infoLen + 1, block);
    const size_t n = outLen < 32 ? outLen : 32;
    memcpy(out, block, n);
    out += n;
    outLen -= n;
    memcpy(t, block, 32);
    prev = 32;
  }
  return true;
}

void keys(const uint8_t* uid, int uidLen, const uint8_t salt[SALT], uint8_t out[SECTORS][KEY]) {
  static const uint8_t INFO[] = {'R', 'F', 'I', 'D', '-', 'A', 0};
  hkdf(salt, SALT, uid, (size_t)uidLen, INFO, sizeof INFO, &out[0][0], SECTORS * KEY);
}

bool decode(const uint8_t b[NBLOCKS][16], Info& o) {
  o = Info{};
  const uint8_t *b1 = b[0], *b2 = b[1], *b4 = b[2], *b5 = b[3], *b6 = b[4], *b9 = b[5], *b12 = b[6], *b16 = b[7];
  text(b1, 8, o.variantId);
  text(b1 + 8, 8, o.materialId);
  text(b2, 16, o.material);
  text(b4, 16, o.type);
  text(b12, 16, o.made);
  memcpy(o.rgba, b5, 4);
  o.weight = u16(b5 + 4);
  const float d = f32(b5 + 8);
  o.diameter = d > 0 && d < 10 ? (uint16_t)(d * 100 + 0.5f) : 0;   // NaN and junk read as unknown
  o.bed = u16(b6 + 6);
  o.nozzleMax = u16(b6 + 8);
  o.nozzleMin = u16(b6 + 10);
  memcpy(o.tray, b9, 16);
  o.colors = 1;
  if (u16(b16) == 2 && u16(b16 + 2) >= 2) {   // format 2: colour info; the second colour is stored ABGR
    o.colors = (uint8_t)(u16(b16 + 2) > 4 ? 4 : u16(b16 + 2));
    for (int i = 0; i < 4; i++) o.rgba2[i] = b16[7 - i];
  }
  bool tray = false;
  for (uint8_t x : o.tray) tray |= x != 0;
  return o.material[0] || tray;
}

}  // namespace bambu
