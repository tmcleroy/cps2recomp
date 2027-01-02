// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The screen all go on from when none is left (-2439), with who each player is (pick.cpp), and for three (third.cpp). The
// game's has two pictures side by side, the Punisher's for the first player and Nick Fury's for the second, each a window on
// its half of a background (scroll 2, and the sheet he lies on in scroll 3) with four objects before it: the body, who works
// on it, who watches, the pulse. Here each seat has his character's, for three narrower: its first 7 tiles across, where the
// body is. The background and the palettes are composed in copies the board is given; the objects are the game's own, a set
// for each seat run by its own code, and their sprites moved. The words for three are in panels.cpp.
#include "pick.h"
#include "third.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace cps2recomp {
using namespace punisher;

namespace {
    // Byte: for how many the screen is this one. Then a byte as it begins, for each seat a bit if he is the second one of his
    // character, and four on if he is Nick Fury (as it ends the seats are let go, one before the others)
    constexpr uint32_t kTogether = 0xFF23D2;
    constexpr uint32_t kAlone = 0xFF23D4; // byte: the seat, where it is for one
    int WhoIs(int seat) {
        return Ram8(kTogether + 1) >> (4 + seat) & 1;
    }

    // The game's objects (8 of C0 bytes, then the order they are drawn in), and each seat's: in video memory the program has no
    // use for, as the copies are. After a seat's, the byte the pulse's objects share (-778C)
    constexpr uint32_t kObjects = 0x920000, kObjectsSize = 0x620, kEach = 0xC0, kPulse = kVars - 0x778C;
    constexpr uint32_t kSeatsObjects = 0x920800, kSeatsSize = 0x800;
    constexpr uint32_t ObjectsOf(int seat) {
        return kSeatsObjects + static_cast<uint32_t>(seat) * kSeatsSize;
    }
    constexpr uint32_t kBack = 0x918000, kBackCopy = 0x928000, kColours = 0x914000, kColoursCopy = 0x92A000, kColoursSize = 0x1800;
    constexpr uint32_t kList = kVars - 0x2478, kSounds = kVars - 0x251A, kGoing = kVars - 0x2431;
    // Where the pictures are: their tiles across, the pixels from one to the next and to the first, and how much higher than the
    // game's (the layers are moved by `up`, and to the left by what the first is from the game's)
    struct Layout {
        int wide, apart, left, up;
    };
    constexpr int kLeft = 16; // (the game's first's)
    int Pictures() {
        return Ram8(kTogether);
    }
    Layout Laid() {
        return Pictures() == 3 ? Layout{7, 128, 8, 8} : Layout{10, 192, kLeft, 0};
    }
    // Whose the pictures are, from the left
    int SeatAt(int picture) {
        return Pictures() == 1 ? Ram8(kAlone) : picture;
    }
    constexpr int kFrom[2] = {16, 208}, kColumn[2] = {1, 13}; // where a character's picture is: in pixels, in tiles

    // Whether a seat has nothing to go on from (4: he has; E: he presses Start)
    bool IsOut(int seat) {
        const uint16_t step = Ram16(Of(seat, kSeats, kSeats + kSeatSize) + 0x08);
        return step != 4 && step != 0x0E;
    }
    // What a seat does on this screen: bit 0 he goes on, 2 his time is out, 4 he has nothing to go on from
    int Doing(int seat) {
        const uint8_t bits = seat == 2 || seat == 1 ? static_cast<uint8_t>(GoingBits(seat) >> 1) : Ram8(kGoing);
        return (bits & 0x15) | (IsOut(seat) && (bits & 1) == 0 ? 0x10 : 0);
    }
    // How grey a seat's picture is, 0 to 15: all of it if he is not in it, and more and more as the screen ends without him
    int OwnGrey(int seat) {
        const uint32_t record = Of(seat, kSeats, kSeats + kSeatSize);
        if (IsOut(seat)) {
            return 15;
        }
        const int left = Ram8(record + 0x30);
        return Ram16(record + 0x36) == 6 && left < 0x14 ? std::min(15, 0x14 - left) : 0;
    }
    int GreyOf(int seat) {
        const bool over = GoOnOver();
        int most = OwnGrey(seat);
        for (int other = 0; over && other < Pictures(); other++) { // (it ends for all at once)
            most = std::max(most, OwnGrey(other));
        }
        return (Doing(seat) & 1) != 0 ? 0 : most;
    }
    uint16_t Greyed(uint16_t colour, int steps) {
        const int r = colour >> 8 & 15, g = colour >> 4 & 15, b = colour & 15;
        const int grey = (std::max({r, g, b}) + std::min({r, g, b})) / 2; // (as 00BA1A)
        const auto to = [&](int v) { return v < grey ? std::min(grey, v + steps) : std::max(grey, v - steps); };
        return static_cast<uint16_t>((colour & 0xF000) | to(r) << 8 | to(g) << 4 | to(b));
    }

