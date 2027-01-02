// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher: a third player (the Board page's Players), as Knights of the Round has a fourth. The game is made for two:
// each has a record (0x100), one for his coming in and going (0xC0), his points, lives, grenades and counts, his controls, a
// bit in a few bytes, half of the panels; the program names them one after the other, the first's and then the second's.
//
// So the third is the second's understudy. All that is the second's by name has a like of the third's (kRanges, kBits,
// his half of the panels), in the last bytes of work RAM, which the program names nothing in and its short pointers reach.
// SwapThird exchanges the two, and every pointer in the objects' memory to one is made to point to the other, so that
// nothing in the game can tell them apart. The third's turn, wherever the game has the second's, is the second's own code
// run again so exchanged.
//
// Much of the game asks who is there as two bits. So that a second player who is out never hides a third who is in, the one
// of them who plays has the second's place (Settle): kSwapped says that they are exchanged. Whose is whose for the port's
// own part goes by the seat (SeatOf, Of).
//
// What chooses between two players has hooks of its own: the enemies' choice, their looks for someone near, the camera.
// With two players none of this does anything: the game runs as the board does.
#include "third.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace cps2recomp {

void SelectFades(); // select.cpp

namespace punisher {

namespace {
    constexpr uint32_t kSecond = kSecondRecord;
    struct Range {
        uint32_t second, size;
    };
    // (the record first: what pointers are to; then his seat's)
    constexpr Range kRanges[] = {
        {kSecond, 0x100},
        {kSeats + kSeatSize, kSeatSize},
        {kVars - 0x67AA, 0x50}, // the queue of what his health bars show
        {kVars - 0x230C, 0x0E}, // what his blow does (09613C)
        {kVars - 0x24E0, 2},    // his controls, and the frame before's
        {kVars - 0x244C, 2},    // ... as his turn takes them
        {kVars - 0x2452, 4},    // his points (BCD)
        {kVars - 0x2468, 2}, {kVars - 0x2464, 2}, // ... that give the next life
        {kVars - 0x245B, 1}, {kVars - 0x2435, 1}, // lives and grenades
        {kVars - 0x204E, 4}, {kVars - 0x2048, 2}, {kVars - 0x2044, 2}, {kVars - 0x2041, 1}, {kVars - 0x203E, 2},
        {kVars - 0x2038, 4},    // what the stage's end counts: points, things, enemies, throws, and the list of them
        {0xFF0490, 0x80},       // ... that list
        {kVars - 0x1FFC, 4},    // where he was last
        {kVars - 0x1FE9, 1},    // his blows' count
        {kVars - 0x1FE0, 2},    // his arrow
        {kVars - 0x0C14, 2},
        {0xFF5BE4, 4},
    };
    constexpr uint32_t kHomeFrom = 0xFFFC9C, kHomeTo = 0xFFFFF0;
    // (the list has no pointers to it but his own, which goes with it: it is kept with the port's own memory)
    constexpr uint32_t kHomeList = 0xFF2400;
    constexpr uint32_t HomeAt(size_t range) {
        if (kRanges[range].second == 0xFF0490) {
            return kHomeList;
        }
        uint32_t at = kHomeFrom;
        for (size_t n = 0; n < range; n++) {
            at += kRanges[n].second == 0xFF0490 ? 0 : (kRanges[n].size + 1) & ~1u;
        }
        return at;
    }
    constexpr uint32_t kHomeBits = HomeAt(std::size(kRanges) - 1) + 4;
    constexpr uint32_t kHome = kHomeFrom, kHomeSeat = HomeAt(1);
    // Bytes with a bit for each player: who is in, who may go on, who plays; three that scenes wait by; points' life; Start
    struct Bits {
        uint32_t at;
        uint8_t seconds;
    };
    constexpr Bits kBits[] = {{kVars - 0x24C3, 2}, {kVars - 0x24C2, 2}, {kVars - 0x2060, 2}, {kVars - 0x2006, 2}, {kVars - 0x200A, 2},
                              {kVars - 0x240B, 2}, {kVars - 0x24E4, 2}, {kVars - 0x24E3, 2}, {kVars - 0x2431, 0x2A}};
    static_assert(kHomeBits + std::size(kBits) <= kHomeTo);

    // What a stage's results keep for him while they run (tally.cpp), and his half of their table: rows 9 to 25
    constexpr Range kTallyRanges[] = {{kVars - 0x78C4, 4}, {kVars - 0x78BC, 4}, {kVars - 0x7880, 0x38}, {kVars - 0x7847, 1}, {kVars - 0x7845, 1}, {kVars - 0x7842, 2}};
    constexpr uint32_t kTallyHome = 0xFF3C00, kTallyText = 0xFF3600;
    constexpr uint32_t kTallyRows = 17;
    constexpr uint32_t TallyHomeAt(size_t range) {
        uint32_t at = kTallyHome;
        for (size_t n = 0; n < range; n++) {
            at += (kTallyRanges[n].size + 1) & ~1u;
        }
        return at;
    }
    // Where the second's place's player was as his last turn ended (TurnsBegin), and the other: words, across and deep
    constexpr uint32_t kPlace = 0xFF23C0, kHomePlace = 0xFF23C4;
    constexpr uint32_t kHeld = 0xFF23EE, kHomeHeld = 0xFF23EF; // ... bytes: and whether he was held still
    // Words that name a player's record, out of the objects' memory: who beat the boss (-2266) and the like
    constexpr uint32_t kNames[] = {kVars - 0x2266, kVars - 0x78EC, kVars - 0x1FF2, kVars - 0x1FE8};

    // His half of the panels: the text's columns 26-47, rows 2-8 and 26-29
    constexpr uint32_t kText = 0x90A000, kHomeText = 0xFF2500;
    template <typename Do> void EachPanelCell(Do &&todo) {
        uint32_t home = kHomeText;
        for (uint32_t column = 26; column < 48; column++) {
            for (uint32_t row = 2; row < 30; row = row == 8 ? 26 : row + 1) {
                todo(kText + column * 0x80 + row * 4, home);
                home += 4;
            }
        }
    }

