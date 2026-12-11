// Demo mode's storage (shell/demo.cpp): a meetup table where strangers play. Every profile and game save lives in
// RAM only and is gone at a reboot or when the mode is switched off, so the kids' own profiles and saves on flash are
// never read or written. The device's settings ("sys": brightness, sound, the demo switch itself) still go to flash.
#pragma once
#include <stdint.h>
#include <string.h>
#include "profiles.h"

namespace shell {
class DemoStore : public Store {
 public:
  void attach(Store* real) { real_ = real; }
  void clear() { for (Entry& e : e_) e.used = false; }
  size_t load(const char* ns, const char* key, void* buf, size_t max) override {
    failed_ = false;
    if (passes(ns)) { const size_t n = real_->load(ns, key, buf, max); failed_ = real_->failed(); return n; }
    const Entry* e = find(ns, key);
    if (!e || e->len > max) return 0;
    memcpy(buf, e->data, e->len); return e->len;
  }
  bool save(const char* ns, const char* key, const void* data, size_t len) override {
    if (passes(ns)) return real_->save(ns, key, data, len);
    if (len > BLOB_MAX || strlen(ns) >= sizeof e_[0].ns || strlen(key) >= sizeof e_[0].key) return false;
    Entry* e = find(ns, key);
    for (Entry& x : e_) if (!e && !x.used) e = &x;
    if (!e) return false;   // full: the game plays on from RAM, as after any failed write
    strcpy(e->ns, ns); strcpy(e->key, key);
    memcpy(e->data, data, len); e->len = (uint16_t)len; e->used = true;
    return true;
  }
  bool failed() const override { return failed_; }
  void erase(const char* ns, const char* key) override {
    if (passes(ns)) { real_->erase(ns, key); return; }
    if (Entry* e = find(ns, key)) e->used = false;
  }

 private:
  bool failed_ = false;
  struct Entry { char ns[16], key[16]; uint16_t len; bool used; uint8_t data[BLOB_MAX]; };
  static constexpr int SLOTS = 24;   // the guest's record, Kid news, the migration marks and six games, with room
  static bool passes(const char* ns) { return !strcmp(ns, "sys"); }
  Entry* find(const char* ns, const char* key) {
    for (Entry& e : e_) if (e.used && !strcmp(e.ns, ns) && !strcmp(e.key, key)) return &e;
    return nullptr;
  }
  Store* real_ = nullptr;
  Entry e_[SLOTS] = {};
};
}  // namespace shell
