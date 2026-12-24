// What the Spools add-on (addons/spools/) sees of the spool scanner: the spools it logged, what the last tag was, and
// how far its page on the home network is. The scanner itself (the reader, the log's flash, the server and the serial
// commands) is not an app's: os/spool_scanner.h.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace spool {

// A logged spool's state (pt_spool, services.h).
enum State : uint8_t { OK = 1, KEY_MISSING = 2 };   // a Bambu tag read; a tag logged by its UID only (no salt yet)

constexpr int CAP = 128;               // the log's spools at most
constexpr const char* NS = "spools";   // the log's namespace (os/nvs_stores.h: nvs2)

void hex(const uint8_t* p, int n, char* out);   // upper case, 2n chars and a NUL
void madeText(const char (&made)[16], char out[32]);   // the tag's "2022_10_15_09_36" as "2022-10-15T09:36"
template <size_t N> void field(const char (&f)[N], char (&out)[N + 1]) {   // a fixed-size field as text
  memcpy(out, f, N);
  out[N] = 0;
}

// The LAN export: while the app is open and lit the board joins the saved wifi and serves /spools.json and /spools.csv.
enum Lan : uint8_t { LAN_OFF, LAN_NO_WIFI, LAN_JOINING, LAN_SERVING, LAN_COUNT };
inline const char* lanName(Lan l) {   // the sim's and the debug line's names
  static const char* const N[LAN_COUNT] = {"off", "nowifi", "joining", "serving"};
  return l < LAN_COUNT ? N[l] : "?";
}
// What the screen shows about the last tag.
enum Status : uint8_t { S_READY, S_READING, S_SAVED, S_KEY_MISSING, S_NOT_BAMBU, S_FAILED, S_COUNT };

}  // namespace spool
