// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dark Warrior II. The board paints a single 384px room at the top of
// the map. Build its wings once in unused graphics space, next to (but
// separate from) the rotating tower. No pixels or clocks in save states.
#pragma once
#include "spiral.h"

namespace cps2recomp::dnd::arena {
constexpr int kSky = 0x3e00 * 4; // 16px tiles
constexpr int kFire = 0x3e50;    // 32px tiles
constexpr int kEdge[] = {0x27fb, 0x2815, 0x2825, 0x2835, 0x2810, 0x2848, 0x2850, 0x2858};
constexpr int kCols = 5, kRows = 6, kPhases = std::size(kEdge);
constexpr int kCloudCols = 10, kCloudRows = 15; // include the HUD overhang and screen shake
static_assert(kSky >= (kDuelTiles + 4*2*6*4)*4);
static_assert(kSky + 2*kCloudCols*kCloudRows <= kFire*4);
inline bool ready;

// The cloud, floor and object planes share the same graphics bank.
// Pack four 64x80 flames across each 16-tile sprite sheet.
constexpr int kPlumes = (kFire + kPhases*kCols*kRows)*4;
constexpr int kScale[] = {15, 13, 11, 9};
constexpr int kEnd = kPlumes + kPhases*16*5;
static_assert(kEnd <= 0x10000);
inline int Plume(int phase, int size) { return kPlumes + phase*80 + size*4; }
inline int Rim(int d) {
    const int x = 192 + d;
    return int(std::round(kArenaY * std::sqrt(std::max(0.0, 1.0 - double(x*x)/(kArenaX*kArenaX)))));
}

// Read the same eight multipart flame layouts used on the front lip.
// Downsample around the foot so each tuft stays upright on the bend.
struct FlameFrame { int first, x, y; };
inline FlameFrame frame[kPhases];
inline void BakeFlames(uint8_t *tiles) {
    unsigned layout = 0x30f832;
    for (int phase = 0; phase < kPhases; ++phase) {
        const int parts = Word(layout+2);
        const unsigned offsets = Pointer(layout+6, false);
        frame[phase] = {Word(layout+10), Word(offsets), Word(offsets+2)};
        for (int part = 0; part < parts; ++part) {
            const int ox = int16_t(Word(offsets + part*4));
            const int oy = int16_t(Word(offsets + part*4 + 2));
            const int tile = Word(layout+10+part*4), attr = Word(layout+12+part*4);
            for (int size = 0; size < 4; ++size) {
                auto *dst = tiles + Plume(phase,size)*128;
                for (int y = 0; y < 80; ++y) {
                    const int v = 80 + spiral::Source(y-80,kScale[size]) - oy;
                    if (v < 0 || v >= 16*(1+(attr>>12))) continue;
                    for (int x = 0; x < 64; ++x) {
                        const int u = 32 + spiral::Source(x-32,kScale[size]) - ox;
                        if (u < 0 || u >= 16*(1+((attr>>8)&15))) continue;
                        const int src = (tile & ~15) + ((tile + u/16)&15) + 16*(v/16);
                        const int pen = spiral::Pen(tiles + src*128 + (v%16)*8, u%16);
                        auto *row = dst + ((y/16)*16 + x/16)*128 + (y%16)*8;
                        if (pen != 15 && spiral::Pen(row,x%16) == 15) spiral::Paint(row,x%16,pen);
                    }
                }
            }
        }
        layout += 10 + 4*parts;
    }
}

// Keep the three stock pairs at their native anchors. Take the animation
// phase and impact shake from the outermost pair of the latched list.
inline void Flames(uint16_t *list, int &last) {
    if (!ready) return;
    for (int i = 0; i <= last; i += 4) {
        const auto *o = list+i;
        if ((o[0] >> 13) != 4 || (o[3] & 63) != 30 || (o[1] >> 13) != 1) continue;
        int phase = 0;
        while (phase < kPhases && frame[phase].first != o[2]) ++phase;
        if (phase == kPhases) continue;
        const int dx = (o[0]&1023) - 64 - 336 - frame[phase].x;
        if (std::abs(dx) > 4) continue;
        const int dy = (o[1]&1023) - 16 - 136 - frame[phase].y;
        // The camera tracks the players by seven vertical pixels in
        // addition to the short two-pixel shakes during a heavy hit.
        if (std::abs(dy) > 12) continue;
        constexpr int distance[] = {21, 56, 84, 103, 110};
        for (int j = 4; j >= 0; --j) {
            const int d = distance[j];
            if (d-32 >= margin || last+8 > 4092) continue;
            const int tile = Plume((phase + 6 - 2*j + 8)%8, std::min(j,3));
            for (int sign : {-1, 1}) {
                auto *out = list + (last += 4);
                out[0] = 0x8000 | ((64 + 192 + sign*(192+d) + dx - 32)&1023);
                out[1] = 0x2000 | (16 + kArenaCentre + Rim(d) + dy - 83);
                out[2] = tile;
                out[3] = 0x431e | (sign < 0 ? 32 : 0);
            }
        }
        return;
    }
}

inline void Graphics(uint8_t *gfx, size_t bytes) {
    ready = false;
    if (bytes < 0x800000 + kEnd*128) return;
    auto *tiles = gfx + 0x800000;
    if (!std::all_of(tiles + kSky*128, tiles + kEnd*128, [](uint8_t b){ return b == 0xff; })) return;
    // Scroll 2: the first two blocks of the upper landing. Continue the
    // cloud banks diagonally and let them darken away from the blue eye.
    const auto bank = Pointer(0x31f08, false);
    if (!bank || bank >= ProgramSize()) return;
    BakeFlames(tiles);
    for (int side = 0; side < 2; ++side) {
        for (int y = -16; y < 224; ++y) {
            for (int d = 0; d < kCloudCols*16; ++d) {
                const int u = d * (108 - std::abs(y-64)/4) / 144;
                const int x = side ? 383-u : u;
                const int h = std::abs(y + d*(128-y)/420);
                const int v = h < 90 ? h : std::abs(90 - (h-90)*4/3);
                const int block = 0x80 + x/256;
                const int pair = Word(0x1ed650 + block*128 + (x%256/32)*16 + (v/32)*2);
                const int tile = 0x1800 + Word(bank + 16*pair + (x/16%2)*8 + (v/16%2)*4);
                if (tile >= kSky) return;
                int pen = spiral::Pen(tiles + tile*128 + (v%16)*8, x%16);
                if (pen >= 8) pen = std::max(1,13 - pen);
                const int shade = std::min((d + ((d^y)&1)*28)/63,2);
                pen = std::max(0, pen - shade);
                const int dst = kSky + (side*kCloudRows + (y+16)/16)*kCloudCols + d/16;
                spiral::Paint(tiles + dst*128 + ((y+16)%16)*8, d%16, pen);
            }
        }
    }
    // Scroll 3 starts its live strip at y=63. Continue the back fire
    // down the ellipse, then the stone courses, leaving sky outside it.
    for (int phase = 0; phase < kPhases; ++phase) {
        for (int d = 0; d <= kArenaX-192; ++d) {
            const int arc = Rim(d);
            const int back = kArenaCentre-arc, front = kArenaCentre+arc;
            for (int y = 0; y < kRows*32; ++y) {
                const int sy = y+63;
                const int v = 58 + sy - back - std::min(d,48)/5;
                if (v < 0) continue;
                int pen;
                if (sy > front) {
                    // A shaded stone fascia under the braziers. Its joints
                    // foreshorten towards the tangent of the outer edge.
                    const int depth = sy-front;
                    const int along = int(kArenaX*std::asin(double(192+d)/kArenaX));
                    const int joint = (along + (depth/14%2)*17)%34;
                    const int tex = spiral::Pen(tiles + 0x27cc*512 + (depth%32)*16, along%32);
                    pen = depth <= 2 ? 13 : depth <= 5 ? 11 : depth%14 == 0 || !joint ? 8
                        : std::clamp(tex-3-depth/12 + (joint == 1), 8, 11);
                } else if (v < 64) {
                    // Borrow the longer tongues at the end of the strip
                    // as the ring turns across the viewer's line of sight.
                    const int u = d <= 64 ? d : 128-d;
                    const bool reverse = phase >= 4;
                    const int tile = kEdge[phase] + (reverse ? -u/32 : u/32) + (v/32)*(reverse ? 4 : 8);
                    pen = spiral::Pen(tiles + tile*512 + (v%32)*16, reverse ? 31-u%32 : u%32);
                } else {
                    const int sx = d*4/5;
                    const int stoneY = std::clamp(sy-127 - (back-121)*std::max(0,169-sy)/48,0,95);
                    const int tile = stoneY < 32 ? (sx < 64 ? 0x280b + sx/32 : 0x27c6)
                                   : (stoneY < 64 ? 0x27cb : 0x27d2) + sx/32;
                    pen = spiral::Pen(tiles + tile*512 + (stoneY%32)*16, sx%32);
                }
                const int dst = kFire + (phase*kRows + y/32)*kCols + d/32;
                spiral::Paint(tiles + dst*512 + (y%32)*16, d%32, pen);
            }
        }
    }
    ready = true;
}

inline bool Tile(int layer, int col, int row, uint16_t &code, uint16_t &attr) {
    const int cols = 384 / (8 << layer);
    const int x = Unwrap(col, cols/2);
    if (x >= 0 && x < cols) return false;
    const bool right = x >= cols;
    const int d = right ? x-cols : -1-x;
    const int flip = right ? 0 : 0x20;
    if (ready && layer == 1 && row >= 31 && row <= 45 && d < kCloudCols) {
        code = kSky + (right*kCloudRows + row-31)*kCloudCols + d;
        attr = 16 | flip;
        return true;
    }
    if (ready && layer == 2 && row >= 58 && row <= 63 && d < kCols) {
        const int edge = Cell(2, right ? 11 : 0, 58) >> 16;
        for (int phase = 0; phase < kPhases; ++phase) {
            if (edge != kEdge[phase]) continue;
            code = kFire + (phase*kRows + row-58)*kCols + d;
            attr = (row >= 62 ? 19 : 16) | flip;
            return true;
        }
    }
    // Keep the board's palette and flip bits on the front courses.
    const int u = layer == 2 && d >= 3 ? 5-d : d;
    const bool lip = layer == 2 && row == 63;
    const uint32_t t = Cell(layer, right ? cols-1-u : u, lip ? 62 : row);
    code = t >> 16;
    attr = uint16_t(t) ^ (u == d ? 0x20 : 0) ^ (lip ? 0x40 : 0);
    return true;
}
} // namespace cps2recomp::dnd::arena
