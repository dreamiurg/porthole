#pragma once
#include <stdint.h>
#include "packed_image.h"

namespace lemon::art {
enum class Scene : uint8_t { Cart, Buyers, Pair, Map, Cafe, Press, Both, Dogs, Picnic, Readers };
class Picture {
 public:
  void prepare(Scene);
  void draw() const;
  void drop() { image_.drop(); pixels_ = nullptr; }

 private:
  packed565::Kept image_;
  const uint8_t* pixels_ = nullptr;
};
}  // namespace lemon::art