    bool g_inner = false;     // (the game's code is being run by a hook here)
    bool g_forOther = false;  // (... for the one who is not in the second's place)
    bool g_choosing = false, g_looking = false, g_camera = false; // (a choice, a look, the camera's code run so)

    // Every short pointer to one of the two records in the objects' memory
    constexpr uint32_t kObjectsFrom = 0xFF8000, kObjectsTo = 0xFFFC68;
    void SwapPointers(uint32_t from, uint32_t to) {
        uint8_t *p = Ram(from), *const end = p + (to - from);
        constexpr uint8_t second[2] = {0x8F, 0x68}, home[2] = {static_cast<uint8_t>(kHome >> 8), static_cast<uint8_t>(kHome)};
        for (; p < end; p += 2) {
            if (p[0] == second[0] && p[1] == second[1]) {
                p[0] = home[0], p[1] = home[1];
            } else if (p[0] == home[0] && p[1] == home[1]) {
                p[0] = second[0], p[1] = second[1];
            }
        }
    }
    uint32_t Exchanged(uint32_t reg) {
        const uint32_t low = reg & 0xFFFFFF;
        return low == kSecond ? kHome | 0xFF000000 : low == kHome ? kSecond | 0xFF000000 : reg;
    }
} // namespace

uint32_t HomeOfCell(uint32_t cell) {
    const uint32_t column = (cell - kText) / 0x80, row = (cell - kText) % 0x80 / 4;
    return kHomeText + ((column - 26) * 11 + (row < 9 ? row - 2 : row - 26 + 7)) * 4;
}

uint32_t HomeOf(uint32_t seconds) {
    for (size_t n = 0; n < std::size(kRanges); n++) {
        if (seconds >= kRanges[n].second && seconds < kRanges[n].second + kRanges[n].size) {
            return HomeAt(n) + (seconds - kRanges[n].second);
        }
    }
    for (size_t n = 0; n < std::size(kTallyRanges); n++) {
        if (seconds >= kTallyRanges[n].second && seconds < kTallyRanges[n].second + kTallyRanges[n].size) {
            return TallyHomeAt(n) + (seconds - kTallyRanges[n].second);
        }
    }
    return seconds;
}

uint32_t HomeOfTallyCell(uint32_t cell) {
    const uint32_t column = (cell - kText) / 0x80, row = (cell - kText) % 0x80 / 4;
    return kTallyText + ((column - 26) * kTallyRows + row - 9) * 4;
}
void ClearTally() {
    std::memset(Ram(kTallyHome), 0, TallyHomeAt(std::size(kTallyRanges)) - kTallyHome);
    for (uint32_t at = 0; at < 22 * kTallyRows * 4; at += 4) {
        SetRam32(kTallyText + at, 0x00200000);
    }
}
void CopyTallyHalf(int fromRow, int toRow) {
    for (uint32_t column = 26; column < 48; column++) {
        for (int row = fromRow; row < toRow; row++) {
            const uint32_t cell = kText + column * 0x80 + static_cast<uint32_t>(row) * 4;
            SetRam32(HomeOfTallyCell(cell), Ram32(cell));
        }
    }
}

void SwapThird() {
    for (size_t n = 0; n < std::size(kRanges); n++) {
        uint8_t *a = Ram(kRanges[n].second), *b = Ram(HomeAt(n));
        std::swap_ranges(a, a + kRanges[n].size, b);
    }
    for (size_t n = 0; n < std::size(kBits); n++) {
        const uint32_t home = kHomeBits + static_cast<uint32_t>(n);
        const uint8_t now = Ram8(kBits[n].at), his = Ram8(home), which = kBits[n].seconds;
        SetRam8(kBits[n].at, static_cast<uint8_t>((now & ~which) | (his & which)));
        SetRam8(home, static_cast<uint8_t>(now & which));
    }
    // (nobody's own: the end of the best score, in the half's first three columns of row 2, and on the screen all go on from the
    // count's last digit, in its first six)
    const bool counts = Ram8(kVars - 0x2439) != 0;
    EachPanelCell([counts](uint32_t cell, uint32_t home) {
        if (cell < kText + (counts ? 32 : 29) * 0x80 && (counts || (cell & 0x7F) == 2 * 4)) {
            return;
        }
        const uint32_t was = Ram32(cell);
        SetRam32(cell, Ram32(home));
        SetRam32(home, was);
    });
    if (Ram8(kTally) != 0) {
        for (size_t n = 0; n < std::size(kTallyRanges); n++) {
            uint8_t *a = Ram(kTallyRanges[n].second), *b = Ram(TallyHomeAt(n));
            std::swap_ranges(a, a + kTallyRanges[n].size, b);
        }
        for (uint32_t column = 26; column < 48; column++) {
            uint8_t *a = Ram(kText + column * 0x80 + 9 * 4), *b = Ram(HomeOfTallyCell(kText + column * 0x80 + 9 * 4));
            std::swap_ranges(a, a + kTallyRows * 4, b);
        }
    }
    std::swap_ranges(Ram(kPlace), Ram(kPlace) + 4, Ram(kHomePlace));
    std::swap_ranges(Ram(kHeld), Ram(kHeld) + 1, Ram(kHomeHeld));
    SwapPointers(kObjectsFrom, kObjectsTo);
    for (const uint32_t name : kNames) {
        SwapPointers(name, name + 2);
    }
    SwapPointers(kHomeFrom, kHomeTo);
    SetRam8(kSwapped, Swapped() ? 0 : 1);
}

// The game's code at `address`, run for whoever is not in the second player's place (with the second's names in the registers)
template <typename Set> void ForTheOther(M68K &c, uint32_t address, Set &&set) {
    const bool inner = g_inner, other = g_forOther;
    g_inner = g_forOther = true;
    SwapThird();
    CallKeeping(c, address, [&] {
        for (uint32_t &a : c.a) {
            a = Exchanged(a);
        }
        set();
    });
    SwapThird();
    g_inner = inner, g_forOther = other;
}
void ForTheOther(M68K &c, uint32_t address) {
    ForTheOther(c, address, [] {});
}

namespace {
    bool HasBit(uint32_t at, bool home) {
        for (size_t n = 0; n < std::size(kBits); n++) {
            if (kBits[n].at == at) {
                return (Ram8(home ? kHomeBits + static_cast<uint32_t>(n) : at) & 2) != 0;
            }
        }
        return false;
    }
    // Whoever is not in the second's place is playing (a record, and a life)
    bool OtherPlays() {
        return Third() && HasBit(kVars - 0x2060, true) && static_cast<int8_t>(Ram8(kHome)) > 0;
    }
    bool OtherIn() {
        return Third() && HasBit(kPlayersIn - 1, true);
    }
} // namespace

bool OtherHas(uint32_t bits) {
    return Third() && HasBit(bits, true);
}
void SetOthers(uint32_t bits, bool on) {
    for (size_t n = 0; n < std::size(kBits); n++) {
        if (kBits[n].at == bits) {
            const uint32_t home = kHomeBits + static_cast<uint32_t>(n);
            SetRam8(home, static_cast<uint8_t>(on ? Ram8(home) | 2 : Ram8(home) & ~2));
        }
    }
}
uint8_t GoingBits(int seat) {
    constexpr size_t which = std::size(kBits) - 1;
    static_assert(kBits[which].at == kVars - 0x2431);
    const bool home = (seat == 2) != Swapped();
    return Ram8(home ? kHomeBits + static_cast<uint32_t>(which) : kBits[which].at) & 0x2A;
}
bool OtherPlaysIn() {
    return OtherIn();
}
bool OtherPlaysNow() {
    return OtherPlays();
}
void RunForTheOther(M68K &c, uint32_t address) {
    ForTheOther(c, address);
}

} // namespace punisher

