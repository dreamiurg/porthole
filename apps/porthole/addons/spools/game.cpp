#include "game.h"
#include <stdio.h>
#include "crc32.h"

namespace spools {

void Game::enter(const AppEnter& e) {
  svc_ = e.svc;
  in_ = Input{};
  home_ = false;
  addr_[0] = 0;
  lan_ = spool::LAN_OFF;
  frames_.reset();
  gate_.shown(e.ms);
  if (svc_) svc_->spools_open(e.ms);
}

void Game::leave() {
  if (svc_) svc_->spools_close();
}

void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  in_ = in;
  gate_.filter(in_, ms);
  if (ui::clicked(in_, HOME)) home_ = true;
  if (!reader()) return;
  svc_->spools_update(ms, nowSec);
  lan_ = (spool::Lan)svc_->spools_lan(addr_, sizeof addr_);
}

void Game::render() {
  View v = {};
  v.homeDown = ui::pressing(in_, HOME);
  v.lan = lan_;
  v.addr = addr_;
  pt_spool last;
  if (reader()) {
    v.reader = true;
    v.status = (spool::Status)svc_->spools_status();
    v.hasSalt = svc_->spools_has_salt();
    v.replaced = svc_->spools_replaced();
    v.again = svc_->spools_again();
    v.count = svc_->spools_count();
    if (svc_->spools_at(svc_->spools_newest(), &last)) v.last = &last;
  }
  // Repaint only when something shown changed.
  struct Look { uint8_t reader, status, salt, replaced, homeDown, lan, again, pad; int32_t count; uint32_t seq, addr; };
  static_assert(sizeof(Look) == 20, "hashed as bytes: no padding the compiler may leave unset");
  const Look look = {v.reader, v.status, v.hasSalt, v.replaced, v.homeDown, v.lan, v.again, 0, v.count, v.last ? v.last->seq : 0,
                     os::crc32(addr_, sizeof addr_)};
  frames_.render(nullptr, 0, os::crc32(&look, sizeof look), [&] { draw(v); });
}

void Game::debugPrint() {
  if (!reader()) { printf("[spools reader=0]\nscreen=%s\n", screenName()); return; }
  static const char* const ST[] = {"ready", "reading", "saved", "key_missing", "not_bambu", "failed"};
  static_assert(sizeof ST / sizeof *ST == spool::S_COUNT, "a name per status");
  printf("[spools reader=1 status=%s count=%d salt=%d replaced=%d lan=%s]\nscreen=%s\n", ST[svc_->spools_status()],
         (int)svc_->spools_count(), svc_->spools_has_salt() != 0, svc_->spools_replaced() != 0, spool::lanName(lan_), screenName());
}

}  // namespace spools
