// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The Punisher's Japanese release (punisherj) as one of the games made from its program, whose sources it builds
// (games/punisher/src; places.h there): where the places those sources name are in this game. Its work RAM is the USA
// release's, variable for variable, so only places in the ROM are listed.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::punisher::family {

struct Place {
    uint32_t punisher, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000AA6, 0x000AA6}, // an instruction, 24 on alike
    {0x000B12, 0x000B12}, // an instruction, 24 on alike
    {0x000B16, 0x000B16}, // an instruction, 24 on alike
    {0x000CAC, 0x000CAC}, // an instruction, 21 on alike
    {0x000FA8, 0x000FA8}, // an instruction, 6 on alike
    {0x000FEC, 0x000FEC}, // an instruction, 6 on alike
    {0x00110E, 0x00110E}, // an instruction, 8 on alike
    {0x001424, 0x001424}, // an instruction, 19 on alike
    {0x00284C, 0x00284C}, // an instruction, 5 on alike
    {0x003534, 0x003534}, // an instruction, 23 on alike
    {0x003584, 0x003584}, // a place the code names so (2/2)
    {0x003918, 0x003918}, // the same bytes, once only
    {0x003924, 0x003924}, // the same bytes, once only
    {0x003958, 0x003958}, // the same bytes, once only
    {0x003964, 0x003964}, // the same entry of a jump table, 4 on alike
    {0x003970, 0x003970}, // the same bytes, once only
    {0x003C96, 0x003C96}, // a place the code names so (3/3)
    {0x00421E, 0x00421E}, // the same entry of a jump table, 17 on alike
    {0x0042B0, 0x0042B0}, // the same entry of a jump table, 4 on alike
    {0x004C6A, 0x004C6A}, // an instruction, 8 on alike
    {0x004CC2, 0x004CC2}, // an instruction, 23 on alike
    {0x005B08, 0x005B08}, // an instruction, 2 on alike
    {0x005B10, 0x005B10}, // an instruction, 2 on alike
    {0x006848, 0x006848}, // an instruction, 24 on alike
    {0x006A4E, 0x006A4E}, // an instruction, 18 on alike
    {0x007832, 0x007832}, // an instruction, 10 on alike
    {0x0078E4, 0x0078E4}, // an instruction, 2 on alike
    {0x007B90, 0x007B90}, // the same entry of a jump table, 24 on alike
    {0x007C30, 0x007C30}, // an instruction, 18 on alike
    {0x007C76, 0x007C76}, // an instruction, 2 on alike
    {0x007C96, 0x007C96}, // an instruction, 18 on alike
    {0x007CEC, 0x007CEC}, // an instruction, 1 on alike
    {0x007D90, 0x007D90}, // the same entry of a jump table, 17 on alike
    {0x007E20, 0x007E20}, // the same bytes, once only
    {0x007E9A, 0x007E9A}, // the same bytes, once only
    {0x007FC4, 0x007FC4}, // an instruction, 6 on alike
    {0x007FDC, 0x007FDC}, // an instruction, 13 on alike
    {0x00801A, 0x00801A}, // an instruction, 8 on alike
    {0x008330, 0x008330}, // an instruction, 24 on alike
    {0x008464, 0x008464}, // an instruction, 24 on alike
    {0x008666, 0x008666}, // an instruction, 24 on alike
    {0x00A0D4, 0x00A0D4}, // an instruction, 24 on alike
    {0x00A22E, 0x00A22E}, // an instruction, 24 on alike
    {0x00A33E, 0x00A33E}, // an instruction, 24 on alike
    {0x00A4E4, 0x00A4E4}, // an instruction, 24 on alike
    {0x00A802, 0x00A802}, // an instruction, 24 on alike
    {0x00A822, 0x00A822}, // an instruction, 24 on alike
    {0x00AA16, 0x00AA16}, // an instruction, 3 on alike
    {0x00AAA2, 0x00AAA2}, // an instruction, 9 on alike
    {0x00AAA8, 0x00AAA8}, // an instruction, 7 on alike
    {0x00AE26, 0x00AE26}, // the same entry of a jump table, 14 on alike
    {0x00AE62, 0x00AE62}, // an instruction, 3 on alike
    {0x00AEA8, 0x00AEA8}, // an instruction, 24 on alike
    {0x00AF46, 0x00AF46}, // an instruction, 15 on alike
    {0x00AF88, 0x00AF88}, // an instruction, 8 on alike
    {0x00B0D2, 0x00B0D2}, // an instruction, 10 on alike
    {0x00B176, 0x00B176}, // an instruction, 8 on alike
    {0x00B17C, 0x00B17C}, // an instruction, 6 on alike
    {0x00B1BE, 0x00B1BE}, // the same entry of a jump table, 13 on alike
    {0x00B4A0, 0x00B4A0}, // an instruction, 7 on alike
    {0x00B620, 0x00B620}, // the same entry of a jump table, 23 on alike
    {0x00B8C4, 0x00B8C4}, // an instruction, 12 on alike
    {0x00B8CA, 0x00B8CA}, // an instruction, 10 on alike
    {0x00BA04, 0x00BA04}, // an instruction, 24 on alike
    {0x00BA0A, 0x00BA0A}, // an instruction, 24 on alike
    {0x00BB06, 0x00BB06}, // an instruction, 15 on alike
    {0x00BF42, 0x00BF42}, // an instruction, 8 on alike
    {0x00C022, 0x00C022}, // an instruction, 24 on alike
    {0x00DE5A, 0x00DE5A}, // an instruction, 6 on alike
    {0x00DE78, 0x00DE78}, // the same bytes, once only
    {0x00DEC2, 0x00DEC2}, // an instruction, 14 on alike
    {0x00DF04, 0x00DF04}, // the same bytes, once only
    {0x00DF06, 0x00DF06}, // the same bytes, once only
    {0x00DF28, 0x00DF28}, // the same bytes, once only
    {0x00DF2A, 0x00DF2A}, // the same bytes, once only
    {0x00DFC2, 0x00DFC2}, // an instruction, 15 on alike
    {0x00E3E6, 0x00E3E6}, // an instruction, 10 on alike
    {0x010428, 0x010428}, // an instruction, 24 on alike
    {0x010788, 0x010788}, // an instruction, 5 on alike
    {0x0107A6, 0x0107A6}, // an instruction, 5 on alike
    {0x0107C4, 0x0107C4}, // an instruction, 4 on alike
    {0x01080A, 0x01080A}, // an instruction, 13 on alike
    {0x0108A0, 0x0108A0}, // an instruction, 15 on alike
    {0x010A30, 0x010A30}, // the same bytes, once only
    {0x010A56, 0x010A56}, // the same bytes, once only
    {0x010AB2, 0x010AB2}, // the same bytes, once only
    {0x010AEA, 0x010AEA}, // the same bytes, once only
    {0x010AF6, 0x010AF6}, // the same bytes, once only
    {0x012258, 0x012258}, // an instruction, 5 on alike
    {0x012282, 0x012282}, // the same bytes, once only
    {0x01229C, 0x01229C}, // the same bytes, once only
    {0x0122B6, 0x0122B6}, // the same bytes, once only
    {0x0122D4, 0x0122D4}, // the same bytes, once only
    {0x012480, 0x012480}, // the same bytes, once only
    {0x0124AA, 0x0124AA}, // the same bytes, once only
    {0x0124C4, 0x0124C4}, // the same bytes, once only
    {0x0124CA, 0x0124CA}, // the same bytes, once only
    {0x0124E4, 0x0124E4}, // the same bytes, once only
    {0x01252E, 0x01252E}, // an instruction, 13 on alike
    {0x0125A0, 0x0125A0}, // the same bytes, once only
    {0x012C60, 0x012C60}, // the same bytes, once only
    {0x012E3E, 0x012E3E}, // the same bytes, once only
    {0x012E44, 0x012E44}, // the same entry of a jump table, 15 on alike
    {0x0130B4, 0x0130B4}, // the same bytes, once only
    {0x0131B6, 0x0131B6}, // the same bytes, once only
    {0x0131F2, 0x0131F2}, // the same bytes, once only
    {0x0132D2, 0x0132D2}, // the same bytes, once only
    {0x0132DC, 0x0132DC}, // the same bytes, once only
    {0x01333E, 0x01333E}, // the same bytes, once only
    {0x013342, 0x013342}, // the same bytes, once only
    {0x013452, 0x013452}, // the same bytes, once only
    {0x0134A6, 0x0134A6}, // the same bytes, once only
    {0x0134BE, 0x0134BE}, // the same bytes, once only
    {0x013544, 0x013544}, // the same bytes, once only
    {0x013550, 0x013550}, // the same bytes, once only
    {0x013576, 0x013576}, // the same bytes, once only
    {0x01359E, 0x01359E}, // the same bytes, once only
    {0x013600, 0x013600}, // the same bytes, once only
    {0x01375E, 0x01375E}, // an instruction, 11 on alike
    {0x0137CC, 0x0137CC}, // the same bytes, once only
    {0x013808, 0x013808}, // the same bytes, once only
    {0x01384C, 0x01384C}, // an instruction, 15 on alike
    {0x013888, 0x013888}, // the same bytes, once only
    {0x0139D6, 0x0139D6}, // the same bytes, once only
    {0x013AF4, 0x013AF4}, // the same bytes, once only
    {0x013B4A, 0x013B4A}, // the same bytes, once only
    {0x013B8E, 0x013B8E}, // the same bytes, once only
    {0x013C28, 0x013C28}, // the same bytes, once only
    {0x013C62, 0x013C62}, // the same bytes, once only
    {0x013C7E, 0x013C7E}, // the same bytes, once only
    {0x013CF6, 0x013CF6}, // the same bytes, once only
    {0x013D26, 0x013D26}, // the same bytes, once only
    {0x0140E4, 0x0140E4}, // an instruction, 4 on alike
    {0x01419C, 0x01419C}, // an instruction, 10 on alike
    {0x01444E, 0x01444E}, // an instruction, 14 on alike
    {0x01495E, 0x01495E}, // an instruction, 9 on alike
    {0x014AF6, 0x014AF6}, // the same bytes, once only
    {0x014C94, 0x014C94}, // an instruction, 24 on alike
    {0x014C9E, 0x014C9E}, // an instruction, 24 on alike
    {0x014F68, 0x014F68}, // an instruction, 3 on alike
    {0x014FCC, 0x014FCC}, // an instruction, 14 on alike
    {0x0150D0, 0x0150D0}, // an instruction, 18 on alike
    {0x0151BE, 0x0151BE}, // a table between two that moved alike (the same bytes)
    {0x0151EC, 0x0151EC}, // the same bytes, once only
    {0x015272, 0x015272}, // an instruction, 7 on alike
    {0x0152A6, 0x0152A6}, // an instruction, 7 on alike
    {0x015320, 0x015320}, // an instruction, 13 on alike
    {0x015328, 0x015328}, // an instruction, 11 on alike
    {0x015354, 0x015354}, // an instruction, 16 on alike
    {0x015362, 0x015362}, // an instruction, 12 on alike
    {0x0153E0, 0x0153E0}, // an instruction, 9 on alike
    {0x0153E8, 0x0153E8}, // an instruction, 7 on alike
    {0x015436, 0x015436}, // an instruction, 9 on alike
    {0x01543E, 0x01543E}, // an instruction, 7 on alike
    {0x0154C2, 0x0154C2}, // an instruction, 14 on alike
    {0x0154CA, 0x0154CA}, // an instruction, 12 on alike
    {0x015522, 0x015522}, // an instruction, 16 on alike
    {0x015530, 0x015530}, // an instruction, 12 on alike
    {0x015588, 0x015588}, // an instruction, 19 on alike
    {0x015600, 0x015600}, // an instruction, 19 on alike
    {0x0156AE, 0x0156AE}, // an instruction, 14 on alike
    {0x0156B6, 0x0156B6}, // an instruction, 12 on alike
    {0x015706, 0x015706}, // an instruction, 16 on alike
    {0x015714, 0x015714}, // an instruction, 12 on alike
    {0x01582C, 0x01582C}, // the same bytes, once only
    {0x015896, 0x015896}, // the same bytes, once only
    {0x015902, 0x015902}, // the same bytes, once only
    {0x015920, 0x015920}, // a table between two that moved alike (the same bytes)
    {0x01593A, 0x01593A}, // the same bytes, once only
    {0x01595C, 0x01595C}, // the same bytes, once only
    {0x01597A, 0x01597A}, // the same bytes, once only
    {0x015994, 0x015994}, // the same bytes, once only
    {0x0159A0, 0x0159A0}, // an instruction, 24 on alike
    {0x015A24, 0x015A24}, // an instruction, 8 on alike
    {0x015A58, 0x015A58}, // an instruction, 8 on alike
    {0x015A8E, 0x015A8E}, // an instruction, 8 on alike
    {0x015AC2, 0x015AC2}, // an instruction, 8 on alike
    {0x015AF8, 0x015AF8}, // an instruction, 9 on alike
    {0x015B30, 0x015B30}, // an instruction, 9 on alike
    {0x016036, 0x016036}, // a table between two that moved alike (the same bytes)
    {0x016144, 0x016144}, // a table between two that moved alike (the same bytes)
    {0x016172, 0x016172}, // the same bytes, once only
    {0x0161BC, 0x0161BC}, // the same bytes, once only
    {0x0161EA, 0x0161EA}, // the same bytes, once only
    {0x016274, 0x016274}, // a table between two that moved alike (the same bytes)
    {0x0162A8, 0x0162A8}, // the same bytes, once only
    {0x0162F8, 0x0162F8}, // the same bytes, once only
    {0x01632C, 0x01632C}, // the same bytes, once only
    {0x0163AA, 0x0163AA}, // the same bytes, once only
    {0x0163B2, 0x0163B2}, // the same bytes, once only
    {0x0163DE, 0x0163DE}, // the same bytes, once only
    {0x0163EA, 0x0163EA}, // the same bytes, once only
    {0x016438, 0x016438}, // the same bytes, once only
    {0x01643E, 0x01643E}, // the same bytes, once only
    {0x016468, 0x016468}, // the same bytes, once only
    {0x016476, 0x016476}, // the same bytes, once only
    {0x0164F8, 0x0164F8}, // a table between two that moved alike (the same bytes)
    {0x016500, 0x016500}, // a table between two that moved alike (the same bytes)
    {0x01654E, 0x01654E}, // the same bytes, once only
    {0x016556, 0x016556}, // the same bytes, once only
    {0x0165AC, 0x0165AC}, // the same bytes, once only
    {0x0165B4, 0x0165B4}, // the same bytes, once only
    {0x016616, 0x016616}, // the same bytes, once only
    {0x01661E, 0x01661E}, // the same bytes, once only
    {0x0166A6, 0x0166A6}, // a table between two that moved alike (the same bytes)
    {0x0166AE, 0x0166AE}, // a table between two that moved alike (the same bytes)
    {0x016706, 0x016706}, // the same bytes, once only
    {0x016714, 0x016714}, // the same bytes, once only
    {0x016776, 0x016776}, // the same bytes, once only
    {0x01677E, 0x01677E}, // the same bytes, once only
    {0x0167DA, 0x0167DA}, // the same bytes, once only
    {0x0167E8, 0x0167E8}, // the same bytes, once only
    {0x01684E, 0x01684E}, // the same bytes, once only
    {0x0168D8, 0x0168D8}, // the same bytes, once only
    {0x01698E, 0x01698E}, // a table between two that moved alike (the same bytes)
    {0x016996, 0x016996}, // a table between two that moved alike (the same bytes)
    {0x0169E6, 0x0169E6}, // the same bytes, once only
    {0x0169F4, 0x0169F4}, // the same bytes, once only
    {0x016A6A, 0x016A6A}, // the same bytes, once only
    {0x016A72, 0x016A72}, // the same bytes, once only
    {0x016AC2, 0x016AC2}, // the same bytes, once only
    {0x016AD0, 0x016AD0}, // the same bytes, once only
    {0x016C3C, 0x016C3C}, // the same bytes, once only
    {0x016C5E, 0x016C5E}, // a table between two that moved alike (the same bytes)
    {0x016C78, 0x016C78}, // the same bytes, once only
    {0x016C9A, 0x016C9A}, // the same bytes, once only
    {0x016CBC, 0x016CBC}, // the same bytes, once only
    {0x016CD6, 0x016CD6}, // the same bytes, once only
    {0x016D12, 0x016D12}, // the same bytes, once only
    {0x016D34, 0x016D34}, // the same bytes, once only
    {0x016D4E, 0x016D4E}, // the same bytes, once only
    {0x016D70, 0x016D70}, // the same bytes, once only
    {0x016D92, 0x016D92}, // the same bytes, once only
    {0x016DAC, 0x016DAC}, // the same bytes, once only
    {0x016DC4, 0x016DC4}, // an instruction, 24 on alike
    {0x016DE0, 0x016DE0}, // an instruction, 24 on alike
    {0x016DE6, 0x016DE6}, // an instruction, 24 on alike
    {0x016E6E, 0x016E6E}, // an instruction, 4 on alike
    {0x01709C, 0x01709C}, // an instruction, 6 on alike
    {0x017244, 0x017244}, // an instruction, 18 on alike
    {0x01726C, 0x01726C}, // an instruction, 11 on alike
    {0x01739A, 0x01739A}, // an instruction, 24 on alike
    {0x0173A6, 0x0173A6}, // an instruction, 24 on alike
    {0x017DE4, 0x017DE4}, // the same bytes, once only
    {0x017E92, 0x017E92}, // the same bytes, once only
    {0x017EA6, 0x017EA6}, // the same bytes, once only
    {0x017FDA, 0x017FDA}, // an instruction, 5 on alike
    {0x017FE0, 0x017FE0}, // an instruction, 4 on alike
    {0x018458, 0x018458}, // the same bytes, once only
    {0x01847E, 0x01847E}, // the same bytes, once only
    {0x018484, 0x018484}, // the same bytes, once only
    {0x0184AA, 0x0184AA}, // the same bytes, once only
    {0x0185E0, 0x0185E0}, // the same bytes, once only
    {0x0185E8, 0x0185E8}, // the same bytes, once only
    {0x0186A6, 0x0186A6}, // an instruction, 18 on alike
    {0x0186E6, 0x0186E6}, // an instruction, 1 on alike
    {0x01872A, 0x01872A}, // an instruction, 7 on alike
    {0x0187C2, 0x0187C2}, // the same bytes, once only
    {0x01895E, 0x01895E}, // an instruction, 6 on alike
    {0x018968, 0x018968}, // an instruction, 4 on alike
    {0x019128, 0x019128}, // the same bytes, once only
    {0x01916E, 0x01916E}, // the same bytes, once only
    {0x019948, 0x019948}, // an instruction, 6 on alike
    {0x019954, 0x019954}, // an instruction, 4 on alike
    {0x019CC4, 0x019CC4}, // an instruction, 24 on alike
    {0x019CE2, 0x019CE2}, // an instruction, 24 on alike
    {0x019E38, 0x019E38}, // an instruction, 5 on alike
    {0x019E3E, 0x019E3E}, // an instruction, 4 on alike
    {0x01A412, 0x01A412}, // an instruction, 20 on alike
    {0x01A418, 0x01A418}, // an instruction, 18 on alike
    {0x01A458, 0x01A458}, // an instruction, 1 on alike
    {0x01A49C, 0x01A49C}, // an instruction, 7 on alike
    {0x01A76A, 0x01A76A}, // the same bytes, once only
    {0x01A776, 0x01A776}, // the same bytes, once only
    {0x01AE02, 0x01AE02}, // an instruction, 5 on alike
    {0x01AE08, 0x01AE08}, // an instruction, 4 on alike
    {0x01B50E, 0x01B50E}, // the same bytes, once only
    {0x01B514, 0x01B514}, // the same bytes, once only
    {0x01C7A6, 0x01C7A6}, // the same bytes, once only
    {0x01C7CE, 0x01C7CE}, // the same bytes, once only
    {0x01D18C, 0x01D18C}, // an instruction, 16 on alike
    {0x01D300, 0x01D300}, // the same entry of a jump table, 24 on alike
    {0x01D314, 0x01D314}, // an instruction, 20 on alike
    {0x01D352, 0x01D352}, // an instruction, 5 on alike
    {0x01D358, 0x01D358}, // an instruction, 4 on alike
    {0x01D3DC, 0x01D3DC}, // an instruction, 24 on alike
    {0x01D3E6, 0x01D3E6}, // an instruction, 24 on alike
    {0x01D52C, 0x01D52C}, // an instruction, 6 on alike
    {0x01D538, 0x01D538}, // an instruction, 4 on alike
    {0x01D700, 0x01D700}, // the same entry of a jump table, 21 on alike
    {0x01D718, 0x01D718}, // an instruction, 16 on alike
    {0x01D746, 0x01D746}, // an instruction, 5 on alike
    {0x01D74C, 0x01D74C}, // an instruction, 4 on alike
    {0x01D76C, 0x01D76C}, // an instruction, 24 on alike
    {0x01D790, 0x01D790}, // an instruction, 24 on alike
    {0x01DCC6, 0x01DCC6}, // an instruction, 17 on alike
    {0x01DCDA, 0x01DCDA}, // the same instructions at the same place, one naming a table that moved // by hand
    {0x01DD0A, 0x01DD0A}, // the same entry of a jump table, 24 on alike
    {0x01DD28, 0x01DD28}, // an instruction, 24 on alike
    {0x01DF24, 0x01DF24}, // an instruction, 5 on alike
    {0x01DF2A, 0x01DF2A}, // an instruction, 4 on alike
    {0x01DFA4, 0x01DFA4}, // an instruction, 17 on alike
    {0x01DFB8, 0x01DFB8}, // the same instructions at the same place, one naming a table that moved // by hand
    {0x01DFE8, 0x01DFE8}, // the same entry of a jump table, 24 on alike
    {0x01E00E, 0x01E00E}, // an instruction, 24 on alike
    {0x01E26E, 0x01E26E}, // an instruction, 5 on alike
    {0x01E274, 0x01E274}, // an instruction, 4 on alike
    {0x01E3D4, 0x01E3D4}, // an instruction, 5 on alike
    {0x01E3DA, 0x01E3DA}, // an instruction, 4 on alike
    {0x01E3E8, 0x01E3E8}, // an instruction, 24 on alike
    {0x01E406, 0x01E406}, // an instruction, 24 on alike
    {0x01E81E, 0x01E81E}, // an instruction, 5 on alike
    {0x01E824, 0x01E824}, // an instruction, 4 on alike
    {0x01E832, 0x01E832}, // an instruction, 24 on alike
    {0x01E876, 0x01E876}, // an instruction, 8 on alike
    {0x01FE0C, 0x01FE0C}, // an instruction, 24 on alike
    {0x01FE74, 0x01FE74}, // an instruction, 4 on alike
    {0x0203CE, 0x0203CE}, // an instruction, 23 on alike
    {0x0203DC, 0x0203DC}, // an instruction, 16 on alike
    {0x02075E, 0x02075E}, // an instruction, 24 on alike
    {0x02077A, 0x02077A}, // an instruction, 24 on alike
    {0x0207A0, 0x0207A0}, // an instruction, 23 on alike
    {0x020824, 0x020824}, // an instruction, 5 on alike
    {0x02082A, 0x02082A}, // an instruction, 4 on alike
    {0x02083C, 0x02083C}, // an instruction, 5 on alike
    {0x020842, 0x020842}, // an instruction, 4 on alike
    {0x020CEC, 0x020CEC}, // an instruction, 5 on alike
    {0x020CF2, 0x020CF2}, // an instruction, 4 on alike
    {0x020E6E, 0x020E6E}, // an instruction, 5 on alike
    {0x020E74, 0x020E74}, // an instruction, 4 on alike
    {0x020EB0, 0x020EB0}, // an instruction, 24 on alike
    {0x020EC6, 0x020EC6}, // an instruction, 24 on alike
    {0x020ED0, 0x020ED0}, // an instruction, 24 on alike
    {0x020EDE, 0x020EDE}, // an instruction, 24 on alike
    {0x02120E, 0x02120E}, // an instruction, 5 on alike
    {0x021214, 0x021214}, // an instruction, 4 on alike
    {0x021228, 0x021228}, // the same bytes, once only
    {0x02122E, 0x02122E}, // the same bytes, once only
    {0x02125E, 0x02125E}, // an instruction, 8 on alike
    {0x021264, 0x021264}, // an instruction, 7 on alike
    {0x0225FC, 0x0225FC}, // the same entry of a jump table, 7 on alike
    {0x022600, 0x022600}, // an instruction, 6 on alike
    {0x02282C, 0x02282C}, // the same entry of a jump table, 8 on alike
    {0x022832, 0x022832}, // an instruction, 6 on alike
    {0x0228B2, 0x0228B2}, // the same entry of a jump table, 6 on alike
    {0x0228BA, 0x0228BA}, // an instruction, 4 on alike
    {0x024BFC, 0x024BFC}, // an instruction, 3 on alike
    {0x024C2E, 0x024C2E}, // an instruction, 13 on alike
    {0x024C42, 0x024C42}, // an instruction, 9 on alike
    {0x024CF8, 0x024CF8}, // the same bytes, once only
    {0x024D36, 0x024D36}, // an instruction, 20 on alike
    {0x024D60, 0x024D60}, // an instruction, 10 on alike
    {0x024D80, 0x024D80}, // an instruction, 10 on alike
    {0x024D86, 0x024D86}, // an instruction, 9 on alike
    {0x024DB6, 0x024DB6}, // an instruction, 12 on alike
    {0x024DC4, 0x024DC4}, // an instruction, 8 on alike
    {0x024DF4, 0x024DF4}, // an instruction, 5 on alike
    {0x024DFA, 0x024DFA}, // an instruction, 4 on alike
    {0x025458, 0x025458}, // an instruction, 4 on alike
    {0x0263FA, 0x0263FA}, // an instruction, 3 on alike
    {0x026452, 0x026452}, // the same bytes, once only
    {0x02652E, 0x02652E}, // the same bytes, once only
    {0x02654E, 0x02654E}, // the same bytes, once only
    {0x0267F6, 0x0267F6}, // an instruction, 7 on alike
    {0x0267FE, 0x0267FE}, // an instruction, 5 on alike
    {0x027D24, 0x027D24}, // an instruction, 24 on alike
    {0x029424, 0x029424}, // the same bytes, once only
    {0x02BBD8, 0x02BBD8}, // the same bytes, once only
    {0x0300C6, 0x0300C6}, // the same bytes, once only
    {0x0338C6, 0x0338C6}, // the same bytes, once only
    {0x033C32, 0x033C32}, // the same bytes, once only
    {0x03545C, 0x03545C}, // an instruction, 14 on alike
    {0x035A90, 0x035A90}, // an instruction, 24 on alike
    {0x0364A8, 0x0364A8}, // the same bytes, once only
    {0x038CE4, 0x038CE4}, // the same instructions at the same place // by hand
    {0x0392B2, 0x0392B2}, // the same bytes, once only
    {0x04408E, 0x04408E}, // the same bytes, once only
    {0x04446A, 0x04446A}, // the same bytes, once only
    {0x0479CC, 0x0479CC}, // the same bytes, once only
    {0x04B59E, 0x04B59E}, // an instruction, 6 on alike
    {0x0501E6, 0x0501E6}, // the same bytes, once only
    {0x052988, 0x052988}, // the same bytes, once only
    {0x052E1C, 0x052E1C}, // the same instructions at the same place // by hand
    {0x054564, 0x054564}, // the same bytes, once only
    {0x054982, 0x054982}, // the same instructions at the same place // by hand
    {0x059544, 0x059544}, // the same instructions at the same place // by hand
    {0x059ACE, 0x059ACE}, // the same bytes, once only
    {0x05E452, 0x05E452}, // an instruction, 24 on alike
    {0x05FA44, 0x05FA44}, // an instruction, 24 on alike
    {0x062118, 0x062118}, // the same bytes, once only
    {0x064634, 0x064634}, // the same bytes, once only
    {0x065DB8, 0x065DB8}, // the same instructions at the same place // by hand
    {0x06A9B6, 0x06A9B6}, // the same instructions at the same place // by hand
    {0x06CEB6, 0x06CEB6}, // an instruction, 19 on alike
    {0x06FC76, 0x06FC76}, // the same bytes, once only
    {0x06FF1A, 0x06FF1A}, // the same bytes, once only
    {0x07975A, 0x07975A}, // the same bytes, once only
    {0x07A012, 0x07A012}, // an instruction, 9 on alike
    {0x07B842, 0x07B842}, // an instruction, 17 on alike
    {0x07B856, 0x07B856}, // an instruction, 12 on alike
    {0x07BCB4, 0x07BCB4}, // an instruction, 17 on alike
    {0x07BCD4, 0x07BCD4}, // an instruction, 8 on alike
    {0x07BE06, 0x07BE06}, // the same bytes, once only
    {0x083514, 0x083514}, // the same bytes, once only
    {0x08FC94, 0x08FC94}, // an instruction, 7 on alike
    {0x09024E, 0x09024E}, // an instruction, 3 on alike
    {0x090266, 0x090266}, // an instruction, 11 on alike
    {0x0910E8, 0x0910E8}, // an instruction, 3 on alike
    {0x091100, 0x091100}, // an instruction, 11 on alike
    {0x09161A, 0x09161A}, // an instruction, 3 on alike
    {0x091632, 0x091632}, // an instruction, 11 on alike
    {0x091A60, 0x091A60}, // an instruction, 3 on alike
    {0x091A78, 0x091A78}, // an instruction, 11 on alike
    {0x095D00, 0x095D00}, // an instruction, 24 on alike
    {0x096378, 0x096378}, // the same entry of a jump table, 18 on alike
    {0x096382, 0x096382}, // an instruction, 15 on alike
    {0x0963B0, 0x0963B0}, // an instruction, 22 on alike
    {0x0963FC, 0x0963FC}, // the same code; the LEA before it names its own table (0B763A, not 0B7514): by hand
    {0x096868, 0x096868}, // an instruction, 5 on alike
    {0x099BE4, 0x099BE4}, // an instruction, 24 on alike
    {0x099C2C, 0x099C2C}, // an instruction, 20 on alike
    {0x099C6A, 0x099C6A}, // an instruction, 24 on alike
    {0x09A0A8, 0x09A0A8}, // an instruction, 11 on alike
    {0x09A0DC, 0x09A0DC}, // an instruction, 20 on alike
    {0x09A3CE, 0x09A3CE}, // an instruction, 24 on alike
    {0x09A3DE, 0x09A3DE}, // an instruction, 22 on alike
    {0x09A496, 0x09A496}, // an instruction, 7 on alike
    {0x09A60C, 0x09A60C}, // the same bytes, once only
    {0x09A6BA, 0x09A6BA}, // the same bytes, once only
    {0x09A78C, 0x09A78C}, // the same bytes, once only
    {0x09A874, 0x09A874}, // the same bytes, once only
    {0x09AC18, 0x09AC18}, // the same bytes, once only
    {0x09B902, 0x09B902}, // the same bytes, once only
    {0x09BF90, 0x09BF90}, // an instruction, 3 on alike
    {0x09C22C, 0x09C22C}, // an instruction, 24 on alike
    {0x09C790, 0x09C790}, // an instruction, 24 on alike
    {0x09C7D0, 0x09C7D0}, // an instruction, 24 on alike
    {0x09C7F6, 0x09C7F6}, // an instruction, 24 on alike
    {0x09C81E, 0x09C81E}, // the same instructions at the same place, one naming a routine that moved // by hand
    {0x09C888, 0x09C888}, // an instruction, 4 on alike
    {0x09C91A, 0x09C91A}, // an instruction, 5 on alike
    {0x09C92C, 0x09C92C}, // an instruction, 24 on alike
    {0x09C9A4, 0x09C9A4}, // an instruction, 24 on alike
    {0x09CA84, 0x09CA84}, // a place the code names so (1/1)
    {0x0A84CC, 0x0A84CC}, // an instruction, 4 on alike
    {0x0A8FAE, 0x0A8FAE}, // an instruction, 11 on alike
    {0x0A8FDA, 0x0A8FDA}, // an instruction, 11 on alike
    {0x0A9006, 0x0A9006}, // an instruction, 11 on alike
    {0x0A9032, 0x0A9032}, // an instruction, 11 on alike
    {0x0AE076, 0x0AE19C}, // this one's own of the same values (0x126 further on) // by hand
    {0x0AE0A6, 0x0AE1CC}, // an instruction, 9 on alike
    {0x0AE0C4, 0x0AE1EA}, // an instruction, 4 on alike
    {0x0AE0D2, 0x0AE1F8}, // an instruction, 11 on alike
    {0x0AE0F6, 0x0AE21C}, // an instruction, 10 on alike
    {0x0AE160, 0x0AE286}, // the same instructions (0x126 further on) // by hand
    {0x0AE162, 0x0AE288}, // the same instructions (0x126 further on) // by hand
    {0x0AE198, 0x0AE2BE}, // the same instructions (0x126 further on) // by hand
    {0x0AE19A, 0x0AE2C0}, // the same instructions (0x126 further on) // by hand
    {0x0AE1BC, 0x0AE2E2}, // the same instructions (0x126 further on) // by hand
    {0x0AE1BE, 0x0AE2E4}, // the same instructions (0x126 further on) // by hand
    {0x0AE20C, 0x0AE332}, // the same instructions (0x126 further on) // by hand
    {0x0AE23C, 0x0AE362}, // the same instructions (0x126 further on) // by hand
    {0x0AE2A8, 0x0AE3CE}, // the same instructions (0x126 further on) // by hand
    {0x0AE2D2, 0x0AE3F8}, // the same instructions (0x126 further on) // by hand
    {0x0AE2E0, 0x0AE406}, // the same instructions (0x126 further on) // by hand
    {0x0AE33A, 0x0AE460}, // an instruction, 8 on alike
    {0x0AE34E, 0x0AE474}, // an instruction, 4 on alike
    {0x0AE99E, 0x0AEAC4}, // the same instructions (0x126 further on) // by hand
    {0x0AEC9C, 0x0AEDC2}, // the same instructions (0x126 further on) // by hand
    {0x10182A, 0x10182A}, // a place the code names so (2/2)
    {0x108C30, 0x108C30}, // a place the code names so (1/1)
    {0x109C10, 0x109C10}, // a place the code names so (1/1)
    {0x111384, 0x111384}, // a place the code names so (1/1)
    {0x1123FA, 0x1123FA}, // a place the code names so (1/1)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

} // namespace cps2recomp::punisher::family