namespace {
    using namespace punisher;

    // Which of the two has the second's place: the one who plays; else the one who is in; else the one who may go on
    int Weight(bool home) {
        return (HasBit(kVars - 0x2060, home) ? 4 : 0) + (HasBit(kPlayersIn - 1, home) ? 2 : 0) + (HasBit(kPlayersIn, home) ? 1 : 0);
    }
    void Settle() {
        // (not on the screen all go on from: the right half of it is not a panel)
        if (Ram8(kVars - 0x2439) == 0 && Weight(true) > Weight(false)) {
            SwapThird();
        }
    }

    // --- Turns
    // The second's turn at something, code of its own that ends in an rts: run, and again as the other's
    bool SecondsTurn(M68K &c) {
        if (!Third() || g_inner) {
            return false;
        }
        const uint32_t turn = c.pc;
        g_inner = true;
        CallKeeping(c, turn);
        ForTheOther(c, turn);
        g_inner = false;
        Return(c);
        return true;
    }
    // Code that goes on after the second's turn, or that has the second's turn first: the other's run before it
    template <uint32_t Turn> bool AlsoRuns(M68K &c) {
        if (Third() && !g_inner) {
            ForTheOther(c, At(Turn));
        }
        return false;
    }
    // 00A802: ... begins, each frame: whoever plays has the second's place, before it is looked at who is out
    bool SeatsBegin(M68K &) {
        if (Third() && !g_inner) {
            Settle();
        }
        return false;
    }
    // 012E44: a player goes into the ranking, at his place (+8E, from 1): lower by each whose points have gone in above his
    // since it was looked up. The game allows for one, a frame before
    bool Ranked(M68K &c) {
        if (Third()) {
            const uint32_t place = (c.a[4] & 0xFFFFFF) + 0x8E, points = Ram32((c.a[4] & 0xFFFFFF) + 0x82), list = kVars - 0x76A;
            while (Ram8(place) < 0x32 && Ram32(Ram32(list + (Ram8(place) - 1u) * 4) & 0xFFFFFF) > points) {
                SetRam8(place, static_cast<uint8_t>(Ram8(place) + 1));
            }
            if (Ram32(Ram32(list + (Ram8(place) - 1u) * 4) & 0xFFFFFF) > points) { // (below the last)
                c.pc = At(0x012E3E);
                return true;
            }
        }
        return false;
    }
    // 012C60: ... and the place he is shown as he writes his name (D5) counts the one other player: the third as well
    bool PlaceShown(M68K &c) {
        if (Third() && Ram32(HomeOf(kVars - 0x2452)) > c.d[1]) {
            c.d[5]++;
        }
        return false;
    }
    // 026452: a sight of the bonus round is put where it starts (A0: across, deep): the third's not on the second's
    bool SightStarts(M68K &c) {
        if (!Third() || SeatOf(0xFF0000u | Ram16(c.a[6] + 0x56)) != 2) {
            return false;
        }
        c.Interpret(c.pc);
        SetRam16(c.a[6] + 0x20, static_cast<uint16_t>(Ram16(c.a[6] + 0x20) - 0x60));
        return true;
    }
    // The instruction at `Site`, in this block or later in it, asks whether anyone is in the game: the other is, too
    template <uint32_t Site> bool AnyoneIn(M68K &c) {
        constexpr uint32_t site = At(Site), in = kPlayersIn - 1;
        if (!Third() || !HasBit(in, true)) {
            return false;
        }
        while (c.pc != site) {
            const uint32_t at = c.pc;
            c.Interpret(at);
            if (c.pc < at || c.pc > site) {
                return true; // (the block went another way)
            }
        }
        const uint8_t bits = Ram8(in);
        SetRam8(in, static_cast<uint8_t>(bits | 2));
        c.Interpret(site);
        SetRam8(in, bits);
        return true;
    }
    // 00A822: the coming in and going of both is done (00AA16)
    bool SeatsDone(M68K &c) {
        if (Third() && !g_inner) {
            const auto his = [&] { c.a[4] = (kSeats + kSeatSize) | 0xFF000000, c.a[6] = kSecond | 0xFF000000; };
            // (on the screen all go on from, one of the two has the count, and as it ends the seats go on from it, 00B1BE: his too)
            if (Ram8(kVars - 0x2439) != 0 && Ram16(kHomeSeat + 0x36) == 2 && Ram16(kSeats + kSeatSize + 0x36) >= 4) {
                ForTheOther(c, At(0x00B1BE), his);
            }
            ForTheOther(c, At(0x00AA16), his);
            Settle();
            if (OtherHas(kPlayersIn)) { // (whether anyone may still go on is asked here: he may)
                const uint8_t bits = Ram8(kPlayersIn);
                SetRam8(kPlayersIn, static_cast<uint8_t>(bits | 2));
                c.Interpret(At(0x00A822));
                SetRam8(kPlayersIn, bits);
                return true;
            }
        }
        return false;
    }
    // 09C7F6: the players' screen after Start: his part in it (09C7E4). If he is not in, his Start brings him (09C92C)
    bool SelectsToo(M68K &c) {
        if (!Third() || g_inner) {
            return false;
        }
        const auto his = [&] { c.a[6] = kSecond | 0xFF000000; };
        if (Ram8(kHome) == 0) {
            ForTheOther(c, At(0x09C92C), his);
            if (OtherIn()) {
                SetRam16(kHome, 0x101);
            }
        }
        if (Ram8(kHome) != 0) {
            ForTheOther(c, At(0x024BFC), his);
        }
        return false;
    }
    // 09C91A: as that screen goes, he may still come in
    bool ComesInLate(M68K &c) {
        SelectFades();
        if (Third() && !g_inner && !OtherIn()) {
            ForTheOther(c, At(0x09C92C), [&] { c.a[6] = kSecond | 0xFF000000; });
        }
        return false;
    }
    // 007832: a stage's variables are cleared: the other's, too
    bool Cleared(M68K &) {
        if (Third() && !g_inner) {
            constexpr uint32_t from = kVars - 0x226A, to = kVars - 0x1F6A;
            for (const Range &range : kRanges) {
                if (range.second >= from && range.second < to) {
                    std::memset(Ram(HomeOf(range.second)), 0, range.size);
                }
            }
            for (size_t n = 0; n < std::size(kBits); n++) {
                if (kBits[n].at >= from && kBits[n].at < to) {
                    SetRam8(kHomeBits + static_cast<uint32_t>(n), 0);
                }
            }
        }
        return false;
    }
    // 007C30: a new game's points, lives and grenades are set, the two's alike: the other's as the second's
    bool GameSet(M68K &) {
        if (Third() && !g_inner) {
            constexpr uint32_t from = kVars - 0x246A, to = kVars - 0x226A;
            for (const Range &range : kRanges) {
                if (range.second >= from && range.second < to) {
                    std::memcpy(Ram(HomeOf(range.second)), Ram(range.second), range.size);
                }
            }
            for (size_t n = 0; n < std::size(kBits); n++) {
                if (kBits[n].at >= from && kBits[n].at < to) {
                    SetRam8(kHomeBits + static_cast<uint32_t>(n), 0);
                }
            }
        }
        return false;
    }
    // 007CEC: a stage's lists of what is hit are empty
    bool ListSet(M68K &) {
        if (Third() && !g_inner) {
            SetRam32(HomeOf(kVars - 0x2038), 0xFF0510);
        }
        return false;
    }
    // 007E9A: a new stage gives each at least so many grenades
    bool GrenadesSet(M68K &) {
        if (Third() && !g_inner) {
            const uint32_t his = HomeOf(kVars - 0x2435);
            SetRam8(his, std::max(Ram8(his), *Program(At(0x0AE076))));
        }
        return false;
    }
    // 00AEA8: that screen is about to be drawn: nothing is left of the panels
    bool ScreenToGoOn(M68K &) {
        if (Third() && !g_inner) {
            EachPanelCell([](uint32_t, uint32_t home) { SetRam32(home, 0x00200000); });
            if (Ram16(kHomeSeat + 0x08) == 4) { // (his count begins again after it, as the first's and the second's: 00AF06)
                SetRam16(kHomeSeat + 0x36, 0);
                SetRam16(kHomeSeat + 0x38, 0);
                SetRam16(kHomeSeat + 0x0C, 0);
            }
        }
        return false;
    }
    // 0042B0: the whole text map is wiped
    bool TextWiped(M68K &) {
        if (Third() && !g_inner) {
            EachPanelCell([](uint32_t, uint32_t home) { SetRam32(home, 0x00200000); });
            SetRam8(kTally, 0);
        }
        return false;
    }
    // 007FC4: as a stage begins (007FDC, for each player's record)
    bool StageBegins(M68K &c) {
        if (Third() && !g_inner) {
            ForTheOther(c, At(0x007FDC), [&] { c.a[6] = kSecond | 0xFF000000; });
        }
        return false;
    }

