// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher: the second Nick Fury's belt (pick.cpp has his colours). Two of its pouches are drawn in the colours of his
// skin, and would stay so whatever he wears. The tiles they are in have a second one each, after the board's, where they
// are in his jacket's colours as the other pouches are; only his sprites are drawn from those.
//
// After them the 3 of the third player's arrow, and of his sight in the bonus round, drawn as the game's own 1 and 2 are; and
// the big 1, 2, 3 and P of the text as sprites' tiles, for the players' marks on the character select (select.cpp), which
// stand where the text's 8-pixel steps do not. Last, the tiles of Nick Fury's picture there that have
// two things in the same colours, for the second one: his neck and his collar, and his shoulder and his cigar's smoke.
#include "game.h"
#include "pick.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    // Where the pouches are: a tile (16 by 16), a row of it, and the points in that row (the leftmost the top bit). Found
    // from all his animations' pictures, each looked at
    struct Row {
        uint16_t tile, row, points;
    };
    constexpr Row kPouches[] = {
        {0x1C22, 4, 0x0170}, {0x1C22, 5, 0x0170}, {0x1C22, 6, 0x0170}, {0x1C26, 4, 0x0030}, {0x1C26, 5, 0x0070},
        {0x1C26, 6, 0x0070}, {0x1C84, 4, 0x0100}, {0x1C84, 5, 0x0100}, {0x1C84, 6, 0x0100}, {0x1C87, 4, 0x0170},
        {0x1C87, 5, 0x0170}, {0x1C87, 6, 0x0170}, {0x1C8C, 4, 0x0170}, {0x1C8C, 5, 0x0170}, {0x1C8C, 6, 0x0170},
        {0x1D27, 9, 0x06E0}, {0x1D27, 10, 0x06E0}, {0x1D27, 11, 0x06E0}, {0x1D2B, 9, 0x000D}, {0x1D2B, 10, 0x000D},
        {0x1D2B, 11, 0x000D}, {0x1D2C, 9, 0xC000}, {0x1D2C, 10, 0xC000}, {0x1D2C, 11, 0xC000}, {0x1D32, 9, 0x06E0},
        {0x1D32, 10, 0x06E0}, {0x1D32, 11, 0x06E0}, {0x1D88, 8, 0x7600}, {0x1D88, 9, 0x7600}, {0x1D88, 10, 0x7600},
        {0x1D8E, 5, 0x0100}, {0x1D8E, 6, 0x3B00}, {0x1D8E, 7, 0x3B00}, {0x1D8E, 8, 0x3A00}, {0x1DC2, 7, 0x6C00},
        {0x1DC2, 8, 0x6C00}, {0x1DC2, 9, 0x6C00}, {0x1DD6, 6, 0xB800}, {0x1DD6, 7, 0xB800}, {0x1DD6, 8, 0xB800},
        {0x1DEA, 6, 0x3800}, {0x1DEA, 7, 0x3800}, {0x1DEA, 8, 0xB800}, {0x1E1D, 15, 0x001B}, {0x1E21, 8, 0x0003},
        {0x1E21, 9, 0x0003}, {0x1E21, 10, 0x0003}, {0x1E22, 8, 0x7000}, {0x1E22, 9, 0x7000}, {0x1E22, 10, 0x7000},
        {0x1E25, 9, 0x000D}, {0x1E25, 10, 0x000D}, {0x1E25, 11, 0x000D}, {0x1E26, 9, 0xC000}, {0x1E26, 10, 0xC000},
        {0x1E26, 11, 0xC000}, {0x1E2A, 8, 0xE000}, {0x1E2A, 9, 0xE000}, {0x1E2A, 10, 0xE000}, {0x1E2D, 0, 0x001B},
        {0x1E2D, 1, 0x001B}, {0x1E87, 0, 0x0020}, {0x1E87, 1, 0x02E0}, {0x1E87, 2, 0x02E0}, {0x1E87, 3, 0x02C0},
        {0x1E8C, 13, 0x006E}, {0x1E8C, 14, 0x006E}, {0x1E8C, 15, 0x006E}, {0x1ED2, 0, 0x2E00}, {0x1ED2, 1, 0x2E00},
        {0x1ED2, 2, 0x2E00}, {0x1ED8, 10, 0x0003}, {0x1ED8, 11, 0x000B}, {0x1ED8, 12, 0x000B}, {0x1EEC, 7, 0x01B8},
        {0x1EEC, 8, 0x01B8}, {0x1EEC, 9, 0x01B8}, {0x1EF8, 9, 0x000D}, {0x1EF8, 10, 0x000D}, {0x1EF8, 11, 0x000D},
        {0x1EF9, 9, 0xC000}, {0x1EF9, 10, 0xC000}, {0x1EF9, 11, 0xC000}, {0x1F22, 5, 0x5C00}, {0x1F22, 6, 0x5C00},
        {0x1F22, 7, 0x5C00}, {0x1F27, 6, 0x05C0}, {0x1F27, 7, 0x05C0}, {0x1F27, 8, 0x05C0}, {0x1F2C, 5, 0x0002},
        {0x1F2C, 6, 0x0002}, {0x1F2C, 7, 0x0002}, {0x1F45, 11, 0x3800}, {0x1F45, 12, 0x3800}, {0x1F45, 13, 0x3800},
        {0x1F7A, 12, 0x0010}, {0x1F7A, 13, 0x0080}, {0x1F7A, 14, 0x01C0}, {0x1F7A, 15, 0x03C0}, {0x1F84, 3, 0x0001},
        {0x1F84, 4, 0x0003}, {0x1F84, 5, 0x0007}, {0x1F84, 6, 0x0003}, {0x1F84, 7, 0x0001}, {0x1F85, 2, 0x8000},
        {0x1F85, 3, 0x4000}, {0x1F85, 4, 0xA000}, {0x1F85, 5, 0xC000}, {0x1F85, 6, 0x8000}, {0x1F8A, 0, 0x0480},
        {0x1F8A, 1, 0x0300}, {0x1F8D, 8, 0x0003}, {0x1F8D, 9, 0x0003}, {0x1F8D, 10, 0x0003}, {0x1F8E, 8, 0x7000},
        {0x1F8E, 9, 0x7000}, {0x1F8E, 10, 0x7000}, {0x1FB9, 4, 0x003B}, {0x1FB9, 5, 0x003B}, {0x1FB9, 6, 0x003B},
        {0x1FBA, 4, 0x8000}, {0x1FBA, 5, 0x8000}, {0x1FBA, 6, 0x8000}, {0x1FBD, 5, 0x0003}, {0x1FBD, 6, 0x0003},
        {0x1FBD, 7, 0x0003}, {0x1FBE, 5, 0x7000}, {0x1FBE, 6, 0x7000}, {0x1FBE, 7, 0x7000}, {0x1FD1, 5, 0x0001},
        {0x1FD1, 6, 0x0003}, {0x1FD1, 7, 0x0003}, {0x1FD1, 8, 0x0001}, {0x1FD2, 5, 0x8000}, {0x1FD2, 6, 0xC000},
        {0x1FD2, 7, 0xA000}, {0x1FD2, 8, 0x4000}, {0x1FD2, 9, 0x8000}, {0x1FE5, 9, 0x000D}, {0x1FE5, 10, 0x000D},
        {0x1FE5, 11, 0x000D}, {0x1FE6, 9, 0xC000}, {0x1FE6, 10, 0xC000}, {0x1FE6, 11, 0xC000}, {0x201B, 11, 0x6000},
        {0x201B, 12, 0xE800}, {0x201B, 13, 0x5C00}, {0x201B, 14, 0x1E00}, {0x201B, 15, 0x0400}, {0x2024, 0, 0x0C00},
        {0x2024, 1, 0x0E00}, {0x2082, 15, 0x0C00}, {0x2092, 0, 0x0C00}, {0x2092, 1, 0x0380}, {0x2092, 2, 0x0380},
        {0x2092, 3, 0x0100}, {0x2122, 12, 0x0003}, {0x2122, 13, 0x0003}, {0x2122, 14, 0x0003}, {0x2123, 12, 0xB000},
        {0x2123, 13, 0xB000}, {0x2123, 14, 0xB000}, {0x2137, 3, 0x02E0}, {0x2137, 4, 0x02E0}, {0x2137, 5, 0x02E0},
        {0x21BD, 9, 0x000D}, {0x21BD, 10, 0x000D}, {0x21BD, 11, 0x000D}, {0x21BE, 9, 0xC000}, {0x21BE, 10, 0xC000},
        {0x21BE, 11, 0xC000}, {0x21C1, 4, 0x0080}, {0x21C1, 5, 0x0380}, {0x21C1, 6, 0x0380}, {0x21C4, 5, 0x0800},
        {0x21C4, 6, 0x0800}, {0x21C4, 7, 0x0800}, {0x221D, 12, 0x0DC0}, {0x221D, 13, 0x0380}, {0x2221, 5, 0x0003},
        {0x2221, 6, 0x0003}, {0x2221, 7, 0x0003}, {0x2222, 5, 0x7000}, {0x2222, 6, 0x7000}, {0x2222, 7, 0x7000},
        {0x226D, 12, 0x1600}, {0x226D, 13, 0x0E00}, {0x2274, 0, 0x0060}, {0x2274, 1, 0x00D8}, {0x2274, 2, 0x00BC},
        {0x22B5, 10, 0x0700}, {0x22B5, 11, 0x0700}, {0x22B5, 12, 0x0700}, {0x22C8, 2, 0x001B}, {0x22C8, 3, 0x001B},
        {0x22C8, 4, 0x001B}, {0x22C9, 2, 0x8000}, {0x22C9, 3, 0x8000}, {0x22C9, 4, 0x8000}, {0x22CE, 0, 0x0017},
        {0x22CE, 1, 0x0017}, {0x2326, 8, 0x0DC0}, {0x2326, 9, 0x0DC0}, {0x2326, 10, 0x0DC0}, {0x232A, 4, 0x0001},
        {0x232A, 5, 0x0001}, {0x232B, 4, 0x7000}, {0x232B, 5, 0x7000}, {0x232B, 6, 0x7000}, {0x232E, 4, 0x0170},
        {0x232E, 5, 0x0170}, {0x232E, 6, 0x0170}, {0x23DC, 6, 0x0600}, {0x23DC, 7, 0x0600}, {0x23DC, 8, 0x0600},
        {0x2421, 9, 0x06E0}, {0x2421, 10, 0x06E0}, {0x2421, 11, 0x06E0}, {0x2426, 9, 0x0020}, {0x2426, 10, 0x0060},
        {0x2426, 11, 0x00E0}, {0x2453, 9, 0x06E0}, {0x2453, 10, 0x06E0}, {0x2453, 11, 0x06E0}, {0x2457, 9, 0x0008},
        {0x2457, 10, 0x0098}, {0x2457, 11, 0x01B8}, {0x245C, 9, 0x06E0}, {0x245C, 10, 0x06E0}, {0x245C, 11, 0x06E0},
        {0x2482, 6, 0x06E0}, {0x2482, 7, 0x06E0}, {0x2482, 8, 0x06E0}, {0x248C, 9, 0x0008}, {0x248C, 10, 0x0098},
        {0x248C, 11, 0x01B8}, {0x24B8, 9, 0x06E0}, {0x24B8, 10, 0x06E0}, {0x24B8, 11, 0x06E0}, {0x24E4, 9, 0x0008},
        {0x24E4, 10, 0x0098}, {0x24E4, 11, 0x01B8}, {0x255D, 6, 0x06E0}, {0x255D, 7, 0x06E0}, {0x255D, 8, 0x06E0},
        {0x2579, 9, 0x06E0}, {0x2579, 10, 0x06E0}, {0x2579, 11, 0x06E0}, {0x259A, 9, 0x0600}, {0x259A, 10, 0x0600},
        {0x259A, 11, 0x0600}, {0x2626, 10, 0x000B}, {0x2626, 11, 0x000B}, {0x2626, 12, 0x000B}, {0x2655, 9, 0x06E0},
        {0x2655, 10, 0x06E0}, {0x2655, 11, 0x06E0}, {0x266E, 6, 0x3800}, {0x266E, 7, 0x3800}, {0x266E, 8, 0xB800},
        {0x2681, 9, 0x06E0}, {0x2681, 10, 0x06E0}, {0x2681, 11, 0x06E0}, {0x26C0, 10, 0x000B}, {0x26C0, 11, 0x000B},
        {0x26C0, 12, 0x000B}, {0x26DB, 6, 0x06E0}, {0x26DB, 7, 0x06E0}, {0x26DB, 8, 0x06E0}, {0x26F7, 6, 0x0600},
        {0x26F7, 7, 0x0600}, {0x26F7, 8, 0x0600}, {0x272D, 4, 0x0100}, {0x272D, 5, 0x0100}, {0x272D, 6, 0x0100},
        {0x2734, 0, 0x0020}, {0x2734, 1, 0x02E0}, {0x2734, 2, 0x02E0}, {0x2734, 3, 0x02C0}, {0x2734, 8, 0x0001},
        {0x2734, 9, 0x0001}, {0x2735, 8, 0xE000}, {0x2735, 9, 0xC000}, {0x2737, 6, 0xB800}, {0x2737, 7, 0xB800},
        {0x2737, 8, 0xB800}, {0x273A, 6, 0x3800}, {0x273A, 7, 0x3800}, {0x273A, 8, 0xB800}, {0x273C, 4, 0x0100},
        {0x273C, 5, 0x0100}, {0x273C, 6, 0x0100}, {0x273E, 4, 0x0100}, {0x273E, 5, 0x0100}, {0x273E, 6, 0x0100},
        {0x2741, 6, 0xB800}, {0x2741, 7, 0xB800}, {0x2741, 8, 0xB800}, {0x274A, 4, 0x0170}, {0x274A, 5, 0x0170},
        {0x274A, 6, 0x0170}, {0x274C, 4, 0x0100}, {0x274C, 5, 0x0100}, {0x274C, 6, 0x0100}, {0x274E, 4, 0x0100},
        {0x274E, 5, 0x0100}, {0x274E, 6, 0x0100}, {0x275A, 4, 0x0170}, {0x275A, 5, 0x0170}, {0x275A, 6, 0x0170},
        {0x275C, 4, 0x0100}, {0x275C, 5, 0x0100}, {0x275C, 6, 0x0100}, {0x275E, 4, 0x0100}, {0x275E, 5, 0x0100},
        {0x275E, 6, 0x0100}, {0x2764, 8, 0x3700}, {0x2764, 9, 0x3700}, {0x2764, 10, 0x3700}, {0x2768, 9, 0x1B80},
        {0x2768, 10, 0x1B80}, {0x2768, 11, 0x1B80}, {0x276A, 4, 0x0170}, {0x276A, 5, 0x0170}, {0x276A, 6, 0x0170},
        {0x277A, 4, 0x0170}, {0x277A, 5, 0x0170}, {0x277A, 6, 0x0170}, {0x278A, 4, 0x0170}, {0x278A, 5, 0x0170},
        {0x278A, 6, 0x0170}, {0x278D, 4, 0x0170}, {0x278D, 5, 0x0170}, {0x278D, 6, 0x0170}, {0x279A, 4, 0x0170},
        {0x279A, 5, 0x0170}, {0x279A, 6, 0x0170}, {0x27C1, 4, 0x0170}, {0x27C1, 5, 0x0170}, {0x27C1, 6, 0x0170},
        {0x27C5, 4, 0x0100}, {0x27C5, 5, 0x0100}, {0x27C5, 6, 0x0100}, {0x27CA, 4, 0x0170}, {0x27CA, 5, 0x0170},
        {0x27CA, 6, 0x0170}, {0x27D0, 4, 0x0170}, {0x27D0, 5, 0x0170}, {0x27D0, 6, 0x0170}, {0x27D2, 4, 0x0170},
        {0x27D2, 5, 0x0170}, {0x27D2, 6, 0x0170}, {0x27D4, 4, 0x0100}, {0x27D4, 5, 0x0100}, {0x27D4, 6, 0x0100},
        {0x27D6, 4, 0x0100}, {0x27D6, 5, 0x0100}, {0x27D6, 6, 0x0100}, {0x27D8, 4, 0x0170}, {0x27D8, 5, 0x0170},
        {0x27D8, 6, 0x0170}, {0x27DA, 4, 0x0170}, {0x27DA, 5, 0x0170}, {0x27DA, 6, 0x0170}, {0x27E0, 4, 0x0170},
        {0x27E0, 5, 0x0170}, {0x27E0, 6, 0x0170}, {0x27E2, 4, 0x0170}, {0x27E2, 5, 0x0170}, {0x27E2, 6, 0x0170},
        {0x27E4, 4, 0x0100}, {0x27E4, 5, 0x0100}, {0x27E4, 6, 0x0100}, {0x27E6, 4, 0x0100}, {0x27E6, 5, 0x0100},
        {0x27E6, 6, 0x0100}, {0x27E8, 4, 0x0170}, {0x27E8, 5, 0x0170}, {0x27E8, 6, 0x0170}, {0x27EA, 4, 0x0170},
        {0x27EA, 5, 0x0170}, {0x27EA, 6, 0x0170}, {0x27F0, 4, 0x0170}, {0x27F0, 5, 0x0170}, {0x27F0, 6, 0x0170},
        {0x27F2, 4, 0x0170}, {0x27F2, 5, 0x0170}, {0x27F2, 6, 0x0170}, {0x27F4, 4, 0x0100}, {0x27F4, 5, 0x0100},
        {0x27F4, 6, 0x0100}, {0x27F6, 4, 0x0100}, {0x27F6, 5, 0x0100}, {0x27F6, 6, 0x0100}, {0x27F8, 4, 0x0170},
        {0x27F8, 5, 0x0170}, {0x27F8, 6, 0x0170}, {0x27FA, 4, 0x0170}, {0x27FA, 5, 0x0170}, {0x27FA, 6, 0x0170},
    };
    constexpr size_t kBytes = 128, kBoardTiles = 0x8000; // (a tile's; the board's graphics hold so many)
    constexpr int kSkin = 11, kCloth = 2;                // (the first of the skin's four colours, and of the jacket's)

    constexpr size_t kTiles = [] {
        size_t count = 0;
        for (size_t n = 0; n < std::size(kPouches); n++) {
            count += n == 0 || kPouches[n].tile != kPouches[n - 1].tile;
        }
        return count;
    }();
    // The 3, a row of points each: a colour of the arrow's, . none
    constexpr const char *kThree[16] = {".....AAAAAAA....",
                                         "....A7611167A...",
                                         "...A611111116A..",
                                         "..A7111AAA1117A.",
                                         "..AAAAA...A111A.",
                                         ".........A1117A.",
                                         "......AAA1116A..",
                                         "......A11117A...",
                                         "......AAA1116A..",
                                         ".........A1117A.",
                                         "..AAAAA...A111A.",
                                         "..A111A...A111A.",
                                         "..A7111AAA1117A.",
                                         "...A611111116A..",
                                         "....A7611167A...",
                                         ".....AAAAAAA...."};
    constexpr uint16_t kTwos[] = {0x4C8D, 0x4C8C, 0x4C7A}; // (the game's 2, in the three lights it blinks in)
    constexpr uint16_t kBig[] = {0x0E00, 0x0E02, 0x0E04, 0x0DAE}; // (the text's, four of 8 by 8 each: two, and two 0x10 on)
    // The tiles of the picture that have two things in the same colours: the points of each row that are the one, and what
    // their colours become (his collar, from his neck; the end of his cigar's smoke, from his shoulder)
    struct Mixed {
        uint16_t tile, points[16];
        uint8_t colours[16];
    };
    constexpr Mixed kMixed[] = {
        {0x6C3F, {0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x007F, 0x007F, 0x007F, 0x00FF, 0x003F, 0x00FF, 0x01FF, 0x03FF, 0x07FF, 0x1FFF, 0x7FFF}, {0, 0, 8, 10, 12, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}},
        {0x6B23, {0xFFFF, 0xFFFF, 0xFFFF}, {0, 0, 0, 10, 11, 12, 6, 7, 8, 10, 10, 11, 12, 13, 14, 15}},
        {0x6B24, {0xFFFF, 0xFFFF, 0xFFFF}, {0, 0, 0, 10, 11, 12, 6, 7, 8, 10, 10, 11, 12, 13, 14, 15}},
    };
    constexpr size_t kMixedAt = kBoardTiles + kTiles + std::size(kTwos) + std::size(kBig);
    bool g_made = false;

    // A point's colour, a bit of it in each of four bytes
    int Point(const uint8_t *planes, int bit) {
        int colour = 0;
        for (int plane = 0; plane < 4; plane++) {
            colour |= (planes[plane] >> bit & 1) << plane;
        }
        return colour;
    }
    void SetPoint(uint8_t *planes, int bit, int colour) {
        for (int plane = 0; plane < 4; plane++) {
            planes[plane] = static_cast<uint8_t>((planes[plane] & ~(1 << bit)) | (colour >> plane & 1) << bit);
        }
    }

    void MakeTiles(std::vector<uint8_t> &graphics) {
        if (graphics.size() != kBoardTiles * kBytes) {
            return;
        }
        graphics.resize((kMixedAt + std::size(kMixed)) * kBytes);
        size_t made = kBoardTiles - 1;
        for (size_t n = 0; n < std::size(kPouches); n++) {
            const Row &row = kPouches[n];
            if (n == 0 || row.tile != kPouches[n - 1].tile) {
                made++;
                std::copy_n(graphics.begin() + static_cast<std::ptrdiff_t>(row.tile * kBytes), kBytes,
                            graphics.begin() + static_cast<std::ptrdiff_t>(made * kBytes));
            }
            for (int x = 0; x < 16; x++) {
                if ((row.points >> (15 - x) & 1) == 0) {
                    continue;
                }
                // (eight points are four bytes, a bit of each point's colour in each)
                uint8_t *planes = &graphics[made * kBytes + row.row * 8u + (x < 8 ? 0 : 4)];
                const int bit = 7 - x % 8;
                const int colour = Point(planes, bit);
                if (colour >= kSkin && colour < kSkin + 4) {
                    SetPoint(planes, bit, colour + kCloth - kSkin);
                }
            }
        }
        for (size_t row = 0; row < 16; row++) {
            for (size_t x = 0; x < 16; x++) {
                const char point = kThree[row][x];
                const int colour = point == '.' ? 15 : point >= 'A' ? point - 'A' + 10 : point - '0';
                for (size_t which = 0; which < std::size(kTwos); which++) { // (lit, filled with 1, 6 and 7; with 7 to 9; and dark, with 9 and 10)
                    const int filled = which == 0 || colour >= 10 ? colour : which == 1 ? (colour == 1 ? 7 : colour + 2) : 9;
                    uint8_t *planes = &graphics[(kBoardTiles + kTiles + which) * kBytes + row * 8 + (x < 8 ? 0 : 4)];
                    for (int plane = 0; plane < 4; plane++) {
                        planes[plane] = static_cast<uint8_t>(planes[plane] | (filled >> plane & 1) << (7 - x % 8));
                    }
                }
            }
        }
        for (size_t n = 0; n < std::size(kBig); n++) {
            for (size_t part = 0; part < 4; part++) { // (a text's tile is 64 bytes, a row of it 8, the same four twice)
                const size_t from = (kBig[n] + part % 2 + part / 2 * 0x10) * 64, to = (kBoardTiles + kTiles + std::size(kTwos) + n) * kBytes + part / 2 * 64 + part % 2 * 4;
                for (size_t row = 0; row < 8; row++) {
                    std::copy_n(graphics.begin() + static_cast<std::ptrdiff_t>(from + row * 8), 4, graphics.begin() + static_cast<std::ptrdiff_t>(to + row * 8));
                }
            }
        }
        for (size_t n = 0; n < std::size(kMixed); n++) {
            const Mixed &mixed = kMixed[n];
            const size_t to = (kMixedAt + n) * kBytes;
            std::copy_n(graphics.begin() + mixed.tile * static_cast<std::ptrdiff_t>(kBytes), kBytes, graphics.begin() + static_cast<std::ptrdiff_t>(to));
            for (size_t row = 0; row < 16; row++) {
                for (int x = 0; x < 16; x++) {
                    if ((mixed.points[row] >> (15 - x) & 1) != 0) {
                        uint8_t *planes = &graphics[to + row * 8 + (x < 8 ? 0 : 4)];
                        SetPoint(planes, 7 - x % 8, mixed.colours[Point(planes, 7 - x % 8)]);
                    }
                }
            }
        }
        g_made = true;
    }
    [[maybe_unused]] const bool kMade = SetGraphicsAdjust(MakeTiles);
} // namespace

uint16_t punisher::ThreesTile(uint16_t twos) {
    for (size_t n = 0; g_made && n < std::size(kTwos); n++) {
        if (kTwos[n] == twos) {
            return static_cast<uint16_t>(kBoardTiles + kTiles + n);
        }
    }
    return twos;
}

uint16_t punisher::MarkTile(int n) {
    return static_cast<uint16_t>(kBoardTiles + kTiles + std::size(kTwos) + static_cast<size_t>(n));
}

uint16_t punisher::PicturesTile(uint16_t tile) {
    for (size_t n = 0; g_made && n < std::size(kMixed); n++) {
        if (kMixed[n].tile == tile) {
            return static_cast<uint16_t>(kMixedAt + n);
        }
    }
    return tile;
}

uint16_t punisher::SecondsTile(uint16_t tile) {
    size_t made = kBoardTiles - 1;
    for (size_t n = 0; g_made && n < std::size(kPouches) && kPouches[n].tile <= tile; n++) {
        made += n == 0 || kPouches[n].tile != kPouches[n - 1].tile;
        if (kPouches[n].tile == tile) {
            return static_cast<uint16_t>(made);
        }
    }
    return tile;
}

} // namespace cps2recomp
