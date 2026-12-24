// The orthographic world view. The game supplies Back and Notes with the backdrop.
#pragma once
#include <memory>
#include "input.h"

namespace island {
class Globe {
 public:
  enum Result { NONE, MISS, INSPECT, SPIN, PORTUGAL };
  Globe();
  ~Globe();
  bool reset();
  void close();
  Result update(const Input& in, uint32_t ms);
  void draw(uint32_t ms) const;
  const char* country() const;

 private:
  struct Map;
  std::unique_ptr<Map> map_;
  float lon_, lat_, startLon_, startLat_;
  int pinX_, pinY_;
  bool visible_, turning_;
  uint8_t picked_;
  void turn(float lon, float lat);
  Result pick(int x, int y, bool linkTap);
};
}  // namespace island
