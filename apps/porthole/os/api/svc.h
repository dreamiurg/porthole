// The services table (services.h) behind the C++ interfaces the shared code takes. A game that plays together holds an
// svc::Radio and gives party::Party what of(e.svc) returns. Header-only.
#pragma once
#include "lan.h"
#include "services.h"

namespace svc {

class Radio final : public lan::Radio {
 public:
  // This table's radio, or nullptr where there is none. Good for as long as this object and the table are.
  lan::Radio* of(const pt_services* s) {
    s_ = s;
    return s->radio_present() ? this : nullptr;
  }
  void start() override { s_->radio_start(); }
  void stop() override { s_->radio_stop(); }
  lan::State state() override { return (lan::State)s_->radio_state(); }
  uint32_t self() override { return s_->radio_self(); }
  void send(const void* data, size_t len, uint32_t to) override { s_->radio_send(data, len, to); }
  size_t recv(void* buf, size_t cap, uint32_t* from) override { return s_->radio_recv(buf, cap, from); }
  int8_t rssi() override { return (int8_t)s_->radio_rssi(); }

 private:
  const pt_services* s_ = nullptr;
};

}  // namespace svc
