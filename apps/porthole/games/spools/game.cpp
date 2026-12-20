#include "game.h"
#include <stdio.h>
#include "crc32.h"

namespace spools {

void Game::enter(const AppEnter& e) {
  in_ = Input{};
  home_ = false;
  addr_[0] = 0;
  lan_ = spool::LAN_OFF;
  frames_.reset();
  gate_.shown(e.ms);
  if (spool::Station* s = spool::station()) s->open(e.ms);
}

void Game::leave() {
  if (spool::Station* s = spool::station()) s->close();
}

void Game::update(uint32_t nowSec, uint32_t ms, const Input& in) {
  in_ = in;
  gate_.filter(in_, ms);
  if (ui::clicked(in_, HOME)) home_ = true;
  spool::Station* s = spool::station();
  if (!s) return;
  s->update(ms, nowSec);
  lan_ = s->lan(addr_, sizeof addr_);
}

void Game::render() {
  const spool::Station* s = spool::station();
  const int newest = s ? s->log().newest() : -1;
  const bool homeDown = ui::pressing(in_, HOME);
  const View v = {s != nullptr, s ? s->status() : spool::S_READY, s && s->hasSalt(), s && s->replaced(), homeDown,
                  s ? s->log().count() : 0, newest >= 0 ? &s->log().at(newest) : nullptr, lan_, addr_};
  // Repaint only when something shown changed.
  struct Look { uint8_t reader, status, salt, replaced, homeDown, lan, pad[2]; int32_t count; uint32_t seq, addr; };
  static_assert(sizeof(Look) == 20, "hashed as bytes: no padding the compiler may leave unset");
  const Look look = {v.reader, v.status, v.hasSalt, v.replaced, v.homeDown, v.lan, {}, v.count, v.last ? v.last->seq : 0,
                     os::crc32(addr_, sizeof addr_)};
  frames_.render(nullptr, 0, os::crc32(&look, sizeof look), [&] { draw(v); });
}

void Game::debugPrint() {
  const spool::Station* s = spool::station();
  if (!s) { printf("[spools reader=0]\nscreen=%s\n", screenName()); return; }
  static const char* const ST[] = {"ready", "reading", "saved", "key_missing", "not_bambu", "failed"};
  static_assert(sizeof ST / sizeof *ST == spool::S_COUNT, "a name per status");
  static const char* const LAN[] = {"off", "nowifi", "joining", "serving"};
  static_assert(sizeof LAN / sizeof *LAN == spool::LAN_COUNT, "a name per LAN state");
  printf("[spools reader=1 status=%s count=%d salt=%d replaced=%d lan=%s]\nscreen=%s\n", ST[s->status()],
         s->log().count(), s->hasSalt(), s->replaced(), LAN[lan_], screenName());
}

}  // namespace spools
