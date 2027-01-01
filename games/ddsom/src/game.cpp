// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Dungeons & Dragons: Shadow over Mystara: what the game's own sources add to the port (see PROGRESS.md): the board's
// settings, free play, the cheats, and what it has of the toolkit's (title.cpp, modes.cpp, music.cpp).
#include "ddsom.h"
#include "state.h"
#include "arena.h"
#include "river.h"

#include <iterator>

namespace cps2recomp {

void RegisterTitle(); // title.cpp
void TitleFrame(Machine &machine);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace ddsom;

    // --- The board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a
    // choice is what the test menu would have set. They go into the variables 02D164 fills, once it has filled them (its
    // rts, 02D2D4: at the board's start and as the show begins); the settings memory is not changed, nor what the test
    // menu shows and saves.
    constexpr const char *kBoardPage = "Board";
    struct Setting {
        const char *name;
        uint32_t variable;
        const uint8_t *values; // the variable's value for each choice after "As the board is set"
    };
    // The chute types, in the Players choice's order (four on one chute first: Enhanced's), as the test menu names them;
    // the board's own order is 0-11 (two players one chute, two two single, two two multi, three one, three two, three
    // three single, three three multi, four one, four two single, four two multi, four four single, four four multi)
    constexpr uint8_t kChuteTypes[] = {7, 10, 11, 8, 9, 3, 5, 6, 4, 0, 1, 2};
    constexpr uint8_t kDifficulties[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kOffOn[] = {0, 1};
    constexpr Setting kSettings[] = {
        {"board_player_mode", kSetChutes, kChuteTypes}, {"board_difficulty", kSetDifficulty, kDifficulties},
        {"board_continue", kSetContinue, kOffOn},       {"board_demo_sound", kSetDemoSound, kOffOn},
    };
    // What 02D24C works out from the chute type (the tables at 02D280 and 02D268)
    constexpr uint8_t kPlayersMoreOf[12] = {0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2};
    constexpr uint8_t kChuteKindOf[12] = {0, 1, 1, 0, 1, 2, 2, 0, 1, 1, 3, 3};
    constexpr uint8_t kChuteMultiOf[12] = {0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1};
    constexpr uint32_t kDerived[] = {kPlayersMore, kChuteKind, kChuteMulti};
    uint8_t g_board[std::size(kSettings) + std::size(kDerived)]; // (the board's own, to put back for its test menu)
    bool g_chosen = false;

    void PutChutes(uint8_t type) {
        if (type >= 12) {
            return;
        }
        SetRam8(kSetChutes, type);
        SetRam8(kPlayersMore, kPlayersMoreOf[type]);
        SetRam8(kChuteKind, kChuteKindOf[type]);
        SetRam8(kChuteMulti, kChuteMultiOf[type]);
    }

    bool SettingsRead(M68K &) {
        g_chosen = false;
        for (size_t n = 0; n < std::size(kSettings); n++) {
            g_board[n] = Ram8(kSettings[n].variable);
        }
        for (size_t n = 0; n < std::size(kDerived); n++) {
            g_board[std::size(kSettings) + n] = Ram8(kDerived[n]);
        }
        for (const Setting &setting : kSettings) {
            const int choice = FeatureValue(setting.name);
            if (choice > 0) {
                SetRam8(setting.variable, setting.values[choice - 1]);
                g_chosen = true;
            }
        }
        // (the continue the coin mode 11 has whatever the setting says: 02D21C)
        if (Ram8(kSetCoin) == 0x11) {
            SetRam8(kSetContinue, 1);
        }
        PutChutes(Ram8(kSetChutes));
        return false;
    }

    void RegisterBoard() {
        Game &game = TheGame();
        game.pages.push_back({kBoardPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is "
                                              "set unless chosen here. Taken when the game starts or is reset."});
        constexpr const char *kAsSet = "As the board is set";
        // (Enhanced chooses the first after "As the board is set": four players, one chute)
        game.features.push_back({"board_player_mode", kBoardPage, "Players",
                                 "How many can play at once, and their coin chutes (the test menu's Chute type: with Multi, each chute's "
                                 "credits are its players' own). A new board is set for two on one chute; Enhanced lets four play.",
                                 kFeatureEnhanced,
                                 {kAsSet, "Four, one chute", "Four, four chutes", "Four, four chutes (multi)", "Four, two chutes",
                                  "Four, two chutes (multi)", "Three, one chute", "Three, three chutes", "Three, three chutes (multi)",
                                  "Three, two chutes", "Two, one chute", "Two, two chutes", "Two, two chutes (multi)"}});
        // Players in the match, on the host's Online page: as many as the Board page's Players seats (as set: a new
        // board's two)
        game.coopMost = 4;
        game.coopPlayers = [] {
            const int mode = FeatureValue("board_player_mode");
            return mode == 0 ? 2 : kPlayersMoreOf[kChuteTypes[mode - 1]] + 2;
        };
        game.features.push_back({"board_difficulty", kBoardPage, "Difficulty", "How hard the game is: 1 (easy) to 8 (hard). A new board: 4.", 0,
                                 {kAsSet, "1 (easy)", "2", "3", "4", "5", "6", "7", "8 (hard)"}});
        game.features.push_back({"board_continue", kBoardPage, "Continue", "Whether a player who has fallen can go on with a credit.", 0,
                                 {kAsSet, "Off", "On"}});
        game.features.push_back({"board_demo_sound", kBoardPage, "Demo sound", "Whether the attract mode plays sound. A new board: on.", 0,
                                 {kAsSet, "Off", "On"}});
        AddHook(0x02D2D4, "SettingsRead", SettingsRead);
    }

    // Free play is the board's own: the coin mode 12 (its test menu's last). The settings memory holds it (game.cfg's
    // board_free_play) and the board's start makes of it the flag and the coin word (ddsom.h); as the menu's Free play is
    // switched while the game runs, those are put as the start would have put them, at once, and off puts back a new
    // board's (coin mode 0, one coin a credit). The test menu has its own say meanwhile, and saves what it is left with.
    // The menu's modes take it out while they run (in RAM only: the settings memory keeps it): score attack puts in a
    // credit and presses Start until the game takes it, which it never does with free play on.
    void FreePlay(Machine &machine) {
        if (machine.testSwitch) {
            return;
        }
        const bool on = FeatureOn("free_play") && !ChoicesLeftOut();
        if (on == (Ram8(kSetCoin) == kSetCoinFreePlay) && on == (Ram8(kFreePlay) != 0)) {
            return;
        }
        SetRam8(kSetCoin, on ? kSetCoinFreePlay : 0);
        SetRam8(kFreePlay, on ? 1 : 0);
        SetRam16(kCoinsWord, 0x0101);
    }

    void Cheats() {
        if (Ram8(kPhase) != kPhasePlaying || !Ram8(kGameOn)) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if (Ram8(p + kInPlay) == 0) {
                continue;
            }
            const uint16_t health = Ram16(p + kHealth), most = Ram16(p + kHealthMax);
            if (FeatureOn("infinite_health") && health != 0 && health < most) {
                SetRam16(p + kHealth, most);
            }
            // (BCD: 9,999, more than the shops ask)
            if (FeatureOn("infinite_silver") && Ram32(p + kSilver) < 0x9999) {
                SetRam32(p + kSilver, 0x9999);
            }
        }
    }

