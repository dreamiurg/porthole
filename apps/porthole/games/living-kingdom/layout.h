#pragma once
#include "ui.h"

namespace kingdom::layout {
// The shell's one way home (ui::sign565 at 12 o'clock), its tap box kept inside the glass for the UI audit.
constexpr ui::Box HOME = {68, 3, 24, 24};
constexpr ui::Box PREV = {36, 122, 28, 22};
constexpr ui::Box MENU = {66, 122, 28, 22};
constexpr ui::Box NEXT = {96, 122, 28, 22};
constexpr int TEXT_X = 66, TEXT_Y = 126, TEXT_W = 348, TEXT_H = 222;
constexpr int FIRST_TEXT_Y = 216, FIRST_TEXT_H = 126;
constexpr int JOURNAL_TEXT_Y = 192, JOURNAL_TEXT_H = 162;
constexpr ui::Box CARD0 = {26, 37, 108, 26};   // under the header, which sits under the sign
constexpr ui::Box CARD1 = {26, 65, 108, 26};
constexpr ui::Box CARD2 = {26, 93, 108, 26};
constexpr int CARD_PAD = 12, CAPTION_Y = 1, DETAIL_Y = 27;
constexpr ui::Box START = {54, 126, 52, 22};
constexpr ui::Box TOOL0 = {26, 42, 50, 24};
constexpr ui::Box TOOL1 = {80, 42, 50, 24};
constexpr ui::Box TOOL2 = {26, 70, 50, 24};
constexpr ui::Box TOOL3 = {80, 70, 50, 24};
constexpr ui::Box TOOL4 = {56, 98, 48, 22};
constexpr ui::Box PARTY0 = {32, 37, 28, 49};
constexpr ui::Box PARTY1 = {66, 37, 28, 49};
constexpr ui::Box PARTY2 = {100, 37, 28, 49};
constexpr ui::Box SLOT0 = {26, 42, 34, 34};
constexpr ui::Box SLOT1 = {63, 42, 34, 34};
constexpr ui::Box SLOT2 = {100, 42, 34, 34};
constexpr ui::Box SLOT3 = {26, 82, 34, 34};
constexpr ui::Box SLOT4 = {63, 82, 34, 34};
constexpr ui::Box SLOT5 = {100, 82, 34, 34};
constexpr ui::Box PLACES[] = {{32,69,40,22}, {36,98,38,22}, {96,70,38,22},
                             {22,42,34,22}, {96,98,38,22}, {100,42,34,22}};
} // namespace kingdom::layout
