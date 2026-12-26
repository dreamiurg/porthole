// Both cores for one frame's drawing: run(svc, fn, ctx) (svc: the game's AppEnter::svc) does fn(ctx, 0) here and fn(ctx, 1) on core 0, and returns when both
// are done. For a game whose picture is too much for one core and splits into two halves that never write the same
// bytes (Kaleidoscope: odd and even rows). The worker sleeps between frames; it takes 6 KB of internal RAM from the first
// run() to stop(), which the game calls in leave(). No worker (no room for it beside a wireless update's share, `mem_spare`), the host and the browser: one after the
// other, the same picture. The same while the board joins a wifi network (`alone`): a frame that waited for the worker
// then froze for up to half a second.
#pragma once
#include "services.h"
#ifdef ESP_PLATFORM
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#endif

namespace both {
using Part = void (*)(void* ctx, int part);
#ifdef ESP_PLATFORM
constexpr uint32_t STACK = 6144;
struct Worker { TaskHandle_t task; SemaphoreHandle_t done; Part fn; void* ctx; int wait; };
inline Worker worker = {};
inline std::atomic<bool> alone{false};   // the runtime's (firmware/net.cpp), not a game's
inline void work(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const Part fn = worker.fn;   // null: stop()
    if (fn) fn(worker.ctx, 1);
    xSemaphoreGive(worker.done);
    if (!fn) vTaskDelete(nullptr);
  }
}
inline bool ready(const pt_services* svc) {
  if (worker.task) return true;
  if (worker.wait > 0) { worker.wait--; return false; }
  worker.wait = 120;   // refused below: asked again in a second or two, not every frame
  if (!svc || !svc->mem_spare(STACK)) return false;
  if (!worker.done) worker.done = xSemaphoreCreateBinary();
  if (!worker.done) return false;
  // Just above core 0's idle task, which gets the rest of every frame (its watchdog stays fed); the radio goes first.
  if (xTaskCreatePinnedToCore(work, "both", STACK, nullptr, tskIDLE_PRIORITY + 1, &worker.task, 0) != pdPASS) worker.task = nullptr;
  if (worker.task) worker.wait = 0;
  return worker.task != nullptr;
}
inline void hand(Part fn, void* ctx) { worker.fn = fn; worker.ctx = ctx; xTaskNotifyGive(worker.task); }
inline void run(const pt_services* svc, Part fn, void* ctx) {
  const bool two = !alone && ready(svc);
  if (two) hand(fn, ctx);
  fn(ctx, 0);
  if (two) xSemaphoreTake(worker.done, portMAX_DELAY); else fn(ctx, 1);
}
inline void stop() {
  if (!worker.task) return;
  hand(nullptr, nullptr);
  xSemaphoreTake(worker.done, portMAX_DELAY);
  worker.task = nullptr;
}
#else
inline void run(const pt_services*, Part fn, void* ctx) { fn(ctx, 0); fn(ctx, 1); }
inline void stop() {}
#endif
}  // namespace both
