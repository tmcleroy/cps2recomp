// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's character select (pick.cpp has how a player is made either character). The board's players' screen after
// Start has two boxes, the Punisher's for player 1 and Nick Fury's for player 2, each player coming into his at once. Here
// each player has a box of his own, two or three of them: it shows the character he is at, with his name over it; the
// stick goes to the other one and a button takes him. Then his own entrance runs in the box, as the board has it. Two may
// be at the same one, and no more: whoever comes to it second is shown, and is, in colours of his own. When all who are in have chosen (or
// their time is up) the screen goes on for as long as the board's does.
//
// The boxes are made again in the screen's own maps from what the game has drawn there: the frames and their grounds
// (32-pixel tiles), the pictures (16-pixel tiles, 10 by 10 a character; 6 of the 10 columns in a box for three), the names'
// bar and the words (8-pixel tiles). Each picture is in palettes of its own, which are given back as the screen ends.
#include "hook_calls.h"
#include "pick.h"
#include "third.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint16_t kTime = 10 * 60 - 1, kStay = 0xC7; // (frames: to choose in; the board's screen after)
    constexpr uint32_t kPads = kVars - 0x24E2;            // each player's stick and buttons, and the frame before's after them
    constexpr uint8_t kRight = 0x01, kLeft = 0x02, kButtons = 0x30;
    constexpr uint32_t kFrames = kVars - 0x2522; // (word: it counts them)

    // --- The words (a column 0x80, a row 4)
    constexpr uint32_t kText = 0x90A000;
    constexpr uint16_t kWordPalette = 0x13, kClockPalette = 0x1E, kBarPalette = 5;
    void Tile(int column, int row, uint16_t tile, uint16_t palette) {
        const uint32_t at = kText + static_cast<uint32_t>(column) * 0x80 + static_cast<uint32_t>(row) * 4;
        SetRam16(at, tile);
        SetRam16(at + 2, palette);
    }
    uint16_t Word(uint32_t place) {
        const uint8_t *bytes = Program(place);
        return static_cast<uint16_t>(bytes[0] << 8 | bytes[1]);
    }
    uint16_t Blank() {
        return Word(At(0x003C96) + ' ' * 2); // (the text's table of letters)
    }
    // A word in the big letters of the screen's own words (two tiles by two each)
    void Big(int column, int row, const char *word, bool shown) {
        for (; *word; word++, column += 2) {
            const int n = *word >= 'A' ? *word - 'A' : *word - '1' + 32;
            const int letter = 0x0D80 + n / 8 * 0x20 + n % 8 * 2;
            for (int t = 0; t < 4; t++) {
                Tile(column + t % 2, row + t / 2, shown && *word != ' ' ? static_cast<uint16_t>(letter + t % 2 + t / 2 * 0x10) : Blank(), kWordPalette);
            }
        }
    }
    // The first column of a seat's box's inside
    int Inside(int seat) {
        return 2 + seat * (Third() ? 16 : 24);
    }
    // A player's mark, "1P", in his box's top left corner: drawn with the frame's sprites (DrawMarks)
    constexpr uint32_t kTwoToStart = kVars - 0x24B9; // byte: a game takes two credits (09C942)
    constexpr uint32_t kMarks = 0xFF23CE; // byte: a bit for each seat, his mark is lit
    void Mark(int seat, bool shown) {
        const uint8_t marks = Ram8(kMarks), his = static_cast<uint8_t>(1 << seat);
        SetRam8(kMarks, static_cast<uint8_t>(shown ? marks | his : marks & ~his));
    }
    // The seconds left, in the digits of the stage's clock (its table: 0AEC9C): between two boxes, over three
    void Clock(int seconds) {
        const int row = Third() ? 2 : 15;
        for (int n = 0; n < 4; n++) {
            const uint16_t tile = seconds < 0 ? Blank() : Word(At(0x0AEC9C) + static_cast<uint32_t>(seconds * 8 + n * 2));
            Tile(23 + n / 2, row + n % 2, tile, kClockPalette);
        }
    }
    // The names' bar: a plain tile of it, and where each name is in the game's (columns of the left half, and of the right)
    uint16_t BarTile(int column, int row) { // (rows 0 and 1; as the game has them)
        const int block = column < 16 ? 0x280 + column : column < 32 ? 0x2C0 + column - 16 : 0x2F0 + column - 32;
        return static_cast<uint16_t>(block + row * 0x10);
    }
    void Name(int seat, int who) {
        constexpr int kColumns = 10, kFirst[2] = {6, 30};
        const int left = Third() ? seat * 16 + 3 : kFirst[seat];
        for (int n = 0; n < kColumns; n++) {
            for (int row = 0; row < 2; row++) {
                Tile(left + n, 4 + row, BarTile(who == 0 && n == 9 ? 2 : kFirst[who] + n, row), kBarPalette);
            }
        }
    }

    // --- The boxes: scroll 3's map, its 12 columns from 16 on and rows 1 to 7
    constexpr int kFrameTiles = 4; // (a box for three: 128 pixels)
    // Each player's ground is his own, whoever he is at: the game's red and green (palettes 6 and 7), and the third's
    constexpr uint32_t kGroundPalettes = 0x914C00, kGround = 6;
    constexpr uint16_t kThirdsGround = 0x609;
    uint32_t FrameCell(int column, int row) {
        return 0x910000 + static_cast<uint32_t>(((16 + column) * 8 + row) * 4);
    }
    // --- The pictures: scroll 2's map, from column 33 on, rows 4 to 13. Both are kept as the game has drawn them (kPictures)
    constexpr uint32_t kPictures = 0xFF3000, kPalettesKept = 0xFF3400;
    constexpr int kPicture = 10;
    uint32_t PictureCell(int column, int row) {
        return 0x90C000 + static_cast<uint32_t>(((33 + column) * 16 + 4 + row) * 4);
    }
    uint32_t KeptCell(int who, int column, int row) {
        return kPictures + static_cast<uint32_t>((who * kPicture * kPicture + row * kPicture + column) * 4);
    }

    // The marks': one of the sprites' (the players' two are 0 and 1), the colours of the text's big letters
    constexpr uint32_t kSpritePalettes = 0x914000, kMarkPalette = 0x1D, kWordColours = 0x914400 + kWordPalette * 32;
    // The pictures' palettes: three for each seat, of scroll 2's that this screen has nothing in
    constexpr uint32_t kPalettes = 0x914800;
    constexpr int kFirstPalette = 0x10, kASeat = 3;
    constexpr int kSmoke = kFirstPalette + 3 * kASeat; // (and one for the second Nick Fury's shoulder with smoke before it)
    constexpr uint32_t kGameColours = At(0x10182A); // (the game's own, 5 to 8: the Punisher's two, Nick Fury's two)
    // ... which of them a tile of the picture is in. Nick Fury's jumper is in his skin's: here it has the second (the one tile
    // with both, his neck's, is in the skin's: PicturesTile)
    int WhichPalette(int who, int column, int row, int game) {
        if (who == 0) {
            return game == 6 ? 1 : 0;
        }
        if (game == 8) {
            return 2;
        }
        return row >= 4 || (row == 3 && column > 5) || (row == 2 && column > 5) ? 1 : 0;
    }
    uint16_t Colour(int who, bool second, int which, int pen) {
        // (the second one's: the Punisher's blues in black, and Nick Fury's jumper and his straps)
        static constexpr uint16_t kBlacks[6] = {0x222, 0x333, 0x555, 0x888, 0xBBB, 0xDDD};
        static constexpr uint16_t kJumper[7] = {0x111, 0x222, 0x333, 0x444, 0x666, 0x888, 0xAAA};
        static constexpr uint16_t kStraps[6] = {0x333, 0x555, 0x777, 0x999, 0xBBB, 0xDDD};
        const int game = who == 0 ? which : which == 2 ? 3 : 2;
        const uint16_t own = Word(kGameColours + static_cast<uint32_t>(game * 32 + pen * 2)) & 0xFFF;
        if (!second) {
            return own;
        }
        if (who == 0) {
            return pen >= 8 && pen < 14 ? kBlacks[pen - 8] : own;
        }
        if (which == 1 && pen >= 1 && pen < 8) {
            return kJumper[pen - 1];
        }
        if (which == 0) { // (the collar's, in his neck's tile)
            return pen == 8 ? kJumper[1] : pen == 10 ? kJumper[2] : pen == 12 ? kJumper[3] : own;
        }
        return which == 1 && pen >= 8 && pen < 14 ? kStraps[pen - 8] : own; // (2: his cigar and its smoke)
    }

    // ... the smoke's: the jumper and a strap, and from 6 on the smoke's colours that PicturesTile's have
    uint16_t SmokesColour(int pen) {
        const bool smoke = pen >= 6 && pen != 8 && pen != 9;
        return Colour(1, !smoke, 1, pen >= 10 && pen < 13 ? pen - 7 : pen);
    }

    // Who is at a character, chosen or not (not `but`, nor a player who is out)
    template <typename Each> void EachAt(int character, int but, Each &&each) {
        for (int seat = 0; seat < Seats(); seat++) {
            if (seat != but && Ram8(Chooser(seat)) != kOut && CharacterOf(seat) == character) {
                each(seat);
            }
        }
    }
    bool Full(int character, int but) {
        int there = 0;
        EachAt(character, but, [&](int) { there++; });
        return there >= kMost;
    }
    // A seat goes to a character: in the character's own colours, or in the second's if someone there has those
    void Go(int seat, int character) {
        bool own = false;
        EachAt(character, seat, [&](int other) { own = own || Ram8(Chooser(other) + 2) == 0; });
        SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(character));
        SetRam8(Chooser(seat) + 2, own ? 1 : 0);
    }
    // Someone has left a character: who is there still, alone and not yet settled, has its own colours
    void Left(int character) {
        int there = 0, last = 0;
        EachAt(character, -1, [&](int seat) { there++, last = seat; });
        if (there == 1 && Ram8(Chooser(last)) == kAt) {
            SetRam8(Chooser(last) + 2, 0);
        }
    }
    // Whoever is out is shown as he would come in: the first and the third the Punisher, the second Nick Fury, or the other if
    // two are at that one
    void PlaceWhoIsOut() {
        bool own[2] = {};
        int there[2] = {};
        for (int who = 0; who < 2; who++) {
            EachAt(who, -1, [&](int seat) { own[who] = own[who] || Ram8(Chooser(seat) + 2) == 0, there[who]++; });
        }
        for (int seat = 0; seat < Seats(); seat++) {
            if (Ram8(Chooser(seat)) == kOut) {
                const int who = there[seat & 1] >= kMost ? 1 - (seat & 1) : seat & 1;
                there[who]++;
                SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(who));
                SetRam8(Chooser(seat) + 2, own[who] ? 1 : 0);
                own[who] = true;
            }
        }
    }

    // A seat's box as it is now
    void Box(int seat) {
        const int who = CharacterOf(seat);
        const uint32_t colours = kGround + static_cast<uint32_t>(seat);
        const int tiles = Third() ? kFrameTiles : 6, left = seat * tiles;
        for (int column = left; column < left + tiles; column++) {
            for (int row = 1; row < 8; row++) {
                const uint32_t cell = FrameCell(column, row) + 2;
                SetRam16(cell, static_cast<uint16_t>((Ram16(cell) & ~31u) | colours));
            }
        }
        const bool second = Ram8(Chooser(seat) + 2) != 0;
        const int columns = Third() ? 6 : kPicture, from = !Third() ? 0 : who ? 1 : 2, to = seat * (Third() ? 8 : 12);
        for (int row = 0; row < kPicture; row++) {
            for (int column = 0; column < columns; column++) {
                uint32_t kept = Ram32(KeptCell(who, from + column, row));
                if (second) {
                    kept = (kept & 0xFFFF) | static_cast<uint32_t>(PicturesTile(static_cast<uint16_t>(kept >> 16))) << 16;
                }
                const bool smoke = second && who == 1 && row == 4 && (from + column == 1 || from + column == 2);
                const int palette = smoke ? kSmoke : kFirstPalette + seat * kASeat + WhichPalette(who, from + column, row, static_cast<int>(kept & 31));
                SetRam32(PictureCell(to + column, row), (kept & ~31u) | static_cast<uint32_t>(palette));
            }
        }
        // (the game darkens the picture behind who has come into it: his record's +1. As light as the box's ground is)
        const bool dark = Ram8(Chooser(seat)) == kChosen && Ram8(Record(seat) + 1) != 0;
        const uint16_t light = Ram16(kGroundPalettes + kGround * 32 + 2) & 0xF000;
        for (int which = 0; which < kASeat; which++) {
            for (int pen = 0; pen < 16; pen++) {
                SetRam16(kPalettes + static_cast<uint32_t>((kFirstPalette + seat * kASeat + which) * 32 + pen * 2),
                         dark ? 0 : static_cast<uint16_t>(light | Colour(who, second, which, pen)));
            }
        }
        for (int pen = 0; second && who == 1 && pen < 16; pen++) {
            SetRam16(kPalettes + static_cast<uint32_t>(kSmoke * 32 + pen * 2), dark ? 0 : static_cast<uint16_t>(light | SmokesColour(pen)));
        }
    }
    void KeepPalettes(bool put) {
        for (uint32_t n = 0; n < 32; n += 4) {
            const uint32_t at = kPalettes + kSmoke * 32 + n, kept = kPalettesKept + (3 * kASeat + 2) * 32 + n;
            put ? SetRam32(at, Ram32(kept)) : SetRam32(kept, Ram32(at));
        }
        for (uint32_t n = 0; n < 32; n += 4) {
            const uint32_t at = kGroundPalettes + (kGround + 2) * 32 + n, kept = kPalettesKept + 3 * kASeat * 32 + n;
            put ? SetRam32(at, Ram32(kept)) : SetRam32(kept, Ram32(at));
        }
        for (uint32_t n = 0; n < 32; n += 4) {
            const uint32_t at = kSpritePalettes + kMarkPalette * 32 + n, kept = kPalettesKept + (3 * kASeat + 1) * 32 + n;
            put ? SetRam32(at, Ram32(kept)) : SetRam32(kept, Ram32(at));
        }
        for (uint32_t n = 0; n < 3 * kASeat * 32; n += 4) {
            const uint32_t at = kPalettes + kFirstPalette * 32 + n;
            put ? SetRam32(at, Ram32(kPalettesKept + n)) : SetRam32(kPalettesKept + n, Ram32(at));
        }
    }

    // 09C790: the players' screen is ready but for its last few words, before its first frame
    bool Begins(M68K &) {
        if (!Picking()) {
            return false;
        }
        for (int seat = 0; seat < Seats(); seat++) {
            SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(seat & 1));
            SetRam32(Chooser(seat), 0);
        }
        if (Third()) { // (as 09C782 has the second's)
            if (OtherPlaysIn()) {
                SetRam16(kHomeRecord, 0x101);
            }
            SetRam16(kHomeRecord + 0x08, 2);
            SetRam8(kHomeRecord + kNumber, 1);
            SetRam16(kHomeRecord + 0x24, 0);
            SetRam16(kHomeRecord + 0x28, 0x320);
        }
        SetRam8(kChoosing, 1);
        SetRam8(kMarks, 0);
        SetRam16(kChooseTime, kTime);
        KeepPalettes(false);
        for (int who = 0; who < 2; who++) {
            for (int cell = 0; cell < kPicture * kPicture; cell++) {
                SetRam32(KeptCell(who, cell % kPicture, cell / kPicture), Ram32(PictureCell(who * 12 + cell % kPicture, cell / kPicture)));
            }
        }
        if (Third()) {
            // Three frames of the left one's tiles, no picture between them, and a skull of the bar's between two names each
            uint32_t frame[6][8];
            for (int cell = 0; cell < 48; cell++) {
                frame[cell / 8][cell % 8] = Ram32(FrameCell(cell / 8, cell % 8));
            }
            for (int column = 0; column < 3 * kFrameTiles; column++) {
                const int part = column % kFrameTiles;
                for (int row = 1; row < 8; row++) {
                    SetRam32(FrameCell(column, row), frame[part == kFrameTiles - 1 ? 5 : part][row]);
                }
            }
            for (int column = 0; column < 22; column++) {
                for (int row = 0; row < kPicture; row++) {
                    SetRam32(PictureCell(column, row), 0x54000000);
                }
            }
            for (int column = 0; column < 48; column++) {
                for (int row = 2; row < 7; row++) {
                    const bool bar = row == 4 || row == 5;
                    Tile(column, row, bar ? BarTile(2, row - 4) : Blank(), bar ? kBarPalette : 0);
                }
            }
            for (int skull = 0; skull < 2; skull++) { // (between the names: columns 21 to 26 of the game's bar)
                for (int n = 0; n < 6; n++) {
                    for (int row = 0; row < 5; row++) {
                        Tile(13 + skull * 16 + n, 2 + row, static_cast<uint16_t>(0x2A5 + row * 0x10 + n), kBarPalette);
                    }
                }
            }
        }
        return false;
    }
    // The middle of a seat's box, as places across go (for two: 09C770, 09C7A2)
    uint16_t Across(int seat) {
        static constexpr uint16_t kAcross[2][3] = {{0x258, 0x320}, {0x238, 0x2B8, 0x338}};
        return kAcross[Third() ? 1 : 0][seat];
    }
    void Chosen(M68K &c, int seat) {
        const uint32_t record = Record(seat);
        SetRam16(record + 0x20, Across(seat));
        SetRam8(record + 0x07, !Third() && seat == 1 ? 0 : 1); // (which way he faces: two face each other)
        SetRam8(Chooser(seat), kChosen);
        Mark(seat, true);
        CallKeeping(c, At(0x005B08)); // (Start's sound)
    }
    void DrawBoxes() {
        for (uint32_t pen = 0; Third() && pen < 16; pen++) {
            const uint16_t red = Ram16(kGroundPalettes + kGround * 32 + pen * 2);
            SetRam16(kGroundPalettes + (kGround + 2) * 32 + pen * 2, pen == 1 ? static_cast<uint16_t>((red & 0xF000) | kThirdsGround) : red);
        }
        for (uint32_t pen = 0; pen < 16; pen++) {
            SetRam16(kSpritePalettes + kMarkPalette * 32 + pen * 2, Ram16(kWordColours + pen * 2));
        }
        for (int seat = 0; seat < Seats(); seat++) {
            Box(seat);
            Name(seat, CharacterOf(seat));
        }
    }
    // 09C7D0: each frame of the screen, D7 those left to it
    bool Chooses(M68K &c) {
        if (!Picking() || Ram8(kChoosing) == 0) {
            return false;
        }
        const uint16_t time = Ram16(kChooseTime);
        bool waiting = false;
        for (int seat = 0; seat < Seats(); seat++) {
            const uint32_t chooser = Chooser(seat);
            const bool blink = (Ram16(kFrames) & 0x20) != 0;
            if (Ram8(Record(seat) + kInPlay) == 0) {
                if (Third()) {
                    const bool can = Ram8(kFreePlay) != 0 || Ram16(kCredits) >= (Ram8(kTwoToStart) != 0 ? 2 : 1);
                    Mark(seat, true);
                    Big(Inside(seat) + 1, 18, can ? "PRESS" : "ENTER", blink);
                    Big(Inside(seat) + 1, 21, can ? "START" : "COIN ", blink);
                }
                continue;
            }
            if (Ram8(chooser) == kOut) {
                Go(seat, Full(CharacterOf(seat), seat) ? 1 - CharacterOf(seat) : CharacterOf(seat));
                SetRam8(chooser, kAt);
                if (Third()) {
                    Big(Inside(seat) + 1, 18, "PRESS", false);
                    Big(Inside(seat) + 1, 21, "START", false);
                }
                if (time == 0) {
                    SetRam16(kChooseTime, kTime); // (he came in as the others were done: he has his own time)
                }
            }
            if (Ram8(chooser) == kAt) {
                const uint32_t pad = Of(seat, kPads, kPads + 2);
                const uint8_t pressed = static_cast<uint8_t>(Ram8(pad) & ~Ram8(pad + 1));
                const int now = CharacterOf(seat);
                if ((pressed & (kLeft | kRight)) != 0 && !Full(1 - now, seat)) {
                    Go(seat, 1 - now);
                    Left(now);
                    CallKeeping(c, At(0x005B10));
                }
                if ((pressed & kButtons) != 0 || Ram16(kChooseTime) == 0) {
                    Chosen(c, seat);
                } else {
                    Mark(seat, (Ram16(kFrames) & 0x10) != 0);
                    waiting = true;
                }
            }
        }
        PlaceWhoIsOut();
        DrawBoxes();
        if (waiting) {
            const uint16_t left = Ram16(kChooseTime);
            Clock(left / 60);
            SetRam16(kChooseTime, static_cast<uint16_t>(left - 1));
            SetLow16(c.d[7], kStay);
        } else {
            Clock(-1);
            SetRam16(kChooseTime, 0);
        }
        return false;
    }
    // 09C81E: the screen is over. Who is out may come in later: he is who his box has shown
    bool Ends(M68K &) {
        if (Picking() && Ram8(kChoosing) != 0) {
            for (int seat = 0; seat < Seats(); seat++) {
                SetRam8(Chooser(seat), kChosen);
            }
            Clock(-1);
            SetRam8(kChoosing, 2);
        }
        return false;
    }
    // 09C888: ... and dark: the palettes are given back
    bool Gone(M68K &) {
        if (Picking() && Ram8(kChoosing) != 0) {
            KeepPalettes(true);
            SetRam8(kChoosing, 0);
        }
        return false;
    }
    // 024BFC: a player's part in the screen: his entrance waits till he has chosen
    bool Enters(M68K &c) {
        const int seat = Picking() && Ram8(kChoosing) == 1 ? SeatOf(c.a[6]) : -1;
        if (seat < 0) {
            return false;
        }
        if (Ram8(Chooser(seat)) == kChosen) { // (he leaps out as he came in, within his own box)
            SetRam16((c.a[6] & 0xFFFFFF) + 0x20, Across(seat));
            SetRam16((c.a[6] & 0xFFFFFF) + 0x22, 0);
            return false;
        }
        Return(c);
        return true;
    }
    // 09C9A4: the words to who is out, in one of the board's two boxes: with three they are in his own
    bool WordsToWhoIsOut(M68K &c) {
        if (!Third() || !Picking() || Ram8(kChoosing) == 0) {
            return false;
        }
        Return(c);
        return true;
    }
    // 09BF90: which screen comes after a coin: the one with the players, whatever the board's Player select says
    bool Screen(M68K &c) {
        if (!Picking()) {
            return false;
        }
        c.pc = At(0x09C22C);
        return true;
    }
} // namespace

