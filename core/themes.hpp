// NEXUSWAVE-HMI-LOCAL - the colour sets of the screen. The first one takes the white, silver and blue of the NEXUSWAVE banner and is the default.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>

#include "settings.hpp"

namespace nexuswave {

struct Theme {
    const char* name;      // a proper name: the same in every language
    std::uint32_t background;
    std::uint32_t card;
    std::uint32_t card_to;       // the bottom of the sheen of a card
    std::uint32_t border;        // the silver edge
    std::uint32_t header;
    std::uint32_t header_to;     // the right end of the bar on top
    std::uint32_t header_text;
    std::uint32_t menu;
    std::uint32_t menu_text;
    std::uint32_t text;
    std::uint32_t muted;
    std::uint32_t accent;
    std::uint32_t accent_text;
    std::uint32_t good;
    std::uint32_t warning;
    std::uint32_t bad;
};

inline constexpr Theme kThemes[kThemeCount] = {
    {"NEXUSWAVE", 0xE4EAF3, 0xFFFFFF, 0xEDF2FA, 0xB4C0D2, 0x0A2257, 0x1D4ED8, 0xFFFFFF, 0x0C1E46, 0xDDE6F6, 0x0F172A, 0x47566E, 0x1D4ED8, 0xFFFFFF, 0x15803D, 0xA34E06, 0xB91C1C},
    {"Deep blue", 0x050A15, 0x13213D, 0x0C1730, 0x3A5078, 0x0A1A3A, 0x1A4590, 0xF8FAFC, 0x081126, 0xC9D6EC, 0xF8FAFC, 0xA9B8D0, 0x4DA8FF, 0x041021, 0x4ADE80, 0xFBBF24, 0xF87171},
    {"Silver", 0xCBD3DF, 0xF8FAFC, 0xE2E8F1, 0x8793A5, 0x3B4759, 0x64748B, 0xFFFFFF, 0x333F52, 0xE8EDF5, 0x0F172A, 0x334155, 0x075E94, 0xFFFFFF, 0x166534, 0x8A3A0C, 0x991B1B},
    {"Graphite", 0x111418, 0x20262F, 0x191E25, 0x46505E, 0x0B0D10, 0x252C37, 0xEBEFF3, 0x0B0D10, 0xC3CBD6, 0xEBEFF3, 0x9AA4B1, 0x7DD3FC, 0x08131C, 0x86EFAC, 0xFCD34D, 0xFCA5A5},
    {"High contrast", 0x000000, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFD400, 0x000000, 0x00FF66, 0xFFD400, 0xFF5050},
};

// The theme of a stored number; a number out of range gives the default one.
inline const Theme& theme_of(int index) { return kThemes[index >= 0 && index < kThemeCount ? index : kDefaultTheme]; }

}  // namespace nexuswave
