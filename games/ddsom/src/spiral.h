// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Mystara's rotating towers. Only the extension tiles and the latched
// object list change. All animation clocks belong to the board.
#pragma once
#include "../../dnd_wide.h"
#include <cmath>

namespace cps2recomp::dnd::spiral {
inline int Pen(const uint8_t *row, int x) {
    row += (x / 8) * 4;
    int pen = 0;
    for (int b = 0; b < 4; ++b) pen |= ((row[b] >> (7 - x % 8)) & 1) << b;
    return pen;
}

inline void Paint(uint8_t *row, int x, int pen) {
    row += (x / 8) * 4;
    for (int b = 0; b < 4; ++b)
        if (!(pen & (1 << b))) row[b] &= uint8_t(~(0x80 >> (x % 8)));
}

// d measures outwards from the edge of the 416-pixel artwork. The far
// arcade leans out at the top. Project its arched bays onto the curved
// wall with increasing pitch and taller windows towards the viewer.
inline int Arcade(int d, int y, int phase, int check) {
    const double axis = d + (y - 38) * (0.46 + 0.0018*d);
    // Match the slant and spacing of the last arcade pier before
    // easing out into the wider bays on the outside of the bend.
    const double seam = std::max(0.0, 1.0 - d/40.0);
    const double outside = axis / (17.5 + 0.032*axis) + 0.10;
    const double pier = (d+1 + (y-10.5)*0.52)/16.25 - 1;
    const double u = outside + (pier-outside)*seam + 0.25*phase;
    const double w = std::abs(u - std::floor(u) - 0.5);
    const double h = y - (axis * 0.47 - 20);
    const double crown = h / (18 + 0.10*d);
    if (w > 0.50 - 0.035*seam) return 12;
    if (w > 0.50 - 0.088*seam) return 11;
    if (w > 0.396 - 0.065*seam || (crown < 0 && w*w*6.4 + crown*crown > 1))
        return w > 0.47 ? 9 : (check && w > 0.35 ? 9 : 10);
    const double slot = (h - 27 - 0.025*axis) / (6.5 + 0.030*d);
    if (std::abs(slot) < 1 && w < 0.188) {
        if (w < 0.031) return 10;
        if (w > 0.155 || std::abs(slot) > 0.84) return check ? 13 : 12;
        return w < 0.078 ? 13 : 14;
    }
    return w > 0.34 && check ? 9 : 8;
}

// The artist used different vanishing points along the turn. Continue
// each joint on its own straight line. Coordinates are in scroll 3 pixels:
// centre on the last original column, rise per 100 pixels outwards and
// width there. Each row follows one of the four vertical scroll banks.
struct Joint {
    double y, rise, width;
};
constexpr Joint down[4][4] = {
    {{111,35,2}, {128.5,47,2}, {155.5,60,2}, {198,84,2}},
    {{107,32,2}, {123.5,45,2}, {148.5,57,2}, {186.5,81,2}},
    {{104,30,2}, {119,42,2}, {141.5,54,2}, {175.5,73,2}},
    {{100,27,2}, {115,39,2}, {134.5,51,2}, {165.5,68,2}},
};
constexpr Joint up[4][13] = {
    {{0.5,0,2}, {8,6,3}, {15.5,7,4}, {23.5,8,4}, {32,11,4}, {41,15,4}, {52,21,4},
     {64,29,3}, {80,38,3}, {101.5,47,4}, {131,58,5}, {175,80,9}, {238,105,10}},
    {{1.5,1,4}, {9.5,6,4}, {17,7,3}, {25,9,3}, {34,12,4}, {44,16,4}, {55,23,4},
     {66,30,5}, {83.5,40,4}, {106.5,51,4}, {138,62,5}, {188,83,9}, {254,111,10}},
    {{3.5,2,4}, {11.5,6,4}, {19,7,3}, {27,9,3}, {36,13,4}, {46,17,4}, {57,24,4},
     {69.5,31,4}, {88,40,3}, {112.5,51,4}, {147.5,66,6}, {204,88,9}, {270,118,10}},
    {{-2,0,3}, {6,5,3}, {13,7,3}, {21,8,3}, {29,10,3}, {38,14,4}, {49,19,4},
     {60,26,3}, {74,35,3}, {94.5,44,4}, {121,54,5}, {159,72,7}, {220,95,10}},
};

template<size_t N>
inline const Joint *JointAt(const Joint (&lines)[N], int d, int y, bool rising) {
    for (const Joint &line : lines) {
        const double mid = line.y + line.rise * (d+1) / 100;
        const double half = line.width * (rising ? 1 + d/260.0 : 1) / 2;
        if (y < mid - half) break;
        if (y < mid + half) return &line;
    }
    return nullptr;
}

// The back flight is picked out by highlights, not the dark grooves
// of the foreground. For each phase, follow the actual two-column
// checker pattern of the last tread pixels. Keep the grain aligned to
// screen pixels while the highlights move out along their own rays.
constexpr int highlights[4][10] = {
    {38, 42, 48, 53, 58, 63, 69, 77, 87, 97},
    {37, 41, 46, 51, 57, 62, 68, 75, 85, 95},
    {36, 40, 45, 50, 55, 61, 66, 73, 82, 92},
    {35, 39, 44, 49, 54, 59, 65, 71, 80, 89},
};

inline int RearStone(const uint8_t *strip, int phase, int d, int y, int shade, int noise) {
    int row = y;
    double nearest = 1e6;
    for (int height : highlights[phase]) {
        const double rise = height < 46 ? -0.06 : std::min(0.24, (height-42)*0.006);
        const double distance = y - (height + (d+1)*rise);
        if (std::abs(distance) < std::abs(nearest)) {
            nearest = distance;
            row = height + int(std::round(distance));
        }
    }
    row = std::clamp(row, phase == 0 ? 38 : 39, 110);
    const auto *tile = strip + (row/32)*8*512;
    int pen = Pen(tile + (row%32)*16, (d+1+y+row)&1);
    // Use the exact board pens in the first tile, then ease into the
    // floor palette. The two palettes differ slightly in their blues.
    if (y < 64 && d < 32) {
        if (pen == 1 && d > 6 && noise <= (d-18)*10) return 11;
        return pen;
    }
    // The rear stair uses a different palette on the board. Its four
    // mauve shades correspond to pens 10..13 on the extension tiles.
    if (row < 64 && pen < 4) pen += 10;
    const double across = std::clamp((d-6)/44.0, 0.0, 1.0);
    const double depth = std::clamp((row-52)/18.0, 0.0, 1.0);
    const double mix = across*depth;
    if (mix == 0) return pen;
    const bool joint = std::abs(nearest) < 0.55;
    const int target = joint ? std::max(0, shade-2) : shade;
    if (mix == 1) return target;
    // Hand the checkerboard over to the grain gradually. No horizontal
    // colour boundary at a tile row and no translucent tile edges.
    const double from = pen >= 10 ? (pen-10)*0.65 - 0.65 : pen;
    const double level = from + (target-from)*mix;
    const double threshold = noise / 255.0;
    if (level < -0.25 + threshold) return 10;
    if (level < 0.22 + threshold && pen == 11) return 11;
    if (level < 0.9 + threshold && pen == 12) return 12;
    return std::clamp(int(std::round(level + threshold)), 0, 7);
}

// Project each tread back to the original right edge. The last five
// columns of each frame are stored in a separate, five-wide tile grid.
inline int RisingStone(const uint8_t *strip, int phase, int d, int y, int noise) {
    auto sample = [&](int x, int row) {
        row = std::clamp(row, 0, 191);
        const auto *tile = strip + (52 + (row/32)*5)*512;
        return Pen(tile + 16*(row%32), 31-x);
    };
    const bool first = d < 32;
    const bool shadowBank = first && y >= 64 && (y < 96 || (phase == 3 && y < 128));
    // The stone cap over the last window has a slightly different
    // silhouette and checker phase in each animation frame.
    constexpr int top[] = {30,30,31,30}, bottom[] = {59,60,60,63};
    const int a = top[phase], b = bottom[phase];
    if (y >= a && y < b && d*36 < (y-a+1)*(b-y)) {
        const int edge = sample(0, y);
        return (d&1) ? edge : 21-edge;
    }

    const auto &lines = up[phase];
    if (const Joint *line = JointAt(lines, d, y, true)) {
        if (line->y < 30) return 9;
        // Pen 7 marks shadow on the middle flight but becomes a
        // highlight in the foreground palette. Continue the original
        // two-tone riser without restarting its checker at the join.
        const int row = int(line->y);
        const int face = sample(0, row);
        if (line->y < 96) {
            if (face == 7 && shadowBank) return 7;
            return 10;
        }
        if (face + sample(0, row+1) == 1 && d < 52 && noise > d*4-134)
            return (d+1+y+row)&1 ? sample(0, row+1) : face;
        return 0;
    }

    // Find the same fractional depth between successive straight
    // risers in the source. This keeps the light bands parallel to
    // the treads as they open out towards the viewer.
    double height = y;
    for (int i = 1; i < int(std::size(lines)); ++i) {
        const Joint &lo = lines[i-1], &hi = lines[i];
        const double start = lo.y + (d+1)*lo.rise/100;
        const double end = hi.y + (d+1)*hi.rise/100;
        if (y > end) continue;
        height = lo.y + (hi.y-lo.y)*(y-start)/(end-start);
        break;
    }
    const int row = int(std::round(height));
    if (row < a) {
        const int source = sample((d+1)&1, row);
        const int tone = source == 3 || (d > 10 && noise > 80) ? 3 : 2;
        return first && y < 32 ? tone : tone+10;
    }
    if (row < b) {
        if (first && y < 32) return 2;
        const double tone = (row-36)*0.045 + d*0.012 + noise/92.0;
        if (tone < 0.25) return 11;
        return std::clamp(int(std::round(tone)), 0, 3);
    }
    const double blend = std::min(1.0, d/56.0);
    const double outer = 0.55 + y*0.026;
    const double edge = std::clamp((height-53)*0.052, 1.0, 5.3);
    const double level = edge + (outer-edge)*blend;
    int stone = std::clamp(int(std::round(level + noise/82.0)), 0, 6);
    if (first) {
        // Carry the actual grain across the seam. Keep the samples
        // inside this tread so dark joints do not get copied twice.
        const int x = (d < 2) ? 1-d : (d*13 + y*7) % std::min(10, 2+d/2);
        const int sy = int(std::round(height - x*height/220));
        const int pen = sample(x, sy);
        const int grain = ((y*29 + d*91 + d*y*3) & 127);
        if (grain >= 4*d && pen > 0 && pen < 8 && !(sy < 100 && pen == 7) && std::abs(pen-edge) < 2.5)
            stone = pen;
        if (shadowBank) stone = std::min(stone, 5);
    }
    return stone;
}

inline int Surface(int d, int y, int phase, bool right, int noise, const uint8_t *strip) {
    const int check = (d ^ y) & 1;
    if (!right) {
        // Only the back wall curves away. The foreground continues
        // through the entire bottom-left corner of the wide viewport.
        const double radius = std::min(1.0, d / 125.0);
        const double wall = (phase == 0 ? 37.5 : 38.5) + 0.30*d + 52*(1 - std::sqrt(1 - radius*radius));
        if (y < wall) {
            // One lit slit touches the top edge in the first view.
            if (phase == 0 && y + 2*(d+1) < 5) {
                const int tip = Pen(strip + 16*(y + 2*(d+1)), 0);
                return tip == 14 ? 14 : 13;
            }
            const int pen = Arcade(d, y, phase, check);
            return d < 32 && y >= 32 && (pen == 12 || pen == 13) ? pen-10 : pen;
        }
    } else if (d > 18 && (d-18)*(d-18) > 360*y) {
        return 15;
    }

    if (right) return RisingStone(strip, phase, d, y, noise);
    const double blend = std::min(1.0, d/56.0);
    const double edge = std::min(5.0, (y-92)*0.058);
    const double outer = 0.40 + y*0.022;
    const double light = (1-blend)*edge + blend*outer;
    const int shade = std::clamp(int(std::floor(light + 0.5 + noise/82.0)), 0, 7);
    const auto &front = down[phase][0];
    if (y < front.y + front.rise*(d+1)/100 - 2)
        return RearStone(strip, phase, d, y, shade, noise);
    // Only the top surfaces are visible on the descending flight.
    if (JointAt(down[phase], d, y, false)) return std::clamp(int(light)-2, 0, 2);
    return shade;
}

inline void Tiles(uint8_t *gfx, size_t bytes) {
    constexpr int base = 0x800000, stride = 512, count = 4 * 2 * 6 * 4;
    duelTilesReady = false;
    if (bytes < base + (kDuelTiles + count) * stride) return;
    auto *out = gfx + base + kDuelTiles * stride;
    if (!std::all_of(out, out + count * stride, [](uint8_t v) { return v == 0xff; })) return;
    for (int view = 0; view < 4; ++view) {
        const auto *strip = gfx + base + (0x1fbc + view*78)*stride;
        for (int side = 0; side < 2; ++side) {
            for (int y = 0; y < 192; ++y) {
                for (int d = 0; d < 128; ++d) {
                    // Anchor the fine stipple to the stone, without copying
                    // the strong diagonal joints into its texture.
                    unsigned hash = (d + 131*y) * 0x9e3779b9u;
                    hash = (hash ^ (hash >> 16)) * 0x7feb352du;
                    const int noise = int(hash >> 25) + int((hash >> 12) & 127) - 127;
                    const int pen = Surface(d, y, view, side, noise, strip);
                    const int tile = (view * 2 + side) * 24 + (y / 32) * 4 + d / 32;
                    Paint(out + tile * stride + 16 * (y % 32), d % 32, pen);
                }
            }
        }
    }
    duelTilesReady = true;
}

// B73B6 runs a miniature around the rear of the well. B7450 then
// counts down offscreen before B7472 allocates the real encounter.
// Build intermediate sizes from the game's own animation and layout
// tables, in extra 16x16 object tiles beyond the last graphics ROM.
constexpr int kBase = 0x30000, kSizes = 8, kFrames = 8;
constexpr int kLargeDog = 5;
constexpr int kRuns[] = {0, 1, 3, 4, 7, -1};
constexpr int kTiles = 16 * 6; // 192 x 96, with the board's 16-tile pitch
constexpr int kEnd = kBase + std::size(kRuns)*kSizes*kFrames*kTiles;
static_assert(kEnd <= 0x40000);
inline const bool reserved = SetGraphicsAdjust([](std::vector<uint8_t> &gfx) {
    if (gfx.size() == kBase*128) gfx.resize(kEnd*128, 0xff);
});
struct Cycle {
    unsigned layouts[kFrames];
    int count, colour;
};
inline Cycle runs[std::size(kRuns)]{};
inline int First(int run, int pose, int size) {
    return kBase + ((run*kFrames + pose)*kSizes + size)*kTiles;
}

// Inverse nearest-neighbour lookup with floor division on both sides
// of the sprite's foot position.
inline int Source(int delta, int scale) {
    return (delta*16 - (delta < 0 ? scale-1 : 0))/scale;
}

inline void Bake(uint8_t *gfx, int run, int pose, unsigned layout) {
    const unsigned offsets = Pointer(layout+6, false);
    const int parts = Word(layout+2);
    if (parts < 1 || parts > 8 || offsets + parts*4 > ProgramSize()) return;
    auto &cycle = runs[run];
    cycle.colour = Word(layout+12) & 31;
    cycle.layouts[pose] = layout;
    cycle.count = pose+1;
    for (int size = 0; size < kSizes; ++size) {
        // The junction uses the little runner coming in, then the
        // full-detail hound at progressively larger sizes going out.
        const int scale = run == kLargeDog ? 9 + size : 16 + size*3;
        auto *dst = gfx + First(run, pose, size)*128;
        for (int part = 0; part < parts; ++part) {
            const int x0 = int16_t(Word(offsets+part*4));
            const int y0 = int16_t(Word(offsets+part*4+2));
            const int first = Word(layout+10+part*4);
            const int attr = Word(layout+12+part*4);
            const int w = 16*(1+((attr>>8)&15)), h = 16*(1+(attr>>12));
            for (int y = 0; y < 96; ++y) {
                const int sy = Source(y-80, scale) - y0;
                if (sy < 0 || sy >= h) continue;
                for (int x = 0; x < 192; ++x) {
                    const int sx = Source(x-96, scale) - x0;
                    if (sx < 0 || sx >= w) continue;
                    const int tile = (first & ~15) + ((first + sx/16)&15) + 16*(sy/16);
                    const int pen = Pen(gfx + tile*128 + (sy%16)*8, sx%16);
                    auto *row = dst + ((y/16)*16 + x/16)*128 + (y%16)*8;
                    if (pen != 15 && Pen(row, x%16) == 15) Paint(row, x%16, pen);
                }
            }
        }
    }
}

inline void Graphics(uint8_t *gfx, size_t bytes) {
    Tiles(gfx, bytes);
    if (!duelTilesReady || bytes != kEnd*128) return;
    for (int run = 0; run < int(std::size(kRuns)); ++run) {
        unsigned frame = run == kLargeDog ? 0x161402 : 0x196c32 + Word(0x196c32 + 2*kRuns[run]);
        for (int pose = 0; pose < kFrames; ++pose, frame += 16) {
            Bake(gfx, run, pose, Pointer(frame+4, false));
            if (Word(frame+2) & 0xff00) break;
        }
    }
}

inline void Runner(uint16_t *list, int &last, int x, int y, int run, int pose, int size, bool flip) {
    const bool shadow = run == kLargeDog;
    const int words = shadow ? 8 : 4;
    if (last + words > 4092 || !runs[run].count || size < 0 || size >= kSizes) return;
    const int tile = First(run, pose % runs[run].count, size);
    std::copy_backward(list, list + last + 4, list + last + 4 + words);
    last += words;
    if (shadow) {
        // The two shadow widths already used by the tower's enemies.
        const bool large = size >= 5;
        list[0] = 0x8000 | ((x + 64 - (large ? 48 : 24)) & 1023);
        list[1] = 0x2000 | ((y + 4) & 1023);
        list[2] = large ? 0x1fd3 : 0x1fcc;
        list[3] = large ? 0x530 : 0x230;
        list += 4;
    }
    list[0] = 0x8000 | ((x + 64 - 96) & 1023);
    list[1] = ((tile >> 3) & 0x6000) | ((y + 16 - 80) & 1023);
    list[2] = uint16_t(tile);
    list[3] = 0x5b00 | (flip ? 0x20 : 0) | runs[run].colour;
}

inline void Runners(uint16_t *list, int &last) {
    if (!duelTilesReady || !runs[0].count) return;
    // 002150 iterates 38 effect records. 0x41 is the tower approach.
    for (unsigned a = 0xffd49e; a < 0xffd49e + 38*96; a += 96) {
        if (!Ram8(a) || Ram8(a+2) != 0x41 || Ram8(a+4) != 4) continue;
        const int type = Ram8(a+3);
        if (type > 8) continue;
        const int anim = *Program(0xb74da + 8*type);
        int run = 0;
        while (run < kLargeDog && kRuns[run] != anim) ++run;
        if (run == kLargeDog) continue;
        const auto &cycle = runs[run];
        int pose = 0;
        while (pose < cycle.count && cycle.layouts[pose] != Ram32(a+0x34)) ++pose;
        if (pose == cycle.count) continue;

        const int tick = 32 - int16_t(Ram16(a+0x42));
        if (tick < 1 || tick > 33) continue;
        // A single sweeping bend, tangent to the rear walk on entry.
        // The final leg heads right to the real spawn at camera X-64.
        const double u = tick / 36.0;
        const double v = 1 - u;
        int x = int(std::round(-31*v*v*v - 3*83*v*v*u - 3*119*v*u*u - 64*u*u*u));
        int y = int(std::round(75 + 79*u + 31*u*u*(3-2*u)));
        const bool facingRight = tick >= 20;
        int size = std::min(7, tick/5);
        pose = (pose + (tick+2)/4) % cycle.count;
        if (run == 1 && facingRight) {
            run = kLargeDog;
            size = (tick-20)/2;
            pose = (tick-12)/4;
        }
        // The elves leap into the original flash high above the stairs.
        if (type >= 7 && tick > 23) {
            const double jump = (tick-23)/16.0;
            x += int(18*jump);
            y = int(151 - 91*jump*(2-jump));
            pose = 2;
        }
        Runner(list, last, x, y, run, pose, size, facingRight);
    }

    // B748A passes the wave record to the enemy. Its depth is rolled
    // only now. Bridge the allocation, initialisation and object latch
    // up to the first visible running pose, using that exact depth.
    for (unsigned a = 0xffa99e; a < 0xffa99e + 22*192; a += 192) {
        if (!Ram8(a) || !Ram16(a+0x46)) continue;
        const int x = int16_t(Ram16(a+8) - Ram16(0xff8506));
        const int kind = Ram16(a+2);
        const bool first = !Ram8(a+1) && x == -64;
        if (kind == 0xc04 || kind == 0xd04) {
            // Close the leap at the first frames of the teleport flash.
            const bool flash = x == -48 && Ram16(a+12) == 80 && Ram32(a+0x34) == 0x3010c8;
            if (first || flash) {
                const int step = first ? 0 : std::clamp(5-int(Ram16(a+0x30)), 1, 4);
                Runner(list, last, -59 + step*3, 69-step*5, kind == 0xc04 ? 2 : 3, 2, 6-step, true);
            }
            continue;
        }
        const bool entering = x == -48 && !Ram16(a+10) && Ram32(a+0x34) == runs[kLargeDog].layouts[0];
        if ((kind == 0x601 || kind == 0x603) && (first || entering)) {
            const int step = entering ? 3 : Ram8(a+4) ? 2 : 1;
            const int y = 280 - Ram16(a+16);
            Runner(list, last, -72 + step*6, 182 + (y-182)*step/3, kLargeDog, 0, 7, true);
        }
    }
}

} // namespace cps2recomp::dnd::spiral
