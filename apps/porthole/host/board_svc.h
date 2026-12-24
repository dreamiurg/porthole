// Several boards in one process, each with a radio of its own. The build's services table (os/services.cpp) has the one
// radio of lan::radio(), as a device does; a BoardSvc is that table with its own radio, for the AppEnter::svc of one
// board of a room. It lives as long as the board's Game. Test-only, host-only.
#pragma once
#include <utility>
#include "host/check.h"
#include "svc.h"

class BoardSvc {
 public:
  explicit BoardSvc(lan::Radio* r) {
    while (at_ < MAX && slot(at_).used) at_++;
    assert(at_ < MAX);
    slot(at_) = {r, true};
  }
  ~BoardSvc() { slot(at_) = {}; }
  BoardSvc(const BoardSvc&) = delete;
  BoardSvc& operator=(const BoardSvc&) = delete;
  void use(lan::Radio* r) { slot(at_).radio = r; }
  const pt_services* svc() const { return table(at_, std::make_integer_sequence<int, MAX>()); }

 private:
  static constexpr int MAX = 8;   // boards alive at once
  struct Slot { lan::Radio* radio = nullptr; bool used = false; };
  static Slot& slot(int i) { static Slot s[MAX]; return s[i]; }
  // A plain C function has no board to look at, so each slot has functions of its own.
  template <int I> static pt_services make() {
    pt_services t = *pt_services_table();
    t.radio_present = [] { return (int32_t)(slot(I).radio != nullptr); };
    t.radio_start = [] { slot(I).radio->start(); };
    t.radio_stop = [] { slot(I).radio->stop(); };
    t.radio_state = [] { return (int32_t)slot(I).radio->state(); };
    t.radio_self = [] { return slot(I).radio->self(); };
    t.radio_send = [](const void* data, size_t len, uint32_t to) { slot(I).radio->send(data, len, to); };
    t.radio_recv = [](void* buf, size_t cap, uint32_t* from) { return slot(I).radio->recv(buf, cap, from); };
    t.radio_rssi = [] { return (int32_t)slot(I).radio->rssi(); };
    return t;
  }
  template <int... I> static const pt_services* table(int at, std::integer_sequence<int, I...>) {
    static const pt_services t[] = {make<I>()...};
    return &t[at];
  }
  int at_ = 0;
};
