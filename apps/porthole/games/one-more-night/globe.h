// The orthographic world view. The map gets the glass: the goal sits at the top edge, one hint or name at the bottom edge.
// It draws Back and Notes; the game answers a tap on them.
#pragma once
#include <memory>
#include "earth.h"
#include "input.h"
#include "services.h"

namespace island {
int edgeWidth(const char* text);   // of its lines at the bottom edge, px

class Globe {
 public:
  enum Result { NONE, MISS, INSPECT, SPIN, PORTUGAL, ICELAND };
  Globe();
  ~Globe();
  bool reset(const pt_services* svc, bool iceland = false, bool found = false);
  void close();
  Result update(const Input& in, uint32_t ms);
  bool isOpen() const { return earth_.isOpen(); }
  void draw(uint32_t ms) const;
  const char* country() const;
  bool gliding() const { return glide_.moving(); }   // by itself, after a flick

 private:
  struct Paint;
  std::unique_ptr<Paint> paint_;   // before earth_, which reads it
  earth::Earth earth_;
  float startLon_, startLat_;
  earth::Earth::Spot pin_, island_;
  earth::Glide glide_;
  bool visible_, turning_, islandVisible_, caught_;
  int slid_;   // how far the finger has been from where it began, squared
  bool dragged_, tapped_;   // a hint that teaches a move leaves once the player has made it
  uint8_t picked_;
  enum class Held : uint8_t { NONE, GOAL, BACK, NOTES } held_;
  uint32_t ms_, touchAt_;
  const char* hint() const;
  void remind(const Input& in);
  Held under(const Input& in) const;
  Result drag(const Input& in, uint32_t dt);
  void turn(float lon, float lat);
  void drawIceland() const;
  struct Pick { uint8_t id; Result result; };
  Pick pickIceland(uint8_t id, int x, int y) const;
  Pick pick(int x, int y) const;   // what a tap at a px means
  Pick pressed_{};                 // where the finger went down: a tap means that, however it wobbles
  Result goal();
};
}  // namespace island
