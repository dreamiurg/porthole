// The globe seen close, on a finer map (os/api/earth.h): Fifty's states at the play scale, closer, further out and over
// the seams of its windows. Every cell drawn is compared with a slow projection straight from the map's runs, so a
// faster globe can show that it still draws the same.
// Run: make test
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <iterator>
#include <vector>
#include "earth_data.h"
#include "games/fifty/generated/map.h"
#include "gfx565.h"
#include "ground.h"

using namespace fifty;
namespace {
int checks = 0;
uint16_t pixels[gfx565::W * gfx565::H];
constexpr int LAND = earth::OWN + 1;   // + a land's number
struct Plain final : earth::Look {     // a color for each land
  uint16_t ink[LAND + ELSEWHERE + 1];
  Plain() : Look(ink, 0) { for (size_t i = 0; i < std::size(ink); i++) ink[i] = (uint16_t)(1000 + i); }
  uint8_t land(uint8_t id, int, int) const override { return (uint8_t)(LAND + id); }
  uint8_t water(int, int) const override { return earth::OWN; }
  bool keep(int, int) const override { return false; }
} look;
uint8_t around[std::size(earth::NAMES)];
const earth::Fine FINE = {WINDOWS, std::size(WINDOWS), RUNS, MEXICO, around};

std::vector<uint8_t> unpacked(const uint8_t* runs, size_t bytes) {
  std::vector<uint8_t> out;
  for (size_t i = 0; i < bytes; i += 2) out.insert(out.end(), runs[i], runs[i + 1]);
  return out;
}
std::vector<uint8_t> world, sheets[std::size(WINDOWS)];

int landAt(double lon, double lat) {
  for (size_t i = 0; i < std::size(WINDOWS); i++) {
    const earth::Window& w = WINDOWS[i];
    for (double turn : {0., -360., 360.}) {
      const double x = (lon + turn - w.west) * w.scale, y = (w.north - lat) * w.scale;
      if (x >= 0 && y >= 0 && x < w.width && y < w.height) return sheets[i][(size_t)y * w.width + (size_t)x];
    }
  }
  return around[world[(size_t)((90 - lat) * 3) * 1080 + (size_t)(fmod(lon + 540, 360) * 3)]];
}

int exact(const earth::Earth& e, double x, double y) {   // a cell of the glass
  const double RAD = M_PI / 180, r = 120 * e.zoom(), s = sin(e.lat() * RAD), c = cos(e.lat() * RAD);
  const double dx = x - 119.5, dy = 119.5 - y, dz = sqrt(r * r - dx * dx - dy * dy);
  return landAt(e.lon() + atan2(dx, c * dz - s * dy) / RAD, asin((s * dz + c * dy) / r) / RAD);
}

int shown(int land) { return land ? LAND + land : earth::OWN; }
int8_t want[240][240];
template <class F> bool allNear(int x, int y, int r, F ok) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (!ok(want[y + j][x + i])) return false;
  return true;
}

void compare(earth::Earth& e, float lon, float lat, float zoom) {
  e.turn(lon, lat, zoom);
  ground::show(nullptr);
  e.draw();
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) want[y][x] = (int8_t)exact(e, x, y);
  int inland = 0, off = 0;
  for (int y = 3; y < 237; y++) for (int x = 3; x < 237; x++) {
    if (hypot(x - 119.5, y - 119.5) > 118) continue;
    const int shade = pixels[y * 2 * gfx565::W + x * 2] - 1000, land = want[y][x];
    if (allNear(x, y, 3, [&](int other) { return other == land; })) {   // nothing but this land around, or an islet narrower than a cell
      inland++;
      CHECK(shade == shown(land) || (!land && shade == earth::SHELF));
    } else if (shade >= earth::OWN) {   // not a coast's or a border's: that of a land beside it
      off += allNear(x, y, 1, [&](int other) { return shade != shown(other); });
    }
  }
  printf("%6.1f %5.1f x%4.1f: %5d cells inland, %d off\n", e.lon(), e.lat(), e.zoom(), inland, off);
  CHECK(off < 5);
}

void maps() {
  for (size_t i = 0; i < std::size(around); i++) {
    const char* name = earth::NAMES[i];
    auto is = [&](const char* s) { return name && !strcmp(name, s); };
    around[i] = !i || is("United States of America") ? 0 : is("Canada") ? CANADA : is("Mexico") ? MEXICO : ELSEWHERE;
  }
  world = unpacked(earth::RUNS, sizeof earth::RUNS);
  CHECK(world.size() == 1080 * 540);
  for (size_t i = 0; i < std::size(WINDOWS); i++) {
    sheets[i] = unpacked(RUNS + WINDOWS[i].first, WINDOWS[i].bytes);
    CHECK(sheets[i].size() == (size_t)WINDOWS[i].width * WINDOWS[i].height);
  }
}

void views(earth::Earth& e) {
  compare(e, -96, 39, 2.45f);        // the whole country
  compare(e, -96, 39, PLAY);
  compare(e, -84.6f, 43.5f, PLAY);   // the lakes
  compare(e, -122, 48, PLAY);        // out of the window's corner
  compare(e, -71.6f, 41.6f, 3 * PLAY);
  compare(e, -152.4f, 64.3f, PLAY);
  compare(e, -179.9f, 55, PLAY);     // over 180
  compare(e, 171, 60, PLAY);         // over the seam of the far west
  compare(e, -157, 20.5f, PLAY);
  compare(e, 60, -89, PLAY);         // it stops short of the pole
  CHECK(e.lat() > -80);
  compare(e, 10, 89, 1);             // and goes no further out than 2
  CHECK(e.zoom() == earth::FINE_ZOOM && e.lat() < 60);
}

void picks(earth::Earth& e) {
  e.turn(-74.7f, 40.1f, 3 * PLAY);
  const auto s = e.spot(-74.7f, 40.1f);
  CHECK(e.pick(s.x, s.y) == landAt(-74.7, 40.1));
  earth::Earth::Near near[8];
  e.turn(-90, 45, PLAY);
  CHECK(e.near(240, 240, 20, near, 8) >= 1 && near[0].country <= MEXICO);
  e.turn(-76, 23, PLAY);             // islands that only show
  for (int y = 0; y < 480; y += 40) for (int x = 0; x < 480; x += 40)
    for (int i = e.near(x, y, 26, near, 8); i--;) CHECK(near[i].country && near[i].country <= MEXICO);
  uint8_t lit[256] = {};
  e.turn(-99.3f, 31.5f, PLAY);
  const int texas = landAt(-99.35, 31.48);
  lit[texas] = earth::CHOSEN;
  e.draw(lit);
  CHECK(pixels[240 * gfx565::W + 240] == 1000 + earth::CHOSEN);
  e.draw();
  CHECK(pixels[240 * gfx565::W + 240] == 1000 + LAND + texas);
}

struct World final : earth::Look {
  using Look::Look;
  uint8_t land(uint8_t, int, int) const override { return earth::OWN; }
  uint8_t water(int, int) const override { return earth::OWN; }
  bool keep(int, int) const override { return false; }
};
}  // namespace

int main() {
  gfx565::target(pixels);
  maps();
  earth::Earth e;
  CHECK(e.open(nullptr, look, &FINE));
  views(e);
  picks(e);
  const World plain(look.ink, 0);    // closed and opened without it: the world as it was
  e.close();
  CHECK(e.open(nullptr, plain));
  e.turn(-99, 39);
  CHECK(!strcmp(earth::NAMES[e.pick(240, 240)], "United States of America"));
  printf("test_earth_fine: %d checks passed\n", checks);
}