// 09C91A: a frame of the screen as it goes dark
void SelectFades() {
    if (Picking() && Ram8(kChoosing) != 0) {
        DrawBoxes();
    }
}

void punisher::DrawMarks(M68K &c) {
    if (Ram8(kChoosing) == 0) {
        return;
    }
    const int kFromEdge = Third() ? 2 : 8; // (pixels in from the box's inside, which begins at 48 down)
    for (int n = 0; n < Seats() * 2; n++) {
        const int seat = n / 2;
        if ((Ram8(kMarks) >> seat & 1) == 0) {
            continue;
        }
        const uint32_t at = c.a[4] & 0xFFFFFF; // (a sprite: across from 64 left of the picture, down from 16 above it, tile, palette)
        SetRam16(at, static_cast<uint16_t>(64 + Inside(seat) * 8 + kFromEdge + n % 2 * 16));
        SetRam16(at + 2, static_cast<uint16_t>(16 + 48 + kFromEdge));
        SetRam16(at + 4, MarkTile(n % 2 ? 3 : seat));
        SetRam16(at + 6, kMarkPalette);
        c.a[4] += 8;
    }
}

void PickFrame(bool wanted) {
    if (Ram8(kPlayersIn) == 0 && Ram8(kVars - 0x2439) == 0 && (wanted || Picking())) { // (never on: nothing of the game's memory is touched)
        SetRam8(kPickOn, wanted ? 1 : 0);
        SetRam8(kChoosing, 0);
        for (int seat = 0; seat < Seats(); seat++) { // (the demonstrations' players are the board's)
            SetRam8(kPicked + static_cast<uint32_t>(seat), wanted ? static_cast<uint8_t>(seat & 1) : 0);
            SetRam32(Chooser(seat), 0);
            SetRam16(kJoins + static_cast<uint32_t>(seat) * 2, 0);
        }
    }
}

void RegisterSelect() {
    TheGame().features.push_back({"board_character_select", "Board", "Character select",
                                  "The players choose who they are after Start: either can be the Punisher or Nick Fury, and both the "
                                  "same one, the second in other colours. Always so with three players. The players' screen "
                                  "is then shown whatever Player select says. Takes effect with the next game.",
                                  0});
    AddHook(HookAt(At(0x09BF90)), "SelectScreen", Screen);
    AddHook(HookAt(At(0x09C790)), "SelectBegins", Begins);
    AddHook(HookAt(At(0x09C7D0)), "SelectChooses", Chooses);
    AddHook(HookAt(At(0x09C81E)), "SelectEnds", Ends);
    AddHook(HookAt(At(0x09C888)), "SelectGone", Gone);
    AddHook(HookAt(At(0x024BFC)), "SelectEnters", Enters);
    AddHook(HookAt(At(0x09C9A4)), "SelectWords", WordsToWhoIsOut);
}

} // namespace cps2recomp
