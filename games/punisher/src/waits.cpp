// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's third player (third.cpp) in the scenes that walk the players: at a stage's start and end and between its rooms.
// Each player's own script has him say that he is where he was to go (-2006) and that he is done (-200A), a bit each; the players
// (0225FC) and the scene's script wait for the bits to be those of who plays (-2060). With three, all three are waited for:
// else the other goes on without the second, or is left where he was.
//
// The game begins such a scene when the two stand still (00801A): the third must, too, or he would not be given his script.
//
// The third's bits are kept apart (third.cpp, kBits), where the game does not clear them with the two's: they are as soon as
// the two's are seen to have been.
#include "third.h"

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint32_t kThere = kVars - 0x2006, kDone = kVars - 0x200A, kHere = kVars - 0x2060;
    constexpr uint32_t Seen(uint32_t flag) { // byte: the two's bits as they were last seen
        return flag == kThere ? 0xFF23EC : 0xFF23ED;
    }

    void Cleared(uint32_t flag) {
        const uint8_t now = Ram8(flag);
        if (now == 0 && Ram8(Seen(flag)) != 0) {
            SetOthers(flag, false);
        }
        SetRam8(Seen(flag), now);
    }
    // 00801A: whether a scene may begin (Z): each who is in the game plays, and stands on the ground with nothing else to do
    bool MayBegin(M68K &c) {
        const bool here = OtherHas(kHere), in = OtherHas(kVars - 0x24C3), bonus = Ram8(kStage) == 7;
        if (!here && !in) {
            return false;
        }
        const uint32_t record = kHomeRecord, does = Ram32(record + 0x0C);
        const bool stands = Ram32(record + 0x08) == 0x00040000 && ((does >> 16) == 0 || (bonus && does == 0x0088001C));
        if ((bonus || here == in) && (!here || (stands && Ram16(record + 0x24) == Ram16(record + 0x50)))) {
            return false; // (then it goes by the two)
        }
        c.d[0] = (c.d[0] & ~0xFFu) | 1;
        c.flagZ = false;
        Return(c);
        return true;
    }
    // Whether the other goes by a script of the scene's (should he ever not, nobody waits for him)
    bool Walks() {
        return Ram32(kHomeRecord + 0x08) == 0x00040014;
    }
    // The instruction at `Site` reads the bits, which are held against who plays: not all of them, if the other's is not there
    template <uint32_t Site, uint32_t Flag> bool Waited(M68K &c) {
        constexpr uint32_t site = At(Site);
        if (!Third()) {
            return false;
        }
        if (Site != 0x022600) { // (a player's own turn, the other's too, his bits exchanged for the second's)
            Cleared(Flag);
        }
        if (!OtherHas(kHere) || OtherHas(Flag) || !Walks()) {
            return false;
        }
        const uint32_t start = c.pc;
        while (c.pc >= start && c.pc < site) {
            c.Interpret(c.pc);
        }
        if (c.pc == site) {
            const uint8_t two = Ram8(Flag);
            SetRam8(Flag, two | 0x80);
            c.Interpret(site);
            SetRam8(Flag, two);
        }
        return true;
    }
    // 010428: who was there is done (-2006 to -200A)
    bool ThereIsDone(M68K &) {
        if (Third()) {
            Cleared(kThere);
            SetOthers(kDone, OtherHas(kThere));
            SetOthers(kThere, false);
        }
        return false;
    }
    // 00DEC2: whether a player in the game has pressed a button, to go on from a scene
    bool GoesOn(M68K &c) {
        const uint32_t pad = HomeOf(kVars - 0x24E0);
        const uint8_t pressed = Ram8(pad) & static_cast<uint8_t>(~Ram8(pad + 1)) & 0x30;
        if (!OtherHas(kVars - 0x24C3) || pressed == 0) {
            return false;
        }
        c.d[0] = (c.d[0] & ~0xFFu) | pressed;
        c.flagZ = c.flagN = false;
        Return(c);
        return true;
    }
} // namespace

void punisher::SceneFlags() {
    Cleared(kThere);
    Cleared(kDone);
}

void punisher::RegisterWaits() {
    AddHook(HookAt(At(0x00801A)), "SceneMayBegin", MayBegin);
    AddHook(HookAt(At(0x0225FC)), "WaitsThere", Waited<0x022600, kThere>);
    AddHook(HookAt(At(0x00DE5A)), "SceneDone", Waited<0x00DE5A, kDone>);
    AddHook(HookAt(At(0x00DE78)), "SceneThere", Waited<0x00DE78, kThere>);
    AddHook(HookAt(At(0x00DF04)), "SceneDoneOr", Waited<0x00DF06, kDone>);
    AddHook(HookAt(At(0x00DF28)), "SceneThereOr", Waited<0x00DF2A, kThere>);
    AddHook(HookAt(At(0x010788)), "RoomDone", Waited<0x010788, kDone>);
    AddHook(HookAt(At(0x0107A6)), "RoomDoneToo", Waited<0x0107A6, kDone>);
    AddHook(HookAt(At(0x0107C4)), "RoomThere", Waited<0x0107C4, kThere>);
    AddHook(HookAt(At(0x012258)), "EndDone", Waited<0x012258, kDone>);
    AddHook(HookAt(At(0x012282)), "EndDoneTwo", Waited<0x012282, kDone>);
    AddHook(HookAt(At(0x01229C)), "EndDoneThree", Waited<0x01229C, kDone>);
    AddHook(HookAt(At(0x0122B6)), "EndDoneFour", Waited<0x0122B6, kDone>);
    AddHook(HookAt(At(0x0122D4)), "EndThere", Waited<0x0122D4, kThere>);
    AddHook(HookAt(At(0x012480)), "LastDone", Waited<0x012480, kDone>);
    AddHook(HookAt(At(0x0124AA)), "LastDoneTwo", Waited<0x0124AA, kDone>);
    AddHook(HookAt(At(0x0124C4)), "LastDoneThree", Waited<0x0124CA, kDone>);
    AddHook(HookAt(At(0x0124E4)), "LastDoneFour", Waited<0x0124E4, kDone>);
    AddHook(HookAt(At(0x010428)), "ThereIsDone", ThereIsDone);
    AddHook(HookAt(At(0x00DEC2)), "GoesOn", GoesOn);
}

} // namespace cps2recomp