    // 000CAC: the board's controls are read. The other's are, too: whose are in the second's place goes by who is there
    bool ControlsRead(M68K &c) {
        if (!Third()) {
            return false;
        }
        const uint8_t seconds = Ram8(kVars - 0x24E0), pad = static_cast<uint8_t>(~c.Read(0xF1C001, 0));
        const uint8_t thirds = pad & 0x3F;
        const uint32_t home = HomeOf(kVars - 0x24E0), start = kHomeBits + 6;
        SetRam8(home + 1, Ram8(home));
        SetRam8(home, Swapped() ? seconds & 0x3F : thirds);
        SetRam8(kVars - 0x24E0, Swapped() ? thirds : seconds);
        // (Start: bit 1 of the byte, and of the frame before's)
        const uint8_t starts = Ram8(kVars - 0x24E4), secondStarts = starts & 2, thirdStarts = (pad & 0x80) ? 2 : 0;
        SetRam8(start + 1, Ram8(start));
        SetRam8(start, Swapped() ? secondStarts : thirdStarts);
        SetRam8(kVars - 0x24E4, static_cast<uint8_t>((starts & ~2) | (Swapped() ? thirdStarts : secondStarts)));
        // (nobody is in the game: the third's Start begins one, as the second's does, from the second's place)
        const bool can = Ram8(kFreePlay) != 0 || Ram16(kCredits) != 0;
        if (Ram8(kPlayersIn) == 0 && !g_inner && !Swapped() && can && thirdStarts && !secondStarts) {
            SwapThird();
        }
        return false;
    }

