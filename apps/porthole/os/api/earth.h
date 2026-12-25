// The Earth from space, a globe as wide as the glass that turns under a finger. It has every country of earth_data.h;
// a game brings the colors and draws its own pins, names and buttons on top (ground.h: mark() what you draw).
#pragma once
#include <memory>
#include "services.h"

namespace earth {
constexpr int SIDE = 240;   // cells across the glass, 2 px each

// What a cell shows, as an index into the game's colors: these, then the game's own from OWN.
enum Shade : uint8_t {
  SHELF, SURF,     // water two cells and one cell from land; SURF is also the coast's sunny side
  RIM, BORDER,     // the coast's far side; where two countries meet
  SHINE,           // the sunny coast of the Look's bright country
  CHOSEN,          // for a lit country
  NONE,            // never drawn: off the glass, or kept for something under it
  OWN
};

// Asked once per cell, not per turn. The globe keeps a reference: a Look lives as long as its globe is open.
struct Look {
  const uint16_t* colors;   // RGB565, by shade
  uint8_t bright;           // a country's number, 0: none
  Look(const uint16_t* palette, uint8_t country) : colors(palette), bright(country) {}
  virtual ~Look() = default;
  virtual uint8_t land(uint8_t country, int col, int row) const = 0;   // a cell of the map: 3 a degree, from 180 W 90 N
  virtual uint8_t water(int x, int y) const = 0;                       // a cell of the glass
  virtual bool keep(int x, int y) const = 0;                           // a cell of the glass that never turns
};

class Earth {
 public:
  struct Spot { int x, y; bool front; };   // px on the glass; front: on the side we see
  struct Geo { float lon, lat; };
  struct Near { uint8_t country, px; };    // how far off its nearest cell is, 0: right there
  Earth();
  ~Earth();
  bool open(const pt_services* svc, const Look& look);   // false: no memory. turn() comes next
  void close();
  bool isOpen() const { return !!map_; }
  // The rest only while open.
  void turn(float lon, float lat, float zoom = 1);   // what is in the middle of the glass, degrees east and north
  float lon() const { return lon_; }
  float lat() const { return lat_; }
  float zoom() const { return zoom_; }
  static Spot spot(const Geo& middle, float zoom, const Geo& place);   // on a globe turned to `middle`
  Spot spot(float lon, float lat) const { return spot({lon_, lat_}, zoom_, {lon, lat}); }
  Geo at(int x, int y) const;           // where on Earth a px is; past the edge, the nearest there
  uint8_t pick(int x, int y) const;     // the named country at a px, or right beside it; 0: none, or two of them
  int near(int x, int y, int px, Near* out, int max) const;   // the named countries no further off; how many
  // Over ground.h's picture, only what changed. lit: a shade for each country's number, 0: as it is, for as many as
  // earth_data.h names; edge: the shade of a lit country's outline, 0: none.
  void draw(const uint8_t* lit = nullptr, uint8_t edge = 0) const;

 private:
  struct Map;
  std::unique_ptr<Map> map_;
  float lon_ = 0, lat_ = 0, zoom_ = 1;
};

// What the finger went down on. A tap may wobble and turn the globe a little: it still means that place.
class Press {
 public:
  void down(const Earth& globe, int x, int y);   // px on the glass
  Earth::Spot place(const Earth& globe) const;   // where that place is by now

 private:
  Earth::Geo view_{}, at_{};
  int x_ = 0, y_ = 0;
};

// How a globe moves by itself after a flick, the same in every game: on at the finger's speed, a very little, and it
// stands in under half a second. In degrees as at zoom 1; closer, divide by the zoom.
class Glide {
 public:
  static constexpr float PULL = 0.75f;   // degrees for a logical px of drag: the land stays under the finger
  void follow(int dx, int dy, uint32_t ms);   // every frame of a drag: the logical px since the last one, ms ago
  Earth::Geo step(uint32_t ms);               // let go: how far it turns by itself in that time
  void stop() { lon_ = lat_ = 0; }            // a touch stops it at once
  bool moving() const { return lon_ != 0 || lat_ != 0; }
  bool fast() const;                          // too fast to have meant a tap on it

 private:
  float lon_ = 0, lat_ = 0;   // degrees a second
};
}  // namespace earth
