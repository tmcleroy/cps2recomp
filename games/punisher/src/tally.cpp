// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's third player (third.cpp) in a stage's results: the task at 0130B4, which counts the clock, the health, the
// grenades and the things picked up of each of two, step by step, till both have none left. Its own counts for the second
// player, and his half of its table, are the third's too while it runs (kTally: third.cpp exchanges them with the rest);
// what the two count at once (the clock) is run for both, and in what each counts for himself the third has the second's
// place as soon as the second has no more. The table is shown in three by panels.cpp.
#include "third.h"

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint32_t kRow = kVars - 0x78BC, kThings = kVars - 0x7880; // (the second's; kTallyRanges)
    constexpr uint32_t kCount = kVars - 0x7847, kCounted = kVars - 0x7845, kIcons = kVars - 0x7842;
    constexpr uint16_t kPerfect = 0x88; // (health full)

    // The other counts, too: he is in the stage
    bool Counts() {
        return Third() && Ram8(kTally) != 0 && OtherPlaysNow();
    }
    // If the second has none of what is counted now and the other has, he has the second's place
    void Next(uint32_t what, int size) {
        if (!Counts()) {
            return;
        }
        const uint32_t home = what >= kSecondRecord && what < kSecondRecord + 0x100 ? kHomeRecord + what - kSecondRecord : HomeOf(what);
        const auto left = [size](uint32_t at) { return size == 1 ? Ram8(at) : static_cast<uint32_t>(static_cast<int16_t>(Ram16(at)) > 0 ? Ram16(at) : 0); };
        if (left(what) == 0 && left(home) != 0) {
            SwapThird();
        }
    }

    // 0130B4: the results' task begins
    bool Begins(M68K &) {
        if (Third()) {
            SetRam8(kTally, 1);
            ClearTally();
        }
        return false;
    }
    // 0132D2: the row of the totals is there, nothing in it: the third's
    bool TotalsThere(M68K &) {
        if (Third() && Ram8(kTally) != 0) {
            CopyTallyHalf(9, 11);
            SetRam8(kTally, 2);
        }
        return false;
    }
    // 0132DC: whoever beat the boss has his points (-2266: his record)
    bool BossBeaten(M68K &) {
        if (Counts() && Ram16(kVars - 0x2266) == static_cast<uint16_t>(kHomeRecord)) {
            SwapThird();
        }
        return false;
    }
    // 01333E: the words over it are gone, and the rows come in
    bool TableComes(M68K &) {
        if (Third() && Ram8(kTally) != 0) {
            SetRam8(kTally, 3);
        }
        return false;
    }
    // 013342: the table is there
    bool TableThere(M68K &) {
        if (Third() && Ram8(kTally) != 0) {
            CopyTallyHalf(11, 26);
        }
        return false;
    }
    // 013452: the health is to be counted, from nothing; what each point of it is worth goes by the lives left, which are put by
    bool LivesPutBy(M68K &) {
        if (Counts()) {
            SetRam32(HomeOf(kRow), 0);
            SetRam8(HomeOf(kThings), Ram8(HomeOf(kVars - 0x245B)));
        }
        return false;
    }
    // 01419C: a row of the table (two high, from A0 on, 42 columns) is lit as it is counted (D0 2), or no more (0): the third's half
    bool RowLit(M68K &c) {
        if (!Third() || Ram8(kTally) == 0) {
            return false;
        }
        const uint32_t from = c.a[0] & 0xFFFFFF;
        for (uint32_t column = 0; column < 42; column++) {
            const uint32_t cell = from + column * 0x80;
            if (cell < 0x90A000 + 26 * 0x80) {
                continue;
            }
            const uint32_t home = HomeOfTallyCell(cell);
            const bool grenade = Ram16(home) == 0x7EC || Ram16(home) == 0x7ED;
            const uint16_t palette = (c.d[0] & 0xFFFF) != 0 ? (grenade ? 0x13 : 2) : (grenade ? 0x17 : 0);
            SetRam16(home + 2, palette);
            SetRam16(home + 6, palette);
        }
        return false;
    }
    // 010A30: a stage is over: of two, the one who did not beat the boss (-2266: who did) is on one knee from here on. Of three
    // the other two are
    bool Kneels(M68K &c) {
        constexpr uint32_t kHere = kVars - 0x2060;
        if (!Third() || !OtherHas(kHere)) {
            return false;
        }
        const uint16_t beat = Ram16(kVars - 0x2266);
        const uint8_t here = Ram8(kHere);
        for (const uint32_t record : {Player(0), kSecondRecord, kHomeRecord}) {
            const bool in = record == kHomeRecord || (here & (record == kSecondRecord ? 2 : 1)) != 0;
            if (in && beat != 0 && (here & 3) != 0 && beat != static_cast<uint16_t>(record)) {
                SetRam32(record + 0x0C, 0x008C0000);
            }
        }
        c.pc = At(0x010A56);
        return true;
    }
    // 0134BE: a tick of the health's count
    bool HealthTick(M68K &) {
        Next(kSecondRecord + kHealth, 2);
        return false;
    }
    // 0134A6: who has it full is marked (P2's mark is 2)
    bool HealthMarked(M68K &) {
        if (Counts()) {
            const int16_t health = static_cast<int16_t>(Ram16(kHomeRecord + kHealth));
            SetRam16(kHomeRecord + kHealth, static_cast<uint16_t>(health < 0 ? 0 : health));
            SetRam8(HomeOf(kCount), health == kPerfect ? 2 : 0);
        }
        return false;
    }
    // 013544: the health is counted: who had it full is told so, the two's marks together
    bool Perfect(M68K &) {
        Next(kCount, 1);
        return false;
    }
    // 013550: ... and is done: the third, if he had, too
    bool PerfectDone(M68K &c) {
        if (Counts() && Ram8(HomeOf(kCount)) != 0) {
            SetRam8(kVars - 0x7848, 0);
            SetRam8(kCount, 0);
            SwapThird();
            SetRam16(c.a[6] + 0x12, 8); // (that step again: 013544's place in the table at 01342C)
            Return(c);
            return true;
        }
        return false;
    }
    // 013576, 01359E: at the last stage's end each life left is as much health: the third's with the second's
    bool Lives(M68K &c) {
        if (Counts()) {
            const uint32_t lives = kVars - 0x245B, his = HomeOf(lives);
            if (static_cast<int8_t>(Ram8(lives)) <= 0 && static_cast<int8_t>(Ram8(his)) > 0) {
                SwapThird();
            }
            if (static_cast<int8_t>(Ram8(his)) > 0) {
                RunForTheOther(c, At(0x013600));
            }
        }
        return false;
    }
    // 01375E: the grenades are to be counted
    bool GrenadesBegin(M68K &) {
        if (Counts()) {
            SetRam8(HomeOf(kCount), Ram8(HomeOf(kVars - 0x2435)));
            SetRam8(HomeOf(kCounted), 0);
            SetRam32(HomeOf(kRow), 0);
        }
        return false;
    }
    // 0131B6, 0131F2, 0137CC, 013808: a tick of theirs
    bool GrenadesTick(M68K &) {
        Next(kCount, 1);
        return false;
    }
    // 01384C: the things picked up are to be counted (0140E4 sorts them)
    bool ThingsBegin(M68K &c) {
        if (Counts()) {
            SetRam8(HomeOf(kCount), 0);
            SetRam8(HomeOf(kCounted), 0);
            SetRam16(HomeOf(kIcons), 0);
            SetRam32(HomeOf(kRow), 0);
            for (uint32_t n = 0; n < 0x38; n++) {
                SetRam8(HomeOf(kThings) + n, 0);
            }
            RunForTheOther(c, At(0x0140E4));
        }
        return false;
    }
    // 013888: a tick of theirs
    bool ThingsTick(M68K &) {
        Next(kVars - 0x2044, 2);
        return false;
    }
    // 0139D6: a bonus stage's: the best is named out of the first and the better of the other two. 013CF6, 013D26: a tick of its count
    bool HitsCompared(M68K &) {
        if (Counts() && Ram8(HomeOf(kVars - 0x1FE9)) > Ram8(kVars - 0x1FE9)) {
            SwapThird();
        }
        return false;
    }
    bool HitsTick(M68K &) {
        Next(kVars - 0x1FE9, 1);
        return false;
    }
    // 013AF4, 013B8E, 013C28, 013C7E: a bonus stage's totals are there, nothing in them
    bool HitsTotals(M68K &) {
        if (Third() && Ram8(kTally) != 0) {
            CopyTallyHalf(9, 26); // (with the words over both halves)
            SetRam8(kTally, 4);
        }
        return false;
    }
    // 013B4A, 013C62: its winner is named, -7846 the words: the first's name or the second's, which are the characters'
    bool WinnerNamed(M68K &) {
        const uint32_t words = kVars - 0x7846;
        const uint16_t which = Ram16(words);
        if (Picking() && (which == 0x22 || which == 0x23 || which == 0x26 || which == 0x27)) {
            const int seat = (which & 1) == 0 ? 0 : SeatOf(Player(1));
            SetRam16(words, static_cast<uint16_t>((which & ~1) | CharacterOf(seat)));
        }
        return false;
    }
    // 014AF6: a button hurries it: the third's too
    bool Hurried(M68K &c) {
        if (Counts()) {
            c.d[0] |= Ram8(HomeOf(kVars - 0x24E0)) & 0x30;
        }
        return false;
    }
    // 010AB2: its words are wiped (as asked at 010AA2)
    bool Over(M68K &) {
        if (Third()) {
            SetRam8(kTally, 0);
        }
        return false;
    }
} // namespace