    // 01709C: the players' turns are given their controls: the other's
    bool ControlsTaken(M68K &) {
        if (Third()) {
            const uint32_t taken = HomeOf(kVars - 0x244C);
            SetRam8(taken + 1, Ram8(taken));
            SetRam8(taken, Ram8(HomeOf(kVars - 0x24E0)));
        }
        return false;
    }
    // 007C96, 007D90, 007E20, 010AEA: ... and are given none
    bool ControlsLeft(M68K &) {
        if (Third()) {
            SetRam16(HomeOf(kVars - 0x244C), 0);
        }
        return false;
    }
    // 01E832: a player has lost his life. If he is not alone in the game (01E876) he counts as playing till he is back
    bool LosesLife(M68K &c) {
        constexpr uint32_t site = At(0x01E876), in = kPlayersIn - 1;
        const uint8_t bits = Ram8(in);
        if (!Third() || !HasBit(in, true) || (bits & 3) == 0) {
            return false;
        }
        while (c.pc != site) {
            c.Interpret(c.pc);
        }
        SetRam8(in, 3);
        c.Interpret(site);
        SetRam8(in, bits);
        return true;
    }
    // 00B176: the count of the screen all go on from is hurried by a button of the first or the second (00B138): the other's
    bool CountHurried(M68K &c) {
        const uint32_t pad = HomeOf(kVars - 0x24E0);
        if (!OtherHas(kPlayersIn) || (Ram8(pad) & 0x30) == 0) {
            return false;
        }
        if ((Ram8(pad + 1) & 0x30) == 0) {
            c.pc = At(0x00B17C); // (a second at once)
            return true;
        }
        c.d[0] = (c.d[0] & ~0xFFu) | 8;
        return false;
    }

    // The other is put beside the second, where a scene has just put the two: on his side away from the first (behind him, as
    // he faces, if they are in line), and not as deep: in line with the first; between the two if they are far enough apart;
    // on the second's near side if the first stands on something
    constexpr int kApart = 0x28;
    void Move(uint32_t record, int across, int deep) {
        for (const uint32_t at : {0x20u, 0x48u}) {
            SetRam16(record + at, static_cast<uint16_t>(Ram16(record + at) + across));
        }
        for (const uint32_t at : {0x28u, 0x4Au}) {
            SetRam16(record + at, static_cast<uint16_t>(Ram16(record + at) + deep));
        }
    }
    void StandApart() {
        const uint32_t first = Player(0);
        const auto place = [](uint32_t record, uint32_t at) { return static_cast<int>(static_cast<int16_t>(Ram16(record + at))); };
        const bool two = Ram8(first) != 0;
        const int across = two ? place(kSecond, 0x20) - place(first, 0x20) : 0, deep = two ? place(first, 0x28) - place(kSecond, 0x28) : 0;
        int side = across >= 8 ? kApart : across <= -8 ? -kApart : Ram8(kSecond + 7) ? -kApart : kApart, nearer = deep;
        if (two && std::abs(deep) >= 24) {
            nearer = deep / 2;
        } else if (two && (deep == 0 || place(first, 0x24) != place(kSecond, 0x24))) {
            nearer = -12;
        }
        if (two && Ram8(kStage) == 1 && place(first, 0x28) == 0x270 && place(kSecond, 0x28) == 0x250) {
            // (the swim to the castle, 00C222: a lane for each in the water's height)
            Move(first, 0, 18);
            Move(kSecond, 0, 22);
            side = -0x10, nearer = -28;
        } else if (two && Ram8(kStage) == 0 && std::abs(place(first, 0x20) - 284) <= 4 && std::abs(place(first, 0x28) - 1396) <= 4) {
            // (the head of the stairs outside the bar: the three between the door's edge and the railing)
            Move(first, -10, 0);
            Move(kSecond, -10, 0);
            side = 24, nearer = -12;
        } else if (two && Ram8(kStage) == 4 && place(first, 0x28) == 0x50 && place(kSecond, 0x28) == 0x40 && across == -0x20) {
            side = 0x40, nearer = 0; // (up from the sewer: the wall is at the second's side)
        }
        for (const uint32_t at : {0x20u, 0x24u, 0x28u, 0x48u, 0x4Au, 0x50u}) {
            SetRam16(kHome + at, Ram16(kSecond + at));
        }
        Move(kHome, side, nearer);
    }

