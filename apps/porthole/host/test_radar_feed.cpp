// Radar's reads of adsb.fi and adsbdb.com (firmware/radar_planes.h) with the board's ArduinoJson: a plane around home, the
// nearest ones, and which routes are believed. The answers come from outside, so most of this is bad ones.
#include "host/check.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "firmware/radar_planes.h"

using namespace net::planes;

namespace {
struct Heap : ArduinoJson::Allocator {
  void* allocate(size_t n) override { return malloc(n); }
  void deallocate(void* p) override { free(p); }
  void* reallocate(void* p, size_t n) override { return realloc(p, n); }
} heap;
struct Full : ArduinoJson::Allocator {   // no memory left
  void* allocate(size_t) override { return nullptr; }
  void deallocate(void*) override {}
  void* reallocate(void*, size_t) override { return nullptr; }
} full;

const Spot HOME{47.5, -122.25};
bool near(double a, double b, double by = 0.01) { return fabs(a - b) <= by; }

bool read(const std::string& body, Nearest& out, const Spot& home = HOME) {
  DeserializationError e;
  return readPlanes(body, &heap, home, out, e);
}
int count(const std::string& aircraft) {   // planes in an answer with these aircraft
  Nearest out{};
  assert(read("{\"ac\":[" + aircraft + "]}", out));
  return out.n;
}
air::Plane plane(const std::string& fields) {   // one aircraft at home with these fields
  Nearest out{};
  assert(read("{\"ac\":[{\"lat\":47.5,\"lon\":-122.25" + (fields.empty() ? "" : "," + fields) + "}]}", out) && out.n == 1);
  return out.at[0].p;
}

void aroundHome() {
  Nearest out{};
  assert(read(R"({"now":1,"ac":[{"hex":"a1","flight":"ASA123  ","lat":48.5,"lon":-122.25,"alt_baro":12000,"alt_geom":12500,
      "gs":431.7,"track":271.5,"true_heading":90,"category":"A3","dbFlags":0}],"total":1})", out));
  assert(out.n == 1);
  const Seen& s = out.at[0];
  assert(s.lat == 48.5 && s.lon == -122.25);
  assert(near(s.p.northKm, 111) && near(s.p.eastKm, 0) && near(s.d2, 111 * 111, 1));
  assert(s.p.trackDeg == 271.5f && s.p.knots == 431 && s.p.altFt == 12000 && s.p.kind == air::K_AIRLINER);
  assert(!strcmp(s.p.call, "ASA123") && !s.p.route[0]);
  // East shrinks with the latitude, and the antimeridian is no wall: 0.2 degrees either way.
  assert(read(R"({"ac":[{"lat":60,"lon":-179.9}]})", out, {60, 179.9}) && near(out.at[0].p.eastKm, 11.1));
  assert(read(R"({"ac":[{"lat":60,"lon":179.9}]})", out, {60, -179.9}) && near(out.at[0].p.eastKm, -11.1));
}

void placeless() {   // no position, a wrong one, or on the ground: not a plane
  assert(count("") == 0);
  for (const char* a : {"{}", "null", "7", "\"x\"", "[]", R"({"lat":47})", R"({"lon":-122})", R"({"lat":"47","lon":"-122"})",
                        R"({"lat":null,"lon":-122})", R"({"lat":true,"lon":-122})", R"({"lat":[47],"lon":{"a":1}})",
                        R"({"lat":90.1,"lon":0})", R"({"lat":0,"lon":-180.1})", R"({"lat":1e999,"lon":0})",
                        R"({"lat":0,"lon":-1e999})", R"({"lat":47,"lon":-122,"alt_baro":"ground"})"})
    assert(count(a) == 0 && count(std::string(a) + R"(,{"lat":47,"lon":-122})") == 1);   // and the next one is still read
  assert(count(R"({"lat":90,"lon":180},{"lat":-90,"lon":-180},{"lat":47,"lon":-122})") == 3);
}

void otherFields() {
  const air::Plane bare = plane("");
  assert(!bare.call[0] && bare.altFt == air::NO_ALT && bare.knots == 0 && bare.trackDeg == 0 && bare.kind == air::K_AIRLINER);
  const air::Plane odd = plane(R"("flight":7,"alt_baro":[],"alt_geom":"9","gs":"fast","track":"n","true_heading":{},"category":3,"dbFlags":"1")");
  assert(!odd.call[0] && odd.altFt == air::NO_ALT && odd.knots == 0 && odd.trackDeg == 0 && odd.kind == air::K_AIRLINER);
  // Callsign: trimmed, cut to 8.
  assert(!strcmp(plane(R"("flight":"  N1 2  ")").call, "N1 2"));
  assert(!plane(R"("flight":"        ")").call[0]);
  assert(!strcmp(plane(R"("flight":"ABCDEFGHIJKL")").call, "ABCDEFGH"));
  // Altitude: the pressure one first, the other when that is missing, neither when out of range.
  assert(plane(R"("alt_geom":900)").altFt == 900 && plane(R"("alt_baro":-1200.6,"alt_geom":900)").altFt == -1201);
  assert(plane(R"("alt_baro":"?","alt_geom":900)").altFt == 900);
  assert(plane(R"("alt_baro":100000)").altFt == air::NO_ALT && plane(R"("alt_baro":-1e999)").altFt == air::NO_ALT);
  // Speed fits its 16 bits; the heading stands in for a missing track.
  assert(plane(R"("gs":-5)").knots == 0 && plane(R"("gs":1e9)").knots == 65535);
  assert(plane(R"("true_heading":45)").trackDeg == 45 && plane(R"("track":0,"true_heading":45)").trackDeg == 0);
  // Military wins over small; the other flag bits mean nothing here.
  assert(plane(R"("category":"A1")").kind == air::K_SMALL && plane(R"("category":"A2","dbFlags":2)").kind == air::K_SMALL);
  assert(plane(R"("category":"A1","dbFlags":9)").kind == air::K_MILITARY);
}

