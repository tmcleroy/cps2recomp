// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's character select (pick.cpp has how it is made): what its sources share.
#pragma once

#include "lift.h"
#include "punisher.h"

#include <cstdint>

namespace cps2recomp::punisher {

// The select's own memory, in work RAM the program names nothing in (FF1900-FF4DFF; the board's test clears it as the
// rest), so that a save state has it
constexpr uint32_t kPickOn = 0xFF2010;    // byte: players choose who they are (changed only between games)
constexpr uint32_t kPicked = 0xFF2012;    // byte for each seat: who he is, 0 the Punisher, 1 Nick Fury
constexpr uint32_t kChoosing = 0xFF2015;  // byte: 1 the players' screen is on, 2 it goes dark (select.cpp)
constexpr uint32_t kChooseTime = 0xFF2016; // word: frames left to
constexpr uint32_t kTwinOpen = 0xFF2018;  // byte: the seat whose sprites are being drawn, and 1 (pick.cpp, Drawn)
constexpr uint32_t kTwins = 0xFF2A00;     // a second one of the same character: his palettes, for each seat (pick.cpp)
// The select, for each seat: byte 0 what he does, 2 whether he is the second one of his character
constexpr uint32_t kChooses = 0xFF2100;
enum Choice { kOut, kAt, kChosen };
constexpr int kMost = 2; // (so many can be the same one)
constexpr uint32_t Chooser(int seat) {
    return kChooses + static_cast<uint32_t>(seat) * 4;
}

constexpr uint32_t kJoins = 0xFF23D6; // word for each seat: frames left to choose in, as he joins a game that is on (joins.cpp)

inline bool Picking() {
    return Ram8(kPickOn) != 0;
}
inline int CharacterOf(int seat) {
    return Ram8(kPicked + static_cast<uint32_t>(seat)) & 1;
}
// What keeps each player's way in and out of the game (his continue, his joining in): a record for each seat, +2 the seat
constexpr uint32_t kSeats = kVars - 0xB2A, kSeatSize = 0xC0;
// The third player (third.cpp): whether three play (changed only between games), and whether he has the second's place now
constexpr uint32_t kThirdOn = 0xFF2011, kSwapped = 0xFF2019;
constexpr uint32_t kHomeRecord = 0xFFFC9C, kHomeSeatRecord = 0xFFFD9C; // the records of the one who has not
inline bool Third() {
    return Ram8(kThirdOn) != 0;
}
inline bool Swapped() {
    return Ram8(kSwapped) != 0;
}
inline int Seats() {
    return Third() ? 3 : 2;
}
// A seat's player's record (0 to 2)
inline uint32_t Record(int seat) {
    return seat == 0 ? Player(0) : (seat == 2) != Swapped() ? kHomeRecord : Player(1);
}
// The seat of a player's record, or of his seat's (-1: none's)
inline int SeatOf(uint32_t record) {
    record &= 0xFFFFFF;
    if (record == Player(0) || record == kSeats) {
        return 0;
    }
    if (record == Player(1) || record == kSeats + kSeatSize) {
        return Swapped() ? 2 : 1;
    }
    if (Third() && (record == kHomeRecord || record == kHomeSeatRecord)) {
        return Swapped() ? 1 : 2;
    }
    return -1;
}

// The tile the second Nick Fury has in place of one of Nick Fury's (belt.cpp: most are the same)
uint16_t SecondsTile(uint16_t tile);
// The 3 in place of a tile of the game's 2 (of the arrow over a player who comes in, and of his sight in the bonus round); any
// other tile as it is
uint16_t ThreesTile(uint16_t twos);
// The players' marks' tiles: 0 to 2 their numbers, 3 the P (belt.cpp); and their sprites put after the frame's (select.cpp)
uint16_t MarkTile(int n);
// The tile the second Nick Fury's picture on the character select has in place of one of Nick Fury's (belt.cpp)
uint16_t PicturesTile(uint16_t tile);
void DrawMarks(M68K &c);

} // namespace cps2recomp::punisher
