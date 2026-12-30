#pragma once
#include <stdint.h>
#include "packed_image.h"

namespace lemon::art {
enum class Scene : uint8_t { Cart, Buyers, Pair, Map, Cafe, Press, Both, Dogs, Picnic, Readers };
class Picture {
 public:
  void prepare(Scene);
  void draw() const;
  // The guests, with physical x centers and hop bits in mouse, bear, rabbit, fox order.
  void counter(const int* xs, int hopMask, int lift) const;
  // The guests at the live stand. Draw the scenery between the stall and its guests.
  void stall() const;
  void guest(int face, int x, int lift, bool first) const;
  void mouse() const;  // Close-up on Pair.
  void drop() { image_.drop(); pixels_ = nullptr; }

 private:
  packed565::Kept image_;
  const uint8_t* pixels_ = nullptr;
};
}  // namespace lemon::art
