// A tiny llama2.c-style language model for the LLM research POC (docs: llm/README.md). Not built into the shipping
// firmware: only `make LLM=1 ...` and the PlatformIO env `llm` compile this directory.
//
// Model: Karpathy's llama2.c Llama-2 architecture (RMSNorm, RoPE, grouped-query attention, SwiGLU), weights either
// fp32 (llama2.c's v0 .bin) or int8 with one float scale per output row ("PQ81", tools/quantize.py). Weights are read
// where they lie (flash on the board) or copied into RAM; the run state (activations, KV cache) is allocated here.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace llm {

struct Config { int dim, hidden, layers, heads, kv, vocab, seq; };

// One weight matrix per layer, stacked: layer l's rows*cols block starts at l*rows*cols (scales at l*rows).
struct Matrix { const float* f; const int8_t* q; const float* s; int rows, cols; };

enum Place : uint8_t { AS_IS, COPY, FLOAT };   // read in place, copied to RAM, or dequantized to fp32 in RAM

class Model {
 public:
  // Borrows data (unless copied); maxSeq caps the KV cache (the line's prompt plus what it writes). False if the
  // bytes are not a model this reads or RAM ran out.
  bool load(const uint8_t* data, size_t len, int maxSeq, Place place = AS_IS);
  void release();
  float* forward(int token, int pos);   // the logits for the next token after token at pos
  const Config& config() const { return c_; }
  bool quantized() const { return wq_.q != nullptr; }
  size_t stateBytes() const { return state_; }
  size_t weightBytes() const { return weights_; }
  size_t ramWeights() const { return ramWeights_; }

 private:
  Config c_{};
  int maxSeq_ = 0;
  const float *attNorm_ = nullptr, *ffnNorm_ = nullptr, *finalNorm_ = nullptr;
  Matrix emb_{}, wq_{}, wk_{}, wv_{}, wo_{}, w1_{}, w2_{}, w3_{}, cls_{};
  float *x_ = nullptr, *xb_ = nullptr, *xb2_ = nullptr, *hb_ = nullptr, *hb2_ = nullptr, *q_ = nullptr;
  float *att_ = nullptr, *logits_ = nullptr, *kc_ = nullptr, *vc_ = nullptr;
  void* block_ = nullptr;     // the run state, one allocation
  void* owned_ = nullptr;     // the weights' RAM copy, if any
  size_t state_ = 0, weights_ = 0, ramWeights_ = 0;
  bool mapFloat(const uint8_t* d, size_t len);
  bool mapQ8(const uint8_t* d, size_t len);
  bool dequantize();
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
  const char* raw(int token) const { return vocab_[token]; }
  int encode(const char* text, bool bos, int* out, int max) const;   // llama2.c's BPE; returns the count
  int size() const { return n_; }

 private:
  char** vocab_ = nullptr; float* scores_ = nullptr; int* sorted_ = nullptr; char* bytes_ = nullptr;
  char* pool_ = nullptr;
  int n_ = 0;
  int find(const char* s, int len) const;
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
  void set(const char* const* words, int n);   // borrows words; n 0 = no list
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

struct Settings { float temp = 0.8f, topp = 0.9f; int maxNew = 40; bool quote = false, oneSentence = false; uint64_t seed = 1; };

// One line: the prompt fed a token per step, then sampled tokens until a stop (BOS/EOS, a newline, the closing quote
// in quote mode, the end of a sentence on an allowlist or with oneSentence, or maxNew).
class Gen {
 public:
  void start(Model& m, const Tokenizer& t, const char* prompt, const Settings& s, Allow* allow = nullptr);
  int step();   // 0 a prompt token, 1 a token written, -1 done
  bool done() const { return done_; }
  const char* text() const { return text_; }
  int written() const { return written_; }
  int promptLen() const { return n_; }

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
  bool stopAt(int next, const char* p);
  void append(const char* p);
};

// Surprise: the mean negative log-likelihood (nats) per word of text after BOS, and per token. Returns words.
int surprise(Model& m, const Tokenizer& t, const char* text, float* perWord, float* perToken);

void* ram(size_t n);   // PSRAM on the board, the heap on the host
void unram(void* p);

}  // namespace llm
