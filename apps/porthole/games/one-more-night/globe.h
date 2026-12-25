// The orthographic world view. The game supplies Back and Notes with the backdrop.
#pragma once
#include <memory>
#include "input.h"
#include "services.h"

namespace island {
class Globe {
 public:
  enum Result { NONE, MISS, INSPECT, SPIN, PORTUGAL, ICELAND };
  Globe();
  ~Globe();
  bool reset(const pt_services* svc, bool iceland = false);
  void close();
  Result update(const Input& in, uint32_t ms);
  void draw(uint32_t ms) const;
  const char* country() const;

 private:
  struct Map;
  std::unique_ptr<Map> map_;
  float lon_, lat_, startLon_, startLat_;
  int pinX_, pinY_, islandX_, islandY_;
  bool visible_, turning_, islandVisible_;
  uint8_t picked_;
  void turn(float lon, float lat);
  void drawIceland() const;
  Result pickIceland(int x, int y);
  Result pick(int x, int y, bool linkTap);
};
}  // namespace island