    // A seat's palettes in the copy: his sprites', his pulse's and of who works on him, and three of his background's
    constexpr uint32_t SuitOf(int seat) {
        return 8 + static_cast<uint32_t>(seat);
    }
    constexpr uint32_t PulseOf(int seat) {
        return 11 + static_cast<uint32_t>(seat);
    }
    constexpr uint32_t HelpersOf(int seat) {
        return 14 + static_cast<uint32_t>(seat);
    }
    constexpr uint32_t BackOf(int seat) {
        return 0x16 + static_cast<uint32_t>(seat) * 3;
    }
    constexpr uint32_t SheetOf(int seat) {
        return 10 + static_cast<uint32_t>(seat);
    }
    void Colours() {
        std::memcpy(Ram(kColoursCopy), Ram(kColours), kColoursSize);
        for (int picture = 0; picture < Pictures(); picture++) {
            const int seat = SeatAt(picture), who = WhoIs(seat), grey = GreyOf(seat);
            const bool twin = (Ram8(kTogether + 1) >> seat & 1) != 0;
            // (the game keeps both characters' as they are in colour, 00BABA: the sprites', the pulse's, the background's three
            // and the sheet's)
            const uint32_t kept = kVars - 0x7A6E + static_cast<uint32_t>(who) * 6 * 32;
            const uint32_t to[6] = {SuitOf(seat), PulseOf(seat), 0x40 + BackOf(seat), 0x41 + BackOf(seat), 0x42 + BackOf(seat), 0x60 + SheetOf(seat)};
            for (uint32_t palette = 0; palette < 6; palette++) {
                for (uint32_t n = 0; n < 16; n++) {
                    uint16_t colour = Ram16(kept + palette * 32 + n * 2);
                    if (const uint16_t second = SecondsColour(who, static_cast<int>(n)); palette == 0 && twin && second != 0) {
                        colour = static_cast<uint16_t>((colour & 0xF000) | second);
                    }
                    // (as bright as the screen is now)
                    const uint16_t bright = Ram16(kColours + (0x50 + static_cast<uint32_t>(who) * 3) * 32) & 0xF000;
                    const auto shown = [&](uint16_t from) { return static_cast<uint16_t>((Greyed(from, grey) & 0xFFF) | bright); };
                    SetRam16(kColoursCopy + to[palette] * 32 + n * 2, shown(colour));
                    if (palette == 0) {
                        // (the Punisher's helper is in his own colours whoever of the two he has; the second Nick Fury's is in
                        // black as he is, and what is drawn about him in brown too)
                        const uint16_t helpers = twin && who == 1 ? (n == 14 ? static_cast<uint16_t>(0x111) : colour) : Ram16(kept + n * 2);
                        SetRam16(kColoursCopy + HelpersOf(seat) * 32 + n * 2, shown(helpers));
                    }
                }
            }
        }
        for (uint32_t n = 0; n < 16; n++) {
            SetRam16(kColoursCopy + (0x20 + kGoOnBlack) * 32 + n * 2, 0xF000);
        }
    }
    constexpr uint32_t BackCell(int column, int row) {
        return static_cast<uint32_t>((row & 15) + column * 16 + (row >> 4) * 0x400) * 4;
    }
    // The sheets, of 4 tiles of scroll 3 (32 pixels) in its row 29: in the same map, past the columns of scroll 2 on screen
    constexpr int kSheet[2] = {1, 7};
    constexpr uint32_t SheetCell(int column) {
        return (29u & 7) * 4 + static_cast<uint32_t>(column) * 32 + (29u >> 3) * 0x800;
    }
    void Background() {
        for (uint32_t at = 0x1000; at < 0x1800; at += 4) { // (the rows on screen: 16 to 31)
            SetRam32(kBackCopy + at, 0x54000000);
        }
        std::memcpy(Ram(kBackCopy + 0x1800), Ram(kBack + 0x1800), 0x800);
        for (int column = 0; column < 16; column++) {
            SetRam32(kBackCopy + SheetCell(column), 0x1B800000);
        }
        const Layout laid = Laid();
        for (int seat = 0; seat < Pictures(); seat++) {
            for (int column = 0; column < 4; column++) {
                const uint32_t cell = Ram32(kBack + SheetCell(kSheet[WhoIs(seat)] + column));
                SetRam32(kBackCopy + SheetCell(1 + seat * laid.apart / 32 + column), (cell & ~31u) | SheetOf(seat));
            }
        }
        for (int seat = 0; seat < Pictures(); seat++) {
            const int who = WhoIs(seat);
            for (int column = 0; column < laid.wide; column++) {
                for (int row = 22; row < 31; row++) {
                    // (the pulse's grid, rows 28 on, has its own right edge)
                    const int theirs = kColumn[who] + (row >= 28 && column == laid.wide - 1 ? 9 : column);
                    const uint32_t cell = Ram32(kBack + BackCell(theirs, row));
                    const uint32_t palette = (cell & 31) - (who == 0 ? 0x10 : 0x13);
                    if (palette < 3) {
                        SetRam32(kBackCopy + BackCell(1 + seat * laid.apart / 16 + column, row), (cell & ~31u) | (BackOf(seat) + palette));
                    }
                }
            }
        }
    }

