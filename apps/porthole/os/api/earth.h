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

// A finer map of a part of the world, for a globe seen close. Its lands have the game's own numbers, and so do pick(),
// near(), draw()'s lit and Look::land(), whose cells are 10 a degree here. The world's own lands show around it. It
// lives as long as its globe is open.
struct Window {            // a piece of it, in cells row by row from its north-west corner
  int16_t west, north;     // degrees; west from -190
  uint8_t scale;           // cells a degree
  uint16_t width, height;
  uint32_t first, bytes;   // its part of the runs: how many cells, then whose, 0 for water
};
struct Fine {
  const Window* windows;
  int n;                   // up to 3
  const uint8_t* runs;
  uint8_t named;           // lands 1 to this can be picked and have borders; the ones after only show
  const uint8_t* around;   // for each country's number: its land's here, 0 for one that the windows hold
};
constexpr float FINE_ZOOM = 2;   // turn() with a finer map goes no further out, and never as far as a pole

class Earth {
 public:
  struct Spot { int x, y; bool front; };   // px on the glass; front: on the side we see
  struct Geo { float lon, lat; };
  struct Near { uint8_t country, px; };    // how far off its nearest cell is, 0: right there
  Earth();
  ~Earth();
  bool open(const pt_services* svc, const Look& look, const Fine* fine = nullptr);   // false: no memory. turn() comes next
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
