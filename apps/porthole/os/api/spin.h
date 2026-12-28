// A globe under a finger: how it turns (Spin) and how it leads the finger to a place that is out of view (Lead). What it
// looks like and what it says are the game's. Whereabouts has its own copy of both. Physical px and degrees.
#pragma once
#include "earth.h"
#include "input.h"

namespace earth {
struct View { Earth::Geo middle; float zoom; };
enum class Compass : uint8_t { NORTH, EAST, SOUTH, WEST };
float apart(const Earth::Geo& a, const Earth::Geo& b);        // degrees
Compass toward(const Earth::Geo& from, const Earth::Geo& to);  // the short way round

class Spin {
 public:
  static constexpr uint32_t TURN_MS = 800, ZOOM_MS = 350;
  explicit Spin(float pole) : pole_(pole) {}       // no further north or south: past it, east and west turn over
  bool open(const pt_services* svc, const Look& look, const View& at, const Fine* fine = nullptr);
  void close() { earth_.close(); }
  using Limit = Earth::Geo (*)(const View& now, const Earth::Geo& to);
  void within(Limit stay) { stay_ = stay; }        // how far a finger or a flick gets on the way to a place; go() goes anywhere
  bool isOpen() const { return earth_.isOpen(); }
  void hand(const Input& in, uint32_t ms);         // a finger on it; then, every frame,
  void step(uint32_t ms);                          // it moves by itself: on its way, or let go in a flick
  bool dragged() const { return dragged_; }        // this press turned it: with Input::tap a wobble, and it is back where it was
  bool stopped() const { return stopped_; }        // this press met that limit
  bool caught() const { return caught_; }          // this press met it moving, so it is no tap either
  bool moving() const { return going() || glide_.moving(); }
  void go(const View& to, uint32_t over = TURN_MS, float arc = 0);   // arc: the zoom halfway, 0: straight there
  void halt() { glide_.stop(); }
  const Earth& earth() const { return earth_; }
  View now() const { return {{earth_.lon(), earth_.lat()}, earth_.zoom()}; }
  float pole() const { return pole_; }
  uint32_t ms() const { return ms_; }

 private:
  void turn(const View& to);
  bool going() const { return ms_ - goAt_ < goMs_; }   // on its way
  void pull(const Input& in, uint32_t ms);
  Earth::Geo limited(const Earth::Geo& to);
  void grab(int x, int y);                         // the drag starts here
  Earth earth_;
  float pole_, arc_ = 0;
  View from_ = {{0, 0}, 1}, to_ = from_, down_ = from_;
  uint32_t ms_ = 0, goAt_ = 0, goMs_ = 0;
  Glide glide_;
  bool dragged_ = false, held_ = false, caught_ = false, met_ = false;   // met_: a press came while it was on its way
  Limit stay_ = nullptr;
  bool stopped_ = false;
  float grabX_ = 0, grabY_ = 0;
};

// After a miss: a pull arrow from the place's side of the glass inward, the way a finger brings it in, then a ring round
// the middle once the place is in there. One arrow with one meaning, and both change only while the globe stands: what
// turns over within a flick tells nothing (nine first plays, docs/whereabouts/playtest.md).
class Lead {
 public:
  static constexpr int RING = 100;   // px round the middle of the glass
  enum class Sign : uint8_t { NONE, PULL, RING };
  enum class Say : uint8_t { AS_IT_WAS, NOTHING, GLOWS, IN_RING, PULL_IN, OTHER_WAY };   // what the words should tell now
  struct Step { int x, y; };

  void off() { sign_ = Sign::NONE; turned_ = false; }
  void miss(const Spin& s, const Earth::Geo& place);          // the first one: sign() says which it is
  void again() { sign_ = Sign::NONE; turned_ = true; settled_ = false; }   // another zoom: the arrow comes once it stands
  void press(const Spin& s, const Earth::Geo& place);         // a finger comes down
  Say follow(Spin& s, const Input& in, const Earth::Geo& place, bool glows);   // every frame while it leads
  bool on() const { return sign_ != Sign::NONE || turned_; }
  Sign sign() const { return sign_; }
  Compass to() const { return to_; }
  Step inward() const;                                        // along the arrow
  uint32_t since() const { return since_; }                   // the arrow points this way

 private:
  Say passing(const Spin& s, const Earth::Spot& at);
  Say stood(const Spin& s, const Input& in, const Earth::Geo& place, bool glows);
  void pull(Compass to, uint32_t ms);
  bool along(const Input& in) const;
  bool wrongWay(const Spin& s, const Input& in, float off) const;
  Sign sign_ = Sign::NONE;
  Compass to_ = Compass::NORTH;
  bool turned_ = false, settled_ = false, fetches_ = false;
  float farOff_ = 0, nearest_ = 0;   // from the middle to the place, when the finger came down and a frame ago
  uint32_t since_ = 0;
};
bool inSight(const Earth::Spot& s);
bool inRing(const Earth::Spot& s, bool shown = false);   // shown: the ring is up, so no flicker at its edge
}  // namespace earth
