// Host command line for the LLM POC: generate, score and time with llm/llm.cpp on this machine.
//   llmcli MODEL TOK gen "PROMPT" [seed] [count] [temp] [quote] [allowlist.txt]
//   llmcli MODEL TOK score FILE           (one sentence a line; prints per-word and per-token surprise)
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <string>
#include <algorithm>
#include "../llm.h"

static std::vector<uint8_t> slurp(const char* p) {
  FILE* f = fopen(p, "rb"); if (!f) { perror(p); exit(1); }
  std::vector<uint8_t> v; uint8_t b[65536]; size_t n;
  while ((n = fread(b, 1, sizeof b, f)) > 0) v.insert(v.end(), b, b + n);
  fclose(f); return v;
}
static double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static int score(llm::Model& m, const llm::Tokenizer& t, const char* path) {
  FILE* f = fopen(path, "r"); char line[512];
  if (!f) return 1;
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0; if (!line[0]) continue;
    float w, tk; double t0 = ms(); llm::surprise(m, t, line, &w, &tk);
    printf("%.3f\t%.3f\t%.2fms\t%s\n", w, tk, ms() - t0, line);
  }
  fclose(f); return 0;
}

// the allowlist file's words, lowercased, sorted, once each
static std::vector<std::string> readWords(const char* path) {
  std::vector<std::string> words; FILE* f = fopen(path, "r"); char w[64];
  if (!f) return words;
  while (fscanf(f, "%63s", w) == 1) { for (char* c = w; *c; c++) *c = (char)tolower(*c); words.push_back(w); }
  fclose(f); std::sort(words.begin(), words.end()); words.erase(std::unique(words.begin(), words.end()), words.end());
  return words;
}

static void generate(llm::Model& m, const llm::Tokenizer& t, int argc, char** argv) {
  const char* prompt = argc > 4 ? argv[4] : "";
  const uint64_t seed = argc > 5 ? strtoull(argv[5], nullptr, 10) : 1;
  const int count = argc > 6 ? atoi(argv[6]) : 1;
  llm::Settings s; s.temp = argc > 7 ? (float)atof(argv[7]) : 0.8f; s.quote = argc > 8 && atoi(argv[8]);
  const std::vector<std::string> words = argc > 9 ? readWords(argv[9]) : std::vector<std::string>();
  std::vector<const char*> ptrs; llm::Allow allow;
  for (auto& w : words) ptrs.push_back(w.c_str());
  allow.set(ptrs.data(), (int)ptrs.size());
  double genMs = 0, ttftMs = 0; long toks = 0;
  for (int i = 0; i < count; i++) {
    s.seed = seed + i;
    llm::Gen g; g.start(m, t, prompt, s, argc > 9 ? &allow : nullptr);
    double t0 = ms(), first = 0; int r;
    while ((r = g.step()) >= 0) if (r == 1 && !first) first = ms() - t0;
    genMs += ms() - t0; ttftMs += first; toks += g.written() + g.promptLen();
    printf("%llu\t%s\n", (unsigned long long)(seed + i), g.text());
  }
  fprintf(stderr, "model %s: %s, weights %zu B, state %zu B; %.1f tok/s (prompt+written), ttft %.2f ms\n", argv[1],
          m.quantized() ? "q8" : "fp32", m.weightBytes(), m.stateBytes(), toks / (genMs / 1000), ttftMs / count);
}

int main(int argc, char** argv) {
  if (argc < 4) { fprintf(stderr, "usage: see the top of llmcli.cpp\n"); return 1; }
  auto mb = slurp(argv[1]), tb = slurp(argv[2]);
  const char* place = getenv("PLACE");
  llm::Model m;
  if (!m.load(mb.data(), mb.size(), 256, place && *place == 'f' ? llm::FLOAT : llm::AS_IS)) { fprintf(stderr, "bad model\n"); return 1; }
  llm::Tokenizer t;
  if (!t.load(tb.data(), tb.size(), m.config().vocab)) { fprintf(stderr, "bad tokenizer\n"); return 1; }
  if (!strcmp(argv[3], "score")) return argc > 4 ? score(m, t, argv[4]) : 1;
  generate(m, t, argc, argv);
  return 0;
}