    // 016DC4: the players' turns begin. A scene puts the two where it wants them, all at once; the other goes with the second
    bool TurnsBegin(M68K &) {
        if (!Third() || g_inner) {
            return false;
        }
        SceneFlags();
        // (scenes also hold the two still, +D7, and take them away, their records' first byte cleared with their bits left. Each
        // one's own script holds him too, as he jumps down somewhere or comes in: that is not for the other)
        const uint8_t held = Ram8(kSecond + 0xD7);
        const bool stands = Ram32(kHome + 0x08) == 0x00040000 && Ram16(kHome + 0x0C) == 0;
        if (held != Ram8(kHeld) || (Ram16(kStep) == kStepPlay && held == 0 && stands)) {
            SetRam8(kHome + 0xD7, held);
        }
        if (Ram8(Player(0)) == 0 && Ram8(kSecond) == 0 && HasBit(kVars - 0x2060, false)) {
            SetRam8(kHome, 0);
        }
        const int across = static_cast<int16_t>(Ram16(kSecond + 0x20)), deep = static_cast<int16_t>(Ram16(kSecond + 0x28));
        const int moved = std::abs(across - static_cast<int16_t>(Ram16(kPlace))) + std::abs(deep - static_cast<int16_t>(Ram16(kPlace + 2)));
        if (OtherIn() && Ram8(kSecond) != 0 && Ram8(kHome) != 0 && moved >= 40) {
            StandApart();
            SetRam8(kHome + 7, Ram8(kSecond + 7));
        }
        return false;
    }
    // Scenes walk each player to a place of his own (his record's +A 0x14, the place at +B0), by his number: the other to the
    // second's. He stops a step behind him
    constexpr uint32_t kWalksTo = 0xFF23D0; // word: the place he has been given
    void OwnPlace() {
        const uint32_t place = kHome + 0xB0;
        uint16_t to = Ram16(place);
        if (Ram16(kHome + 0x08) != 4 || Ram16(kHome + 0x0A) != 0x14) {
            to = 0;
        } else if (to != Ram16(kWalksTo) && to != 0 && to == Ram16(kSecond + 0xB0)) {
            to = static_cast<uint16_t>(to + (static_cast<int16_t>(to - Ram16(kSecond + 0x20)) < 0 ? kApart : -kApart));
            SetRam16(place, to);
        }
        SetRam16(kWalksTo, to);
    }
    // 016DE0: the second's turn is done (if nobody holds him: +55 kept at +FF); the other's
    bool OthersTurn(M68K &c) {
        if (Third() && !g_inner) {
            OwnPlace();
            SetRam8(kHome + 0xFF, Ram8(kHome + 0x55));
            if (Ram8(kHome + 0xFF) == 0) {
                ForTheOther(c, At(0x017244));
            }
        }
        return false;
    }
    // 016DE6: what each was dealt this frame is put by (as the program does for the two)
    bool Dealt(M68K &) {
        if (Third() && !g_inner) {
            SetRam32(kHome + 0xB4, Ram32(kHome + 0xF0));
            SetRam32(kHome + 0xB8, Ram32(kHome + 0xF4));
            SetRam32(kHome + 0xF0, 0);
            SetRam32(kHome + 0xF4, 0);
            SetRam8(kHome + 0x98, 0);
            SetRam8(kHome + 0x89, 0);
        }
        return false;
    }
    // 016E6E: the turn of one who was held comes after the enemies'
    bool HeldTurn(M68K &c) {
        if (Third() && !g_inner) {
            if (Ram8(kHome + 0xFF) != 0) {
                ForTheOther(c, At(0x017244));
            }
            for (const auto &[place, record] : {std::pair{kPlace, kSecond}, std::pair{kHomePlace, kHome}}) {
                SetRam16(place, Ram16(record + 0x20));
                SetRam16(place + 2, Ram16(record + 0x28));
            }
            SetRam8(kHeld, Ram8(kSecond + 0xD7));
            SetRam8(kHomeHeld, Ram8(kHome + 0xD7));
        }
        return false;
    }

    // 00110E: a word for the task that writes the panels (D0 what, D1 which: 09CA84). The other's is done at once, as he is
    bool Said(M68K &c) {
        if (!Third() || !g_forOther) {
            return false;
        }
        const uint32_t what = c.d[0] & 0xFFFF;
        if (what < 0x3C) {
            const uint8_t *entry = Program(At(0x09CA84) + what);
            CallKeeping(c, static_cast<uint32_t>(entry[0] << 24 | entry[1] << 16 | entry[2] << 8 | entry[3]));
        }
        Return(c);
        return true;
    }

    // --- Whose it is: code that goes by a player's number to his points, his things or his bars, with the player at A<Reg>
    template <int Reg> bool WhoseIsIt(M68K &c) {
        if (!Third() || g_forOther || (c.a[Reg] & 0xFFFFFF) != kHome) {
            return false;
        }
        const uint32_t code = c.pc;
        ForTheOther(c, code);
        Return(c);
        return true;
    }
    // ... an object's, by the word at +At of A6
    template <uint32_t Word> bool WhoseObject(M68K &c) {
        if (!Third() || g_forOther || Ram16(c.a[6] + Word) != static_cast<uint16_t>(kHome)) {
            return false;
        }
        const uint32_t code = c.pc;
        ForTheOther(c, code);
        Return(c);
        return true;
    }

