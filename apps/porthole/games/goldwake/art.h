#pragma once

namespace goldwake::art {
// Physical centre and width, snapped to the 2x pixel grid.
void sprite(int id, int x, int y, int size, bool flip = false);
void scene(int id);  // -1 cover, 0..5 in port order, 6 open sea
void drop();
}  // namespace goldwake::art
