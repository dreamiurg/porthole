// When a game teaches itself (the how-to card, os/api/howto.h): every open in demo mode; on a profile until that profile
// finishes its first round of the game, and again after AWAY_DAYS away from it. No switch and nothing by age or profile.
// What each kid has done is one blob a kid in nvs2 (os/nvs_stores.h), "howto"/"s<id>": a row per game, by a tag of the
// game's store name (its store never changes; a label may). The shell opens it with the game and is the game's Teach.
#pragma once
#include <stdint.h>
#include "app.h"
#include "profiles.h"

namespace shell {
constexpr const char* TEACH_NS = "howto";
// IDs 25 and up start a second block. Older boards must keep reading the original 100 bytes.
constexpr const char* TEACH_MORE = "howto2";
constexpr uint32_t AWAY_DAYS = 14;
// One row: the game's tag (a crc of its store, 0 = an empty row) with DONE set once a round was finished, and the day
// (os::dayOf) it was last opened on a set clock, 0 never. Persisted: append rows only, never reorder the fields.
struct TeachRow { uint16_t tag, day; };
struct TeachSave {
  static constexpr uint8_t VERSION = 1, ROWS = 24;
  static constexpr uint16_t DONE = 0x8000;
  uint8_t version = VERSION, pad[3] = {};
  TeachRow rows[ROWS] = {};
};
static_assert(sizeof(TeachSave) == 100, "howto/s<id>: a version and 24 four-byte rows");

uint16_t teachTag(const char* store);   // never 0, never with DONE set

struct Lesson { const char* store; int gameId; };
class KidTeach final : public Teach {
 public:
  // The kid opened `store`: works out due() from what was saved, then marks today. demo: always due, nothing saved.
  void open(Store& st, int id, Lesson game, uint32_t nowSec, bool demo);
  bool due() const override { return due_; }
  void done() override;   // the first finished round: saved once, later rounds write nothing

 private:
  const char* ns_ = TEACH_NS;
  Store* st_ = nullptr;
  int id_ = -1;
  bool due_ = true, demo_ = false;
  int row_ = -1;   // this game's row in save_, -1 when the save is full
  TeachSave save_{};
  int rowFor(uint16_t tag);   // this game's row, a new one if needed, -1 when full
  void mark(uint32_t nowSec);   // due_ from the row, then today on it
  void write();
};
}  // namespace shell