    // 00AF88: the other of the two is out of the game: the one with the count would have a screen for one. Of three each has his
    // picture, whoever is out in grey: as for one whose count has ended only now
    bool ForOne(M68K &c) {
        if (!Third()) {
            return false;
        }
        c.pc = At(0x00AF46);
        return true;
    }
    // 00B0D2: the screen's objects are made
    bool Made(M68K &c) {
        if (!Picking() || Ram8(kVars - 0x2439) == 0) {
            return false;
        }
        // (two who are the Punisher and Nick Fury, in this order, have the game's own; and so has one of them alone, whose
        // picture is larger, in the middle: only its colours and what it goes by are others')
        const int alone = std::max(0, SeatOf(c.a[4]));
        const bool together = Ram8(kVars - 0x2432) != 0;
        const bool boards = together ? !Third() && CharacterOf(0) == 0 && CharacterOf(1) == 1
                                     : CharacterOf(alone) == std::min(alone, 1) && Ram8(Chooser(alone) + 2) == 0;
        SetRam8(kTogether, static_cast<uint8_t>(boards ? 0 : together ? Seats() : 1));
        SetRam8(kAlone, static_cast<uint8_t>(alone));
        if (boards) {
            return false;
        }
        SetRam8(kTogether + 1, 0);
        for (int seat = 0; seat < Seats(); seat++) {
            SetRam8(kTogether + 1, static_cast<uint8_t>(Ram8(kTogether + 1) | (Ram8(Chooser(seat) + 2) != 0 ? 1 << seat : 0) | CharacterOf(seat) << (4 + seat)));
            const uint32_t own = ObjectsOf(seat);
            std::memcpy(Ram(own), Ram(kObjects), kObjectsSize);
            SetRam8(own + kObjectsSize, 0);
            for (uint32_t object = own; object < own + 8 * kEach; object += kEach) {
                const uint32_t task = Ram32(object + 0x72);
                const bool nicks = task == At(0x09A874) || task == At(0x09A60C) || task == At(0x09A78C) || task == At(0x09AC18);
                if (nicks != (CharacterOf(seat) == 1) || (Pictures() == 3 && task == At(0x09A874))) {
                    SetRam8(object, 0); // (another character's; and who watches, beyond the narrower picture)
                }
            }
        }
        return false;
    }
    // 09A496: the objects' turns, and the frame's list of sprites made of them
    bool g_running = false;
    uint32_t g_helpsFrom = 0, g_helpsTo = 0; // (while they run: where the sprites of who works on him are in the list)
    bool Turns(M68K &c) {
        if (g_running || !Picking() || Pictures() == 0) {
            return false;
        }
        g_running = true;
        const uint16_t list = Ram16(kList), sounds = Ram16(kSounds);
        const uint32_t from = list == 0x9000 ? 0x904000 : 0x900000; // (the one not shown)
        const uint8_t going = Ram8(kGoing);
        const Layout laid = Laid();
        std::vector<uint16_t> sprites;
        for (int picture = 0; picture < Pictures(); picture++) {
            const int seat = SeatAt(picture), who = WhoIs(seat);
            const uint16_t said = Ram16(kSounds);
            std::memcpy(Ram(kObjects), Ram(ObjectsOf(seat)), kObjectsSize);
            SetRam8(kPulse, Ram8(ObjectsOf(seat) + kObjectsSize));
            SetRam8(kGoing, static_cast<uint8_t>(Doing(seat) << who));
            SetRam16(kList, list);
            g_helpsFrom = g_helpsTo = 0;
            CallKeeping(c, At(0x09A496));
            SetRam8(kGoing, going);
            if (said != sounds) { // (one pulse is heard at a time)
                SetRam16(kSounds, said);
            }
            std::memcpy(Ram(ObjectsOf(seat)), Ram(kObjects), kObjectsSize);
            SetRam8(ObjectsOf(seat) + kObjectsSize, Ram8(kPulse));
            for (uint32_t at = from; at < from + 0x800 && Ram16(at + 6) < 0xFF00; at += 8) {
                const int across = (Ram16(at) & 511) - 64 - kFrom[who];
                const uint16_t look = Ram16(at + 6), palette = look & 31;
                const bool pulse = palette == 0x17 || palette == 0x18;
                if (Pictures() > 1 && pulse && (across < 0 || across >= laid.wide * 16)) { // (its own grid is 10 tiles across)
                    continue;
                }
                sprites.push_back(Pictures() == 1 ? Ram16(at) : static_cast<uint16_t>(across + 64 + laid.left + seat * laid.apart));
                sprites.push_back(static_cast<uint16_t>(Ram16(at + 2) - laid.up));
                sprites.push_back(Ram16(at + 4));
                const bool helps = g_helpsFrom != 0 && at >= g_helpsFrom && (g_helpsTo == 0 || at < g_helpsTo);
                sprites.push_back(static_cast<uint16_t>((look & ~31) | (pulse ? PulseOf(seat) : palette >= 2 ? palette : helps ? HelpersOf(seat) : SuitOf(seat))));
            }
        }
        uint32_t at = from;
        for (const uint16_t word : sprites) {
            SetRam16(at, word);
            at += 2;
        }
        SetRam32(at, 0x100); // (its end, as 09A508)
        SetRam32(at + 4, 0xFF00);
        g_running = false;
        Return(c);
        return true;
    }
    // 000B16: the vertical blank's interrupt has written where the layers are
    bool Placed(M68K &c) {
        if (Picking() && Pictures() != 0) {
            if (Ram8(kVars - 0x2439) == 0) {
                SetRam8(kTogether, 0);
                return false;
            }
            Colours();
            c.nativeWrites++;
            c.Write(0x80010A, 1, 0x92A0);
            c.nativeWrites--;
            if (Pictures() == 1) {
                return false;
            }
            Background();
            const Layout laid = Laid();
            const int across = kLeft - laid.left - 0x40;
            c.nativeWrites++;
            c.Write(0x800104, 1, 0x9280);
            c.Write(0x800106, 1, 0x9280);
            c.Write(0x800110, 1, static_cast<uint16_t>(Ram16(kVars - 0x250C) + across));
            c.Write(0x800112, 1, static_cast<uint16_t>(0x300 - Ram16(kVars - 0x2508) + laid.up));
            c.Write(0x800114, 1, static_cast<uint16_t>(Ram16(kVars - 0x2504) + across));
            c.Write(0x800116, 1, static_cast<uint16_t>(0x700 - Ram16(kVars - 0x2500) + laid.up));
            c.nativeWrites--;
        }
        return false;
    }
} // namespace