void nearestOnes() {   // more than fit, the farthest first and then the nearest first: the same 48, nearest first
  const int N = air::MAX_PLANES + 20;
  for (const bool farFirst : {true, false}) {
    std::string ac;
    for (int i = 0; i < N; i++) {
      char one[64];
      snprintf(one, sizeof one, "%s{\"lat\":%.2f,\"lon\":-122.25}", i ? "," : "", HOME.lat + 0.01 * (farFirst ? N - i : i + 1));
      ac += one;
    }
    Nearest out{};
    assert(read("{\"ac\":[" + ac + "]}", out) && out.n == air::MAX_PLANES);
    for (int i = 0; i < out.n; i++) assert(near(out.at[i].lat, HOME.lat + 0.01 * (i + 1), 1e-4));
  }
}

void badAnswers() {   // none of them clears what was known
  const std::string good = R"({"ac":[{"lat":47,"lon":-122,"flight":"ABC1","alt_baro":1000}],"n":1})";
  Nearest out{};
  assert(read(good, out) && out.n == 1);
  for (const char* body : {"", "null", "[]", "{}", "7", "<html>", R"({"ac":null})", R"({"ac":{}})", R"({"ac":"x"})", R"({"error":"busy"})"})
    assert(!read(body, out) && out.n == 1 && !strcmp(out.at[0].p.call, "ABC1"));
  for (size_t cut = 0; cut < good.size(); cut++) assert(!read(good.substr(0, cut), out) && out.n == 1);
  DeserializationError e;
  assert(!readPlanes(good, &full, HOME, out, e) && out.n == 1);
  assert(read(R"({"ac":[]})", out) && out.n == 0);   // an empty sky is an answer
}

// ------------------------------------------------------------------------------------------------------------- routes
const char* const SEA = R"("iata_code":"SEA","latitude":47.45,"longitude":-122.31)";
const char* const SFO = R"("iata_code":"SFO","latitude":37.62,"longitude":-122.38)";

std::string body(const std::string& from, const std::string& to) {
  return "{\"response\":{\"flightroute\":{\"callsign\":\"X\",\"origin\":{" + from + "},\"destination\":{" + to + "}}}}";
}
std::string route(const std::string& json, double lat = 42, double lon = -122.3) {   // default: between the two airports
  Seen s{};
  s.lat = lat;
  s.lon = lon;
  char out[8] = "OLD-OLD";
  readRoute(json, &heap, s, out);
  return out;
}

void believable() {
  assert(route(body(SEA, SFO)) == "SEA-SFO" && route(body(SFO, SEA)) == "SFO-SEA");
  assert(route(body(SEA, SFO), 42, -120.3) == "SEA-SFO");   // 165 km off the line
  assert(route(body(SEA, SFO), 42, -119.3).empty());        // 250 km off it
  assert(route(body(SEA, SFO), 36.5, -122.4) == "SEA-SFO"); // 125 km past the destination: a wide approach
  assert(route(body(SEA, SFO), 33.9, -118.4).empty());      // over Los Angeles
  // Without coordinates there is nothing to doubt it by.
  assert(route(body(R"("iata_code":"SEA")", SFO), 0, 0) == "SEA-SFO");
  assert(route(body(SEA, R"("iata_code":"SFO","latitude":"37.62","longitude":null)"), 0, 0) == "SEA-SFO");
}

void noRoute() {
  for (const char* json : {"", "null", "[]", "{}", R"({"response":"unknown callsign"})", R"({"response":{"flightroute":null}})",
                           R"({"response":{"flightroute":{"origin":7,"destination":[]}}})"})
    assert(route(json).empty());
  for (const char* code : {"", R"("iata_code":null)", R"("iata_code":5)", R"("iata_code":"")", R"("iata_code":"SE")", R"("iata_code":"KSEA")"})
    assert(route(body(code, SFO)).empty() && route(body(SEA, code)).empty());
  const std::string good = body(SEA, SFO);
  for (size_t cut = 0; cut < good.size(); cut++) assert(route(good.substr(0, cut)).empty());
}

void cache() {
  Routes r{};
  assert(!r.find("A0") && !r.find(""));
  for (int i = 0; i < 32; i++) r.remember(("A" + std::to_string(i)).c_str(), i % 2 ? "SEA-SFO" : "");
  assert(!strcmp(r.find("A1")->route, "SEA-SFO") && !r.find("A0")->route[0]);   // none known is remembered too
  r.remember("B", "SFO-SEA");   // the oldest makes room
  assert(!r.find("A0") && r.find("A1") && !strcmp(r.find("B")->route, "SFO-SEA"));
}

void urls() {   // home leaves the board only at two decimals (docs/network.md)
  char url[112];
  planesUrl(url, {47.123456, -122.987654}, 50);
  assert(!strcmp(url, "https://opendata.adsb.fi/api/v3/lat/47.12/lon/-122.99/dist/27"));
  planesUrl(url, {-89.999, -179.999}, 0);
  assert(!strcmp(url, "https://opendata.adsb.fi/api/v3/lat/-90.00/lon/-180.00/dist/1"));
  planesUrl(url, {0, 0}, 9999);
  assert(strstr(url, "/dist/250"));
  assert(plainCall("ASA123") && !plainCall("A/B") && !plainCall("A B") && !plainCall("A?") && !plainCall("\xD0\x90"));
}
}  // namespace

int main() {
  aroundHome();
  placeless();
  otherFields();
  nearestOnes();
  badAnswers();
  believable();
  noRoute();
  cache();
  urls();
  puts("radar feed: ok");
}
