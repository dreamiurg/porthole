// The forward pass follows llama2.c's run.c (MIT, Andrej Karpathy) closely; see llm.h.
#include "llm.h"
#ifdef ESP_PLATFORM
#pragma GCC optimize("O2")   // the board builds -Os; this is the hot loop
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

namespace llm {

void* ram(size_t n) {
#ifdef ESP_PLATFORM
  return heap_caps_aligned_alloc(16, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
  return calloc(1, n);
#endif
}
void unram(void* p) {
#ifdef ESP_PLATFORM
  heap_caps_free(p);
#else
  free(p);
#endif
}

// ---- weights

static constexpr uint32_t PQ81 = 0x31385150;   // "PQ81"
static constexpr size_t PQ_HEAD = 64;

struct Cursor {
  const uint8_t* p; const uint8_t* end;
  bool ok = true;
  const float* floats(size_t n) { return (const float*)bytes(n * 4); }
  const uint8_t* bytes(size_t n) {
    if ((size_t)(end - p) < n) { ok = false; return nullptr; }
    const uint8_t* at = p; p += n; return at;
  }
};

static Matrix fpMatrix(Cursor& c, int layers, int rows, int cols) {
  return {c.floats((size_t)layers * rows * cols), nullptr, nullptr, rows, cols};
}
static Matrix q8Matrix(Cursor& c, int layers, int rows, int cols) {
  Matrix m{nullptr, nullptr, nullptr, rows, cols};
  m.s = c.floats((size_t)layers * rows);
  m.q = (const int8_t*)c.bytes(((size_t)layers * rows * cols + 3) & ~(size_t)3);
  return m;
}

bool Model::mapFloat(const uint8_t* d, size_t len) {
  int h[7]; memcpy(h, d, sizeof h);
  c_ = {h[0], h[1], h[2], h[3], h[4], abs(h[5]), h[6]};
  const bool shared = h[5] > 0;
  const int kvDim = c_.dim * c_.kv / c_.heads, L = c_.layers;
  Cursor c{d + 28, d + len};
  emb_ = fpMatrix(c, 1, c_.vocab, c_.dim);
  attNorm_ = c.floats((size_t)L * c_.dim);
  wq_ = fpMatrix(c, L, c_.dim, c_.dim); wk_ = fpMatrix(c, L, kvDim, c_.dim);
  wv_ = fpMatrix(c, L, kvDim, c_.dim); wo_ = fpMatrix(c, L, c_.dim, c_.dim);
  ffnNorm_ = c.floats((size_t)L * c_.dim);
  w1_ = fpMatrix(c, L, c_.hidden, c_.dim); w2_ = fpMatrix(c, L, c_.dim, c_.hidden); w3_ = fpMatrix(c, L, c_.hidden, c_.dim);
  finalNorm_ = c.floats(c_.dim);
  c.bytes((size_t)c_.seq * (c_.dim / c_.heads) * 4);   // freq_cis: run.c computes RoPE itself, and so do we
  cls_ = shared ? emb_ : fpMatrix(c, 1, c_.vocab, c_.dim);
  return c.ok;
}

bool Model::mapQ8(const uint8_t* d, size_t len) {
  int h[8]; memcpy(h, d + 4, sizeof h);
  c_ = {h[0], h[1], h[2], h[3], h[4], h[5], h[6]};
  const int kvDim = c_.dim * c_.kv / c_.heads, L = c_.layers;
  Cursor c{d + PQ_HEAD, d + len};
  attNorm_ = c.floats((size_t)L * c_.dim); ffnNorm_ = c.floats((size_t)L * c_.dim); finalNorm_ = c.floats(c_.dim);
  emb_ = q8Matrix(c, 1, c_.vocab, c_.dim);
  wq_ = q8Matrix(c, L, c_.dim, c_.dim); wk_ = q8Matrix(c, L, kvDim, c_.dim);
  wv_ = q8Matrix(c, L, kvDim, c_.dim); wo_ = q8Matrix(c, L, c_.dim, c_.dim);
  w1_ = q8Matrix(c, L, c_.hidden, c_.dim); w2_ = q8Matrix(c, L, c_.dim, c_.hidden); w3_ = q8Matrix(c, L, c_.hidden, c_.dim);
  cls_ = h[7] ? emb_ : q8Matrix(c, 1, c_.vocab, c_.dim);
  return c.ok;
}

// Every q8 matrix as fp32 in one RAM block: the speed of fp32 arithmetic without fp32's flash size.
bool Model::dequantize() {
  Matrix* all[] = {&emb_, &wq_, &wk_, &wv_, &wo_, &w1_, &w2_, &w3_};
  const bool shared = cls_.q == emb_.q;
  size_t total = 0;
  for (Matrix* m : all) total += (size_t)(m == &emb_ ? 1 : c_.layers) * m->rows * m->cols;
  if (!shared) total += (size_t)cls_.rows * cls_.cols;
  float* f = (float*)ram(total * 4);
  if (!f) return false;
  owned_ = f; ramWeights_ = total * 4;
  auto conv = [&](Matrix& m, int layers) {
    for (size_t r = 0; r < (size_t)layers * m.rows; r++)
      for (int j = 0; j < m.cols; j++) f[r * m.cols + j] = m.q[r * m.cols + j] * m.s[r];
    m.f = f; f += (size_t)layers * m.rows * m.cols; m.q = nullptr; m.s = nullptr;
  };
  for (Matrix* m : all) conv(*m, m == &emb_ ? 1 : c_.layers);
  if (shared) cls_ = emb_; else conv(cls_, 1);
  return true;
}

bool Model::allocState() {
  const int kvDim = c_.dim * c_.kv / c_.heads;
  const size_t floats = (size_t)c_.dim * 4 + (size_t)c_.hidden * 2 + (size_t)c_.heads * maxSeq_ + c_.vocab +
                        (size_t)c_.layers * maxSeq_ * kvDim * 2;
  float* p = (float*)ram(floats * 4);
  if (!p) return false;
  block_ = p; state_ = floats * 4;
  x_ = p; p += c_.dim; xb_ = p; p += c_.dim; xb2_ = p; p += c_.dim; q_ = p; p += c_.dim;
  hb_ = p; p += c_.hidden; hb2_ = p; p += c_.hidden;
  att_ = p; p += (size_t)c_.heads * maxSeq_; logits_ = p; p += c_.vocab;
  kc_ = p; p += (size_t)c_.layers * maxSeq_ * kvDim; vc_ = p;
  return true;
}

bool Model::sane() const {
  return c_.dim > 0 && c_.heads > 0 && c_.kv > 0 && c_.heads % c_.kv == 0 && c_.vocab > 0;
}

bool Model::load(const uint8_t* data, size_t len, int maxSeq, Place place) {
  release();
  if (!data || len < PQ_HEAD) return false;
  uint32_t magic; memcpy(&magic, data, 4);
  if (place == COPY) {
    uint8_t* copy = (uint8_t*)ram(len);
    if (!copy) return false;
    memcpy(copy, data, len); data = copy; owned_ = copy; ramWeights_ = len;
  }
  const bool ok = magic == PQ81 ? mapQ8(data, len) : mapFloat(data, len);
  weights_ = len;
  if (!ok || !sane()) { release(); return false; }
  maxSeq_ = maxSeq < c_.seq ? maxSeq : c_.seq;
  if (place == FLOAT && quantized() && !dequantize()) { release(); return false; }
  if (!allocState()) { release(); return false; }
  return true;
}

void Model::release() {
  if (block_) unram(block_);
  if (owned_) unram(owned_);
  block_ = owned_ = nullptr; state_ = weights_ = ramWeights_ = 0;
  wq_ = Matrix{};
}

// ---- the forward pass

static void rmsnorm(float* o, const float* x, const float* w, int n) {
  float ss = 0;
  for (int j = 0; j < n; j++) ss += x[j] * x[j];
  ss = 1.0f / sqrtf(ss / n + 1e-5f);
  for (int j = 0; j < n; j++) o[j] = w[j] * (ss * x[j]);
}
static void softmax(float* x, int n) {
  float mx = x[0];
  for (int i = 1; i < n; i++) if (x[i] > mx) mx = x[i];
  float sum = 0;
  for (int i = 0; i < n; i++) { x[i] = expf(x[i] - mx); sum += x[i]; }
  for (int i = 0; i < n; i++) x[i] /= sum;
}
// out = W x for layer l: rows outputs of cols inputs.
static void matmul(float* out, const float* x, const Matrix& w, int l) {
  const size_t base = (size_t)l * w.rows * w.cols;
  if (w.f) {
    for (int i = 0; i < w.rows; i++) {
      const float* r = w.f + base + (size_t)i * w.cols;
      float v = 0;
      for (int j = 0; j < w.cols; j++) v += r[j] * x[j];
      out[i] = v;
    }
    return;
  }
  for (int i = 0; i < w.rows; i++) {
    const int8_t* r = w.q + base + (size_t)i * w.cols;
    float v = 0;
    for (int j = 0; j < w.cols; j++) v += (float)r[j] * x[j];
    out[i] = v * w.s[(size_t)l * w.rows + i];
  }
}
static void rope(float* v, int n, int pos, int headSize) {
  for (int i = 0; i < n; i += 2) {
    const float freq = 1.0f / powf(10000.0f, (float)(i % headSize) / (float)headSize);
    const float a = pos * freq, fc = cosf(a), fs = sinf(a);
    const float v0 = v[i], v1 = v[i + 1];
    v[i] = v0 * fc - v1 * fs; v[i + 1] = v0 * fs + v1 * fc;
  }
}

void Model::attention(int l, int pos) {
  const int kvDim = c_.dim * c_.kv / c_.heads, hs = c_.dim / c_.heads, kvMul = c_.heads / c_.kv;
  rmsnorm(xb_, x_, attNorm_ + (size_t)l * c_.dim, c_.dim);
  const size_t off = (size_t)l * maxSeq_ * kvDim;
  float *k = kc_ + off + (size_t)pos * kvDim, *v = vc_ + off + (size_t)pos * kvDim;
  matmul(q_, xb_, wq_, l); matmul(k, xb_, wk_, l); matmul(v, xb_, wv_, l);
  rope(q_, c_.dim, pos, hs); rope(k, kvDim, pos, hs);
  const float scale = 1.0f / sqrtf((float)hs);
  for (int h = 0; h < c_.heads; h++) {
    const float* qh = q_ + h * hs;
    float* att = att_ + (size_t)h * maxSeq_;
    const int kvh = (h / kvMul) * hs;
    for (int t = 0; t <= pos; t++) {
      const float* kt = kc_ + off + (size_t)t * kvDim + kvh;
      float s = 0;
      for (int i = 0; i < hs; i++) s += qh[i] * kt[i];
      att[t] = s * scale;
    }
    softmax(att, pos + 1);
    float* o = xb_ + h * hs;
    memset(o, 0, hs * sizeof(float));
    for (int t = 0; t <= pos; t++) {
      const float* vt = vc_ + off + (size_t)t * kvDim + kvh;
      for (int i = 0; i < hs; i++) o[i] += att[t] * vt[i];
    }
  }
  matmul(xb2_, xb_, wo_, l);
  for (int i = 0; i < c_.dim; i++) x_[i] += xb2_[i];
}

void Model::ffn(int l) {
  rmsnorm(xb_, x_, ffnNorm_ + (size_t)l * c_.dim, c_.dim);
  matmul(hb_, xb_, w1_, l); matmul(hb2_, xb_, w3_, l);
  for (int i = 0; i < c_.hidden; i++) { const float v = hb_[i]; hb_[i] = v / (1.0f + expf(-v)) * hb2_[i]; }
  matmul(xb_, hb_, w2_, l);
  for (int i = 0; i < c_.dim; i++) x_[i] += xb_[i];
}

float* Model::forward(int token, int pos) {
  if (!block_ || pos < 0 || pos >= maxSeq_ || token < 0 || token >= c_.vocab) return nullptr;
  if (emb_.f) memcpy(x_, emb_.f + (size_t)token * c_.dim, c_.dim * sizeof(float));
  else for (int i = 0; i < c_.dim; i++) x_[i] = emb_.q[(size_t)token * c_.dim + i] * emb_.s[token];
  for (int l = 0; l < c_.layers; l++) { attention(l, pos); ffn(l); }
  rmsnorm(x_, x_, finalNorm_, c_.dim);
  matmul(logits_, x_, cls_, 0);
  return logits_;
}

// ---- tokenizer

bool Tokenizer::load(const uint8_t* data, size_t len, int vocab) {
  release();
  if (len < 4 || vocab <= 0) return false;
  vocab_ = (char**)calloc(vocab, sizeof(char*)); scores_ = (float*)calloc(vocab, 4);
  sorted_ = (int*)calloc(vocab, sizeof(int)); pool_ = (char*)malloc(len); bytes_ = (char*)malloc(512);
  if (!vocab_ || !scores_ || !sorted_ || !pool_ || !bytes_) { release(); return false; }
  for (int i = 0; i < 256; i++) { bytes_[i * 2] = (char)i; bytes_[i * 2 + 1] = 0; }
  if (!readEntries(data, len, vocab)) { release(); return false; }
  n_ = vocab;
  sortVocab();
  return true;
}

bool Tokenizer::readEntries(const uint8_t* data, size_t len, int vocab) {
  size_t at = 4, out = 0;
  for (int i = 0; i < vocab; i++) {
    int n;
    if (at + 8 > len) return false;
    memcpy(&scores_[i], data + at, 4); memcpy(&n, data + at + 4, 4); at += 8;
    if (n < 0 || at + n > len || out + n + 1 > len) return false;
    vocab_[i] = pool_ + out; memcpy(vocab_[i], data + at, n); vocab_[i][n] = 0; out += n + 1; at += n;
    sorted_[i] = i;
  }
  return true;
}

// insertion sort by string: 512 entries once, and no qsort context needed
void Tokenizer::sortVocab() {
  for (int i = 1; i < n_; i++) {
    const int v = sorted_[i]; int j = i - 1;
    while (j >= 0 && strcmp(vocab_[sorted_[j]], vocab_[v]) > 0) { sorted_[j + 1] = sorted_[j]; j--; }
    sorted_[j + 1] = v;
  }
}

void Tokenizer::release() {
  free(vocab_); free(scores_); free(sorted_); free(pool_); free(bytes_);
  vocab_ = nullptr; scores_ = nullptr; sorted_ = nullptr; pool_ = nullptr; bytes_ = nullptr; n_ = 0;
}

const char* Tokenizer::piece(int prev, int token) const {
  if (token < 0 || token >= n_) return "";
  const char* p = vocab_[token];
  if (prev == BOS && p[0] == ' ') p++;
  unsigned b;
  if (p[0] == '<' && p[1] == '0' && p[2] == 'x' && strlen(p) == 6 && sscanf(p, "<0x%02X>", &b) == 1) return bytes_ + b * 2;
  return p;
}

int Tokenizer::find(const char* s, int len) const {
  int lo = 0, hi = n_ - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const char* v = vocab_[sorted_[mid]];
    int c = strncmp(v, s, len);
    if (!c) c = v[len] ? 1 : 0;
    if (!c) return sorted_[mid];
    if (c < 0) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}

int Tokenizer::encode(const char* text, bool bos, int* out, int max) const {
  int n = 0;
  if (bos && n < max) out[n++] = BOS;
  if (text[0] && n < max) { const int sp = find(" ", 1); if (sp >= 0) out[n++] = sp; }   // sentencepiece's dummy prefix
  n = bytesOf(text, n, out, max);
  while (mergeBest(out, n)) {}
  return n;
}

// one token per UTF-8 character, or its bytes
int Tokenizer::bytesOf(const char* text, int n, int* out, int max) const {
  for (const char* c = text; *c && n < max;) {
    int len = 1;
    while (len < 4 && (c[len] & 0xC0) == 0x80) len++;
    const int id = find(c, len);
    if (id >= 0) out[n++] = id;
    else for (int i = 0; i < len && n < max; i++) out[n++] = (uint8_t)c[i] + 3;
    c += len;
  }
  return n;
}

// merges the best-scoring pair of neighbors; false when none merges
bool Tokenizer::mergeBest(int* out, int& n) const {
  char buf[64];
  float best = -1e10f; int at = -1, id = -1;
  for (int i = 0; i + 1 < n; i++) {
    const size_t la = strlen(vocab_[out[i]]), lb = strlen(vocab_[out[i + 1]]);
    if (la + lb >= sizeof buf) continue;
    memcpy(buf, vocab_[out[i]], la); memcpy(buf + la, vocab_[out[i + 1]], lb);
    const int m = find(buf, (int)(la + lb));
    if (m >= 0 && scores_[m] > best) { best = scores_[m]; at = i; id = m; }
  }
  if (at < 0) return false;
  out[at] = id;
  memmove(out + at + 1, out + at + 2, (n - at - 2) * sizeof(int));
  n--;
  return true;
}

// ---- the allowlist

static int lower(int ch) { return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch; }
static bool letter(int ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '\''; }
static bool gap(int ch) { return ch == ' ' || ch == '.' || ch == ',' || ch == '!' || ch == '?'; }

void Allow::set(const char* const* words, int n) { w_ = words; n_ = n; len_ = 0; }

// words are sorted; the first not less than s
static int lowerBound(const char* const* w, int n, const char* s, int len) {
  int lo = 0, hi = n;
  while (lo < hi) {
    const int mid = (lo + hi) / 2;
    if (strncmp(w[mid], s, len) < 0) lo = mid + 1; else hi = mid;
  }
  return lo;
}
bool Allow::prefix(const char* s, int len) const {
  const int i = lowerBound(w_, n_, s, len);
  return i < n_ && !strncmp(w_[i], s, len);
}
bool Allow::word(const char* s, int len) const {
  const int i = lowerBound(w_, n_, s, len);
  return i < n_ && !strncmp(w_[i], s, len) && !w_[i][len];
}
bool Allow::atWordEnd() const { return len_ == 0 || word(part_, len_); }

bool Allow::fits(const char* piece) const {
  char part[24]; int len = len_;
  memcpy(part, part_, sizeof part);
  for (const char* c = piece; *c; c++) {
    if (letter(*c)) {
      if (len + 1 >= (int)sizeof part) return false;
      part[len++] = (char)lower(*c);
      if (!prefix(part, len)) return false;
    } else if (gap(*c)) {
      if (len && !word(part, len)) return false;
      len = 0;
    } else {
      return false;
    }
  }
  return true;
}

void Allow::take(const char* piece) {
  for (const char* c = piece; *c; c++) {
    if (letter(*c) && len_ + 1 < (int)sizeof part_) part_[len_++] = (char)lower(*c);
    else len_ = 0;
  }
}

// ---- generation

void Gen::start(Model& m, const Tokenizer& t, const char* prompt, const Settings& s, Allow* allow) {
  m_ = &m; t_ = &t; s_ = s; allow_ = allow; rng_.s = s.seed ? s.seed : 1;
  n_ = t.encode(prompt, true, prompt_, (int)(sizeof prompt_ / sizeof prompt_[0]));
  pos_ = 0; token_ = prompt_[0]; written_ = 0; len_ = 0; text_[0] = 0; done_ = false;
  if (allow_) allow_->reset();
}

static int byProb(const void* a, const void* b) {
  const float x = ((const ProbIndex*)a)->p, y = ((const ProbIndex*)b)->p;
  return x > y ? -1 : x < y ? 1 : 0;
}

void Gen::mask(float* logits, int n) {
  for (int i = 0; i < n; i++) {
    const bool stop = i == Tokenizer::BOS || i == Tokenizer::EOS;
    const bool ok = stop ? written_ > 0 && allow_->atWordEnd() : allow_->fits(t_->piece(token_, i));
    if (!ok) logits[i] = -1e30f;
  }
}

int Gen::sample(float* logits) {
  const int n = m_->config().vocab;
  if (allow_ && allow_->on()) mask(logits, n);
  if (s_.temp <= 0) {
    int best = 0;
    for (int i = 1; i < n; i++) if (logits[i] > logits[best]) best = i;
    return best;
  }
  return topP(logits, n);
}

int Gen::topP(float* logits, int n) {
  for (int i = 0; i < n; i++) logits[i] /= s_.temp;
  softmax(logits, n);
  ProbIndex* idx = idx_;
  if (n > MAX_VOCAB) return 0;
  const float cutoff = (1.0f - s_.topp) / (n - 1);
  int m = 0;
  for (int i = 0; i < n; i++) if (logits[i] >= cutoff) idx[m++] = {logits[i], i};
  qsort(idx, m, sizeof idx[0], byProb);
  float sum = 0; int last = m - 1;
  for (int i = 0; i < m; i++) { sum += idx[i].p; if (sum > s_.topp) { last = i; break; } }
  const float r = rng_.uniform() * sum;
  float acc = 0;
  for (int i = 0; i <= last; i++) { acc += idx[i].p; if (r < acc) return idx[i].i; }
  return idx[last].i;
}

void Gen::append(const char* p) {
  if (!len_) while (*p == ' ') p++;   // the line starts at its first word
  const int n = (int)strlen(p);
  if (len_ + n >= (int)sizeof text_) { done_ = true; return; }
  memcpy(text_ + len_, p, n + 1); len_ += n;
}

bool Gen::stopAt(int next, const char* p) {
  if (next == Tokenizer::BOS || next == Tokenizer::EOS || strchr(p, '\n')) return true;
  if (s_.quote) {
    const char* q = strchr(p, '"');
    if (q) { char head[32]; const int n = (int)(q - p) < 31 ? (int)(q - p) : 31; memcpy(head, p, n); head[n] = 0; append(head); return true; }
  }
  return false;
}

int Gen::step() {
  if (done_) return -1;
  float* logits = m_->forward(token_, pos_);
  if (!logits) { done_ = true; return -1; }
  pos_++;
  if (pos_ < n_) { token_ = prompt_[pos_]; return 0; }
  const int next = sample(logits);
  const char* p = t_->piece(token_, next);
  if (stopAt(next, p)) { done_ = true; return -1; }
  if (allow_) allow_->take(p);
  append(p);
  token_ = next; written_++;
  if (written_ >= s_.maxNew) done_ = true;
  // on an allowlist, a sentence's end is the line's end: the list has no way to say more than one
  const bool one = s_.oneSentence || (allow_ && allow_->on());
  if (one && written_ > 2 && (strchr(p, '.') || strchr(p, '!') || strchr(p, '?'))) done_ = true;
  return 1;
}

int surprise(Model& m, const Tokenizer& t, const char* text, float* perWord, float* perToken) {
  int toks[96];
  const int n = t.encode(text, true, toks, 96);
  double nll = 0;
  for (int i = 0; i + 1 < n; i++) {
    float* logits = m.forward(toks[i], i);
    if (!logits) break;
    softmax(logits, m.config().vocab);
    nll -= log((double)logits[toks[i + 1]] + 1e-30);
  }
  int words = 0;
  for (const char* c = text; *c; c++) if (letter(*c) && (c == text || !letter(c[-1]))) words++;
  if (perWord) *perWord = words ? (float)(nll / words) : 0;
  if (perToken) *perToken = n > 1 ? (float)(nll / (n - 1)) : 0;
  return words;
}

}  // namespace llm
