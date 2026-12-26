// The menu's Home and time zone lookups (firmware/lookup_answers.h) with the board's ArduinoJson: the address as a URL,
// the place's name as the screen can print it, and answers that are short, empty, of the wrong kind or not ASCII.
#include "host/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "firmware/lookup_answers.h"

using namespace net;

namespace {
ArduinoJson::Allocator* const heap = ArduinoJson::detail::DefaultAllocator::instance();
struct Full : ArduinoJson::Allocator {   // no memory left
  void* allocate(size_t) override { return nullptr; }
  void deallocate(void*) override {}
  void* reallocate(void*, size_t) override { return nullptr; }
} full;

struct Wire {   // the stream HTTPClient hands over: it may end before the length its header promised
  std::string body;
  size_t readBytes(char* out, size_t n) {
    n = n < body.size() ? n : body.size();
    memcpy(out, body.data(), n);
    return n;
  }
};

std::string encoded(const char* s) { std::string out; urlEncode(s, out); return out; }
std::string folded(const char* s, size_t max = 96) {
  char out[96];
  foldAscii(s, out, max);
  return out;
}
bool read(const std::string& body, shell::Home& out) { return readPlace(body, heap, out); }
std::string name(const std::string& address) {   // the place's name for an answer with this address
  shell::Home h;
  assert(read(R"([{"lat":"47.5","lon":"-122.25","address":)" + address + "}]", h));
  return h.name;
}
bool zone(const char* body, int length, char (&out)[64]) {
  Wire w{body};
  return readZone(w, length, out);
}

void asked() {
  assert(encoded("") == "" && encoded("aZ09-_.~") == "aZ09-_.~");
  assert(encoded("1 Main St, #5 & 6/7?q=%") == "1%20Main%20St%2C%20%235%20%26%206%2F7%3Fq%3D%25");
  assert(encoded("Zürich\n\x7f\xff") == "Z%C3%BCrich%0A%7F%FF");
  std::string url = "left over";
  placeUrl("a&b", url);
  assert(url == "https://nominatim.openstreetmap.org/search?format=jsonv2&limit=1&addressdetails=1&accept-language=en&q=a%26b");
}

void folding() {
  assert(folded("Seattle, USA") == "Seattle, USA" && folded("") == "");
  assert(folded("Zürich") == "Zurich" && folded("São Tomé") == "Sao Tome" && folded("ÀÿßØ÷") == "AysO/");
  assert(folded("Łódź") == "?od?" && folded("Київ") == "????" && folded("東京") == "??" && folded("a😀b") == "a?b");
  assert(folded("a\tb\x7f\x01") == "ab");
  assert(folded("\x80\xBFx") == "x" && folded("x\xC3") == "x?" && folded("\xC3" "A") == "?A" && folded("\xE6\x9D") == "?");   // broken UTF-8
  assert(folded("abcdef", 4) == "abc" && folded("üüüü", 3) == "uu" && folded("abc", 1) == "");
}

void places() {
  shell::Home h;
  assert(read(R"([{"place_id":7,"lat":"47.4489","lon":"-122.3094","display_name":"1 Main Street, Zürich","address":
      {"house_number":"1","road":"Main Street","city":"Zürich","state":"Zürich","country":"Switzerland","postcode":"8000"}}])", h));
  assert(fabs(h.lat - 47.4489) < 1e-9 && fabs(h.lon + 122.3094) < 1e-9);
  assert(!strcmp(h.name, "Zurich, Zurich, Switzerland"));   // never the street or the postcode
  assert(read(R"([{"lat":"1","lon":"2","address":{"country":"A"}},{"lat":"3","lon":"4","address":{"country":"B"}}])", h));
  assert(h.lat == 1 && h.lon == 2 && !strcmp(h.name, "A"));   // the first match only
}

void names() {
  assert(name(R"({"city":"C","town":"T","village":"V","hamlet":"H","suburb":"S","country":"X"})") == "C, X");
  assert(name(R"({"suburb":"S","hamlet":"H","village":"V","town":"T"})") == "T, ");
  assert(name(R"({"village":"V","state":"R"})") == "V, R, " && name(R"({"suburb":"S","hamlet":"H"})") == "H, ");
  assert(name(R"({"hamlet":"H","village":"V"})") == "V, ");
  assert(name(R"({"state":"R","country":"X"})") == "R, X" && name(R"({"country":"X"})") == "X");
  for (const char* none : {"{}", "null", "7", "\"x\"", "[]", R"({"road":"Main Street","postcode":"8000"})",
                           R"({"city":5,"state":[],"country":{"a":1}})", R"({"city":null,"state":false,"country":1.5})"})
    assert(name(none) == "");
  assert(name(R"({"city":7,"town":"T","country":"X"})") == "X");   // a wrong-typed city hides the town, no more
  const std::string longest = name("{\"city\":\"" + std::string(300, 'a') + "\",\"country\":\"X\"}");
  assert(longest == std::string(95, 'a'));
  assert(name("{\"city\":\"" + std::string(94, 'a') + "éb\"}") == std::string(94, 'a') + "e");
  std::string accents;
  for (int i = 0; i < 80; i++) accents += "é";
  assert(name("{\"city\":\"" + accents + "\"}") == std::string(79, 'e') + "?");   // the 160-byte buffer cuts inside a letter
}

void badPlaces() {
  const std::string good = R"([{"lat":"47.5","lon":"-122.25","address":{"city":"C"}}])";
  shell::Home h;
  for (size_t n = 0; n < good.size(); n++) assert(!read(good.substr(0, n), h));   // cut short anywhere
  assert(read(good, h));
  for (const char* body : {"[]", "{}", "null", "7", "\"x\"", "[null]", "[[]]", "[{}]", "<html>", R"({"error":"x"})",
                           R"([{"lat":"47.5"}])", R"([{"lon":"1"}])", R"([{"lat":47.5,"lon":-122.25}])",
                           R"([{"lat":null,"lon":"1"}])", R"([{"lat":["1"],"lon":"1"}])", R"([{"lat":"90.1","lon":"0"}])",
                           R"([{"lat":"0","lon":"-180.1"}])", R"([{"lat":"nan","lon":"0"}])", R"([{"lat":"0","lon":"inf"}])",
                           R"([{"lat":"1e999","lon":"0"}])"})
    assert(!read(body, h));
  assert(read(R"([{"lat":"-90","lon":"180"}])", h) && h.lat == -90 && h.lon == 180 && !h.name[0]);   // no address at all
  assert(!readPlace(good, &full, h));
}

void zones() {
  char out[64];
  assert(zone("Europe/Kyiv", 11, out) && !strcmp(out, "Europe/Kyiv"));
  assert(zone("America/Los_Angeles\n", 20, out) && !strcmp(out, "America/Los_Angeles"));
  assert(!zone("Europe/Kyiv", 12, out) && !zone("", 5, out));   // the answer ended early
  assert(!zone("Europe/Kyiv", -1, out) && !zone("Europe/Kyiv", 0, out));   // no length, or none
  const std::string spaces = "Europe/Kyiv" + std::string(60, ' ');
  assert(zone(spaces.c_str(), 63, out) && !zone(spaces.c_str(), 64, out));
  assert(!zone("Undefined", 9, out) && !zone("{\"error\":true}", 14, out) && !zone("Київ", 8, out));
}
}  // namespace

int main() {
  asked();
  folding();
  places();
  names();
  badPlaces();
  zones();
  printf("test_lookups: ok\n");
  return 0;
}
