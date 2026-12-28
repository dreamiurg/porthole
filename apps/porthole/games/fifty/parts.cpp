#include "parts.h"
#include <math.h>
#include <algorithm>
#include <iterator>

namespace fifty {
namespace {
using Geo = earth::Earth::Geo;
constexpr float RAD = 0.01745329252f;
// Along the shores and borders, by eye: what the keys show.
constexpr Geo SHORE48[] = {
  {-124.7f, 48.4f}, {-123, 49}, {-95.2f, 49}, {-89.5f, 48}, {-84.5f, 46.5f}, {-83.4f, 45}, {-82.5f, 43}, {-83.2f, 41.9f}, {-79, 42.8f}, {-76.5f, 43.6f},
  {-74.8f, 45}, {-71.5f, 45}, {-69.2f, 47.4f}, {-68, 47.3f}, {-67, 44.8f}, {-70.5f, 43.3f}, {-70, 41.7f}, {-74, 40.5f}, {-75.5f, 38}, {-75.6f, 35.3f},
  {-78, 33.9f}, {-81.2f, 31.7f}, {-81.4f, 30.5f}, {-80.1f, 27}, {-80.5f, 25.2f}, {-81.8f, 26.1f}, {-82.8f, 28}, {-84, 30}, {-85.3f, 29.7f}, {-89.2f, 30.2f},
  {-89.4f, 29.1f}, {-94, 29.7f}, {-97.2f, 27.7f}, {-97.3f, 25.9f}, {-99.2f, 26.5f}, {-101, 29.5f}, {-103.2f, 29}, {-104.8f, 30.6f}, {-106.5f, 31.8f}, {-111, 31.4f},
  {-114.8f, 32.6f}, {-117.1f, 32.5f}, {-120.6f, 34.6f}, {-122, 36.8f}, {-124, 39.5f}, {-124.3f, 42.8f}, {-124, 46.2f}};
constexpr Geo SHORE_ALASKA[] = {
  {-141, 69.6f}, {-150, 70.5f}, {-156.5f, 71.3f}, {-163, 69.5f}, {-166.5f, 68.3f}, {-162, 66.6f}, {-168, 65.6f}, {-166, 64.5f}, {-161, 64.5f}, {-165, 62},
  {-162, 59.8f}, {-158, 58.7f}, {-162, 55.8f}, {-168, 53.4f}, {-159, 55.7f}, {-154, 58}, {-151.5f, 60.3f}, {-150, 59.6f}, {-145, 60.4f}, {-140, 59.7f},
  {-135.5f, 57.2f}, {-131, 54.8f}, {-130, 56}, {-135, 59.6f}, {-141, 60.3f}};
struct Outline { const Geo* at; int n; float west, north, east, south, tall; };   // tall: a degree north to one east, there
constexpr Outline OUTLINES[] = {{SHORE48, std::size(SHORE48), -124.7f, 49, -67, 25.2f, 1.28f}, {SHORE_ALASKA, std::size(SHORE_ALASKA), -168, 71.3f, -130, 53.4f, 2.1f}};

// Around them, no bay cut in, so a pull from one shore to another is never caught: the middle of the map stays inside.
// Alaska's ends where its long chain of islands begins.
constexpr Geo AROUND48[] = {{-124.7f, 48.4f}, {-123, 49}, {-95.2f, 49.3f}, {-69.2f, 47.4f}, {-67, 44.8f}, {-80.1f, 25.2f}, {-97.3f, 25.9f}, {-117.1f, 32.5f}, {-120.6f, 34.6f}, {-124.4f, 40.4f}};
constexpr Geo AROUND_ALASKA[] = {{-141, 69.6f}, {-156.5f, 71.3f}, {-166.5f, 68.3f}, {-168, 65.6f}, {-168, 53.4f}, {-131, 54.8f}, {-130, 56}};
constexpr Geo AROUND_HAWAII[] = {{-159.8f, 22.1f}, {-156.3f, 21.2f}, {-155, 19.6f}, {-155.8f, 19}};
struct Shore { const Geo* at; int n; Geo middle; };
constexpr Shore SHORES[] = {{AROUND48, std::size(AROUND48), {-96, 38}}, {AROUND_ALASKA, std::size(AROUND_ALASKA), {-150, 63}}, {AROUND_HAWAII, std::size(AROUND_HAWAII), {-157.4f, 20.6f}}};

Geo near(const Shore& s, const Geo& g) { return {s.middle.lon + remainderf(g.lon - s.middle.lon, 360), g.lat}; }   // Alaska runs on past 180

struct Off { Geo from; float by; };   // the nearest place inside, and how far away it is; degrees
Off off(const Shore& s, const Geo& at) {
  const float narrow = cosf(at.lat * RAD);
  bool inside = false;
  Off best = {at, 1e9f};
  for (int i = 0; i < s.n; i++) {
    const Geo &a = s.at[i], &b = s.at[(i + 1) % s.n];
    if ((a.lat <= at.lat) != (b.lat <= at.lat) && at.lon < a.lon + (at.lat - a.lat) / (b.lat - a.lat) * (b.lon - a.lon)) inside = !inside;
    const float ex = (b.lon - a.lon) * narrow, ey = b.lat - a.lat, px = (at.lon - a.lon) * narrow, py = at.lat - a.lat;
    const float t = std::clamp((px * ex + py * ey) / (ex * ex + ey * ey), 0.f, 1.f), far = hypotf(px - t * ex, py - t * ey);
    if (far < best.by) best = {{a.lon + t * (b.lon - a.lon), a.lat + t * ey}, far};
  }
  return inside ? Off{at, 0} : best;
}
}  // namespace

Part partOf(const Geo& at) {
  int nearest = 0;
  float least = 1e9f;
  for (int i = 0; i < (int)std::size(SHORES); i++) if (const float by = off(SHORES[i], near(SHORES[i], at)).by; by < least) { least = by; nearest = i; }
  return (Part)nearest;
}

Geo stay(const earth::View& now, const Geo& to) {
  const Shore& s = SHORES[(int)partOf(now.middle)];
  const Geo want = near(s, to), at = near(s, now.middle);
  const Off out = off(s, want);
  const float was = off(s, at).by, most = std::min(2.f, 10 / now.zoom);   // degrees
  if (out.by <= was) return to;   // a flight may have ended further out: from there it only gets nearer
  const float by = std::max(was, std::min(most, was + (out.by - was) * std::max(0.f, 1 - was / most))), k = by / out.by;
  const Geo slid = {out.from.lon + (want.lon - out.from.lon) * k, out.from.lat + (want.lat - out.from.lat) * k};
  const float narrow = cosf(at.lat * RAD);
  auto across = [&](const Geo& a, const Geo& b) { return (a.lon - at.lon) * (b.lon - at.lon) * narrow * narrow + (a.lat - at.lat) * (b.lat - at.lat); };
  const bool back = across(want, s.middle) > 0, along = across(slid, want) > 0.75f * sqrtf(across(slid, slid) * across(want, want));
  if (back || along) return slid;   // toward the others, or much as the shore runs
  auto between = [](float x, float a, float b) { return std::clamp(x, std::min(a, b), std::max(a, b)); };   // out to sea: a pull to the side never slides it far up a slanting shore
  const Geo got = {between(slid.lon, at.lon, want.lon), between(slid.lat, at.lat, want.lat)};
  return off(s, got).by > std::max(was, most) ? at : got;
}

void eachRun(Part part, int size, const std::function<void(int, int, int)>& run) {
  const Outline& s = OUTLINES[(int)part];
  const float k = size / std::max(s.east - s.west, (s.north - s.south) * s.tall), left = (size - (s.east - s.west) * k) / 2;
  const int high = (int)((s.north - s.south) * s.tall * k), top = (size - high) / 2;
  for (int y = 0; y < high; y++) {
    const float lat = s.north - (y + 0.5f) / (s.tall * k);
    float cuts[20];
    int n = 0;
    for (int i = 0; i < s.n; i++) {
      const Geo &p = s.at[i], &q = s.at[(i + 1) % s.n];
      if ((p.lat <= lat) != (q.lat <= lat) && n < (int)std::size(cuts)) cuts[n++] = left + (p.lon + (lat - p.lat) / (q.lat - p.lat) * (q.lon - p.lon) - s.west) * k;
    }
    std::sort(cuts, cuts + n);
    for (int i = 0; i + 1 < n; i += 2) run(top + y, (int)lroundf(cuts[i]), (int)lroundf(cuts[i + 1]));
  }
}
}  // namespace fifty