    // --- Choices
    int Far(uint32_t object, uint32_t record) { // (as 00287C has it)
        return std::abs(static_cast<int16_t>(Ram16(record + 0x20) + Ram16(record + 0x28) - Ram16(object + 0x20) - Ram16(object + 0x28)));
    }
    // An enemy (A6) has chosen whom to go for (+6C, A0 too): the other, if he is nearer, and not where he would be passed over
    void Nearer(M68K &c, bool onlySecond) {
        const uint32_t chosen = 0xFF0000 | Ram16(c.a[6] + 0x6C);
        if (!OtherPlays() || (chosen != Player(0) && chosen != kSecond) || (onlySecond && chosen != kSecond)) {
            return;
        }
        const uint8_t busy = Ram8(chosen + 0xCD), his = Ram8(kHome + 0xCD); // (down, or not to be hit)
        const bool there = static_cast<int8_t>(Ram8(chosen)) > 0;
        if (!there || his < busy || (his == busy && Far(c.a[6], kHome) < Far(c.a[6], chosen))) {
            SetRam16(c.a[6] + 0x6C, static_cast<uint16_t>(kHome));
            c.a[0] = kHome | 0xFF000000;
        }
    }
    template <bool OnlySecond> bool Chooses(M68K &c) {
        if (!Third() || g_choosing || !OtherPlays()) {
            return false;
        }
        const uint64_t cycles = c.cycles;
        const uint32_t code = c.pc;
        g_choosing = true;
        Call(c, code);
        g_choosing = false;
        c.cycles = cycles;
        Nearer(c, OnlySecond);
        Return(c);
        return true;
    }
    // A look at whether a player (A0) is near, that is asked of the first and then of the second: and of the other
    bool Looks(M68K &c) {
        if (!Third() || g_looking || (c.a[0] & 0xFFFFFF) != kSecond || !OtherPlays()) {
            return false;
        }
        const uint32_t code = c.pc;
        const uint64_t cycles = c.cycles;
        g_looking = true;
        const Kept kept(c);
        Call(c, code);
        if (c.flagZ) {
            kept.Put(c);
            c.a[0] = kHome | 0xFF000000;
            c.pc = code;
            Call(c, code);
        }
        g_looking = false;
        c.cycles = cycles;
        Return(c);
        return true;
    }
    // An enemy goes for another player than the one he was after (A2, put in +6C next): the three in turn
    bool GoesForAnother(M68K &c) {
        if (Third() && OtherPlays()) {
            const uint32_t after = Ram16(c.a[6] + 0x6C);
            const bool second = static_cast<int8_t>(Ram8(kSecond)) > 0;
            const uint32_t next = after == (kSecond & 0xFFFF) ? kHome : after == (kHome & 0xFFFF) ? Player(0) : second ? kSecond : kHome;
            c.a[2] = next | 0xFF000000;
        }
        return false;
    }

    // --- The camera (0A84CC): it goes by the two players' places. With three, by the ones furthest apart
    constexpr uint32_t kPlaces[] = {0x20, 0x28, 0x48, 0x4A};
    bool CameraGoes(M68K &c) {
        constexpr uint32_t kHere = kVars - 0x2060; // (who plays, a bit each: 3 is by two, 1 or 2 by one)
        const uint8_t here = Ram8(kHere);
        if (!Third() || g_camera || !HasBit(kHere, true) || (here & 3) == 0) {
            return false;
        }
        const uint32_t first = Player(0);
        uint16_t kept[2][4];
        uint32_t left = kHome, right = kHome;
        for (const uint32_t record : {first, kSecond}) {
            if ((here & (record == first ? 1 : 2)) == 0) {
                continue;
            }
            left = static_cast<int16_t>(Ram16(record + 0x20)) < static_cast<int16_t>(Ram16(left + 0x20)) ? record : left;
            right = static_cast<int16_t>(Ram16(record + 0x20)) >= static_cast<int16_t>(Ram16(right + 0x20)) ? record : right;
        }
        uint16_t put[2][4];
        for (int n = 0; n < 4; n++) {
            kept[0][n] = Ram16(first + kPlaces[n]), kept[1][n] = Ram16(kSecond + kPlaces[n]);
            put[0][n] = Ram16(left + kPlaces[n]), put[1][n] = Ram16(right + kPlaces[n]);
        }
        for (int n = 0; n < 4; n++) {
            SetRam16(first + kPlaces[n], put[0][n]);
            SetRam16(kSecond + kPlaces[n], put[1][n]);
        }
        SetRam8(kHere, here | 3);
        g_camera = true;
        CallKeeping(c, c.pc);
        g_camera = false;
        SetRam8(kHere, static_cast<uint8_t>((Ram8(kHere) & ~3) | (here & 3)));
        for (int n = 0; n < 4; n++) {
            SetRam16(first + kPlaces[n], kept[0][n]);
            SetRam16(kSecond + kPlaces[n], kept[1][n]);
        }
        Return(c);
        return true;
    }

    // 0AE33A: the second's bars are brought up to date (0AE326); the other's
    bool Bars(M68K &c) {
        if (Third() && !g_inner) {
            ForTheOther(c, At(0x0AE34E), [&] { c.a[1] = (kVars - 0x67AA) | 0xFF000000, c.a[2] = 0x90AD18, c.a[3] = 0x90AE98; });
        }
        return false;
    }
} // namespace

bool ThirdsCamera(M68K &c) {
    return CameraGoes(c);
}

void ThirdFrame(bool wanted) {
    if (Ram8(kPlayersIn) == 0 && Ram8(kVars - 0x2439) == 0 && (wanted || Third())) { // (nor as the screen to go on from ends)
        if (Swapped()) {
            SwapThird();
        }
        const uint8_t starts = Ram8(kHomeBits + 6), before = Ram8(kHomeBits + 7);
        for (uint32_t at = kHomeFrom; at < kHomeTo; at += 4) {
            SetRam32(at, 0);
        }
        SetRam8(kHomeBits + 6, starts);
        SetRam8(kHomeBits + 7, before);
        EachPanelCell([](uint32_t, uint32_t home) { SetRam32(home, 0x00200000); });
        SetRam8(kTally, 0);
        SetRam8(kThirdOn, wanted ? 1 : 0);
        SetRam8(kSwapped, 0);
        SetRam8(kHome + kNumber, 1);
        SetRam8(kHomeSeat + 2, 1);
    }
}

