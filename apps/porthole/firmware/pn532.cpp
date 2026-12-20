// PN532 over I2C (NXP UM0701-02, sections 6.2.4 and 7): a request is a frame written to 0x24; the chip ACKs it, then
// answers when done. Every read from it starts with a status byte, bit 0 set once something is ready, so a request is
// collected by reading on later calls until it is. One request is in flight at a time.
#include "pn532.h"
#include <Arduino.h>
#include <Wire.h>
#include <string.h>

namespace pn532 {
namespace {
const uint8_t ADDR = 0x24;
const uint8_t TFI_HOST = 0xD4, TFI_CHIP = 0xD5;
const uint8_t GET_FIRMWARE = 0x02, SAM_CONFIG = 0x14, RF_CONFIG = 0x32, IN_DATA = 0x40, IN_LIST = 0x4A;
const uint8_t MIFARE_AUTH_A = 0x60, MIFARE_READ = 0x30;
const uint8_t FIELD_OFF[] = {RF_CONFIG, 0x01, 0x00};
const uint32_t ANSWER_MS = 250;   // a request not answered by then failed (the tag left, or the chip is gone)

enum Wait : uint8_t { W_NONE, W_ACK, W_ANSWER };
enum Op : uint8_t { OP_NONE, OP_FIND, OP_AUTH, OP_READ };
Wait g_wait = W_NONE;
Op g_op = OP_NONE;
uint8_t g_cmd = 0;
uint32_t g_sent = 0;
uint8_t g_ans[40];   // the answer's data, after D5 and the command code
int g_ansLen = 0;
uint8_t g_uid[7], g_uidLen = 0;
int g_sector = -1;   // the sector authenticated since the last find()

bool send(const uint8_t* body, int n) {   // body: the command code and its parameters
  uint8_t f[32];
  int k = 0;
  f[k++] = 0x00; f[k++] = 0x00; f[k++] = 0xFF;
  f[k++] = (uint8_t)(n + 1); f[k++] = (uint8_t)(-(n + 1));
  f[k++] = TFI_HOST;
  uint8_t sum = TFI_HOST;
  for (int i = 0; i < n; i++) { f[k++] = body[i]; sum += body[i]; }
  f[k++] = (uint8_t)(-sum);
  f[k++] = 0x00;
  Wire.beginTransmission(ADDR);
  Wire.write(f, (size_t)k);
  if (Wire.endTransmission(true) != 0) { g_wait = W_NONE; return false; }
  g_wait = W_ACK;
  g_cmd = body[0];
  g_sent = millis();
  return true;
}

// An answer frame (after the status byte): 00 00 FF LEN LCS D5 CMD+1 data DCS 00, at most max bytes. Into g_ans.
spool::Poll parseAnswer(const uint8_t* f, int max) {
  const int len = f[3];
  if (f[0] || f[1] || f[2] != 0xFF || (uint8_t)(f[3] + f[4]) || len < 2 || len + 7 > max) return spool::P_FAIL;
  if (f[5] != TFI_CHIP || f[6] != g_cmd + 1) return spool::P_FAIL;
  uint8_t sum = 0;
  for (int i = 0; i <= len; i++) sum += f[5 + i];   // data and its checksum
  if (sum) return spool::P_FAIL;
  g_ansLen = len - 2;
  memcpy(g_ans, f + 7, (size_t)g_ansLen);
  return spool::P_DONE;
}

// One read: P_BUSY until the ACK and then the answer are in; P_DONE with g_ans; P_FAIL on a bad frame or a timeout.
spool::Poll collect() {
  if (g_wait == W_NONE) return spool::P_FAIL;
  if (millis() - g_sent > ANSWER_MS) { g_wait = W_NONE; return spool::P_FAIL; }
  // The status byte alone first: not ready is the common case, and every read starts again with it.
  if (Wire.requestFrom((int)ADDR, 1) != 1 || !(Wire.read() & 1)) return spool::P_BUSY;
  uint8_t b[48];
  const int want = g_wait == W_ACK ? 7 : (int)sizeof b;
  if (Wire.requestFrom((int)ADDR, want) != (size_t)want) return spool::P_BUSY;
  for (int i = 0; i < want; i++) b[i] = (uint8_t)Wire.read();
  if (!(b[0] & 1)) return spool::P_BUSY;
  if (g_wait == W_ANSWER) { g_wait = W_NONE; return parseAnswer(b + 1, want - 1); }
  static const uint8_t ACK[] = {0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00};
  if (memcmp(b + 1, ACK, sizeof ACK)) { g_wait = W_NONE; return spool::P_FAIL; }
  g_wait = W_ANSWER;
  return spool::P_BUSY;
}

// A request start to finish, waiting: the boot probe and the field going off only.
bool call(const uint8_t* body, int n, uint32_t ms) {
  if (!send(body, n)) return false;
  for (uint32_t t0 = millis(); millis() - t0 < ms; delay(2)) {
    const spool::Poll p = collect();
    if (p != spool::P_BUSY) return p == spool::P_DONE;
  }
  g_wait = W_NONE;
  return false;
}

// Starts op with this request, or collects it. P_FAIL: it could not be sent or was not answered.
spool::Poll step(Op op, const uint8_t* body, int n) {
  if (g_op != op || g_wait == W_NONE) {
    g_op = op;
    return send(body, n) ? spool::P_BUSY : spool::P_FAIL;
  }
  const spool::Poll p = collect();
  if (p != spool::P_BUSY) g_op = OP_NONE;
  return p;
}
}  // namespace

bool probe() {
  static const uint8_t FIRMWARE[] = {GET_FIRMWARE};
  bool found = false;
  for (int i = 0; i < 3 && !found; i++) {   // the first transfer may only wake it
    found = call(FIRMWARE, sizeof FIRMWARE, 40) && g_ansLen >= 4 && g_ans[0] == 0x32;
    if (!found) delay(10);
  }
  if (!found) return false;
  static const uint8_t SAM[] = {SAM_CONFIG, 0x01, 0x14, 0x00};               // normal mode, no IRQ line
  static const uint8_t RETRIES[] = {RF_CONFIG, 0x05, 0xFF, 0x01, 0x02};     // an empty field answers at once
  return call(SAM, sizeof SAM, 40) && call(RETRIES, sizeof RETRIES, 40) && call(FIELD_OFF, sizeof FIELD_OFF, 40);
}

spool::Poll Reader::find(spool::Tag& t) {
  static const uint8_t LIST[] = {IN_LIST, 0x01, 0x00};   // one target, 106 kbps type A (MIFARE)
  const spool::Poll p = step(OP_FIND, LIST, sizeof LIST);
  if (p == spool::P_BUSY) return p;
  g_sector = -1;
  // NbTg, Tg, SENS_RES (2), SEL_RES (the SAK), the UID's length and the UID
  if (p != spool::P_DONE || g_ansLen < 6 || g_ans[0] != 1 || g_ans[5] > 7 || 6 + g_ans[5] > g_ansLen) return spool::P_NONE;
  g_uidLen = g_ans[5];
  memcpy(g_uid, g_ans + 6, g_uidLen);
  memset(&t, 0, sizeof t);
  memcpy(t.uid, g_uid, g_uidLen);
  t.uidLen = g_uidLen;
  t.sak = g_ans[4];
  return spool::P_DONE;
}

spool::Poll Reader::read(uint8_t block, const uint8_t key[bambu::KEY], uint8_t out[16]) {
  if (block / 4 != g_sector) {   // key A first; the MIFARE auth takes the UID's last four bytes
    uint8_t auth[3 + 1 + bambu::KEY + 4] = {IN_DATA, 0x01, MIFARE_AUTH_A, block};
    memcpy(auth + 4, key, bambu::KEY);
    memcpy(auth + 4 + bambu::KEY, g_uid + (g_uidLen > 4 ? g_uidLen - 4 : 0), 4);
    const spool::Poll p = step(OP_AUTH, auth, sizeof auth);
    if (p == spool::P_BUSY) return p;
    if (p != spool::P_DONE || g_ansLen < 1 || g_ans[0] != 0) { g_sector = -1; return spool::P_FAIL; }
    g_sector = block / 4;
    return spool::P_BUSY;   // the read itself on the next call
  }
  const uint8_t rd[] = {IN_DATA, 0x01, MIFARE_READ, block};
  const spool::Poll p = step(OP_READ, rd, sizeof rd);
  if (p == spool::P_BUSY) return p;
  if (p != spool::P_DONE || g_ansLen < 17 || g_ans[0] != 0) { g_sector = -1; return spool::P_FAIL; }
  memcpy(out, g_ans + 1, 16);
  return spool::P_DONE;
}

void Reader::idle() {
  g_op = OP_NONE;
  g_sector = -1;
  if (g_wait != W_NONE) delay(20);   // let a request in flight finish before the next frame
  g_wait = W_NONE;
  call(FIELD_OFF, sizeof FIELD_OFF, 30);
}

}  // namespace pn532
