// Whereabouts' own globe: the shared one (os/api/earth.h) in this game's colors, how it turns under a finger, and how
// it moves by itself. Physical px and degrees.
#pragma once
#include "earth.h"
#include "input.h"
#include "rules.h"

namespace whereabouts {
enum Ink : uint8_t { SEA = earth::OWN, TREES, CROWNS, LAND, LIT = LAND + 6, GLOW, LIT3, WHITE_EDGE, OUT, INKS };   // LAND + a TINT, from 1

struct Paint final : earth::Look {
  uint16_t bright[INKS], dark[INKS];
  Paint();
  bool dim(bool on) { const uint16_t* was = colors; colors = on ? dark : bright; return colors != was; }   // behind a page; true: draw it all again
  uint8_t land(uint8_t country, int col, int row) const override;
  uint8_t water(int, int) const override { return SEA; }
  bool keep(int, int) const override { return false; }
};

constexpr float CLOSE = 4;          // the zoom of a crowded place
constexpr uint32_t TURN_MS = 800, ZOOM_MS = 350;

View lookAt(int place, int up = 0);   // the place this far above the middle of the glass

struct Pressed {                     // what a finger went down on: a tap means that, however it wobbles
  earth::Earth::Geo at;
  Near near[40];                     // 37 at most, at the edge of the globe
  int n;
};

class Globe {
 public:
  bool open(const pt_services* svc);
  void close() { earth_.close(); }
  bool isOpen() const { return earth_.isOpen(); }
  void hand(const Input& in, uint32_t ms);         // a finger on it; then, every frame,
  void step(uint32_t ms);                          // it moves by itself: on its way, or let go in a flick
  bool dragged() const { return dragged_; }        // this press turned it, if only by a wobble that is still a tap
  const Pressed& pressed() const { return pressed_; }
  bool caught() const { return caught_; }          // this press met it moving, so it is no tap either
  bool moving() const { return ms_ - goAt_ < goMs_ || glide_.moving(); }
  void go(const View& to, uint32_t over = TURN_MS);
  void halt() { glide_.stop(); }
  void zoom(const earth::Earth::Geo& at, float zoom) { go({at, zoom}, ZOOM_MS); }
  void zoom(float zoom);                           // round the middle of the glass, or what is on its way there
  const earth::Earth& earth() const { return earth_; }
  Paint paint;                                     // before earth_, which reads it

 private:
  void turn(const View& to);
  void pull(const Input& in, int dx, int dy, uint32_t ms);
  void grab(int x, int y);                         // the drag starts here
  earth::Earth earth_;
  View from_ = {{10, 20}, 1}, to_ = from_, down_ = from_;
  uint32_t ms_ = 0, goAt_ = 0, goMs_ = 0;
  earth::Glide glide_;
  Pressed pressed_{};
  bool dragged_ = false, held_ = false, caught_ = false, met_ = false;   // met_: a press came while it was on its way
  int grabX_ = 0, grabY_ = 0;
};
}  // namespace whereabouts
