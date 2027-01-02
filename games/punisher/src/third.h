// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's third player (third.cpp has how he is made): what its sources share.
#pragma once

#include "hook_calls.h"
#include "pick.h"

#include <cstdint>

namespace cps2recomp::punisher {

// Everything the second player has by name, and where the third's own is kept (third.cpp, kRanges), by the second's place
uint32_t HomeOf(uint32_t seconds);
// ... and where his own of a cell of the second's half of the panels is kept
uint32_t HomeOfCell(uint32_t cell);
// Where a seat (0 to 2) has what the second player has at `seconds` (the first's is given: the program names it)
inline uint32_t Of(int seat, uint32_t firsts, uint32_t seconds) {
    return seat == 0 ? firsts : (seat == 2) != Swapped() ? HomeOf(seconds) : seconds;
}
// Whether the one who is not in the second's place is in the game
bool OtherPlaysIn();
// The second player's and the third's everything exchanged, and exchanged back
void SwapThird();

// The game's code at `address`, run as the turn of whoever is not in the second's place
void RunForTheOther(M68K &c, uint32_t address);
// Whether whoever is not in the second's place has the second's bit of one of the bytes with a bit a player
bool OtherHas(uint32_t bits);
// ... and has it from now on, or no more
void SetOthers(uint32_t bits, bool on);
// ... and whether he plays now
bool OtherPlaysNow();

// A stage's results (tally.cpp): byte, 1 while they run, 2 with the totals shown, 3 with the table, 4 a bonus round's
// totals. What they keep for the second, and his half of the table (columns 26 to 47), are the third's too meanwhile: emptied,
// and rows of the half copied as they are for him
constexpr uint32_t kTally = 0xFF23CA;
void ClearTally();
void CopyTallyHalf(int fromRow, int toRow);
constexpr uint32_t kSecondRecord = 0xFF8F68;
uint32_t HomeOfTallyCell(uint32_t cell);
void RegisterTally();

// A player's portrait: the text palette it is in (pick.cpp), and those of a second or a third one of his character kept (`shown`)
uint32_t FaceColours(int seat);
void DressFaces(bool shown);

// A colour of the second one of a character, 0 where it is the first's (pick.cpp)
uint16_t SecondsColour(int who, int n);
// The bits of the second's or the third's (`seat`) of the screen to go on from (-2431), as the second's
uint8_t GoingBits(int seat);
// That screen is up with a picture for each player, made for who he is (goon.cpp)
bool GoOnTogether();
constexpr uint32_t kGoOnBlack = 31; // (the text palette that is all black there)
// ... and the time is out for all
bool GoOnOver();
void GoOnDrawn(M68K &c); // (one of its objects is about to be drawn)
void RegisterGoOn();

void RegisterJoins(); // joins.cpp
void SceneFlags();    // waits.cpp: before the players' turns
void RegisterWaits();
void RegisterThird();

} // namespace cps2recomp::punisher

namespace cps2recomp {
void ThirdFrame(bool wanted); // before every frame
} // namespace cps2recomp
