#pragma once
#include "chapter.h"

namespace dawn {
enum Who : uint8_t { BUN, BEAVER, HARE, BADGER, GHOST, MOOSE, KITS, STAG };  // the first six as in BELLS
void portrait(int who, int x, int y, int beat);
void neighbor(int who, int x, int y, int beat);  // the same one, standing in the valley
void faceStar(const Target& t, int x, int y, int beat);  // who is waiting, or what is missing
}  // namespace dawn
