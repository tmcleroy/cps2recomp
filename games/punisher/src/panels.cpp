// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's panels with three players (third.cpp), and the portraits of a second and a third one of the same character
// (pick.cpp). The text screen (8-pixel tiles, a map of 64 x 64 at 908000 whose lower half, 90A000, is the one shown) has 48
// columns: the game gives half of them to each of two players, with the clock between them. For three, 14 columns each, two
// between and one at each end.
//
// - The game's map is not rearranged, and the game writes its two halves as it always does: the one of the second and the
//   third who is not in the second's place has his in a copy of that half (third.cpp). As each vertical blank begins the map is
//   copied to video memory the game never uses (924000), the copy put in three, and the board given the copy's place.
// - A panel's 14 columns: the portrait, the name and the lives as they are; his points above the name's end; his health bar and
//   what he hits's, 10 tiles of them for the game's 17; what he hits's name. The best score is left out, and the clock
//   too until its last ten seconds, when the game has it flash: then it is under the middle panel. The grenades and the weapon
//   in hand stay in the picture's bottom corners, the middle one's between them: a boss's bar is two rows higher, over
//   them, and they are left out of scenes, whose words are there. A player who is out has the game's own words in his panel
//   ("JOIN IN !", "CONTINUE? 20"), 14 columns at most.
#include "hook_calls.h"
#include "pick.h"
#include "third.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint32_t kMap = 0x908000, kCopy = 0x924000, kMapSize = 0x4000, kShownHalf = 0x2000;
    constexpr uint16_t kMapPlace = 0x9080, kCopyPlace = 0x9240;
    constexpr uint32_t kMapPlaceVar = kVars - 0x2476; // (word: the text's place the game gives the board: 000ADA)
    constexpr uint32_t kShown = 0xFF23C8;             // byte: the board has the copy's place
    constexpr uint32_t kSceneLeft = 0xFF23DC;         // byte: frames the grenades are still left out for (SceneOn)

    constexpr uint32_t kBlankCell = 0x00200000;
    constexpr uint16_t kBarEmpty = 0x160, kBarFull = 0x168, kBarEnd = 0x169;
    constexpr int kBar = 17, kShort = 10; // a bar's tiles, the game's and here

    uint32_t At48(uint32_t half, int column, int row) {
        return half + static_cast<uint32_t>(column * 0x80 + row * 4);
    }
    // A cell of a player's half of the panels, by the first player's columns (0 to 21), wherever his is
    uint32_t Theirs(int seat, int column, int row) {
        const uint32_t half = kMap + kShownHalf;
        if (seat == 0) {
            return Ram32(At48(half, column, row));
        }
        const uint32_t cell = At48(half, column + 25, row);
        return Ram32((seat == 2) != Swapped() ? HomeOfCell(cell) : cell);
    }
    bool Shown() {
        return Third() && Ram8(kShown) != 0;
    }
    void SetShown(bool shown) {
        if (Third()) {
            SetRam8(kShown, shown ? 1 : 0);
        }
    }
    // Whether a panel's portrait is at a column of the game's
    bool Faced(int column) {
        const uint16_t tile = Ram16(At48(kMap + kShownHalf, column, 3));
        return tile == 0x209 || tile == 0x20C;
    }
    void Put(int column, int row, uint32_t cell) {
        SetRam32(At48(kCopy + kShownHalf, column, row), cell);
    }
    uint16_t TileOf(uint32_t cell) {
        return static_cast<uint16_t>(cell >> 16);
    }

    bool Blank(uint32_t cell) {
        return TileOf(cell) == 0x20 || TileOf(cell) == 0;
    }

    // A bar's row, from column 4 on: 17 tiles and an end, drawn in 10 and an end at (column, row)
    void Bar(int seat, int from, int column, int row) {
        int tiles = 0, pixels = 0;
        const uint32_t colours = Theirs(seat, 4, from) & 0xFFFF;
        while (tiles <= kBar && TileOf(Theirs(seat, 4 + tiles, from)) != kBarEnd) {
            const int tile = TileOf(Theirs(seat, 4 + tiles, from));
            if (tile < kBarEmpty || tile > kBarFull) {
                return; // (no bar there)
            }
            pixels += tile - kBarEmpty;
            tiles++;
        }
        const int length = std::max(1, (tiles * kShort + kBar - 1) / kBar);
        int left = tiles == 0 ? 0 : (pixels * length + tiles - 1) / tiles; // (anything left is seen)
        for (int n = 0; n < length; n++) {
            const int part = std::min(left, 8);
            Put(column + n, row, static_cast<uint32_t>(kBarEmpty + part) << 16 | colours);
            left -= part;
        }
        Put(column + length, row, static_cast<uint32_t>(kBarEnd) << 16 | colours);
    }

    void Panel(int seat) {
        const int left = seat * 16 + 1;
        const bool face = TileOf(Theirs(seat, 1, 3)) == 0x209 || TileOf(Theirs(seat, 1, 3)) == 0x20C;
        if (!face) {
            // (words, from their first letter on)
            int first = 1;
            while (first < 21 && (TileOf(Theirs(seat, first, 3)) == 0x20 || TileOf(Theirs(seat, first, 3)) == 0)) {
                first++;
            }
            for (int n = 0; first < 21 && n < 14 && first + n < 22; n++) {
                Put(left + n, 3, Theirs(seat, first + n, 3));
                Put(left + n, 4, Theirs(seat, first + n, 4));
            }
            return;
        }
        const uint32_t colours = FaceColours(seat);
        for (int row = 3; row < 6; row++) {
            for (int n = 0; n < 3; n++) {
                Put(left + n, row, (Theirs(seat, 1 + n, row) & 0xFFFF0000) | colours);
            }
        }
        for (int row = 2; row < 5; row++) {
            for (int n = 0; n < 10; n++) {
                Put(left + 3 + n, row, Theirs(seat, 4 + n, row));
            }
        }
        for (int n = 0; n < 7; n++) { // (the points: 15-21, on the name's lower row)
            if (const uint32_t digit = Theirs(seat, 15 + n, 4); TileOf(digit) != 0x20) {
                Put(left + 7 + n, 2, digit);
            }
        }
        if (const int health = TileOf(Theirs(seat, 4, 5)); health >= kBarEmpty && health <= kBarEnd) {
            Bar(seat, 5, left + 3, 5);
        } else { // (joins.cpp's words)
            for (int n = 0; n < 11; n++) {
                Put(left + 3 + n, 5, Theirs(seat, 4 + n, 5));
            }
        }
        for (int row = 6; row < 8; row++) {
            for (int n = 0; n < 3; n++) {
                Put(left + n, row, Theirs(seat, 1 + n, row));
            }
            Bar(seat, row, left + 3, row);
        }
        for (int n = 0; n < 14; n++) {
            Put(left + n, 8, Theirs(seat, 1 + n, 8));
        }
    }
    // A boss's picture, bar and name (columns 5 to 42, rows 27 to 29; a second one's bar in 28) go two rows up, for the middle
    // one's grenades to be in line with the others'
    bool BossRaised() {
        constexpr int kFrom = 5, kTo = 43, kRow = 27, kUp = 2;
        const auto shown = [](int column, int row) { return Ram32(At48(kMap + kShownHalf, column, row)); };
        bool boss = !Blank(shown(kFrom, kRow)) && TileOf(shown(kFrom + 3, kRow)) >= kBarEmpty && TileOf(shown(kFrom + 3, kRow)) <= kBarEnd;
        for (int column = kFrom; column < kTo; column++) {
            boss = boss && Blank(shown(column, kRow - 1)); // (words are two rows high: this is their upper one)
        }
        for (int column = kFrom; boss && column < kTo; column++) {
            for (int row = kRow; row < kRow + 3; row++) {
                Put(column, row - kUp, shown(column, row));
            }
            Put(column, kRow + 1, kBlankCell);
            Put(column, kRow + 2, kBlankCell);
        }
        return boss;
    }
    // A scene is on: between rooms, as a stage begins, all the players held still or walked about, or words at the bottom; and a
    // moment more (their next page comes). The grenades and weapons would be in the words' way
    bool SceneOn() {
        constexpr int kHeld = 40;
        bool held = true; // (nobody there: a stage's title)
        for (int seat = 0; seat < 3; seat++) {
            const uint32_t record = Record(seat);
            held = held && (Ram8(record) == 0 || Ram8(record + 0xD7) != 0 || Ram32(record + 0x08) == 0x00040014);
        }
        bool scene = held || Ram16(kStep) == 0x04 || Ram16(kStep) == 0x0C;
        for (int cell = 0; cell < 38 * 6 && !scene; cell++) {
            scene = !Blank(Ram32(At48(kMap + kShownHalf, 5 + cell % 38, 24 + cell / 38)));
        }
        const int left = Ram8(kSceneLeft);
        SetRam8(kSceneLeft, static_cast<uint8_t>(scene ? kHeld : std::max(left - 1, 0)));
        return scene || left != 0;
    }
    // The grenades (rows 28 and 29: 1-4 the first's, 18-21 the second's) and the weapon in hand (26 and 27: its picture and what is
    // left in it, 0-2 and 3-4; the second's 20-22 and 18-19)
    void Hands(int seat) {
        const uint32_t half = kMap + kShownHalf;
        const auto cell = [&](int column, int row) { return seat == 0 ? Ram32(At48(half, column, row)) : Theirs(seat, column - 25, row); };
        const auto copy = [&](int from, int fromRow, int columns, int to, int toRow) {
            for (int row = 0; row < 2; row++) {
                for (int n = 0; n < columns; n++) {
                    if (const uint32_t what = cell(from + n, fromRow + row); !Blank(what)) {
                        Put(to + n, toRow + row, what);
                    }
                }
            }
        };
        if (seat == 1) {
            copy(43, 28, 4, 20, 28);
            copy(45, 26, 3, 25, 28);
            copy(43, 26, 2, 28, 28);
        } else if (seat == 2) {
            copy(43, 26, 5, 43, 26);
            copy(43, 28, 5, 43, 28);
        }
    }

    // A stage's results (tally.cpp): the two halves of their table, the second's 23 columns on from the first's, in 16 columns
    // each: the total under its name, a row's words and its number side by side, and what was picked up
    void Results(int seat, int shown) {
        // (the bonus round's boards are the first's and the second's, the third's things between them)
        const int left = (shown == 4 && seat > 0 ? 3 - seat : seat) * 16 + 1, totals = shown == 4 ? 14 : 9; // (the row they are in)
        const bool table = shown == 3;
        const auto cell = [&](int column, int row) {
            if (seat == 0) {
                return Ram32(At48(kMap + kShownHalf, column, row));
            }
            const uint32_t at = At48(kMap + kShownHalf, column + 23, row);
            return column < 3 ? kBlankCell : Ram32((seat == 2) != Swapped() ? HomeOfTallyCell(at) : at);
        };
        const auto put = [&](int column, int row, uint32_t what) {
            if (TileOf(what) != 0x20) {
                Put(left + column, row, what);
            }
        };
        for (int row = 0; row < 2; row++) {
            for (int n = 0; n < 5; n++) {
                put(n, totals + (shown == 4 ? -1 : 0) + row, cell(3 + n, totals + row));
            }
            for (int n = 0; n < 14; n++) {
                put(1 + n, totals + (shown == 4 ? 1 : 2) + row, cell(8 + n, totals + row));
            }
        }
        for (int row = 11; table && row < 20; row++) {
            for (int n = 0; n < 9; n++) {
                put(n, row + 2, cell(3 + n, row));
            }
            for (int n = 0; n < 7; n++) {
                put(8 + n, row + 2, cell(15 + n, row));
            }
        }
        for (int n = 0; table && n < 12 * 6; n++) { // (what was picked up: pictures of 3 by 2, six in a row, the second's
            // a column nearer; here four in a row, the first twelve)
            const int picture = n / 6, column = n % 3, row = n % 6 / 3;
            put(1 + picture % 4 * 3 + column, 22 + picture / 4 * 2 + row, cell((seat == 0 ? 4 : 3) + picture % 6 * 3 + column, 20 + picture / 6 * 2 + row));
        }
    }

    void CopyMap() {
        for (uint32_t at = 0; at < kMapSize; at += 4) {
            SetRam32(kCopy + at, Ram32(kMap + at));
        }
    }
    void Compose() {
        CopyMap();
        for (int column = 0; column < 48; column++) {
            for (int row = 2; row < 9; row++) {
                Put(column, row, kBlankCell);
            }
        }
        for (int column = 43; column < 48; column++) {
            for (int row = 26; row < 30; row++) {
                Put(column, row, kBlankCell);
            }
        }
        const int results = Ram8(kTally); // (2 the totals, 3 the whole table)
        for (int column = 0; results >= 2 && column < 48; column++) {
            for (int row = 9; row < (results == 3 ? 28 : 13); row++) {
                Put(column, row, kBlankCell);
            }
        }
        for (int seat = 0; seat < 3; seat++) {
            Panel(seat);
        }
        const bool boss = results < 2 && BossRaised(), scene = results < 2 && !boss && SceneOn(); // (a boss's fight is none)
        for (int cell = 0; scene && cell < 5 * 4; cell++) {
            Put(cell % 5, 26 + cell / 5, kBlankCell); // (the first's)
        }
        for (int seat = 0; seat < 3; seat++) {
            if (!scene) {
                Hands(seat);
            }
            if (results >= 2 && Ram8(Record(seat) + kInPlay) != 0) {
                Results(seat, results);
            }
        }
        const bool runsOut = Ram16(kVars - 0x6752) == 0 && results == 0; // (its tens, twice)
        for (int column = 22; runsOut && column < 26; column++) { // (the clock)
            for (int row = 4; row < 8; row++) {
                if (const uint32_t cell = Ram32(At48(kMap + kShownHalf, column, row)); TileOf(cell) != 0x20) {
                    Put(column, row + 5, cell);
                }
            }
        }
    }

    // The bonus round: the first's name and points on the left and the second's on the right, each over a board that counts his
    // hits, the clock between them. The third's are over and under the clock, and the right board is always the second's
    bool BonusRound() {
        if (!Third() || Ram8(kStage) != 7 || !OtherPlaysIn() || TileOf(Ram32(At48(kMap + kShownHalf, 29, 3))) == 0x20) {
            return false;
        }
        CopyMap();
        for (int column = 0; column < 48; column++) {
            for (int row = 2; row < 6; row++) {
                Put(column, row, kBlankCell);
            }
            for (int row = 26; row < 30; row++) {
                Put(column, row, kBlankCell);
            }
        }
        constexpr int kOver[3] = {6, 32, 19}; // (the columns each one's name is in, over his board, and the third's between them)
        for (int seat = 0; seat < 3; seat++) {
            for (int n = 0; n < 10; n++) {
                for (int row = 2; row < 5; row++) {
                    Put(kOver[seat] + n, row, Theirs(seat, 4 + n, row));
                }
            }
            for (int n = 0; n < 7; n++) {
                Put(kOver[seat] + 2 + n, 5, Theirs(seat, 15 + n, 4));
            }
        }
        const uint32_t firsts = kVars - 0x1FEA, seconds = kVars - 0x1FE9;
        const uint8_t hits = Ram8(Of(2, firsts, seconds)), rights = Ram8(Of(1, firsts, seconds));
        for (int n = 0; n < 8; n++) { // (in the clock's digits: 0AEC9C)
            const uint8_t *digits = Program(At(0x0AEC9C) + (n < 4 ? hits >> 4 : hits & 15) * 8u + n % 4 * 2u);
            Put(22 + n / 4 * 2 + n % 4 / 2, 9 + n % 2, static_cast<uint32_t>(digits[0] << 8 | digits[1]) << 16 | 0x1E);
        }
        for (int n = 0; n < 2; n++) { // (the board's: 003570)
            const uint8_t *digit = Program(At(0x003584) + (n == 0 ? rights >> 4 : rights & 15) * 2u);
            SetRam16(0x910000 + 0x2A44 + static_cast<uint32_t>(n) * 0x20, static_cast<uint16_t>(digit[0] << 8 | digit[1]));
        }
        if (const int results = Ram8(kTally); results == 4) {
            for (int column = 0; column < 48; column++) {
                for (int row = 13; row < 17; row++) {
                    Put(column, row, kBlankCell);
                }
            }
            for (int seat = 0; seat < 3; seat++) {
                Results(seat, results);
            }
        }
        return true;
    }

    // That screen for three (goon.cpp): a frame about each one's picture, and under it which player he is and his words
    bool GoOnWords() {
        if (!Third() || !GoOnTogether()) {
            return false;
        }
        CopyMap();
        for (int column = 0; column < 48; column++) {
            for (int row = 3; row < 30; row++) {
                // (the count a row higher: the pictures are 8 pixels up, to have the words under them)
                const bool count = row < 11 && column >= 17 && column <= 30;
                Put(column, row, count ? Ram32(At48(kMap + kShownHalf, column, row + 1)) : kBlankCell);
            }
        }
        const uint8_t *letters = Program(At(0x003C96));
        for (int seat = 0; seat < 3; seat++) {
            const int left = 1 + seat * 16;
            for (int column = 0; column < 14; column++) {
                const bool side = column == 0 || column == 13;
                for (int row = 0; row < 12; row += side ? 1 : 11) { // (its tiles, 00BCBE: 23C to 23E, 24C and 24E, 25C to 25E)
                    const uint32_t across = column == 0 ? 0 : column == 13 ? 2 : 1, down = row == 0 ? 0 : row == 11 ? 2 : 1;
                    Put(left + column, 11 + row, (0x23C + across + down * 0x10) << 16);
                }
            }
            for (int row = 18; row < 24; row++) { // (the sheet is a little wider than the frame: a full tile, in black)
                Put(left + 14, row, 0x1C0000 | kGoOnBlack);
            }
            const auto tile = [&](char c) { return static_cast<uint16_t>(letters[c * 2] << 8 | letters[c * 2 + 1]); };
            const auto blank = [&](int column) {
                const uint16_t there = TileOf(Theirs(seat, column, 3));
                return there == 0x20 || there == 0 || there == tile(' ');
            };
            int first = 1, last = seat == 0 ? 18 : 21; // (the count is beside the first's)
            while (first <= last && blank(first)) {
                first++;
            }
            while (last > first && blank(last)) {
                last--;
            }
            // (in the middle under it: FREE PLAY and JOIN IN ! are 9 long, INSERT COIN 11; as it ends, the same for all)
            constexpr char kOver[] = "GAME OVER";
            const bool over = GoOnOver();
            const int words = over ? 9 : std::min(last - first + 1, 14), at = left + (Ram8(kFreePlay) != 0 ? 1 : 0);
            const int from = words > 11 ? left : at + 3; // (INSERT 2 COINS has all the room there is)
            for (int row = 0; row < 2; row++) { // (letters two tiles high)
                const auto letter = [&](char c) { return (static_cast<uint32_t>(tile(c)) << 16 | 2) + static_cast<uint32_t>(row) * 0x100000; };
                if (words <= 11) {
                    Put(at, 28 + row, letter(static_cast<char>('1' + seat)));
                    Put(at + 1, 28 + row, letter('P'));
                }
                for (int n = 0; n < words; n++) {
                    Put(from + n, 28 + row, over ? letter(kOver[n]) : Theirs(seat, first + n, 3 + row));
                }
            }
        }
        return true;
    }
    // The ending's last screen has the names of the two for the ranking at the top: the other's are at the bottom, with which
    // player he is
    bool WordsBelow() {
        const bool writes = Ram16(kHomeSeatRecord + 0x08) == 6 && !Faced(1) && !Faced(26); // (his name)
        if (!Third() || Ram8(kVars - 0x2439) != 0 || !writes) {
            return false;
        }
        const int other = Swapped() ? 1 : 2;
        CopyMap();
        int first = 1;
        while (first < 21 && (TileOf(Theirs(other, first, 3)) == 0x20 || TileOf(Theirs(other, first, 3)) == 0)) {
            first++;
        }
        if (first < 21) {
            const uint8_t *letters = Program(At(0x003C96));
            const auto letter = [&](char c) { return static_cast<uint32_t>(letters[c * 2] << 8 | letters[c * 2 + 1]) << 16 | 2; };
            for (int row = 0; row < 2; row++) { // (letters two tiles high)
                const uint32_t lower = static_cast<uint32_t>(row) * 0x100000;
                Put(16, 28 + row, letter(static_cast<char>('1' + other)) + lower);
                Put(17, 28 + row, letter('P') + lower);
                for (int n = 0; n < 16 && first + n < 22; n++) {
                    Put(19 + n, 28 + row, Theirs(other, first + n, 3 + row));
                }
            }
        }
        return true;
    }

    // 000AA6: the vertical blank's interrupt begins
    bool BlankBegins(M68K &) {
        if (!Picking() || Ram16(kMapPlaceVar) != kMapPlace) {
            SetShown(false);
            return false;
        }
        const bool words = GoOnWords() || WordsBelow() || BonusRound();
        const bool panels = !words && (Faced(1) || Faced(26));
        DressFaces(panels);
        if (panels && !Third()) {
            for (int seat = 0; seat < 2; seat++) {
                for (int cell = 0; cell < 9 && Faced(seat ? 26 : 1); cell++) {
                    SetRam16(At48(kMap + kShownHalf, (seat ? 26 : 1) + cell % 3, 3 + cell / 3) + 2, static_cast<uint16_t>(FaceColours(seat)));
                }
            }
        }
        if (Third() && panels) {
            Compose();
        }
        SetShown(Third() && (panels || words));
        return false;
    }
    // 000B12: ... the board's registers are written
    bool BlankWritten(M68K &c) {
        if (Shown()) {
            c.nativeWrites++; // (as the game's own write: the picture drawn from the game's side is told, video/native.h)
            c.Write(0x800102, 1, kCopyPlace);
            c.nativeWrites--;
        }
        return false;
    }
} // namespace

void RegisterPanels() {
    AddHook(HookAt(At(0x000AA6)), "PanelsMade", BlankBegins);
    AddHook(HookAt(At(0x000B12)), "PanelsShown", BlankWritten);
}

} // namespace cps2recomp
