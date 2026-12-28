#include "spin.h"
#include <math.h>
#include <algorithm>
#include "gfx565.h"

namespace earth {
namespace {
constexpr float RAD = 0.01745329252f;
constexpr int DRAG = 4;   // logical px that make a press a drag
}  // namespace

float apart(const Earth::Geo& a, const Earth::Geo& b) {
  const float n = a.lat * RAD, m = b.lat * RAD;
  return acosf(std::clamp(sinf(n) * sinf(m) + cosf(n) * cosf(m) * cosf((b.lon - a.lon) * RAD), -1.f, 1.f)) / RAD;
}

Compass toward(const Earth::Geo& from, const Earth::Geo& to) {
  const float east = remainderf(to.lon - from.lon, 360) * cosf((from.lat + to.lat) / 2 * RAD), north = to.lat - from.lat;
  if (fabsf(east) > fabsf(north)) return east > 0 ? Compass::EAST : Compass::WEST;
  return north > 0 ? Compass::NORTH : Compass::SOUTH;
}

bool Spin::open(const pt_services* svc, const Look& look, const View& at, const Fine* fine) {
  if (!earth_.open(svc, look, fine)) return false;
  goMs_ = 0; glide_.stop(); dragged_ = false;
  turn(at);
  return true;
}

void Spin::turn(const View& to) { earth_.turn(to.middle.lon, std::clamp(to.middle.lat, -pole_, pole_), to.zoom); }

void Spin::go(const View& to, uint32_t over, float arc) {
  from_ = now();
  to_ = to;
  to_.middle.lon = from_.middle.lon + remainderf(to.middle.lon - from_.middle.lon, 360);   // the short way round
  goAt_ = ms_; goMs_ = over; arc_ = arc;
  glide_.stop();
}

void Spin::step(uint32_t ms) {
  const uint32_t dt = ms - ms_;
  const bool went = going();
  ms_ = ms;
  if (went) {
    const float t = std::min(1.f, (float)(ms - goAt_) / goMs_), k = t * t * (3 - 2 * t);
    auto mix = [k](float a, float b) { return k == 1 ? b : a + (b - a) * k; };   // exactly there
    float zoom = mix(from_.zoom, to_.zoom);
    if (arc_ > 0) zoom += (arc_ - (from_.zoom + to_.zoom) / 2) * 4 * k * (1 - k);
    turn({{mix(from_.middle.lon, to_.middle.lon), mix(from_.middle.lat, to_.middle.lat)}, zoom});
  } else if (!held_ && moving()) {
    const Earth::Geo by = glide_.step(dt);
    const Earth::Geo from = now().middle, to = {from.lon + by.lon / earth_.zoom(), from.lat + by.lat / earth_.zoom()}, got = limited(to);
    turn({got, earth_.zoom()});
    if (stay_ && apart(from, got) < apart(from, to) / 4) glide_.stop();   // at rest there, so the next touch is a tap
  }
}

Earth::Geo Spin::limited(const Earth::Geo& to) {
  if (!stay_) return to;
  const Earth::Geo got = stay_(now(), to);
  stopped_ = stopped_ || got.lon != to.lon || got.lat != to.lat;
  return got;
}

void Spin::grab(int x, int y) {
  down_ = now();
  grabX_ = x; grabY_ = y;
}

void Spin::hand(const Input& in, uint32_t ms) {
  if (in.pressed) {
    caught_ = going() || glide_.fast();
    glide_.stop(); dragged_ = stopped_ = false;
    grab(in.x, in.y);
  }
  const int dx = in.x - in.downX, dy = in.y - in.downY;
  const bool pulls = in.down && dx * dx + dy * dy >= DRAG * DRAG;
  if (going()) {   // a drag takes over, but a zoom gets there first
    met_ = true;
    if (!pulls || from_.zoom != to_.zoom || arc_ > 0) return;
    goMs_ = 0;
  }
  if (met_) grab(in.x, in.y);   // the drag starts from where it got to
  met_ = false;
  if (in.tap && held_ && dragged_) { turn(down_); glide_.stop(); }   // a tap that wobbled: it means the place the finger went down on
  held_ = in.down;
  if (pulls) dragged_ = true;
  if (dragged_ && in.down) pull(in, ms);
}

void Spin::pull(const Input& in, uint32_t ms) {
  const float dx = in.x - grabX_, dy = in.y - grabY_, deg = Glide::PULL / down_.zoom;
  if (in.x != in.px || in.y != in.py) {
    const Earth::Geo to = {down_.middle.lon - dx * deg, down_.middle.lat + dy * deg}, got = limited(to);
    turn({got, down_.zoom});
    if (stopped_) {   // the land slipped under the finger: on the way back it follows at once
      grabX_ += (got.lon - to.lon) / deg;
      grabY_ -= (got.lat - to.lat) / deg;
    }
  }
  glide_.follow(in.x - in.px, in.y - in.py, ms - ms_);
}

// ---- leading the finger

bool inSight(const Earth::Spot& s) { return s.front && gfx565::inCircle(s.x, s.y, 15); }
bool inRing(const Earth::Spot& s, bool shown) { return s.front && hypotf(s.x - 240.f, s.y - 240.f) < Lead::RING + (shown ? 8 : -8); }

void Lead::pull(Compass to, uint32_t ms) {
  if (to != to_ || sign_ != Sign::PULL) since_ = ms;
  to_ = to; sign_ = Sign::PULL;
}

void Lead::miss(const Spin& s, const Earth::Geo& place) {
  off();
  settled_ = false;
  if (inRing(s.earth().spot(place.lon, place.lat))) sign_ = Sign::RING;
  else pull(toward(s.now().middle, place), s.ms());
}

void Lead::press(const Spin& s, const Earth::Geo& place) {
  fetches_ = sign_ == Sign::PULL;
  nearest_ = farOff_ = apart(s.now().middle, place);
}

Lead::Step Lead::inward() const {
  return {to_ == Compass::EAST ? -1 : to_ == Compass::WEST ? 1 : 0, to_ == Compass::NORTH ? 1 : to_ == Compass::SOUTH ? -1 : 0};
}

bool Lead::along(const Input& in) const {   // the drag went where the arrow points
  const Step way = inward();
  const int dx = in.x - in.downX, dy = in.y - in.downY;
  return dx * way.x + dy * way.y > std::max(abs(dx), abs(dy)) / 2;
}

// A drag that took the place further off: along the arrow, say. At a pole or a limit the globe does not even move.
bool Lead::wrongWay(const Spin& s, const Input& in, float off) const {
  const float grown = hypotf(in.x - in.downX, in.y - in.downY);
  return s.dragged() && grown > 12 && off - farOff_ > (s.stopped() || fabsf(s.earth().lat()) > s.pole() - 1 ? -0.5f : 4 / s.earth().zoom());
}

Lead::Say Lead::passing(const Spin& s, const Earth::Spot& at) {   // the globe still turns: only what is plain to see
  if (inRing(at, sign_ == Sign::RING)) {
    if (sign_ != Sign::PULL || !s.dragged()) return Say::AS_IT_WAS;
    sign_ = Sign::RING;
    return Say::IN_RING;
  }
  if (sign_ == Sign::PULL || (sign_ == Sign::NONE && inSight(at))) return Say::AS_IT_WAS;
  sign_ = Sign::NONE;
  return Say::NOTHING;
}

Lead::Say Lead::follow(Spin& s, const Input& in, const Earth::Geo& place, bool glows) {
  if (in.down && s.dragged()) turned_ = true;
  if (!turned_) return Say::AS_IT_WAS;
  const bool told = settled_;
  settled_ = !in.down && !s.moving();
  const Earth::Spot at = s.earth().spot(place.lon, place.lat);
  const Say meanwhile = settled_ ? Say::AS_IT_WAS : passing(s, at);
  const float off = apart(s.now().middle, place);
  if (fetches_ && !in.down && off > nearest_ && along(in)) s.halt();   // a quick pull along the arrow stops where the place comes closest
  nearest_ = off;
  if (told || !settled_) return meanwhile;
  return stood(s, in, place, glows);
}

Lead::Say Lead::stood(const Spin& s, const Input& in, const Earth::Geo& place, bool glows) {   // the globe came to rest
  const Earth::Spot at = s.earth().spot(place.lon, place.lat);
  if (glows && inSight(at)) { sign_ = Sign::NONE; return Say::GLOWS; }
  if (inRing(at, sign_ == Sign::RING)) { sign_ = Sign::RING; return Say::IN_RING; }
  const bool wrong = sign_ == Sign::PULL && !along(in) && wrongWay(s, in, nearest_);
  pull(toward(s.now().middle, place), s.ms());
  return wrong && !along(in) ? Say::OTHER_WAY : Say::PULL_IN;   // round the far side the same way is the short one again
}
}  // namespace earth
