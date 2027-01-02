// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher: either player as either character, both as the same one too (the Board page's Character select). In the
// game who a player is and where he sits are one number, his record's +2: player 1 is the Punisher, player 2 Nick Fury.
// Most of what reads it wants the seat (his lives, his panel, his bit in who is in, his place in a scene); what wants the
// character is listed below (his animations, his voice, his reach, how long a hold lasts), and is given it instead: the
// block of the game's code it is in is run up to it an instruction at a time, and that one instruction finds the character
// in +2. The hooks are where blocks of the program start, so that with nobody picked otherwise the game runs as the board
// does.
#include "hook_calls.h"
#include "pick.h"
#include "third.h"

namespace cps2recomp {

namespace {
    using namespace punisher;

    // The block run up to an instruction in it (false: it went another way)
    bool RunTo(M68K &c, uint32_t site) {
        const uint32_t start = c.pc;
        while (c.pc >= start && c.pc < site) {
            c.Interpret(c.pc);
        }
        return c.pc == site;
    }
    // The instruction at `Site` asks who the player at A<Reg> is
    template <uint32_t Site, int Reg> bool Who(M68K &c) {
        constexpr uint32_t site = At(Site);
        if (!Picking()) {
            return false;
        }
        if (!RunTo(c, site)) {
            return true;
        }
        const uint32_t record = c.a[Reg] & 0xFFFFFF;
        const int seat = SeatOf(record);
        const uint8_t number = Ram8(record + kNumber);
        if (seat >= 0) {
            SetRam8(record + kNumber, static_cast<uint8_t>(CharacterOf(seat)));
        }
        c.Interpret(site);
        if (seat >= 0) {
            SetRam8(record + kNumber, number);
        }
        return true;
    }

    // The instruction at `Site` asks for a scene who is in the game (`Asked`: a bit for each seat), to say what is said when the
    // Punisher is alone (1), Nick Fury is (2), or both are there: it is told of the characters
    template <uint32_t Site, uint32_t Asked> bool Cast(M68K &c) {
        constexpr uint32_t site = At(Site);
        if (!Picking()) {
            return false;
        }
        if (!RunTo(c, site)) {
            return true;
        }
        const uint8_t seats = Ram8(Asked);
        uint8_t cast = 0;
        for (int seat = 0; seat < Seats(); seat++) {
            const bool here = seat == 0 ? (seats & 1) != 0 : (seat == 2) != Swapped() ? OtherHas(Asked) : (seats & 2) != 0;
            cast |= static_cast<uint8_t>(here ? 1 << CharacterOf(seat) : 0);
        }
        SetRam8(Asked, cast);
        c.Interpret(site);
        SetRam8(Asked, seats);
        return true;
    }

    // The instruction at `Site` puts who was hit (A0's +5C, the seat for a player) in the list the panels show his name from
    template <uint32_t Site> bool Named(M68K &c) {
        constexpr uint32_t site = At(Site);
        const int seat = Picking() ? SeatOf(c.a[0]) : -1;
        if (seat < 0) {
            return false;
        }
        if (!RunTo(c, site)) {
            return true;
        }
        const uint32_t name = c.a[0] + 0x5C;
        const uint16_t was = Ram16(name);
        SetRam16(name, static_cast<uint16_t>(CharacterOf(seat)));
        c.Interpret(site);
        SetRam16(name, was);
        return true;
    }

    // 01726C: a player's turn, his seat's words just set: +EE is by who he is (what holds a weapon in his hands: 0B5F42)
    bool Turn(M68K &c) {
        const int seat = Picking() ? SeatOf(c.a[6]) : -1;
        if (seat >= 0) {
            SetRam16(c.a[6] + 0xEE, static_cast<uint16_t>(CharacterOf(seat) * 4));
        }
        return false;
    }
    // 0186E6, 01A458: where what he throws starts (D1 across, D2 up), set with the seat's store of objects
    bool Throws(M68K &c) {
        const int seat = Picking() ? SeatOf(c.a[6]) : -1;
        if (seat >= 0) {
            c.d[1] = CharacterOf(seat) ? 0x74 : 0x58;
            c.d[2] = CharacterOf(seat) ? 0x1B : 0x0E;
        }
        return false;
    }