void punisher::RegisterTally() {
    AddHook(HookAt(At(0x0130B4)), "TallyBegins", Begins);
    AddHook(HookAt(At(0x0132D2)), "TallyTotals", TotalsThere);
    AddHook(HookAt(At(0x0132DC)), "TallyBoss", BossBeaten);
    AddHook(HookAt(At(0x01333E)), "TallyTableComes", TableComes);
    AddHook(HookAt(At(0x013342)), "TallyTable", TableThere);
    AddHook(HookAt(At(0x013452)), "TallyLivesPutBy", LivesPutBy);
    AddHook(HookAt(At(0x01419C)), "TallyRowLit", RowLit);
    AddHook(HookAt(At(0x010A30)), "TallyKneels", Kneels);
    AddHook(HookAt(At(0x0134A6)), "TallyHealthMarked", HealthMarked);
    AddHook(HookAt(At(0x0134BE)), "TallyHealth", HealthTick);
    AddHook(HookAt(At(0x013544)), "TallyPerfect", Perfect);
    AddHook(HookAt(At(0x013550)), "TallyPerfectDone", PerfectDone);
    AddHook(HookAt(At(0x013576)), "TallyLives", Lives);
    AddHook(HookAt(At(0x01359E)), "TallyLivesToo", Lives);
    AddHook(HookAt(At(0x01375E)), "TallyGrenadesBegin", GrenadesBegin);
    for (const uint32_t tick : {HookAt(At(0x0131B6)), HookAt(At(0x0131F2)), HookAt(At(0x0137CC)), HookAt(At(0x013808))}) {
        AddHook(tick, "TallyGrenades", GrenadesTick);
    }
    AddHook(HookAt(At(0x01384C)), "TallyThingsBegin", ThingsBegin);
    AddHook(HookAt(At(0x013888)), "TallyThings", ThingsTick);
    AddHook(HookAt(At(0x0139D6)), "TallyHitsCompared", HitsCompared);
    AddHook(HookAt(At(0x013CF6)), "TallyHits", HitsTick);
    AddHook(HookAt(At(0x013D26)), "TallyHitsToo", HitsTick);
    for (const uint32_t there : {HookAt(At(0x013AF4)), HookAt(At(0x013B8E)), HookAt(At(0x013C28)), HookAt(At(0x013C7E))}) {
        AddHook(there, "TallyHitsTotals", HitsTotals);
    }
    AddHook(HookAt(At(0x013B4A)), "TallyWinner", WinnerNamed);
    AddHook(HookAt(At(0x013C62)), "TallyWinnerToo", WinnerNamed);
    AddHook(HookAt(At(0x014AF6)), "TallyHurried", Hurried);
    AddHook(HookAt(At(0x010AB2)), "TallyOver", Over);
}

} // namespace cps2recomp