bool punisher::GoOnTogether() {
    return Picking() && Pictures() > 1 && Ram8(kVars - 0x2439) != 0;
}
bool punisher::GoOnOver() {
    if (!GoOnTogether()) {
        return false;
    }
    for (int seat = 0; seat < Pictures(); seat++) {
        const int doing = Doing(seat);
        if ((doing & 0x14) == 0 || (doing & 1) != 0) {
            return false; // (he has time left, or goes on)
        }
    }
    return true;
}
void punisher::GoOnDrawn(M68K &c) {
    if (g_running) {
        const uint32_t task = Ram32(c.a[6] + 0x72), at = c.a[4] & 0xFFFFFF;
        if (task == At(0x09A6BA) || task == At(0x09A78C)) {
            g_helpsFrom = at;
        } else if (g_helpsFrom != 0 && g_helpsTo == 0) {
            g_helpsTo = at;
        }
    }
}
void punisher::RegisterGoOn() {
    AddHook(HookAt(At(0x00AF88)), "GoOnForOne", ForOne);
    AddHook(HookAt(At(0x00B0D2)), "GoOnMade", Made);
    AddHook(HookAt(At(0x09A496)), "GoOnTurns", Turns);
    AddHook(HookAt(At(0x000B16)), "GoOnPlaced", Placed);
}

} // namespace cps2recomp