    // A second one of the same character, in colours of his own. As each frame's list of sprites is finished, before it is
    // shown, his are changed to one of the objects' 32 palettes that nothing else on the screen is drawn in, and it is
    // written there. He moves to another as soon as something comes that uses it, and what he leaves is put back as it was.
    constexpr uint32_t kPalettes = 0x914000; // (the objects': 32 of 16 words, a colour's low 12 bits, its brightness above)
    // ... his colours, by character: the 16 of his palette, 0 those that stay as they are
    constexpr uint16_t kTwin[2][16] = {{0, 0xFFF, 0xDDD, 0xBBB, 0x999, 0x777, 0x777, 0x444, 0x333, 0x222, 0x111},
                                       {0, 0, 0x999, 0x666, 0x444, 0x222, 0xDDD, 0xBBB, 0x999, 0x666, 0x555}};
    // ... and what he flashes in at a special attack and as he gets up: the game's is palette 4 for both
    constexpr uint8_t kFlash = 4;
    // ... and his portrait's, in the text's palettes: the game's are 6 and 7
    constexpr uint32_t kTextPalettes = 0x914400;
    constexpr uint16_t kTwinFace[2][16] = {{0, 0, 0, 0, 0, 0, 0xAAA, 0x777, 0x555, 0x333, 0x222},
                                           {0, 0, 0x888, 0x555, 0x333, 0x222, 0xBBB, 0x999, 0x777, 0x555, 0x333}};
    // The second one's flash, by character: 0 those that are the game's
    constexpr uint16_t kTwinFlash[2][16] = {{0, 0, 0, 0, 0, 0, 0xFCC, 0xE99, 0xC77, 0xA55, 0x722},
                                            {0, 0, 0xFCD, 0xD89, 0xB57, 0x724, 0xEEE, 0xCCC, 0xAAA, 0x666, 0x444}};
    // For each seat (kTwins on), for his suit, his flash and his portrait: byte 0 the palette (0: none), 2 the 16 words last written
    // there, 0x22 the 16 that were there; for his suit, 0x42 and 0x44 where his sprites begin and end in the frame's list
    constexpr uint32_t kTwinSize = 0x46;
    enum Kind { kSuit, kFlashing, kFace, kKinds };
    constexpr uint32_t Twin(int seat, Kind kind = kSuit) {
        return kTwins + (static_cast<uint32_t>(seat) * kKinds + kind) * kTwinSize;
    }

    // The board shows a list of sprites a frame after the palettes it was made with: a twin's sprites in the list before are still to
    // be shown, in the palette he had. So what he leaves keeps his colours till the next list is done (as Twin: what was
    // there is with it. Not his portrait's: the text has no such lag); and what the others were drawn in in the list before
    // is not free yet (a bit each, for each seat)
    constexpr uint32_t Left(int seat, Kind kind) {
        return 0xFF2C80 + (static_cast<uint32_t>(seat) * kKinds + kind) * kTwinSize;
    }
    constexpr uint32_t UsedBefore(int seat) {
        return 0xFF23F0 + static_cast<uint32_t>(seat) * 4;
    }

