// The services table (services.h) behind the C++ interfaces the shared code takes. A game that plays together passes
// svc::radio(e.svc) to party::Party where it passed lan::radio(). Header-only.
#pragma once
#include "lan.h"
#include "services.h"

namespace svc {

class Radio final : public lan::Radio {
 public:
  void start() override { s_->radio_start(); }
  void stop() override { s_->radio_stop(); }
  lan::State state() override { return (lan::State)s_->radio_state(); }
  uint32_t self() override { return s_->radio_self(); }
  void send(const void* data, size_t len, uint32_t to) override { s_->radio_send(data, len, to); }
  size_t recv(void* buf, size_t cap, uint32_t* from) override { return s_->radio_recv(buf, cap, from); }
  int8_t rssi() override { return (int8_t)s_->radio_rssi(); }

 private:
  friend lan::Radio* radio(const pt_services* s);
  const pt_services* s_ = nullptr;
};

// The table's radio, or nullptr where there is none, as lan::radio() says it. One object: the device has one table.
inline lan::Radio* radio(const pt_services* s) {
  static Radio r;
  r.s_ = s;
  return s && s->radio_present() ? &r : nullptr;
}

}  // namespace svc
