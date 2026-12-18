#include "lab.h"
#include <initializer_list>
#include <math.h>
#include <new>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "llm.h"
#include "llm/generated/lab_data.h"
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_timer.h>
#else
#include <chrono>
#endif

namespace lab {

static int64_t nowUs() {
#ifdef ESP_PLATFORM
  return esp_timer_get_time();
#else
  return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

static void stdoutPrint(const char* s) { fputs(s, stdout); fflush(stdout); }
static Print g_print = stdoutPrint;
void setPrint(Print p) { g_print = p ? p : stdoutPrint; }
static void say(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char* fmt, ...) {
  char buf[400];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
  g_print(buf);
}

static const char* const STORY_PROMPTS[] = {
  "The little dog looked at Lily and said, \"", "Tom threw the ball. The puppy barked and said, \"",
  "Mom smiled at the puppy and said, \"", "The puppy found a big bone and said, \"",
  "It was raining. The dog looked out the window and said, \"",
};
static const char* const PLACES[] = {"flash", "ram", "float"};

// What a run of lines (or sentences scored) measured.
struct Stats {
  int lines = 0, tokens = 0, prompt = 0, frames = 0;
  int64_t stepUs = 0, ttftWallUs = 0, ttftStepUs = 0, lineWallUs = 0, frameUs = 0, worstFrameUs = 0;
};

// One bench job: count lines (or sentences, score) from a model, placed, with an allowlist (0 none, else its size).
struct Job { int model; llm::Place place; int allow; int count; bool score; bool starts = false; };

struct State {
  bool on = false;
  int model = -1; llm::Place place = llm::AS_IS;
  llm::Model m; llm::Tokenizer t; llm::Gen g; llm::Allow allow;
  bool generating = false, starts = false; uint64_t seed = 0; int allowN = 0;
  int64_t lineStart = 0, lineStep = 0, ttftWall = 0, ttftStep = 0;
  int64_t budgetUs = 8000, lastFrame = 0, startedUs = 0;
  float lastTokS = 0, lastTtftMs = 0, fps = 0, worstMs = 0;
  int64_t fpsWindowStart = 0; int fpsFrames = 0; int64_t fpsWorst = 0;
  char line[320] = {0};
  char status[48] = {0};
  // the bench
  bool bench = false, repro = false, reproDone = false; int job = 0, done = 0; Stats st{}; char first[320] = {0};
  int64_t baseUntil = 0;
};
static State* S = nullptr;

static State& st() {
  if (!S) S = new (llm::ram(sizeof(State))) State();
  return *S;
}

static const char* const* allowWords(int n) {
  return n == 20 ? labdata::WORDS20 : n == 100 ? labdata::WORDS100 : labdata::WORDS300;
}
static int allowCount(int n) {
  return n == 20 ? labdata::N_WORDS20 : n == 100 ? labdata::N_WORDS100 : labdata::N_WORDS300;
}

static void memLine(const char* when) {
#ifdef ESP_PLATFORM
  say("[llm] mem %s psram_free=%u internal_free=%u\n", when, (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
#else
  (void)when;
#endif
}

static bool loadModel(int i, llm::Place place) {
  State& s = st();
  if (s.model == i && s.place == place) return true;
  const labdata::Entry& e = labdata::MODELS[i];
  memLine("before");
  const int64_t t0 = nowUs();
  if (!s.m.load(e.data, e.len, 160, place)) { say("[llm] %s: load failed (%s)\n", e.name, PLACES[place]); s.model = -1; return false; }
  if (!s.t.size() && !s.t.load(labdata::TOK, sizeof labdata::TOK, s.m.config().vocab)) { say("[llm] tokenizer failed\n"); return false; }
  s.model = i; s.place = place;
  const llm::Config& c = s.m.config();
  say("[llm] load %s place=%s %s dim=%d layers=%d hidden=%d flash=%u ram_weights=%u state=%u load_ms=%.1f\n", e.name,
      PLACES[place], s.m.quantized() ? "q8" : "fp32", c.dim, c.layers, c.hidden, (unsigned)s.m.weightBytes(),
      (unsigned)s.m.ramWeights(), (unsigned)s.m.stateBytes(), (nowUs() - t0) / 1000.0);
  memLine("after");
  return true;
}

static void startLine(uint64_t seed, const char* prompt = nullptr) {
  State& s = st();
  const labdata::Entry& e = labdata::MODELS[s.model];
  llm::Settings set;
  set.quote = !e.cues;
  set.oneSentence = s.starts;
  set.seed = seed;
  if (!prompt && s.starts) prompt = labdata::STARTS[(seed - 1) % labdata::N_STARTS];
  if (!prompt) prompt = e.cues ? e.cues[(seed - 1) % e.nCues] : STORY_PROMPTS[(seed - 1) % 5];
  if (s.allowN) s.allow.set(allowWords(s.allowN), allowCount(s.allowN));
  s.g.start(s.m, s.t, prompt, set, s.allowN ? &s.allow : nullptr);
  s.seed = seed; s.generating = true;
  s.lineStart = nowUs(); s.lineStep = s.ttftWall = s.ttftStep = 0;
  snprintf(s.status, sizeof s.status, "%s", prompt);
}

static void finishLine() {
  State& s = st();
  s.generating = false;
  const int toks = s.g.written() + s.g.promptLen();
  s.lastTokS = s.lineStep ? toks * 1e6f / (float)s.lineStep : 0;
  s.lastTtftMs = s.ttftWall / 1000.0f;
  const char* t = s.g.text();
  const bool joined = !s.starts || !*t || strchr(".,!?", *t);   // "Good night" + "!" needs no space
  snprintf(s.line, sizeof s.line, "%s%s%s", s.starts ? s.status : "", joined ? "" : " ", t);
  say("[llm] %s prompt=\"%s\" seed=%llu ttft_ms=%.1f ttft_compute_ms=%.1f tokens=%d+%d tok_s=%.1f line_ms=%.1f \"%s\"\n",
      labdata::MODELS[s.model].name, s.status, (unsigned long long)s.seed, s.ttftWall / 1000.0, s.ttftStep / 1000.0,
      s.g.promptLen(), s.g.written(), s.lastTokS, (nowUs() - s.lineStart) / 1000.0, s.line);
  if (!s.bench) return;
  if (s.repro) {   // seed 1 again: the same text means a game can keep a seed instead of the line
    s.repro = false; s.reproDone = true;
    say("[llm] repro %s allow=%d starts=%d seed=1 same=%s\n", labdata::MODELS[s.model].name, s.allowN, s.starts,
        strcmp(s.g.text(), s.first) ? "no" : "yes");
    return;
  }
  Stats& b = s.st;
  b.lines++; b.tokens += s.g.written(); b.prompt += s.g.promptLen(); b.stepUs += s.lineStep;
  b.ttftWallUs += s.ttftWall; b.ttftStepUs += s.ttftStep; b.lineWallUs += nowUs() - s.lineStart;
  if (b.lines == 1) snprintf(s.first, sizeof s.first, "%s", s.g.text());
}

// Model steps until the frame's budget is spent (at least one).
static void runSteps() {
  State& s = st();
  const int64_t t0 = nowUs();
  while (s.generating) {
    const int64_t a = nowUs();
    const int r = s.g.step();
    const int64_t b = nowUs();
    s.lineStep += b - a;
    if (r == 1 && !s.ttftWall) { s.ttftWall = b - s.lineStart; s.ttftStep = s.lineStep; }
    if (r < 0) { finishLine(); break; }
    if (b - t0 >= s.budgetUs) break;
  }
}

// ---- the bench

static const Job* jobs(int& n) {
  static Job list[24];
  n = 0;
  for (int i = 0; i < labdata::N_MODELS; i++) list[n++] = {i, llm::AS_IS, 0, 20, false};
  list[n++] = {0, llm::COPY, 0, 5, false};
  list[n++] = {0, llm::FLOAT, 0, 5, false};
  for (int a : {20, 100, 300}) list[n++] = {labdata::VOICE_MODEL, llm::AS_IS, a, 20, false};
  for (int a : {0, 100, 300}) list[n++] = {labdata::VOICE_MODEL, llm::AS_IS, a, 20, false, true};
  for (int i = 0; i < labdata::N_MODELS; i++) list[n++] = {i, llm::AS_IS, 0, labdata::N_SENTENCES, true};
  return list;
}

static void report(const Job& j) {
  State& s = st();
  const Stats& b = s.st;
  const char* name = labdata::MODELS[j.model].name;
  if (j.score) {
    say("[llm] summary score %s sentences=%d mean_ms=%.2f\n", name, b.lines, b.stepUs / 1000.0 / (b.lines ? b.lines : 1));
    return;
  }
  const int n = b.lines ? b.lines : 1;
  say("[llm] summary %s place=%s allow=%d starts=%d lines=%d tok_s=%.1f ttft_ms=%.1f ttft_compute_ms=%.1f line_ms=%.1f "
      "written_mean=%.1f fps=%.1f worst_frame_ms=%.1f\n",
      name, PLACES[j.place], j.allow, j.starts, b.lines, (b.tokens + b.prompt) * 1e6 / (double)(b.stepUs ? b.stepUs : 1),
      b.ttftWallUs / 1000.0 / n, b.ttftStepUs / 1000.0 / n, b.lineWallUs / 1000.0 / n, (double)b.tokens / n,
      b.frames * 1e6 / (double)(b.frameUs ? b.frameUs : 1), b.worstFrameUs / 1000.0);
}

static void startJob() {
  State& s = st();
  int n; const Job* list = jobs(n);
  if (s.job >= n) { s.bench = false; say("[llm] bench done in %.1f s\n", (nowUs() - s.startedUs) / 1e6); return; }
  const Job& j = list[s.job];
  s.st = Stats{}; s.done = 0; s.first[0] = 0; s.allowN = j.allow; s.starts = j.starts; s.repro = s.reproDone = false;
  if (!loadModel(j.model, j.place)) { s.job++; startJob(); }
}

static void scoreOne(const Job& j) {
  State& s = st();
  const char* text = labdata::SENTENCES[s.done];
  float w, t;
  const int64_t a = nowUs();
  llm::surprise(s.m, s.t, text, &w, &t);
  s.st.stepUs += nowUs() - a; s.st.lines++;
  say("[llm] score %s set=%s word=%.3f token=%.3f \"%s\"\n", labdata::MODELS[j.model].name, labdata::SENTENCE_SET[s.done], w, t, text);
}

static void benchTick() {
  State& s = st();
  if (nowUs() < s.baseUntil && s.st.frames < 90) return;   // the baseline: 3 s (or 90 frames) with nothing running
  if (s.baseUntil) {
    say("[llm] baseline fps=%.1f worst_frame_ms=%.1f\n", s.st.frames * 1e6 / (double)(s.st.frameUs ? s.st.frameUs : 1), s.st.worstFrameUs / 1000.0);
    s.baseUntil = 0; startJob();
  }
  int n; const Job* list = jobs(n);
  if (!s.bench) return;
  const Job& j = list[s.job];
  if (j.score) { scoreOne(j); if (++s.done < j.count) return; }
  else if (s.generating) { runSteps(); return; }
  else if (s.done < j.count) { startLine((uint64_t)++s.done); return; }
  else if (j.count >= 20 && !s.reproDone) { report(j); s.repro = true; startLine(1); return; }
  if (!s.reproDone) report(j);
  s.job++; startJob();
}

static void startBench() {
  State& s = st();
  s.bench = true; s.job = 0; s.st = Stats{}; s.generating = false;
  s.startedUs = nowUs(); s.baseUntil = s.startedUs + 3000000;
  say("[llm] bench: %d models, budget %lld ms a frame\n", labdata::N_MODELS, (long long)(s.budgetUs / 1000));
}

// ---- the screen

bool on() { return S && S->on; }

static llm::Place placeOf(const char* p) {
  if (!strncmp(p, "float", 5)) return llm::FLOAT;
  return *p == 'r' ? llm::COPY : llm::AS_IS;
}

// the commands that only change a setting; false for any other
static bool setting(State& s, const char* a) {
  if (!strncmp(a, "model ", 6)) { const int i = atoi(a + 6); if (i >= 0 && i < labdata::N_MODELS) loadModel(i, s.place); return true; }
  if (!strncmp(a, "place ", 6)) { loadModel(s.model < 0 ? 0 : s.model, placeOf(a + 6)); return true; }
  if (!strncmp(a, "budget ", 7)) { s.budgetUs = atoi(a + 7) * 1000LL; return true; }
  if (!strncmp(a, "allow ", 6)) { s.allowN = atoi(a + 6); return true; }
  if (!strncmp(a, "starts ", 7)) { s.starts = atoi(a + 7) != 0; return true; }
  return false;
}

void cmd(const char* args) {
  State& s = st();
  char buf[128];
  snprintf(buf, sizeof buf, "%s", args);
  buf[strcspn(buf, "\r\n")] = 0;
  const char* a = buf;
  while (*a == ' ') a++;
  if (!*a) { s.on = !s.on; if (s.on && s.model < 0) loadModel(0, llm::AS_IS); say("[llm] lab %s\n", s.on ? "on" : "off"); return; }
  s.on = true;
  if (!strncmp(a, "bench", 5)) { startBench(); return; }
  if (setting(s, a)) return;
  if (!strncmp(a, "gen", 3)) { if (s.model < 0) loadModel(0, llm::AS_IS); a += 3; while (*a == ' ') a++; startLine(s.seed + 1, *a ? a : nullptr); return; }
  say("[llm] commands: (none) bench model N place flash|ram|float budget MS allow 0|20|100|300 starts 0|1 gen [PROMPT]\n");
}

void input(const Input& in) {
  State& s = st();
  if (!in.tap || s.bench) return;
  if (in.y < 30) { s.on = false; say("[llm] lab off\n"); return; }
  if (in.x < 40 || in.x > 120) {
    const int n = labdata::N_MODELS;
    loadModel((s.model + (in.x < 40 ? n - 1 : 1)) % n, s.place); s.line[0] = 0; return;
  }
  if (!s.generating) startLine(s.seed + 1);
}

static void frameStats() {
  State& s = st();
  const int64_t t = nowUs();
  const int64_t dt = s.lastFrame ? t - s.lastFrame : 0;
  s.lastFrame = t;
  if (!dt || dt > 2000000) return;   // the first frame, or one after the lab was away
  if (s.bench) { s.st.frames++; s.st.frameUs += dt; if (dt > s.st.worstFrameUs) s.st.worstFrameUs = dt; }
  if (!s.fpsWindowStart) s.fpsWindowStart = t;
  s.fpsFrames++; if (dt > s.fpsWorst) s.fpsWorst = dt;
  if (t - s.fpsWindowStart >= 1000000) {
    s.fps = s.fpsFrames * 1e6f / (float)(t - s.fpsWindowStart); s.worstMs = s.fpsWorst / 1000.0f;
    s.fpsWindowStart = t; s.fpsFrames = 0; s.fpsWorst = 0;
  }
}

void tick() {
  State& s = st();
  if (!s.on) return;
  frameStats();
  if (s.bench) benchTick();
  else if (s.generating) runSteps();
}

void draw() {
  using namespace gfx;
  State& s = st();
  clear(C_NAVY);
  textCentered(80, 8, "x", C_LTGRAY);
  textCentered(80, 22, s.model >= 0 ? labdata::MODELS[s.model].name : "-", C_YELLOW);
  textCentered(80, 32, s.bench ? "bench running" : s.generating ? s.status : "tap: new line", C_LTGRAY);
  char lines[6][40];
  const int n = wrap(s.generating ? s.g.text() : s.line, 124, lines, 6);
  for (int i = 0; i < n; i++) text(18, 46 + i * 10, lines[i], C_WHITE);
  char buf[40];
  snprintf(buf, sizeof buf, "%.0f tok/s  ttft %.0f ms", s.lastTokS, s.lastTtftMs);
  textCentered(80, 110, buf, C_MINT);
  snprintf(buf, sizeof buf, "%.0f fps  worst %.0f ms", s.fps, s.worstMs);
  textCentered(80, 120, buf, C_MINT);
  // the ball goes by the clock: a frame that came late shows as a jump
  const float ph = (float)((nowUs() / 1000) % 2000) / 2000.0f;
  const int bx = 50 + (int)(60 * (ph < 0.5f ? ph * 2 : 2 - ph * 2));
  circle(bx, 138, 5, C_ORANGE);
  textCentered(20, 80, "<", C_LTGRAY); textCentered(140, 80, ">", C_LTGRAY);
}

}  // namespace lab