    // Whether a seat's player is the second one of his character (who chose him last: select.cpp)
    bool IsTwin(int seat) {
        return Ram8(Chooser(seat) + 2) != 0;
    }
    constexpr uint32_t PalettesOf(Kind kind) {
        return kind == kFace ? kTextPalettes : kPalettes;
    }
    // What the game has done to a twin's palette since it was written is done to what was there: new colours are in its place; a
    // fade (0AF072: the brightness of whatever is there, a step up or down) is that step for it too
    void Keep(uint32_t twin, uint32_t palettes) {
        const uint32_t palette = Ram8(twin);
        for (uint32_t n = 0; palette != 0 && n < 16; n++) {
            const uint16_t now = Ram16(palettes + palette * 32 + n * 2), step = static_cast<uint16_t>(now - Ram16(twin + 2 + n * 2));
            if (step != 0) {
                const uint32_t was = twin + 0x22 + n * 2;
                SetRam16(was, (step & 0xFFF) != 0 ? now : static_cast<uint16_t>(Ram16(was) + step));
                SetRam16(twin + 2 + n * 2, now);
            }
        }
    }
    void Leave(uint32_t twin, uint32_t palettes) {
        Keep(twin, palettes);
        const uint32_t palette = Ram8(twin);
        for (uint32_t n = 0; palette != 0 && n < 16; n++) {
            SetRam16(palettes + palette * 32 + n * 2, Ram16(twin + 0x22 + n * 2));
        }
        SetRam8(twin, 0);
    }
    // 004C6A, 004CC2: a stage's palettes are put in; 033C32, 06CEB6, 07975A: an object's own, over some of the last ones
    // (Bushwacker's among them). What the twins have is given back first (they take others as the frame's list is done)
    bool PalettesPut(M68K &) {
        for (int seat = 0; Picking() && seat < Seats(); seat++) {
            for (const Kind kind : {kSuit, kFlashing, kFace}) {
                Leave(Left(seat, kind), PalettesOf(kind));
                Leave(Twin(seat, kind), PalettesOf(kind));
            }
        }
        return false;
    }
    void Dress(int seat, Kind kind) {
        const uint32_t twin = Twin(seat, kind), palette = Ram8(twin);
        const int who = CharacterOf(seat);
        Keep(twin, PalettesOf(kind));
        for (uint32_t n = 0; n < 16; n++) {
            // (his character's as it is now, faded or not)
            const uint32_t theirs = kind == kFace ? 6u + who : kind == kFlashing ? kFlash : static_cast<uint32_t>(who);
            uint16_t colour = Ram16(PalettesOf(kind) + theirs * 32 + n * 2);
            if (const uint16_t second = (kind == kFace ? kTwinFace : kind == kFlashing ? kTwinFlash : kTwin)[who][n]; second != 0) {
                colour = static_cast<uint16_t>((colour & 0xF000) | second);
            }
            const uint32_t at = PalettesOf(kind) + palette * 32 + n * 2;
            SetRam16(at, colour);
            SetRam16(twin + 2 + n * 2, colour);
        }
    }

