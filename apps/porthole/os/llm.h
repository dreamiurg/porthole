// A tiny llama2.c-style language model, small enough to live in the firmware (docs: llm/README.md). This header is the
// inference core; os/lines_writer.h runs it off the frame path, and is what AppEnter::svc's lines_* call.
//
// Model: Karpathy's llama2.c Llama-2 architecture (RMSNorm, RoPE, grouped-query attention, SwiGLU) with int8 weights,
// one float scale per output row ("PQ81", llm/README.md). Weights are read where they lie (flash on the board); the
// run state (activations, KV cache) is allocated here, in PSRAM on the board.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace llm {

struct Config { int dim, hidden, layers, heads, kv, vocab, seq; };

// One weight matrix per layer, stacked: layer l's rows*cols block starts at l*rows*cols (scales at l*rows).
struct Matrix { const int8_t* q; const float* s; int rows, cols; };

class Model {
 public:
  // Borrows data; maxSeq caps the KV cache (the line's start plus what it writes). False if the bytes are not a PQ81
  // model or RAM ran out.
  bool load(const uint8_t* data, size_t len, int maxSeq);
  void release();
  float* forward(int token, int pos);   // the logits for the next token after token at pos
  const Config& config() const { return c_; }
  int maxSeq() const { return maxSeq_; }

 private:
  Config c_{};
  int maxSeq_ = 0;
  const float *attNorm_ = nullptr, *ffnNorm_ = nullptr, *finalNorm_ = nullptr;
  Matrix emb_{}, wq_{}, wk_{}, wv_{}, wo_{}, w1_{}, w2_{}, w3_{}, cls_{};
  float *x_ = nullptr, *xb_ = nullptr, *xb2_ = nullptr, *hb_ = nullptr, *hb2_ = nullptr, *q_ = nullptr;
  float *att_ = nullptr, *logits_ = nullptr, *kc_ = nullptr, *vc_ = nullptr;
  void* block_ = nullptr;     // the run state, one allocation
  bool map(const uint8_t* d, size_t len);
  bool allocState();
  bool sane() const;
  void attention(int l, int pos);
  void ffn(int l);
};

class Tokenizer {
 public:
  static constexpr int BOS = 1, EOS = 2;
  bool load(const uint8_t* data, size_t len, int vocab);   // llama2.c's tokenizer.bin; borrows nothing
  void release();
  // The text of token after prev (a leading space dropped after BOS; "<0x0A>" as its byte).
  const char* piece(int prev, int token) const;
  int encode(const char* text, int* out, int max) const;   // BOS, then llama2.c's BPE; returns the count

 private:
  char** vocab_ = nullptr; float* scores_ = nullptr; int* sorted_ = nullptr; char* bytes_ = nullptr;
  char* pool_ = nullptr;
  const char** text_ = nullptr;   // each token's text, "<0x0A>" decoded to its byte once at load
  int n_ = 0;
  int find(const char* s, int len) const;
  const char* decode(const char* p) const;
  bool readEntries(const uint8_t* data, size_t len, int vocab);
  void sortVocab();
  int bytesOf(const char* text, int n, int* out, int max) const;
  bool mergeBest(int* out, int& n) const;
};

// xorshift64*, as llama2.c: the same seed draws the same numbers on every platform.
struct Rng {
  uint64_t s;
  uint32_t next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return (uint32_t)((s * 0x2545F4914F6CDD1Dull) >> 32); }
  float uniform() { return (float)(next() >> 8) / 16777216.0f; }
};

// A word allowlist for generation: which tokens may come next so that every word written is on the list
// (letters and apostrophes; case ignored), with spaces and . , ! ? between words.
class Allow {
 public:
  void set(const char* const* words, int n);   // borrows words, lowercase and sorted; n 0 = no list
  bool on() const { return n_ > 0; }
  void reset() { len_ = 0; }
  bool fits(const char* piece) const;   // after the text so far
  void take(const char* piece);         // the piece was written
  bool atWordEnd() const;

 private:
  const char* const* w_ = nullptr; int n_ = 0;
  char part_[24] = {0}; int len_ = 0;   // the word being written, lowercase
  bool prefix(const char* s, int len) const;
  bool word(const char* s, int len) const;
};

struct ProbIndex { float p; int i; };
constexpr int MAX_VOCAB = 512;

struct Settings { int maxNew = 40; uint64_t seed = 1; };
constexpr float TEMP = 0.8f, TOP_P = 0.9f;   // the sampler: llama2.c's defaults, which Kiwi was judged at

// One line: the start fed a token per step, then sampled tokens until a stop (BOS/EOS, a newline, the end of a
// sentence on an allowlist, or maxNew).
class Gen {
 public:
  void start(Model& m, const Tokenizer& t, const char* prompt, const Settings& s, Allow& allow);   // an Allow with no list: any word
  int step();   // 0 a start token, 1 a token written, -1 done
  const char* text() const { return text_; }
  int length() const { return len_; }
  int wholeWords() const;   // the length of text up to its last whole word: those bytes never change

 private:
  Model* m_ = nullptr; const Tokenizer* t_ = nullptr; Allow* allow_ = nullptr;
  Settings s_{}; Rng rng_{1};
  int prompt_[96] = {0}; int n_ = 0, pos_ = 0, token_ = 0, written_ = 0;
  bool done_ = true;
  char text_[256] = {0}; int len_ = 0;
  ProbIndex idx_[MAX_VOCAB];
  int sample(float* logits);
  void mask(float* logits, int n);
  int topP(float* logits, int n);
  void append(const char* p);
  void endWord();
};

void* ram(size_t n);   // PSRAM on the board, the heap on the host; zeroed
void unram(void* p);

}  // namespace llm