    // 01C6AA: the stage's time counted (ddsom.h, kStageTime): not, while the clock stands still
    bool StageTimeCounts(M68K &c) {
        if (!FeatureOn("infinite_time") || ChoicesLeftOut()) {
            return false;
        }
        c.pc = kStageTimeCounted;
        return true;
    }

    // What the sources keep from one frame to the next, with the machine's state: which of the variables in RAM hold the
    // player's choices, and the board's own to put back for the test menu. Without them a state loaded in a program
    // started afresh would have its test menu save the choices as the board's.
    void State(Archive &ar) {
        ModesState(ar);
        ar.Bytes(g_board, sizeof g_board);
        ar.Pod(g_chosen);
    }

    // Near and far column writers at 02F6DC and 032714 (USA 960619).
    // The stride is set by the game in each painter at +0x40.
    constexpr dnd::Stage kStageView{kVars + 0x34, {
        {0xFF84FE, 0x2FDA6, 0x1ED650, 0x31F08, 0, 0x1800, 18, 4},
        {0xFF854E, 0x32B8E, 0x239470, 0x338AE, 0, 0x1F00, 16, 2}
    }, -1, 0, 0x2EF00};

    // Old wide saves can leave a living Shadow Elf one or more 256-pixel
    // scroll banks off the airship deck. Even after the floor lookup is
    // fixed it walks on that copy and the encounter waits for it forever.
    // 039864 visits 22 enemy records. +10 is ground depth, +0C is altitude.
    void RecoverAirshipElves() {
        if (!dnd::live || dnd::scene != 11) return;
        for (int i = 0; i < 22; ++i) {
            const uint32_t enemy = kVars + 0x299E + i * 0xC0;
            if (Ram8(enemy) != 1 || Ram16(enemy + 2) != 0x0C04 || !Ram16(enemy + 0x62)) continue;
            if (Ram16(enemy + 0x10) >= 256) {
                // The open lane on both scroll banks starts at depth 80.
                SetRam16(enemy + 0x10, 80);
            }
        }
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        const bool user = Ram8(kGameOn) != 0;
        const bool demo = Ram8(kShowPartStep) == 2 && (Ram8(kShowPart) == 4 || Ram8(kShowPart) == 10 || Ram8(kShowPart) == 14);
        // Keep the width during the underground crossing's exit scroll
        // and the arena's loot, dialogue and teleport to the shop.
        const int scene = Ram8(kStageView.scene);
        const int phase = Ram8(kPhase);
        const bool clear = phase == 0x10 && (scene == 41 || scene == 64);
        // The small raft keeps moving during the fades between the river,
        // oracle and underground channel. Extend the picture only there,
        // leaving the scripted movement to the board.
        const bool riverFade = scene >= 7 && scene <= 9 && (phase == 8 || phase == 0x10);
        dnd::Draw(machine, (phase == kPhasePlaying || clear || riverFade) && (user || demo),
                  user && !riverFade, kStageView);
        RecoverAirshipElves();
        dnd::river::Footing();
    }