    // 014FCC, 0159A0: an object is drawn, its sprites put in the list from A4 on: where a twin's own begin is kept, and, as the
    // next object's turn comes, where they end
    void Ends(uint32_t at) {
        const uint8_t open = Ram8(kTwinOpen);
        if (open != 0) {
            SetRam16(Twin(open - 1) + 0x44, static_cast<uint16_t>(at));
            SetRam8(kTwinOpen, 0);
        }
    }
    // The arrow over a player as he comes in (its task: 025458) and his sight in the bonus round (0263FA): whose they are is at
    // +56, his seat's record or his own. The third's say 3P. The arrow is in the suit's colours of who he is (the game's, by his
    // number: palette 0 or 1), the second one's for a twin (ListDone)
    constexpr uint32_t Arrow(int seat) { // two words: where its sprites begin in the frame's list, and 1 until they end; where they end
        return 0xFF23E0 + static_cast<uint32_t>(seat) * 4;
    }
    void ArrowDrawn(M68K &c, bool begins) {
        for (int seat = 0; seat < Seats(); seat++) {
            const uint16_t from = Ram16(Arrow(seat));
            if ((from & 1) == 0) {
                continue;
            }
            for (uint32_t at = (c.a[4] & 0xFF0000) | (from & ~1u); at < (c.a[4] & 0xFFFFFF); at += 8) {
                if (seat == 2) {
                    SetRam16(at + 4, ThreesTile(Ram16(at + 4)));
                }
                if ((Ram8(at + 7) & 31) < 2) {
                    SetRam8(at + 7, static_cast<uint8_t>((Ram8(at + 7) & 0xE0) | CharacterOf(seat)));
                }
            }
            SetRam16(Arrow(seat), from & 0xFFFE);
            SetRam16(Arrow(seat) + 2, static_cast<uint16_t>(c.a[4]));
        }
        const uint32_t task = Ram32(c.a[6] + 0x72);
        const int seat = begins && (task == At(0x025458) || task == At(0x0263FA)) ? SeatOf(0xFF0000u | Ram16(c.a[6] + 0x56)) : -1;
        if (seat >= 0) {
            SetRam16(Arrow(seat), static_cast<uint16_t>(c.a[4] | 1));
        }
    }
    bool Drawn(M68K &c) {
        if (!Picking()) {
            return false;
        }
        GoOnDrawn(c);
        ArrowDrawn(c, true);
        Ends(c.a[4]);
        const int seat = SeatOf(c.a[6]);
        if (seat >= 0 && IsTwin(seat)) {
            SetRam16(Twin(seat) + 0x42, static_cast<uint16_t>(c.a[4]));
            SetRam16(Twin(seat) + 0x44, static_cast<uint16_t>(c.a[4]));
            SetRam8(kTwinOpen, static_cast<uint8_t>(seat + 1));
        }
        return false;
    }
    bool ShadowDrawn(M68K &c) {
        if (Picking()) {
            Ends(c.a[4]);
            ArrowDrawn(c, false);
        }
        return false;
    }
    // A twin's palette is `next` from now on (0: none)
    void Move(uint32_t twin, uint32_t palettes, uint8_t next) {
        if (next == Ram8(twin)) {
            return;
        }
        Leave(twin, palettes);
        SetRam8(twin, next);
        for (uint32_t n = 0; next != 0 && n < 16; n++) {
            const uint16_t was = Ram16(palettes + next * 32u + n * 2);
            SetRam16(twin + 2 + n * 2, was);
            SetRam16(twin + 0x22 + n * 2, was);
        }
    }
    // A palette for `twin` that nothing is drawn in (`used`) and no other twin has, his own flash's too (0: there is none): what was
    // in one they have is with them
    uint8_t Free(uint32_t twin, uint32_t palettes, uint32_t used) {
        for (int seat = 0; seat < Seats(); seat++) {
            for (const Kind kind : {kSuit, kFlashing, kFace}) {
                if (PalettesOf(kind) == palettes) {
                    used |= (Twin(seat, kind) != twin ? 1u << (Ram8(Twin(seat, kind)) & 31) : 0) | 1u << (Ram8(Left(seat, kind)) & 31);
                }
            }
        }
        uint8_t next = 31;
        while (next > 1 && (used >> next & 1)) {
            next--;
        }
        return next > 1 ? next : 0;
    }
    // One of a twin's palettes, as the frame's list is done: found, or another found where something else is drawn in it now, and
    // written; his sprites drawn in `from` (or in what he had) made to be in it. `used`: the palettes that are taken
    void Choose(int seat, Kind kind, bool is, uint8_t from, uint32_t begin, uint32_t end, uint32_t &used) {
        const uint32_t twin = Twin(seat, kind);
        const uint8_t now = Ram8(twin);
        uint8_t next = is ? now : 0;
        if (is && (now == 0 || (used >> now & 1))) {
            next = Free(twin, kPalettes, used | Ram32(UsedBefore(seat))); // (none: he is drawn as the first is till there is one)
        }
        if (now != 0 && next != now) {
            for (uint32_t n = 0; n < kTwinSize; n += 2) {
                SetRam16(Left(seat, kind) + n, Ram16(twin + n));
            }
            SetRam8(twin, 0);
        }
        Move(twin, kPalettes, next);
        const uint8_t to = next != 0 ? next : from;
        for (uint32_t at = begin; at < end; at += 8) {
            const uint8_t in = Ram8(at + 7) & 31;
            if (in != to && (in == from || (now != 0 && in == now))) {
                SetRam8(at + 7, static_cast<uint8_t>((Ram8(at + 7) & 0xE0) | to));
            }
        }
        if (next != 0) {
            used |= 1u << next;
            Dress(seat, kind);
        }
    }
    // 014F68: the frame's list is done but for its end (A4)
    bool ListDone(M68K &c) {
        if (!Picking()) {
            return false;
        }
        Ends(c.a[4]);
        ArrowDrawn(c, false);
        DrawMarks(c);
        for (int seat = 0; seat < Seats(); seat++) {
            Leave(Left(seat, kSuit), kPalettes);
            Leave(Left(seat, kFlashing), kPalettes);
        }
        const uint32_t end = c.a[4] & 0xFFFFFF, start = end & 0xFFC000;
        for (int seat = 0; seat < Seats(); seat++) {
            const uint32_t twin = Twin(seat), record = Record(seat);
            const bool is = Ram8(record + kInPlay) != 0 && IsTwin(seat);
            // What all the others are drawn in, and the characters' own two and their flash
            const uint32_t from = start | Ram16(twin + 0x42), to = start | Ram16(twin + 0x44);
            uint32_t used = 3 | 1u << kFlash;
            for (uint32_t at = start; at < end; at += 8) {
                if (at < from || at >= to) {
                    used |= 1u << (Ram8(at + 7) & 31);
                }
            }
            const uint32_t others = used;
            if (!is && Ram8(twin) == 0 && Ram8(Twin(seat, kFlashing)) == 0) {
                SetRam32(UsedBefore(seat), others);
                continue;
            }
            Choose(seat, kSuit, is, static_cast<uint8_t>(CharacterOf(seat)), from, to, used);
            Choose(seat, kFlashing, is, kFlash, from, to, used);
            SetRam32(UsedBefore(seat), others);
            for (uint32_t at = from; is && CharacterOf(seat) == 1 && at < to; at += 8) {
                SetRam16(at + 4, SecondsTile(Ram16(at + 4)));
            }
            const uint32_t arrow = start | Ram16(Arrow(seat)), arrowEnd = start | Ram16(Arrow(seat) + 2);
            for (uint32_t at = arrow; is && Ram8(twin) != 0 && Ram16(Arrow(seat) + 2) != 0 && at < arrowEnd; at += 8) {
                if ((Ram8(at + 7) & 31) == CharacterOf(seat)) {
                    SetRam8(at + 7, static_cast<uint8_t>((Ram8(at + 7) & 0xE0) | Ram8(twin)));
                }
            }
        }
        for (int seat = 0; seat < Seats(); seat++) { // (who is not drawn in the next list has none in it)
            SetRam16(Twin(seat) + 0x42, 0);
            SetRam16(Twin(seat) + 0x44, 0);
            SetRam32(Arrow(seat), 0);
        }
        return false;
    }

