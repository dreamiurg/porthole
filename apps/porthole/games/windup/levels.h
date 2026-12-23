// Windup's levels: three worlds of eight, in play order. The table, and what each level has to prove, is
// docs/specs/2026-12-23-windup/design.md; host/test_windup.cpp proves it for this one (the par program wins, world 1's
// par is the shortest there is, no world 2 level can be done without a repeat, nor 17 to 23 without a jump).
// A level's number is its place here and its bit in the save: append only, never reorder.
#pragma once
#include <string.h>
#include <stdint.h>

namespace windup {
constexpr int GRID = 5;          // the board is GRID x GRID squares
constexpr int WORLD_LEVELS = 8;
constexpr int FIRST_AGAIN = 8, FIRST_ALL = 12, FIRST_JUMP = 16;   // from 0: the first level with an "again" tile in its tray, with an "all again", with a jump
struct Level {
  const char* map;   // GRID rows of GRID, top to bottom: '.' floor, '#' block, '*' star, ^ > v < the robot and where it faces
  uint8_t slots;     // how many of the rim's slots are open
  const char* par;   // a program that earns the key, one letter a tile: F L R, J jump, 2 3 4 again, X Y Z all again x2 x3 x4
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
    {"..*...................^..", 2, "F4"},   // 9: Again, again
    {"..........^...*..........", 3, "RF4"},   // 10: Turn, then again
    {".............*......^....", 5, "F2RF3"},   // 11: Two counts
    {"....*.####.####.####^####", 5, "F4RF4"},   // 12: Up and over
    {"...*.#.........^.........", 5, "FRFLY"},   // 13: Stairs
    {"....*#..............^....", 5, "FRFLZ"},   // 14: Big stairs
    {"..*..#..............^#...", 6, "F2RFLX"},   // 15: Tall stairs
    {"......###..###..###.^###*", 4, "F4RY"},   // 16: Round the block
    // 3: Jumps
    {"..*.......#####.......^..", 3, "FJF"},   // 17: Hop
    {"..*..#####.....#####..^..", 2, "J2"},   // 18: Two fences
    {"....*.....#####.....^....", 6, "FJFRF4"},   // 19: Hop and turn
    {"......###..#*#..###.^....", 5, "RF2LJ"},   // 20: Island
    {"*#.#..#.#..####.#.#..#.#^", 6, "LJ2RF4"},   // 21: Hurdles
    {"##*#.##.#.##.#..###.^....", 7, "RF2LJF2"},   // 22: The pocket
    {"....*####.#.#...####^....", 6, "RF4LJ2"},   // 23: Fence run
    {"#..#*..#...#...#....^....", 5, "JRJLX"},   // 24: Hop the stairs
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
