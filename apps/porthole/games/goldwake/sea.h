#pragma once
#include "input.h"
#include "voyage.h"

namespace goldwake {
class Sea {
 public:
  int update(Voyage& v, const Input& in, uint32_t ms);
  void draw(const Voyage& v, uint32_t ms) const;
  bool mapTap(const Voyage& v, const Input& in);
  void drawMap(const Voyage& v) const;
  void stop();
  int miles(const Voyage& v) const;
  bool nearby(const Voyage& v, int place) const;
  bool onReef(const Voyage& v) const;
  int course = Nothing;  // a bearing, never a steering command

 private:
  void steer(const Voyage& v, const Input& in);
  void aim(const Voyage& v, const Input& in);
  int move(Voyage& v, float dt);
  void compass(const Voyage& v) const;
  uint32_t patrol_[3] = {};
  float destX_ = 0, destY_ = 0;
  uint32_t last_ = 0;
  int target_ = Nothing;
  bool steering_ = false, moving_ = false, flip_ = false;
};
}  // namespace goldwake