    // 0AE23C: a player's panel (0AE20C: in the bonus round, his name alone): his face and his name by who he is, in the
    // boxes of his seat. The Punisher's name is three rows high, one above Nick Fury's.
    template <bool Face> bool Panel(M68K &c) {
        const int seat = Picking() ? SeatOf(c.a[6]) : -1;
        const int box = seat > 0 ? 1 : 0; // (the third's is the second's: third.cpp)
        if (seat < 0 || CharacterOf(seat) == box) {
            return false;
        }
        const int who = CharacterOf(seat);
        const uint32_t face = box ? 0x90AD0C : 0x90A08C, name = face + 3 * 0x80 - (who ? 0 : 4);
        const auto put = [&](uint32_t routine, uint32_t at, uint32_t tile, uint32_t palette, uint32_t columns) {
            c.a[2] = at, c.d[1] = tile, c.d[2] = palette, c.d[3] = columns - 1;
            Bsr(c, routine);
        };
        if (Face) {
            put(At(0x0AE2A8), face, who ? 0x209 : 0x20C, who ? 7 : 6, 3);
        }
        put(who ? At(0x0AE99E) : At(0x0AE2A8), name, who ? 0x230 : 0x200, 4, 9);
        if (Face) {
            c.pc = box ? At(0x0AE2E0) : At(0x0AE2D2);
        } else {
            Return(c);
        }
        return true;
    }

