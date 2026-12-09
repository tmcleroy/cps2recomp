// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Armored Warriors: the bonus count with a column per player after some sections, with four (not yet seen on the
// screen with four: made-up play has not reached one since). The program has the count for one, two and three
// (037B5C, by the players in, A5+1DF; four.cpp takes four as three), and three's (0382CC) has each player's column 16
// text columns on from the one before, written out for each with its own places: the label ("1P", 0382E4), the
// bonus's picture and its count (x1, 038308, 0384B8), the bonus (00005826's big digits, 038580).
// With four:
// - the three columns are put 12 columns apart (kColumns: each place the count names moved by its column, 4k + 2 to
//   the left), so that a fourth fits on the right;
// - the fourth's column is drawn as the third's is, 12 columns on, with the game's own routines (038946, 03896C,
//   0389E4, 005826) when the count begins (TallyFour), its bonus put in its score then (1000 for each of +109, as
//   038994 counts it); the "PERFECT" bonus (20000, 0386C6) given to it as to the others. It does not count for the
//   "WIN" (A5-45FB, worked out for three at 0382DE).
#include "armwar.h"
#include "hook_calls.h"

namespace cps2recomp {

bool FourPlayers(); // four.cpp

namespace {
    using namespace armwar;

    constexpr uint32_t kColumn = 0x80, kVideo = 0x900000;
    // The count's big label digits (2 x 2 tiles, 038946): "1" 50C, "2" 50E, "3" 580 (0382F0, 03835C, 0383DC); "4" after it
    constexpr uint16_t kFourDigit = 0x0582;

    bool FourCount() {
        return FourPlayers() && Ram8(kInGame) == 4;
    }

    // Where three's count names a place in the text screen (lea $90xxxx,aN): the instruction after it, and N
    struct Place {
        uint32_t address;
        uint8_t reg;
    };
    constexpr Place kColumns[] = {
        {HookAt(0x0382EA), 4}, {HookAt(0x03830E), 4}, {HookAt(0x038322), 4}, {HookAt(0x038334), 4}, {HookAt(0x038356), 4},
        {HookAt(0x03837A), 4}, {HookAt(0x03838E), 4}, {HookAt(0x0383A0), 4}, {HookAt(0x0383D6), 4}, {HookAt(0x0383FA), 4},
        {HookAt(0x03840E), 4}, {HookAt(0x038420), 4}, {HookAt(0x0384BE), 4}, {HookAt(0x0384C8), 4}, {HookAt(0x0384EA), 4},
        {HookAt(0x0384F4), 4}, {HookAt(0x03850E), 4}, {HookAt(0x038518), 4}, {HookAt(0x03857C), 4}, {HookAt(0x038586), 1},
        {HookAt(0x0385E6), 4}, {HookAt(0x0385F0), 1}, {HookAt(0x038648), 4}, {HookAt(0x038652), 1}, {HookAt(0x0386D2), 1},
        {HookAt(0x038744), 1}, {HookAt(0x03876C), 1}, {HookAt(0x0387CC), 1}, {HookAt(0x038830), 1}, {HookAt(0x03888C), 1},
    };

    // The column a place of three's count goes to with four: player k's (k = its column / 16) 4k + 2 to the left
    uint32_t Moved(uint32_t at) {
        const uint32_t column = (at - kVideo) / kColumn;
        const uint32_t k = column / 16 > 2 ? 2 : column / 16;
        return at - (4 * k + 2) * kColumn;
    }
    // The fourth's place for one of the third's: 12 columns on from the third's with four
    uint32_t Fourth(uint32_t third) {
        return Moved(third) + 12 * kColumn;
    }

    bool ColumnFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        for (const Place &place : kColumns) {
            if (place.address == c.pc) {
                c.a[place.reg] = Moved(c.a[place.reg]);
                break;
            }
        }
        return false;
    }

