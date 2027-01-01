// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2027 Kyle2077. Part of cps2recomp.
// Windows menu glyphs. Read installed fonts only, never a font from the ROM folder.
// Included by smooth_text.cpp after stb_truetype.
#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#include <filesystem>
#include <fstream>


namespace port {
namespace {
struct MenuFace {
    std::vector<unsigned char> data;
    stbtt_fontinfo info{};
    explicit MenuFace(const wchar_t *name) {
        wchar_t path[MAX_PATH];
        const auto n = GetWindowsDirectoryW(path, MAX_PATH);
        if (!n || n >= MAX_PATH) return;
        std::ifstream file(std::filesystem::path(path) / L"Fonts" / name, std::ios::binary | std::ios::ate);
        if (!file || file.tellg() < 16) return;
        data.resize(static_cast<size_t>(file.tellg()));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char *>(data.data()), data.size()) ||
            !stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0))) data.clear();
    }
    bool Has(uint32_t ch) const { return !data.empty() && stbtt_FindGlyphIndex(&info, ch); }
};

const uint8_t *SquareGlyph(uint32_t ch, int side) {
    if (side < 1 || side > 512) return nullptr;
    const bool jp = menuJapanese || (ch >= 0x3040 && ch <= 0x30ff);
    using Key = std::pair<uint32_t, int>;
    static thread_local std::map<Key, std::vector<uint8_t>> cache;
    const Key key{ch, jp ? -side : side};
    if (auto i = cache.find(key); i != cache.end()) return i->second.data();
    const auto faceFor = [](bool ja) -> const MenuFace & {
        if (ja) { static MenuFace gothic(L"YuGothM.ttc"); return gothic; }
        static MenuFace yahei(L"msyh.ttc");
        return yahei;
    };
    const MenuFace *face = &faceFor(jp);
    if (!face->Has(ch)) face = &faceFor(!jp);
    if (!face->Has(ch)) {
        static MenuFace fallback(L"msgothic.ttc");
        if (!fallback.Has(ch)) return nullptr;
        face = &fallback;
    }
    if (cache.size() > 4096) cache.clear();
    auto &mask = cache[key];
    mask.resize(side * side);
    const auto *font = &face->info;
    const float scale = stbtt_ScaleForMappingEmToPixels(font, static_cast<float>(side));
    int x0, y0, x1, y1;
    stbtt_GetCodepointBitmapBox(font, ch, scale, scale, &x0, &y0, &x1, &y1);
    const int w = x1 - x0, h = y1 - y0;
    if (w <= 0 || h <= 0) return mask.data();
    std::vector<uint8_t> bitmap(w * h);
    stbtt_MakeCodepointBitmap(font, bitmap.data(), w, h, w, scale, scale, ch);
    // Align ideographs on a common baseline. Punctuation keeps its own bearings.
    int top, bottom;
    stbtt_GetCodepointBitmapBox(font, 0x65E5, scale, scale, nullptr, &top, nullptr, &bottom);
    const int dy = (side - top - bottom) / 2 + y0;
    for (int y = 0; y < h; ++y) {
        if (dy + y < 0 || dy + y >= side) continue;
        for (int x = 0; x < w; ++x) {
            if (x0 + x < 0 || x0 + x >= side) continue;
            const int opacity = bitmap[y * w + x];
            mask[(dy + y) * side + x0 + x] = static_cast<uint8_t>(std::min(255, opacity * 5 / 4));
        }
    }
    return mask.data();
}
} // namespace
} // namespace port
#endif