    // 00421E: a part of the text is wiped, D1 which (its table: 004250). With player 2's panel (6) goes the top of the
    // Punisher's name, a row above it, as the game does for player 1's (5, and then 4)
    bool Wiped(M68K &c) {
        if (Picking() && (c.d[1] & 0xFFFF) == 6) {
            for (uint32_t column = 0; column < 2; column++) {
                SetRam32(0x90AE88 + column * 0x80, 0x00200000);
            }
        }
        return false;
    }
} // namespace

uint16_t punisher::SecondsColour(int who, int n) {
    return kTwin[who][n];
}
uint32_t punisher::FaceColours(int seat) {
    const uint8_t palette = Ram8(Twin(seat, kFace));
    return IsTwin(seat) && palette != 0 ? palette : 6u + static_cast<uint32_t>(CharacterOf(seat));
}
void punisher::DressFaces(bool shown) {
    uint32_t used = 0;
    for (uint32_t column = 0; shown && column < 64; column++) {
        for (uint32_t row = 0; row < 32; row++) {
            const uint32_t cell = 0x90A000 + column * 0x80 + row * 4;
            if (Ram16(cell) != 0x20 && !(row >= 3 && row < 6 && (column - 1 < 3 || column - 26 < 3))) {
                used |= 1u << (Ram16(cell + 2) & 31);
            }
        }
    }
    used |= 0xC1; // (the words' own, and the two portraits')
    for (int seat = 0; seat < Seats(); seat++) {
        const uint32_t twin = Twin(seat, kFace);
        uint8_t next = Ram8(twin);
        const bool there = Ram8(Record(seat) + kInPlay) != 0 || Ram16(kJoins + static_cast<uint32_t>(seat) * 2) != 0; // (or chooses)
        if (!shown || !IsTwin(seat) || !there) {
            next = 0;
        } else if (next == 0 || (used >> next & 1)) {
            next = Free(twin, kTextPalettes, used);
        }
        Move(twin, kTextPalettes, next);
        if (next != 0) {
            used |= 1u << next;
            Dress(seat, kFace);
        }
    }
}

void RegisterPick() {
    AddHook(HookAt(At(0x00421E)), "PickWiped", Wiped);
    for (const uint32_t put : {HookAt(At(0x004C6A)), HookAt(At(0x004CC2)), HookAt(At(0x033C32)), HookAt(At(0x06CEB6)), HookAt(At(0x07975A))}) {
        AddHook(put, "PickPalettesPut", PalettesPut);
    }
    AddHook(HookAt(At(0x014FCC)), "PickDrawn", Drawn);
    AddHook(HookAt(At(0x0159A0)), "PickShadowDrawn", ShadowDrawn);
    AddHook(HookAt(At(0x014F68)), "PickListDone", ListDone);
    AddHook(HookAt(At(0x0AE160)), "PickNamed", Named<0x0AE162>);
    AddHook(HookAt(At(0x0AE198)), "PickNamedToo", Named<0x0AE19A>);
    AddHook(HookAt(At(0x0AE1BC)), "PickNamedLast", Named<0x0AE1BE>);
    AddHook(HookAt(At(0x0AE23C)), "PickPanel", Panel<true>);
    AddHook(HookAt(At(0x0AE20C)), "PickPanelBonus", Panel<false>);
    AddHook(HookAt(At(0x01739A)), "Who173A6", Who<0x0173A6, 6>);
    AddHook(HookAt(At(0x017DE4)), "Who17DE4", Who<0x017DE4, 6>);
    AddHook(HookAt(At(0x017E92)), "Who17EA6", Who<0x017EA6, 6>);
    AddHook(HookAt(At(0x017FDA)), "Who17FE0", Who<0x017FE0, 6>);
    AddHook(HookAt(At(0x018458)), "Who18458", Who<0x018458, 6>);
    AddHook(HookAt(At(0x01847E)), "Who18484", Who<0x018484, 6>);
    AddHook(HookAt(At(0x0184AA)), "Who184AA", Who<0x0184AA, 6>);
    AddHook(HookAt(At(0x0185E0)), "Who185E8", Who<0x0185E8, 6>);
    AddHook(HookAt(At(0x0186A6)), "Who186A6", Who<0x0186A6, 6>);
    AddHook(HookAt(At(0x01872A)), "Who1872A", Who<0x01872A, 6>);
    AddHook(HookAt(At(0x0187C2)), "Who187C2", Who<0x0187C2, 6>);
    AddHook(HookAt(At(0x01895E)), "Who18968", Who<0x018968, 6>);
    AddHook(HookAt(At(0x019128)), "Who1916E", Who<0x01916E, 6>);
    AddHook(HookAt(At(0x019948)), "Who19954", Who<0x019954, 6>);
    AddHook(HookAt(At(0x019CC4)), "Who19CE2", Who<0x019CE2, 6>);
    AddHook(HookAt(At(0x019E38)), "Who19E3E", Who<0x019E3E, 6>);
    AddHook(HookAt(At(0x01A412)), "Who1A418", Who<0x01A418, 6>);
    AddHook(HookAt(At(0x01A49C)), "Who1A49C", Who<0x01A49C, 6>);
    AddHook(HookAt(At(0x01A76A)), "Who1A776", Who<0x01A776, 6>);
    AddHook(HookAt(At(0x01AE02)), "Who1AE08", Who<0x01AE08, 6>);
    AddHook(HookAt(At(0x01B50E)), "Who1B514", Who<0x01B514, 6>);
    AddHook(HookAt(At(0x01C7A6)), "Who1C7CE", Who<0x01C7CE, 6>);
    AddHook(HookAt(At(0x01D18C)), "Who1D18C", Who<0x01D18C, 6>);
    AddHook(HookAt(At(0x01D300)), "Who1D314", Who<0x01D314, 6>);
    AddHook(HookAt(At(0x01D352)), "Who1D358", Who<0x01D358, 6>);
    AddHook(HookAt(At(0x01D3DC)), "Who1D3E6", Who<0x01D3E6, 6>);
    AddHook(HookAt(At(0x01D52C)), "Who1D538", Who<0x01D538, 6>);
    AddHook(HookAt(At(0x01D700)), "Who1D718", Who<0x01D718, 6>);
    AddHook(HookAt(At(0x01D746)), "Who1D74C", Who<0x01D74C, 6>);
    AddHook(HookAt(At(0x01D76C)), "Who1D790", Who<0x01D790, 6>);
    AddHook(HookAt(At(0x01DCC6)), "Who1DCDA", Who<0x01DCDA, 6>);
    AddHook(HookAt(At(0x01DD0A)), "Who1DD28", Who<0x01DD28, 6>);
    AddHook(HookAt(At(0x01DF24)), "Who1DF2A", Who<0x01DF2A, 6>);
    AddHook(HookAt(At(0x01DFA4)), "Who1DFB8", Who<0x01DFB8, 6>);
    AddHook(HookAt(At(0x01DFE8)), "Who1E00E", Who<0x01E00E, 6>);
    AddHook(HookAt(At(0x01E26E)), "Who1E274", Who<0x01E274, 6>);
    AddHook(HookAt(At(0x01E3D4)), "Who1E3DA", Who<0x01E3DA, 6>);
    AddHook(HookAt(At(0x01E3E8)), "Who1E406", Who<0x01E406, 6>);
    AddHook(HookAt(At(0x01E81E)), "Who1E824", Who<0x01E824, 6>);
    AddHook(HookAt(At(0x01FE0C)), "Who1FE74", Who<0x01FE74, 6>);
    AddHook(HookAt(At(0x0203CE)), "Who203DC", Who<0x0203DC, 6>);
    AddHook(HookAt(At(0x020824)), "Who2082A", Who<0x02082A, 6>);
    AddHook(HookAt(At(0x02083C)), "Who20842", Who<0x020842, 6>);
    AddHook(HookAt(At(0x020CEC)), "Who20CF2", Who<0x020CF2, 6>);
    AddHook(HookAt(At(0x020E6E)), "Who20E74", Who<0x020E74, 6>);
    AddHook(HookAt(At(0x020EB0)), "Who20EC6", Who<0x020EC6, 6>);
    AddHook(HookAt(At(0x020ED0)), "Who20EDE", Who<0x020EDE, 6>);
    AddHook(HookAt(At(0x02120E)), "Who21214", Who<0x021214, 6>);
    AddHook(HookAt(At(0x021228)), "Who2122E", Who<0x02122E, 6>);
    AddHook(HookAt(At(0x02125E)), "Who21264", Who<0x021264, 6>);
    AddHook(HookAt(At(0x02282C)), "Who22832", Who<0x022832, 6>);
    AddHook(HookAt(At(0x0228B2)), "Who228BA", Who<0x0228BA, 6>);
    AddHook(HookAt(At(0x024DF4)), "Who24DFA", Who<0x024DFA, 6>);
    AddHook(HookAt(At(0x024C2E)), "Who24C42", Who<0x024C42, 6>);
    AddHook(HookAt(At(0x024CF8)), "Who24CF8", Who<0x024CF8, 6>);
    AddHook(HookAt(At(0x024D36)), "Who24D60", Who<0x024D60, 6>);
    AddHook(HookAt(At(0x024D80)), "Who24D86", Who<0x024D86, 6>);
    AddHook(HookAt(At(0x024DB6)), "Who24DC4", Who<0x024DC4, 6>);
    AddHook(HookAt(At(0x00B8C4)), "WhoB8CA", Who<0x00B8CA, 4>);
    AddHook(HookAt(At(0x00BA04)), "WhoBA0A", Who<0x00BA0A, 0>);
    AddHook(HookAt(At(0x00BB06)), "WhoBB06", Who<0x00BB06, 4>);
    AddHook(HookAt(At(0x09A3CE)), "Who9A3DE", Who<0x09A3DE, 4>);
    AddHook(HookAt(At(0x0267F6)), "Who267FE", Who<0x0267FE, 0>);
    AddHook(HookAt(At(0x07B842)), "Who7B856", Who<0x07B856, 4>);
    AddHook(HookAt(At(0x07BCB4)), "Who7BCD4", Who<0x07BCD4, 4>);
    AddHook(HookAt(At(0x00BF42)), "CastEnding", Cast<0x00BF42, kPlayersIn - 1>);
    AddHook(HookAt(At(0x00C022)), "CastEndingVoice", Cast<0x00C022, kPlayersIn - 1>);
    AddHook(HookAt(At(0x00AE62)), "CastContinue", Cast<0x00AE62, kPlayersIn>);
    AddHook(HookAt(At(0x00E3E6)), "CastScene", Cast<0x00E3E6, kVars - 0x2060>);
    AddHook(HookAt(At(0x010AEA)), "CastSceneAfter", Cast<0x010AF6, kVars - 0x2060>);
    AddHook(HookAt(At(0x01726C)), "PickTurn", Turn);
    AddHook(HookAt(At(0x0186E6)), "PickThrows", Throws);
    AddHook(HookAt(At(0x01A458)), "PickThrowsToo", Throws);
}

} // namespace cps2recomp
