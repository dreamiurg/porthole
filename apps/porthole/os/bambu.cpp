#include "bambu.h"
#include <string.h>
#include "sha256.h"

namespace bambu {
namespace {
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
  sha::Sha256 s;
  s.add(data, n);
  s.end(out);
}

void hmac(const uint8_t* key, size_t keyLen, const uint8_t* data, size_t n, uint8_t out[32]) {
  uint8_t k[64] = {}, pad[64], inner[32];
  if (keyLen > 64) sha256(key, keyLen, k);
  else if (keyLen) memcpy(k, key, keyLen);
  sha::Sha256 a, b;
  for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x36;
  a.add(pad, 64);
  a.add(data, n);
  a.end(inner);
  for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x5c;
  b.add(pad, 64);
  b.add(inner, 32);
  b.end(out);
}

bool hkdf(Bytes salt, Bytes ikm, Bytes info, uint8_t* out, size_t outLen) {
  const size_t infoLen = info.n;
  if (outLen > 255 * 32 || infoLen > 64) return false;
  uint8_t prk[32], t[32 + 64 + 1], block[32];
  hmac(salt.p, salt.n, ikm.p, ikm.n, prk);
  size_t prev = 0;
  for (uint8_t i = 1; outLen; i++) {
    // T(i) = HMAC(PRK, T(i-1) | info | i); T(i-1) is already at the front of t
    if (infoLen) memcpy(t + prev, info.p, infoLen);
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
  hkdf({salt, SALT}, {uid, (size_t)uidLen}, {INFO, sizeof INFO}, &out[0][0], SECTORS * KEY);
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
