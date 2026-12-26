// What the Home and time zone lookups ask and what they make of the answers, plain enough for host tests
// (host/test_lookups.cpp). The jobs themselves: lookups.cpp.
#pragma once
#include <ArduinoJson.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "system.h"
#include "timezone.h"

namespace net {
inline bool validSpot(double lat, double lon) { return lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180; }   // NaN: false

template <class Str>
void urlEncode(const char* s, Str& out) {   // RFC 3986: only the unreserved characters stay as they are
  static const char DIGITS[] = "0123456789ABCDEF";
  for (; *s; s++) {
    const unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') { out += (char)c; continue; }
    out += '%'; out += DIGITS[c >> 4]; out += DIGITS[c & 15];
  }
}

// The geocoder's UTF-8 name as printable ASCII, cut to max-1: Latin-1 letters (U+00C0..U+00FF, lead byte 0xC3) lose
// their accents, any other non-ASCII character becomes '?', control bytes go.
inline void foldAscii(const char* s, char* out, size_t max) {
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  size_t n = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p && n + 1 < max; p++) {
    if (*p >= 0x20 && *p < 0x7F) out[n++] = (char)*p;
    else if (*p == 0xC3 && (p[1] & 0xC0) == 0x80) out[n++] = LATIN1[*++p & 0x3F];
    else if (*p >= 0xC0) out[n++] = '?';   // the lead byte of another character; its continuation bytes are dropped
  }
  out[n] = 0;
}

// Only the town, the region and the country: the street address is never kept, not even as the place's name.
inline void placeName(JsonObjectConst a, char* out, size_t max) {
  const char* town = a["city"] | a["town"] | a["village"] | a["hamlet"] | a["suburb"] | "";
  char utf8[160];
  snprintf(utf8, sizeof utf8, "%s%s%s%s%s", town, *town ? ", " : "", a["state"] | "", a["state"].is<const char*>() ? ", " : "",
           a["country"] | "");
  foldAscii(utf8, out, max);
}

// Nominatim's search for a typed address. Str: Arduino's String on the board, std::string in tests.
template <class Str>
void placeUrl(const char* address, Str& url) {
  url = "https://nominatim.openstreetmap.org/search?format=jsonv2&limit=1&addressdetails=1&accept-language=en&q=";
  urlEncode(address, url);
}

// Nominatim's answer: its first place. False when nothing matched or it makes no sense.
template <class In>
bool readPlace(In& in, ArduinoJson::Allocator* mem, shell::Home& out) {
  JsonDocument filter(mem), doc(mem);
  filter[0]["lat"] = filter[0]["lon"] = true;
  for (const char* k : {"city", "town", "village", "hamlet", "suburb", "state", "country"}) filter[0]["address"][k] = true;
  if (deserializeJson(doc, in, DeserializationOption::Filter(filter))) return false;
  const char* lat = doc[0]["lat"].as<const char*>();   // strings in Nominatim's answer; [] when nothing matched
  const char* lon = doc[0]["lon"].as<const char*>();
  if (!lat || !lon) return false;
  out.lat = strtod(lat, nullptr);
  out.lon = strtod(lon, nullptr);
  placeName(doc[0]["address"], out.name, sizeof out.name);
  return validSpot(out.lat, out.lon);
}

// ipapi.co's answer: one plain IANA name of `length` bytes, as its header said (-1: it did not say).
template <class In>
bool readZone(In& in, int length, char (&out)[64]) {
  if (length <= 0 || length >= 64) return false;
  char body[64] = {};
  if (in.readBytes(body, (size_t)length) != (size_t)length) return false;
  return timezones::detectedZone(body, (size_t)length, out);
}
}  // namespace net
