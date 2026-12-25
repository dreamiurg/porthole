// Island's art pack for a browser: fetched in pieces while the game runs, the page being shown first and then a little
// way ahead. The pack holds its pages in story order, so the bytes after a page are the next scenes.
#pragma once
#include <memory>
#include <stdint.h>
#include <vector>

namespace island {
class Stream {
 public:
  static constexpr uint32_t PIECE = 65536;            // what one file on the server holds
  static constexpr unsigned AHEAD = 16, AT_ONCE = 6;   // 1 MB is about four scenes
  using Get = void (*)(uint32_t piece);                // start fetching; it answers with arrive()

  void open(uint32_t bytes, Get get);
  uint32_t size() const { return bytes_; }
  int32_t read(uint32_t offset, void* dst, uint32_t bytes);   // 1 here, 0 out of range, -1 still on its way
  void pump();                                         // once a frame, after the reads
  uint8_t* arrive(uint32_t piece, uint32_t bytes);     // where to put them; null on a wrong size
  void lost(uint32_t piece);                           // the fetch failed: the piece may be asked for again

 private:
  struct Piece { std::unique_ptr<uint8_t[]> data; bool asked = false; };
  std::vector<Piece> pieces_;
  std::vector<uint32_t> wanted_;   // this frame's missing pieces
  uint32_t bytes_ = 0, last_ = 0;   // last_: the furthest piece the latest frame with a full read used
  unsigned active_ = 0;
  bool read_ = false;
  Get get_ = nullptr;

  uint32_t length(uint32_t piece) const;
  void ask(uint32_t piece);
};

#ifdef __EMSCRIPTEN__
namespace web {   // on when the page set PORTHOLE_ISLAND_ART, the folder that holds <pack id>/<piece>.bin
bool on();
bool art();   // the page has the pictures, as pieces or as one mounted file
int32_t size();
int32_t read(uint32_t offset, void* dst, uint32_t bytes);
void pump();
}  // namespace web
#endif
}  // namespace island