    // The bonus shown in a column (+138, BCD) at the third's place for it (9011D0), in big digits (005826)
    void DrawBonus(M68K &c, uint32_t p) {
        CallKeeping(c, 0x005826, [&] {
            c.a[1] = Fourth(0x9011D0);
            c.d[0] = Ram32(p + 0x138);
            SetLow16(c.d[2], 3);
        });
    }

    // 0382DE (three's count begins): the fourth's column, as 0383CC-038420 and 038508-03852A draw the third's; its
    // bonus into its score
    bool TallyFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        const uint32_t p = Player(3);
        const uint16_t colour = Ram8(p + 0x183);
        const auto Draw2x2 = [&](uint32_t at, uint16_t tile, uint16_t tileColour) {
            CallKeeping(c, 0x038946, [&] {
                c.a[4] = at;
                SetLow16(c.d[0], tile);
                SetLow16(c.d[1], tileColour);
            });
        };
        Draw2x2(Fourth(0x9013B8) - kColumn, kFourDigit, colour); // ("4", where the third's "3" is but a column left:
        Draw2x2(Fourth(0x9013B8) + kColumn, 0x056A, colour);     //  the third's label is a column right of the others')
        const bool four = Ram8(kStage) == 4;
        CallKeeping(c, 0x03896C, [&] {
            c.a[4] = Fourth(0x901244);
            SetLow16(c.d[0], four ? 0x16C0 : 0x16E0);
            SetLow16(c.d[1], four ? 0x1A : 0x12);
        });
        SetRam16(Fourth(0x901448), 0x58);
        SetRam16(Fourth(0x901448) + 2, 0);
        CallKeeping(c, 0x0389E4, [&] { // (its count, x1)
            c.a[0] = p;
            c.a[4] = Fourth(0x9014C4);
        });
        Draw2x2(Fourth(0x9015D0), 0x80, 3);
        const uint8_t count = Ram8(p + 0x109); // (BCD)
        SetRam32(p + 0x138, static_cast<uint32_t>(count) << 12); // (BCD: count thousands)
        if (count != 0) {
            CallKeeping(c, 0x00550E, [&] { // (into its score: a3 just past what is added, as 038592-0385A4)
                c.a[0] = p;
                c.a[3] = p + 0x13C;
            });
            CallKeeping(c, 0x00551E, [&] { c.a[0] = p; });
        }
        SetRam8(p + 0x109, 0);
        DrawBonus(c, p);
        return false;
    }

    // 038704 (the first player given the "PERFECT" bonus, 20000, at 0386C6: the others are given it after): the
    // fourth's too
    bool PerfectFour(M68K &c) {
        if (!FourCount()) {
            return false;
        }
        const uint32_t p = Player(3);
        const uint32_t shown = Ram32(p + 0x138);
        SetRam32(p + 0x138, 0x20000);
        CallKeeping(c, 0x00550E, [&] {
            c.a[0] = p;
            c.a[3] = p + 0x13C;
        });
        CallKeeping(c, 0x00551E, [&] { c.a[0] = p; });
        // (the bonus shown, BCD, with 20000 more)
        uint32_t sum = 0, carry = 0;
        for (int digit = 0; digit < 8; digit++) {
            uint32_t d = ((shown >> (4 * digit)) & 0xF) + ((0x20000u >> (4 * digit)) & 0xF) + carry;
            carry = d > 9 ? 1 : 0;
            sum |= (d > 9 ? d - 10 : d) << (4 * digit);
        }
        SetRam32(p + 0x138, sum);
        DrawBonus(c, p);
        return false;
    }
} // namespace

void RegisterFourTally() {
    for (const Place &place : kColumns) {
        AddHook(place.address, "ColumnFour", ColumnFour);
    }
    AddHook(0x0382DE, "TallyFour", TallyFour);
    AddHook(0x038704, "PerfectFour", PerfectFour);
}

} // namespace cps2recomp
