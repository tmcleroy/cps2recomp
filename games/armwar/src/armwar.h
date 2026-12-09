// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Armored Warriors (armwar, Europe 941024): names for what is known of the game's memory, with how each was found.
// The game keeps its variables at A5 = FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::armwar {

constexpr uint32_t kVars = 0xFF8000; // A5

// The controls as the game reads them each frame (000C26): a byte for each player, players 1-4 (804000, 804010)
constexpr uint32_t kControls = kVars + 0xB8;

// The cabinet's setting (byte, 0-6: the test menu's), and what 0012BE works out from it (table 0013EC): the player
// count (byte: 0 two players, 1 three, 2 four; never 2 from the board's settings) and the coin chutes (D7)
constexpr uint32_t kCabinet = kVars + 0xE6;
constexpr uint32_t kPlayerCount = kVars + 0xD6;

// The coin counts (bytes, one for each chute: 001828 counts them up to 9; with one chute every player's pointer at
// A5+66 names the first, 001146)
constexpr uint32_t kCredits = kVars + 0x5E;

// Who is in the game: a bit each (A5+1DE; tables by it have 16 entries, 0064DC) and how many (A5+1DF, 0-4: tables by
// it have entries for 0-3 only, four.cpp). Who pressed Start for a new game: a bit each (A5+1DD, 0018A0 on)
constexpr uint32_t kInMask = kVars + 0x1DE, kInGame = kVars + 0x1DF, kStarters = kVars + 0x1DD;

// The players: four records of 0x1C0 bytes from FF958A (the fourth the program's own, unused by the board)
constexpr int kPlayers = 4;
constexpr uint32_t kPlayer = kVars + 0x158A, kPlayerSize = 0x1C0;
inline uint32_t Player(int n) {
    return kPlayer + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kInPlay = 0x00;    // byte: bit 0 while the player is in the game
constexpr uint32_t kCharacter = 0xD2; // byte: which mech (put in as the game starts, 00C6B8)
constexpr uint32_t kHealthMost = 0x50; // word: the health it starts at (003DDA)
constexpr uint32_t kHealth = 0x52;     // word: the health (the bar's +54 follows it: 008188)
constexpr uint32_t kLives = 0x159;     // byte: lives left (shown "x1", 008426; from A5+D8 at the start, D9 on a continue)

// The stage (A5+1D0, 0-7) and its part (1D1); the stage's clock ("TIME 04:29"): minutes (A5-6198) and seconds (A5-6197,
// BCD), counted down at 00B176 each time the frame count (A5-6196) reaches 0x3C (found from RAM a second apart)
constexpr int kStages = 8;
constexpr uint32_t kStage = kVars + 0x1D0, kClockFrames = kVars - 0x6196;

} // namespace cps2recomp::armwar
