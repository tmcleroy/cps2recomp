// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// A player who joins a game that is on chooses who he is, as at the character select (select.cpp): his panel has the
// character's face and name, the stick goes to the other one, a button takes him, and so does the end of the time. The game
// waits to bring him in till then. One who goes on after his last life is who he was.
//
// His seat's record (A4) is at step E as he comes in; 00B620 is where it gives him his lives.
#include "third.h"

#include <algorithm>
#include <string_view>

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint16_t kFrames = 8 * 60;
    constexpr uint32_t Left(int seat) {
        return kJoins + static_cast<uint32_t>(seat) * 2;
    }

    // Whether a seat's player is in the game, or may still go on: his character is his
    bool Has(int seat) {
        const auto bit = [seat](uint32_t at) { return seat == 0 ? (Ram8(at) & 1) != 0 : (seat == 2) != Swapped() ? OtherHas(at) : (Ram8(at) & 2) != 0; };
        return bit(kPlayersIn) || bit(kPlayersIn - 1);
    }
    int Others(int seat, int character) {
        int there = 0;
        for (int other = 0; other < Seats(); other++) {
            there += other != seat && Has(other) && CharacterOf(other) == character;
        }
        return there;
    }
    // He is `character` now, in the second one's colours if somebody has the character's own
    void Be(int seat, int character) {
        bool own = false;
        for (int other = 0; other < Seats(); other++) {
            own = own || (other != seat && Has(other) && CharacterOf(other) == character && Ram8(Chooser(other) + 2) == 0);
        }
        SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(character));
        SetRam8(Chooser(seat), kChosen);
        SetRam8(Chooser(seat) + 2, own ? 1 : 0);
    }

    // His half of the panels (the third's is the second's: third.cpp), by the first's columns
    uint32_t Place(int seat, int column, int row) {
        return 0x90A000 + static_cast<uint32_t>((column + (seat == 0 ? 0 : 25)) * 0x80 + row * 4);
    }
    void Cell(int seat, int column, int row, uint32_t cell) {
        SetRam32(Place(seat, column, row), cell);
    }
    void Wipe(int seat) {
        for (int column = 1; column < 22; column++) {
            for (int row = 3; row < 9; row++) {
                Cell(seat, column, row, 0x00200000);
            }
        }
        for (int column = 4; column < 13; column++) { // (the top of the Punisher's name; the rest of the row is the scores')
            Cell(seat, column, 2, 0x00200000);
        }
    }
    void Draw(M68K &c, int seat, bool both, int seconds) {
        Wipe(seat);
        CallKeeping(c, At(0x0AE23C)); // (A6: his record)
        for (int cell = 0; cell < 9; cell++) { // (in the second one's colours, if he would be)
            SetRam16(Place(seat, 1 + cell % 3, 3 + cell / 3) + 2, static_cast<uint16_t>(FaceColours(seat)));
        }
        for (int column = 4; column < 22; column++) {
            Cell(seat, column, 5, 0x00200000); // (no health yet)
        }
        for (int row = 3; row < 5; row++) { // (nor lives, and the x before them)
            Cell(seat, 12, row, 0x00200000);
            Cell(seat, 13, row, 0x00200000);
        }
        // (under the name, where his health will be. The small letters: a tile each, by their ASCII)
        const std::string_view words = both ? "<SELECT> " : "SELECT ";
        for (size_t n = 0; n <= words.size(); n++) {
            const char letter = n < words.size() ? words[n] : static_cast<char>('0' + seconds);
            Cell(seat, 4 + static_cast<int>(n), 5, static_cast<uint32_t>(letter) << 16 | 2);
        }
    }

    // 00B4A0: a player who was out has pressed Start, and it is paid for
    bool Joins(M68K &c) {
        const int seat = Picking() ? SeatOf(c.a[4]) : -1;
        if (seat >= 0) {
            SetRam16(Left(seat), kFrames);
            Be(seat, Others(seat, CharacterOf(seat)) >= kMost ? 1 - CharacterOf(seat) : CharacterOf(seat));
        }
        return false;
    }
    // 00B620: he comes in
    bool ComesIn(M68K &c) {
        const int seat = Picking() ? SeatOf(c.a[4]) : -1;
        if (seat < 0 || Ram16(Left(seat)) == 0) {
            return false;
        }
        const uint16_t left = Ram16(Left(seat));
        if (Ram8(kStage) == 7) { // (a bonus round is too short to choose in)
            SetRam16(Left(seat), 0);
            return false;
        }
        if (Ram16(kStep) == kStepPlay) { // (between stages there are no panels: he chooses in the next)
            const int who = CharacterOf(seat);
            const bool both = Others(seat, 1 - who) < kMost;
            const uint32_t controls = kVars - (seat == 0 ? 0x24E2 : 0x24E0);
            const uint8_t pressed = Ram8(controls) & static_cast<uint8_t>(~Ram8(controls + 1));
            if ((pressed & 3) != 0 && both) {
                Be(seat, 1 - who);
            }
            if ((pressed & 0x30) != 0 || left == 1) {
                SetRam16(Left(seat), 0);
                Be(seat, CharacterOf(seat));
                Wipe(seat);
                return false;
            }
            Draw(c, seat, both, (left + 59) / 60);
            SetRam16(Left(seat), static_cast<uint16_t>(left - 1));
        }
        Return(c);
        return true;
    }
} // namespace

void punisher::RegisterJoins() {
    AddHook(HookAt(At(0x00B4A0)), "Joins", Joins);
    AddHook(HookAt(At(0x00B620)), "ComesIn", ComesIn);
}

} // namespace cps2recomp
