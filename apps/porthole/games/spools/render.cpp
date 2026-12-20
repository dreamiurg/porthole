// Spools' look: a workbench at night. Charcoal glass, paper-white IBM Plex Mono, a safety-yellow home key, and the last
// spool as a ring in its own filament colour. Physical px; the home box is logical (the game hit-tests it).
#include <stdio.h>
#include <string.h>
#include "canvas.h"
#include "font.h"
#include "game.h"
#include "generated/fonts.h"
#include "launcher_icon.h"
#include "palette.h"

namespace spools {
using namespace canvas;
namespace {
constexpr uint16_t c565(uint32_t c) { return rgb888_to_565(c); }
constexpr uint16_t BG = c565(0x1E2124), PAPER = c565(0xEDE8DC), DIM = c565(0x8C8A84), RIM = c565(0x55595E);
constexpr uint16_t KEY = c565(0xF2C230), KEY_DOWN = c565(0xB8922A), GOOD = c565(0x7CC47F), WARN = c565(0xF29E4C);
constexpr uint16_t BAD = c565(0xE5675A);
constexpr int CX = 240, RING_X = 150, RING_Y = 245, RING_R = 72, BAND_R = 50, HOLE_R = 26, INFO_X = 240;

uint16_t rgba565(const uint8_t* c) { return c565((uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | c[2]); }
void centered(const font::Font& f, const char* s, int cy, uint16_t c) {
  font::text(f, s, CX - font::textWidth(f, s) / 2, cy - f.lineHeight / 2, c);
}

void home(bool down) {
  const int cx = (HOME.x + HOME.w / 2) * 3, cy = (HOME.y + HOME.h / 2) * 3;
  roundBox({cx - 30, cy - 26, cx + 30, cy + 26}, 8, down ? KEY_DOWN : KEY);
  const int roof[] = {cx, cy - 16, cx + 16, cy - 1, cx - 16, cy - 1};
  poly(roof, 3, BG);
  roundBox({cx - 10, cy - 2, cx + 10, cy + 14}, 0, BG);
}

void status(const View& v) {
  const char* s = "Touch a spool";
  uint16_t c = PAPER;
  switch (v.status) {
    case spool::S_READY: if (!v.hasSalt) s = "Ready, no key"; break;
    case spool::S_READING: s = "Reading..."; c = KEY; break;
    case spool::S_SAVED: s = v.replaced ? "Saved, oldest out" : v.again ? "Saved again" : "Saved"; c = GOOD; break;
    case spool::S_KEY_MISSING: s = "Logged, no key"; c = WARN; break;
    case spool::S_NOT_BAMBU: s = "Not a Bambu tag"; c = BAD; break;
    default: s = "Lifted too soon"; c = BAD; break;
  }
  if (!v.reader) { s = "No reader"; c = BAD; }
  centered(FONT32, s, 125, c);
  if (v.reader && !v.hasSalt) centered(FONT24, "key: USB spoolkey", 160, DIM);
}

// The last spool: a ring of its colour (a second colour as the inner band), and what its tag said beside it.
void last(const View& v) {
  disc(RING_X, RING_Y, RING_R + 3, DIM);   // light enough that a black spool still reads as a ring
  // A tag that was not saved shows no spool, so the one before is not taken for it.
  const bool none = v.status == spool::S_NOT_BAMBU || v.status == spool::S_FAILED;
  const spool::Spool* p = none ? nullptr : v.last;
  const bool ok = p && p->state == spool::OK;
  disc(RING_X, RING_Y, RING_R, ok ? rgba565(p->rgba) : BG);
  disc(RING_X, RING_Y, BAND_R, ok ? rgba565(p->colors > 1 ? p->rgba2 : p->rgba) : BG);
  disc(RING_X, RING_Y, HOLE_R + 3, RIM);
  disc(RING_X, RING_Y, HOLE_R, BG);
  char a[40] = "", b[40] = "", c[40] = "";
  if (!p) {
    snprintf(a, sizeof a, "%s", none ? "Nothing saved" : "Nothing yet");
  } else if (!ok) {
    char uid[15];
    spool::hex(p->uid, p->uidLen, uid);
    snprintf(a, sizeof a, "Tag %s", uid);
    snprintf(b, sizeof b, "needs the key");
  } else {
    char type[17], material[9];
    spool::field(p->type, type);
    spool::field(p->material, material);
    snprintf(a, sizeof a, "%s", type[0] ? type : material);
    snprintf(b, sizeof b, "%u g  %u.%02u mm", p->weight, p->diameter / 100, p->diameter % 100);
    char made[32];
    spool::madeText(p->made, made);
    snprintf(c, sizeof c, "made %.7s", made);   // the year and month
  }
  font::text(FONT24, a, INFO_X, RING_Y - 52, PAPER);
  font::text(FONT24, b, INFO_X, RING_Y - 12, DIM);
  font::text(FONT24, c, INFO_X, RING_Y + 28, DIM);
}

void counts(const View& v) {
  char s[32];
  if (!v.count) snprintf(s, sizeof s, "No spools yet");
  else snprintf(s, sizeof s, "%d spool%s%s", v.count, v.count == 1 ? "" : "s", v.count >= spool::CAP ? " (full)" : "");
  centered(FONT32, s, 355, PAPER);
}

// Where to fetch the log: the board's name and address while it serves, else why not.
void lan(const View& v) {
  if (v.lan == spool::LAN_SERVING) {
    char name[48];
    snprintf(name, sizeof name, "%s", v.addr);
    char* ip = strchr(name, ' ');
    if (ip) *ip++ = 0;
    centered(FONT24, name, 398, KEY);
    if (ip) centered(FONT24, ip, 426, DIM);
  } else if (v.lan == spool::LAN_JOINING) {
    centered(FONT24, "Joining Wi-Fi...", 405, DIM);
  } else if (v.lan == spool::LAN_NO_WIFI) {
    centered(FONT24, "No Wi-Fi: USB only", 405, DIM);
  }
}
}  // namespace

void draw(const View& v) {
  roundBox(FULL, 0, BG);
  home(v.homeDown);
  status(v);
  last(v);
  counts(v);
  lan(v);
}

const gfx::Sprite& icon() { return LAUNCHER_ICON; }

}  // namespace spools