void punisher::RegisterThird() {
    for (const uint32_t turn : {HookAt(At(0x001424)), HookAt(At(0x0078E4)), HookAt(At(0x00DFC2)), HookAt(At(0x01080A)), HookAt(At(0x0108A0)),
                                HookAt(At(0x01252E)), HookAt(At(0x0125A0)), HookAt(At(0x09024E)), HookAt(At(0x0910E8)), HookAt(At(0x09161A)),
                                HookAt(At(0x091A60)), HookAt(At(0x095D00)), HookAt(At(0x08FC94)),
                                HookAt(At(0x01444E)), HookAt(At(0x01495E))}) {
        AddHook(turn, "SecondsTurn", SecondsTurn);
    }
    AddHook(HookAt(At(0x090266)), "OthersBlow", AlsoRuns<0x09024E>);
    AddHook(HookAt(At(0x091100)), "OthersBlowToo", AlsoRuns<0x0910E8>);
    AddHook(HookAt(At(0x091632)), "OthersBlowThree", AlsoRuns<0x09161A>);
    AddHook(HookAt(At(0x091A78)), "OthersBlowFour", AlsoRuns<0x091A60>);
    AddHook(HookAt(At(0x00A802)), "SeatsBegin", SeatsBegin);
    AddHook(HookAt(At(0x026452)), "SightStarts", SightStarts);
    AddHook(HookAt(At(0x012C60)), "PlaceShown", PlaceShown);
    AddHook(HookAt(At(0x012E44)), "Ranked", Ranked);
    AddHook(HookAt(At(0x00AAA2)), "AnyoneIn", AnyoneIn<0x00AAA8>);
    AddHook(HookAt(At(0x00AE26)), "AnyoneInToo", AnyoneIn<0x00AE26>);
    AddHook(HookAt(At(0x00A822)), "SeatsDone", SeatsDone);
    AddHook(HookAt(At(0x09C7F6)), "SelectsToo", SelectsToo);
    AddHook(HookAt(At(0x09C91A)), "ComesInLate", ComesInLate);
    AddHook(HookAt(At(0x007C30)), "GameSet", GameSet);
    AddHook(HookAt(At(0x007CEC)), "ListSet", ListSet);
    AddHook(HookAt(At(0x007E9A)), "GrenadesSet", GrenadesSet);
    AddHook(HookAt(At(0x00AEA8)), "ScreenToGoOn", ScreenToGoOn);
    AddHook(HookAt(At(0x0042B0)), "TextWiped", TextWiped);
    AddHook(HookAt(At(0x007832)), "OthersCleared", Cleared);
    AddHook(HookAt(At(0x007FC4)), "StageBegins", StageBegins);
    AddHook(HookAt(At(0x000CAC)), "ControlsRead", ControlsRead);
    AddHook(HookAt(At(0x01709C)), "ControlsTaken", ControlsTaken);
    for (const uint32_t left : {HookAt(At(0x007C96)), HookAt(At(0x007D90)), HookAt(At(0x007E20)), HookAt(At(0x010AEA))}) {
        AddHook(left, "ControlsLeft", ControlsLeft);
    }
    AddHook(HookAt(At(0x01E832)), "LosesLife", LosesLife);
    AddHook(HookAt(At(0x00B176)), "CountHurried", CountHurried);
    AddHook(HookAt(At(0x016DC4)), "TurnsBegin", TurnsBegin);
    AddHook(HookAt(At(0x016DE0)), "OthersTurn", OthersTurn);
    AddHook(HookAt(At(0x016DE6)), "Dealt", Dealt);
    AddHook(HookAt(At(0x016E6E)), "HeldTurn", HeldTurn);
    AddHook(HookAt(At(0x00110E)), "Said", Said);
    AddHook(HookAt(At(0x003534)), "WhoseHits", WhoseIsIt<0>);
    AddHook(HookAt(At(0x07A012)), "WhoseGrenade", WhoseIsIt<2>);
    AddHook(HookAt(At(0x083514)), "WhoseThrow", WhoseIsIt<1>);
    AddHook(HookAt(At(0x06FF1A)), "WhoseThrowToo", WhoseObject<0x5E>);
    AddHook(HookAt(At(0x099BE4)), "WhoseIcon", WhoseIsIt<0>);
    AddHook(HookAt(At(0x099C2C)), "WhoseIconGone", WhoseIsIt<0>);
    AddHook(HookAt(At(0x099C6A)), "WhoseShots", WhoseIsIt<0>);
    AddHook(HookAt(At(0x09A0A8)), "WhosePoints", WhoseObject<0x5E>);
    AddHook(HookAt(At(0x09A0DC)), "WhoseThing", WhoseObject<0x5E>);
    for (const uint32_t bar : {HookAt(At(0x0AE0A6)), HookAt(At(0x0AE0C4)), HookAt(At(0x0AE0D2)), HookAt(At(0x0AE0F6))}) {
        AddHook(bar, "WhoseBar", WhoseObject<0x5E>);
    }
    AddHook(HookAt(At(0x00284C)), "Chooses", Chooses<false>);
    for (const uint32_t choice : {HookAt(At(0x003918)), HookAt(At(0x003924)), HookAt(At(0x003958)), HookAt(At(0x003964)), HookAt(At(0x003970))}) {
        AddHook(choice, "ChoosesSecond", Chooses<true>);
    }
    for (const uint32_t look : {HookAt(At(0x03545C)), HookAt(At(0x02BBD8)), HookAt(At(0x0501E6)), HookAt(At(0x062118)), HookAt(At(0x038CE4)),
                                HookAt(At(0x04408E)), HookAt(At(0x052988)), HookAt(At(0x054564)), HookAt(At(0x059544)), HookAt(At(0x027D24)),
                                HookAt(At(0x029424)), HookAt(At(0x035A90)), HookAt(At(0x0479CC)), HookAt(At(0x05E452)), HookAt(At(0x05FA44)),
                                HookAt(At(0x064634)), HookAt(At(0x065DB8)), HookAt(At(0x06A9B6)), HookAt(At(0x09B902)), HookAt(At(0x07BE06))}) {
        AddHook(look, "Looks", Looks);
    }
    for (const uint32_t place : {HookAt(At(0x0338C6)), HookAt(At(0x0364A8)), HookAt(At(0x0392B2)), HookAt(At(0x04446A)), HookAt(At(0x052E1C)),
                                 HookAt(At(0x054982)), HookAt(At(0x059ACE))}) {
        AddHook(place, "GoesForAnother", GoesForAnother);
    }
    AddHook(HookAt(At(0x0AE33A)), "Bars", Bars);
    RegisterTally();
    RegisterWaits();
    RegisterGoOn();
}

} // namespace cps2recomp
