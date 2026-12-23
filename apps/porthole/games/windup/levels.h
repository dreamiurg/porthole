// Windup's levels: two worlds of eight, in play order. The table, and what each level has to prove, is
// docs/specs/2026-12-23-windup/design.md; host/test_windup.cpp proves it for this one (the par program wins, world 1's
// par is the shortest there is, no world 2 level can be done without a loop).
// A level's number is its place here and its bit in the save: append only, never reorder.
#pragma once
#include <string.h>
#include <stdint.h>

namespace windup {
constexpr int GRID = 5;          // the board is GRID x GRID squares
constexpr int WORLD_LEVELS = 8;
constexpr int FIRST_LOOP = 8, FIRST_COUNT = 9, FIRST_END = 12;   // from 0: the first level with a loop, the one to change its count on, and the first made for a loop end
struct Level {
  const char* map;   // GRID rows of GRID, top to bottom: '.' floor, '#' block, '*' star, ^ > v < the robot and where it faces
  uint8_t slots;     // how many of the rim's slots are open
  const char* par;   // a program that earns the key, one letter a tile: F L R, 2 3 4 a loop, E its end
  const char* laid = "";   // tiles already on the rim until the level is solved: watch a loop, change one, fill one, go on after one
};
constexpr Level LEVELS[] = {
    // 1: Steps
    {".......*.........^.......", 3, "FF"},   // 1: First steps
    {"..*...................^..", 4, "FFFF"},   // 2: Long walk
    {"............^*...........", 4, "RF"},   // 3: Turn right
    {"............*.......^....", 6, "FFRFF"},   // 4: Corner
    {"......*...........<......", 6, "FFRFF"},   // 5: Other way
    {".......*....#....^.......", 8, "LFRFFRF"},   // 6: Round the box
    {"..*..##...........##....^", 9, "LFFRFFFF"},   // 7: Two walls
    {"*.........#.........^....", 9, "FRFLFFFLF"},   // 8: The long way
    // 2: Again
    {"..*...................^..", 2, "4F", "4F"},   // 9: Again, again
    {"..........^...*..........", 3, "R4F", "R2F"},   // 10: Turn, then loop
    {"...*...........^.........", 5, "3FRFL", "3"},   // 11: Stairs
    {"....*...............^....", 6, "4FRFL"},   // 12: Big stairs
    {"....*.####.####.####^####", 6, "4FER4F", "4FE"},   // 13: Loop, then walk
    {"..*.................^....", 6, "2FFRFL"},   // 14: Tall stairs
    {">.......................*", 6, "4FRFL"},   // 15: Down the stairs
    {"......###..###..###.^###*", 5, "34FER"},   // 16: Round the block
};
constexpr int N_LEVELS = sizeof LEVELS / sizeof LEVELS[0];
constexpr int N_WORLDS = N_LEVELS / WORLD_LEVELS;
constexpr bool wellFormed() {
  for (const Level& l : LEVELS) {
    int n = 0;
    while (l.map[n]) n++;
    if (n != GRID * GRID) return false;
  }
  return N_LEVELS % WORLD_LEVELS == 0;
}
static_assert(wellFormed(), "every map is GRID x GRID, every world full");
inline int par(int level) { return (int)strlen(LEVELS[level].par); }   // tiles, for a gold key
}  // namespace windup
