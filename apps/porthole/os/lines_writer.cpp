#include "lines_writer.h"
#include <atomic>
#include <new>
#include <string.h>
#include "llm.h"
#include "utf8.h"
#include "llm/generated/kiwi.h"   // llm/embed.py: the Makefile and the PlatformIO pre-script write it
#ifdef ESP_PLATFORM
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#elif !defined(__EMSCRIPTEN__)
#include <thread>
#endif

namespace lines {
namespace {

constexpr int MAX_SEQ = 128;   // the KV cache's length: any start (at most 96 tokens) and a line, cut to fit
// ~5 KB in PSRAM beside the model's state, so the request and the line take no static internal RAM. The writer reads
// the request and writes the line only while g_alive; the loop touches them only while it is not.
struct Engine {
  llm::Model m; llm::Tokenizer t; llm::Allow allow; llm::Gen gen;
  bool loaded;
  char start[96];
  llm::Settings set;
};
Engine* g_engine = nullptr;
std::atomic<uint8_t> g_state{IDLE};
std::atomic<bool> g_cancel{false}, g_alive{false};
std::atomic<int> g_shown{0};   // the bytes of the line written so far, which no later token changes

void freeEngine() {
  if (!g_engine) return;
  g_engine->m.release(); g_engine->t.release();
  g_engine->~Engine(); llm::unram(g_engine); g_engine = nullptr;
}

bool load(Engine& e) {   // the model's state and the tokenizer, once; the weights stay where they are
  if (!e.loaded) e.loaded = e.m.load(KIWI, sizeof KIWI, MAX_SEQ) && e.t.load(TOKENIZER, sizeof TOKENIZER, e.m.config().vocab);
  return e.loaded;
}

void write() {   // the writer: one line
  Engine& e = *g_engine;
  uint8_t end = FAILED;
  if (load(e)) {
    e.gen.start(e.m, e.t, e.start, e.set, e.allow);
    while (!g_cancel.load(std::memory_order_relaxed) && e.gen.step() >= 0) {
      g_shown.store(e.gen.wholeWords(), std::memory_order_release);
#ifdef HOST_BUILD
      if (test::onToken) test::onToken();
#endif
    }
    end = READY;
  }
  uint8_t working = WORKING;   // a cancel() already said IDLE: leave it
  g_state.compare_exchange_strong(working, end);
  g_alive.store(false, std::memory_order_release);
}

#ifdef ESP_PLATFORM
// Idle priority on core 0, as the radio's jobs: it time-slices with IDLE0, so a line never starves the task watchdog.
void task(void*) { write(); vTaskDelete(nullptr); }
bool spawn() { return xTaskCreatePinnedToCore(task, "porthole-llm", 6144, nullptr, tskIDLE_PRIORITY, nullptr, 0) == pdPASS; }
void join() { while (g_alive.load(std::memory_order_acquire)) vTaskDelay(1); }
#elif defined(__EMSCRIPTEN__)
bool spawn() { write(); return true; }   // no threads in the browser build: a line there is ~20 ms
void join() {}
#else
// Detached, as the board's task: a sim that exits with a line written and no stop() must not abort on a joinable thread.
bool spawn() {
  if (test::threaded) std::thread(write).detach();
  else write();
  return true;
}
void join() { while (g_alive.load(std::memory_order_acquire)) std::this_thread::yield(); }
#endif

}  // namespace

bool ask(const Ask& a) {
  // A writer that said READY or FAILED has only its last store left: wait it out, so a line asked for at once after
  // the last one is never refused. One still writing, or cancelled and not yet stopped, is busy.
  if (g_alive.load(std::memory_order_acquire) && (state() == WORKING || state() == IDLE)) return false;
  join();
  if (!g_engine) {
    void* p = llm::ram(sizeof(Engine));
    if (!p) return false;
    g_engine = new (p) Engine();
  }
  Engine& e = *g_engine;
  utf8::copy(e.start, sizeof e.start, a.start ? a.start : "");
  e.set = llm::Settings{};
  e.set.seed = a.seed;
  e.set.maxNew = a.maxTokens;
  e.allow.set(a.words, a.words ? a.nWords : 0);
  g_cancel.store(false);
  g_shown.store(0);
  g_state.store(WORKING);
  g_alive.store(true, std::memory_order_release);
  if (spawn()) return true;
  g_alive.store(false); g_state.store(IDLE);
  return false;
}

State state() { return (State)g_state.load(std::memory_order_acquire); }
const char* line() { return state() == READY ? g_engine->gen.text() : ""; }   // the writer is done with it

int sofar(char* out, int n) {
  int len = 0;
  const State st = state();
  if (n <= 0) return 0;
  if (st == WORKING || st == READY) {
    len = g_shown.load(std::memory_order_acquire);
    if (len > n - 1) len = n - 1;
    memcpy(out, g_engine->gen.text(), len);
  }
  out[len] = 0;
  return len;
}

void cancel() {
  g_state.store(IDLE);
  g_cancel.store(true);
}

void stop() {
  cancel();
  join();
  freeEngine();
}

}  // namespace lines
