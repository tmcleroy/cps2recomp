// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2027 Kyle2077. Part of cps2recomp.
// The Vesuvia encounter. Finish the two ends of the deck in scroll 2,
// leaving the moving water visible between the logs and through the spray.
#pragma once
#include "arena.h"

namespace cps2recomp::dnd::river {
// Unused space between the tower and arena tiles. The same bytes are
// addressed from the object bank for the six frames of disturbed water.
constexpr int kEnds = 0xf700, kSpray = kEnds + 64, kFrames = 6;
constexpr int kEnd = kSpray + kFrames*32;
static_assert(kEnds >= (kDuelTiles + 4*2*6*4)*4 && kEnds + 2*5*5 <= kSpray);
static_assert(kEnd <= arena::kSky);
inline bool ready;

// The nine logs have slightly different lengths. Their average cut line
// runs parallel to the two diagonal bands of lashing in the original art.
inline int Tip(bool bow, int log) {
    constexpr int stagger[] = {0, 2, -1, 1, -2, 0, 2, -1, 1};
    return (bow ? 514 : 55) - 8*log + stagger[bow ? log : 8-log];
}

inline int Bamboo(const uint8_t *tiles, bool bow, int x, int y) {
    if (y >= 72) return 15;
    const int log = y/8, v = y%8;
    // Distance inward from the cut. Outline the oval rim, then the
    // dark hollow and its lower reflected light. The stern is in shade.
    const int d = (bow ? -1 : 1)*(x-Tip(bow,log));
    constexpr int rim[] = {3, 1, 0, 0, 0, 0, 1, 3};
    if (d < rim[v]) return 15;
    if (d < 7-rim[v]) {
        constexpr int cap[] = {3, 3, 3, 2, 2, 3, 3, 3};
        if (d == rim[v] || v == 0 || v == 7) return v <= 2 ? 3 : 0;
        if (d >= cap[v] && d <= 6-cap[v] && v >= 2 && v <= 5)
            return v == 5 ? 2 : 0;
        return (v < 4 ? 6 : 4) - !bow;
    }
    // Continue the actual fibres and bindings right up to the rim.
    // Column 5 of each repeat precedes column 0, including at x < 0.
    constexpr int first[] = {0x4a0a,0x4a14,0x4a1c,0x4a26,0x4a2e};
    constexpr int last[] = {0x4a12,0x4a18,0x4a20,0x4a2a,0x4a32};
    const int col = (x+96)/16-6;
    const int src = bow && col <= 29 ? last[y/16]+col-28 : first[y/16]+(col+6)%6;
    return spiral::Pen(tiles + src*128 + (y%16)*8, x&15);
}

// Each object follows three logs. Short bow crests break into droplets,
// while long, flatter streaks drift away behind the stern. Use the same
// blue object palette as the river, with transparent gaps for its ripples.
inline int Foam(bool bow, int x, int y, int phase) {
    const int v = y-4;
    const int step = std::clamp(v,0,23)/8;
    const int along = bow ? x-27+8*step : 61-x-8*step;
    if (along < 4 || v < -3 || v >= 27) return 15;
    const int wave = (v+24+phase*2)%12;
    const int rise = wave < 6 ? wave : 11-wave;
    unsigned grain = unsigned(y*113 + x + phase*5)*0x9e3779b9u;
    grain = (grain ^ (grain >> 16))*0x85ebca6bu;
    const unsigned noise = grain >> 24;
    const int width = bow ? 9+rise*2 : 16+rise*4;
    if (along >= width || v < 0 || v >= 24) {
        if (bow && along < width+8 && noise < 9) return 1;
        return 15;
    }
    if (along < 6) return noise < 80 ? 3 : 4;
    if (bow && along < 7+rise) return noise < 48 ? 1 : noise < 135 ? 2 : 3;
    if (!bow && (v+phase*2)%6 < 2 && noise < 160) return noise < 24 ? 1 : 2;
    return noise < 80 ? 3 : noise < 114 ? 2 : 15;
}

inline void Graphics(uint8_t *gfx, size_t bytes) {
    ready = false;
    if (bytes < 0x800000 + kEnd*128) return;
    auto *tiles = gfx + 0x800000;
    if (!std::all_of(tiles+kEnds*128, tiles+kEnd*128, [](uint8_t v){ return v == 0xff; })) return;
    for (int side = 0; side < 2; ++side) {
        for (int y = 0; y < 80; ++y) {
            for (int x = 0; x < 80; ++x) {
                const int dst = kEnds + side*25 + 5*(y/16) + x/16;
                const int pen = Bamboo(tiles, side, x+(side ? 448 : -16), y);
                spiral::Paint(tiles + dst*128 + (y%16)*8, x%16, pen);
            }
        }
        for (int p = 0; p < kFrames; ++p) {
            for (int y = 0; y < 32; ++y) {
                for (int x = 0; x < 64; ++x) {
                    const int dst = kSpray + p*32 + side*4 + (y/16)*16 + x/16;
                    spiral::Paint(tiles + dst*128 + (y%16)*8, x%16, Foam(side,x,y,p));
                }
            }
        }
    }
    ready = true;
}

inline bool Tile(int col, int row, uint16_t &code, uint16_t &attr) {
    const int x = Unwrap(col,16);
    if (x >= 4 && x < 28) return false;
    code = 0x1800;
    attr = 0;
    if (ready && row >= 40 && row < 45 && x >= -1 && x <= 32) {
        code = kEnds + (x < 4 ? x+1 : 25+x-28) + (row-40)*5;
        attr = 16;
    }
    return true;
}

inline void Wake(uint16_t *list, int &last) {
    if (!ready || last+24 > 4092 || (Cell(1,4,40)>>16) != 0x4a0e) return;
    // Tie the animation to the moving cliff. No new counter in save states.
    const int tick = Ram16(0xff8556)/9;
    std::copy_backward(list, list+last+4, list+last+28);
    last += 24;
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i < 3; ++i) {
            const int x = Tip(side,3*i) - (side ? 27 : 61);
            const int tile = kSpray + ((tick + 2*i + side)%kFrames)*32 + side*4;
            *list++ = 0x8000 | (x & 1023);
            *list++ = 0x2000 | (16+125+i*24);
            *list++ = tile;
            *list++ = 0x1317;
        }
    }
}

// Grounded enemies target points up to 64 pixels past a player. The
// original rectangular stops leave them standing in the water near the
// two acute corners. Leave their scripted entrances and jumps intact.
inline void Footing() {
    if (!live || !riverBattle) return;
    for (unsigned a = 0xffa99e; a < 0xffa99e + 22*192; a += 192) {
        if (Ram16(a) != 0x0101 || Ram8(a+4) != 2 || !Ram16(a+0x62) || Ram16(a+12)) continue;
        const int centre = DeckCentre(int16_t(Ram16(a+16)));
        const int x = int16_t(Ram16(a+8));
        const int foot = std::clamp(x,centre-kDeckReach,centre+kDeckReach);
        if (foot != x) SetRam16(a+8, foot);
    }
}
} // namespace cps2recomp::dnd::river
