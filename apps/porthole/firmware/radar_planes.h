// Radar's plain logic: what the board asks adsb.fi and adsbdb.com, and what it makes of their answers. No radio and no
// Arduino, so host/test_radar_feed.cpp runs all of it with the same ArduinoJson the board uses (host/vendor/). Both
// answers come from outside: every field may be missing, of another type or out of range.
#pragma once
#include <ArduinoJson.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "air.h"

// The host's copy and platformio.ini's lib_deps are updated together.
static_assert(ARDUINOJSON_VERSION_MAJOR == 7 && ARDUINOJSON_VERSION_MINOR == 4 && ARDUINOJSON_VERSION_REVISION == 2);

namespace net::planes {
inline constexpr double KM_PER_DEG = 111.0, DEG = M_PI / 180;

struct Spot { double lat, lon; };

// This fetch's nearest planes, nearest first, with their positions.
struct Seen { air::Plane p; float d2; double lat, lon; };
struct Nearest {
  Seen at[air::MAX_PLANES];
  int n = 0;
  void keep(const Seen& s) {   // when full the farthest falls off
    int to = n;
    while (to > 0 && at[to - 1].d2 > s.d2) to--;
    if (to >= air::MAX_PLANES) return;
    const int kept = n < air::MAX_PLANES ? n : air::MAX_PLANES - 1;
    memmove(at + to + 1, at + to, (size_t)(kept - to) * sizeof *at);
    at[to] = s;
    n = kept + 1;
  }
};

// The routes seen.
// ponytail: a 32-callsign round-robin cache; grow it if a busy hub's sky keeps evicting routes it still shows.
struct Route { char call[9]; char route[8]; };
struct Routes {
  Route at[32];
  int next = 0;
  const Route* find(const char* call) const {
    for (const Route& r : at)
      if (r.call[0] && !strcmp(r.call, call)) return &r;
    return nullptr;
  }
  void remember(const char* call, const char* route) {   // route "" = none known (a 404 or an unlikely one)
    Route& r = at[next];
    next = (next + 1) % (int)(sizeof at / sizeof at[0]);
    snprintf(r.call, sizeof r.call, "%s", call);
    snprintf(r.route, sizeof r.route, "%s", route);
  }
};

// Home leaves the device rounded to 2 decimals (~1 km), the only thing about the household that does. dist: nautical miles.
inline void planesUrl(char (&url)[112], const Spot& home, float km) {
  const float nm = km / 1.852f;
  snprintf(url, sizeof url, "https://opendata.adsb.fi/api/v3/lat/%.2f/lon/%.2f/dist/%d", home.lat, home.lon,
           (int)ceilf(nm < 1 ? 1 : nm > 250 ? 250 : nm));
}
inline bool plainCall(const char* call) {   // nothing odd goes into a URL
  for (; *call; call++)
    if (!isalnum((unsigned char)*call)) return false;
  return true;
}

// The rest of a plane: callsign (space-padded in adsb.fi's answer), altitude and kind.
inline void describe(JsonObject a, air::Plane& p) {
  const char* fl = a["flight"] | "";
  while (*fl == ' ') fl++;
  size_t n = strnlen(fl, sizeof p.call - 1);
  while (n && fl[n - 1] == ' ') n--;
  memcpy(p.call, fl, n);
  p.call[n] = 0;
  JsonVariant baro = a["alt_baro"], geom = a["alt_geom"];
  auto ft = [](double v) { return v > -2000 && v < 100000 ? (int32_t)lround(v) : air::NO_ALT; };   // NaN/inf: none
  p.altFt = baro.is<double>() ? ft(baro.as<double>()) : geom.is<double>() ? ft(geom.as<double>()) : air::NO_ALT;
  const char* cat = a["category"] | "";
  p.kind = ((a["dbFlags"] | 0) & 1) ? air::K_MILITARY
           : (!strcmp(cat, "A1") || !strcmp(cat, "A2")) ? air::K_SMALL : air::K_AIRLINER;
}

// One adsb.fi aircraft as a plane around home; false if it has no position or is on the ground.
inline bool toPlane(JsonObject a, const Spot& home, Seen& s) {
  if (!a["lat"].is<double>() || !a["lon"].is<double>()) return false;
  JsonVariant baro = a["alt_baro"];
  if (baro.is<const char*>() && !strcmp(baro.as<const char*>(), "ground")) return false;
  s = Seen{};
  s.lat = a["lat"].as<double>();
  s.lon = a["lon"].as<double>();
  if (!(fabs(s.lat) <= 90 && fabs(s.lon) <= 180)) return false;   // network data: also refuses NaN and infinity
  double dlon = s.lon - home.lon;
  if (dlon > 180) dlon -= 360; else if (dlon < -180) dlon += 360;   // across the antimeridian
  s.p.eastKm = (float)(dlon * KM_PER_DEG * cos(home.lat * DEG));   // flat earth: fine for a few hundred km
  s.p.northKm = (float)((s.lat - home.lat) * KM_PER_DEG);
  s.d2 = s.p.eastKm * s.p.eastKm + s.p.northKm * s.p.northKm;
  s.p.trackDeg = a["track"].is<float>() ? a["track"].as<float>() : a["true_heading"] | 0.0f;
  const float gs = a["gs"] | 0.0f;
  s.p.knots = (uint16_t)(gs < 0 ? 0 : gs > 65535 ? 65535 : gs);
  describe(a, s.p);
  return true;
}

// adsb.fi's answer into `out`. False, with `out` as it was, when it is no list of aircraft.
template <class In>
bool readPlanes(In& in, ArduinoJson::Allocator* mem, const Spot& home, Nearest& out, DeserializationError& e) {
  JsonDocument filter(mem), doc(mem);
  JsonObject f = filter["ac"].add<JsonObject>();
  for (const char* k : {"lat", "lon", "track", "true_heading", "gs", "alt_baro", "alt_geom", "flight", "category", "dbFlags"})
    f[k] = true;
  e = deserializeJson(doc, in, DeserializationOption::Filter(filter));
  if (e || !doc["ac"].is<JsonArray>()) return false;
  out.n = 0;
  Seen s;
  for (JsonObject a : doc["ac"].as<JsonArray>())
    if (toPlane(a, home, s)) out.keep(s);
  return true;
}

inline double centralAngle(double la1, double lo1, double la2, double lo2) {
  const double c = sin(la1) * sin(la2) + cos(la1) * cos(la2) * cos(lo2 - lo1);
  return acos(c < -1 ? -1 : c > 1 ? 1 : c);
}
inline double bearing(double la1, double lo1, double la2, double lo2) {
  return atan2(sin(lo2 - lo1) * cos(la2), cos(la1) * sin(la2) - sin(la1) * cos(la2) * cos(lo2 - lo1));
}
// Airlines reuse flight numbers, and adsbdb can name another day's route: trusted only with the plane within 200 km of
// the origin-destination great circle and not past the destination. Airports without coordinates: trusted.
inline bool onRoute(const Seen& s, JsonObject o, JsonObject d) {
  if (!o["latitude"].is<double>() || !o["longitude"].is<double>() || !d["latitude"].is<double>() ||
      !d["longitude"].is<double>())
    return true;
  const double alat = o["latitude"].as<double>() * DEG, alon = o["longitude"].as<double>() * DEG;
  const double blat = d["latitude"].as<double>() * DEG, blon = d["longitude"].as<double>() * DEG;
  const double plat = s.lat * DEG, plon = s.lon * DEG, max = 200.0 / 6371.0;
  const double ap = centralAngle(alat, alon, plat, plon), ab = centralAngle(alat, alon, blat, blon);
  const double xt = asin(sin(ap) * sin(bearing(alat, alon, plat, plon) - bearing(alat, alon, blat, blon)));
  return fabs(xt) <= max && ap <= ab + max;
}

// adsbdb's answer for the plane `s`: "SEA-SFO", or "" when it names no route or an unlikely one.
template <class In>
void readRoute(In& in, ArduinoJson::Allocator* mem, const Seen& s, char (&route)[8]) {
  route[0] = 0;
  JsonDocument filter(mem), doc(mem);
  for (const char* airport : {"origin", "destination"})
    for (const char* k : {"iata_code", "latitude", "longitude"}) filter["response"]["flightroute"][airport][k] = true;
  if (deserializeJson(doc, in, DeserializationOption::Filter(filter))) return;
  JsonObject o = doc["response"]["flightroute"]["origin"], d = doc["response"]["flightroute"]["destination"];
  const char* oc = o["iata_code"] | "";
  const char* dc = d["iata_code"] | "";
  if (strlen(oc) == 3 && strlen(dc) == 3 && onRoute(s, o, d)) snprintf(route, sizeof route, "%.3s-%.3s", oc, dc);
}
}  // namespace net::planes