    void Frame(Machine &machine) {
        // The test menu shows and saves the variables: the board's own go back while its switch is held, and the choices
        // come back when the board starts again
        if (g_chosen && machine.testSwitch) {
            for (size_t n = 0; n < std::size(kSettings); n++) {
                SetRam8(kSettings[n].variable, g_board[n]);
            }
            for (size_t n = 0; n < std::size(kDerived); n++) {
                SetRam8(kDerived[n], g_board[std::size(kSettings) + n]);
            }
            g_chosen = false;
        }
        ModesFrame(machine);
        FreePlay(machine); // (free play and the cheats are not the board's own game: out while a mode runs)
        if (!ChoicesLeftOut()) {
            Cheats();
        }
        TitleFrame(machine);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    RegisterTitle();
    RegisterModes();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's hit points go down."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still: no HURRY UP."});
    game.features.push_back({"infinite_silver", "Cheats", "Infinite silver", "Every player always has silver to spend in the shops."});
    AddHook(kStageTimeCount, "StageTimeCounts", StageTimeCounts);
    dnd::Register(game);
    game.graphics = [](uint8_t *gfx, size_t bytes) {
        dnd::spiral::Graphics(gfx, bytes);
        dnd::arena::Graphics(gfx, bytes);
        dnd::river::Graphics(gfx, bytes);
    };
    dnd::arenaTile = dnd::arena::Tile;
    dnd::arenaFlames = dnd::arena::Flames;
    dnd::deckTile = dnd::river::Tile;
    dnd::deckWake = dnd::river::Wake;
    dnd::drawRunners = dnd::spiral::Runners;
    AddWatch(0x003620, "StagePlayerEdge<true>", dnd::PlayerEdge<true>);
    AddWatch(0x00363E, "StagePlayerEdge<false>", dnd::PlayerEdge<false>);
    AddWatch(0x002516, "StageFloor", dnd::Floor);
    AddWatch(0x001F04, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x001FE4, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x001E32, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x00E78A, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x00E818, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x00E8A4, "StageAdmit<0>", dnd::Admit<0>);
    AddWatch(0x001F40, "StageAdmit<1>", dnd::Admit<1>);
    AddWatch(0x001EAA, "StageAdmit<1>", dnd::Admit<1>);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
