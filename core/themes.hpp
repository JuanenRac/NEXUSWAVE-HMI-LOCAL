// NEXUSWAVE-HMI-LOCAL - the colour sets of the screen. The first one, take the white, silver and blue of the NEXUSWAVE banner; the dark one is the default.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>

#include "settings.hpp"

namespace nexuswave {

struct Theme {
    const char* name;      // a proper name: the same in every language
    std::uint32_t background;
    std::uint32_t card;
    std::uint32_t border;
    std::uint32_t header;
    std::uint32_t header_text;
    std::uint32_t text;
    std::uint32_t muted;
    std::uint32_t accent;
    std::uint32_t accent_text;
    std::uint32_t good;
    std::uint32_t warning;
    std::uint32_t bad;
};

inline constexpr Theme kThemes[kThemeCount] = {
    {"NEXUSWAVE", 0xF5F7F9, 0xFFFFFF, 0xB2BAC2, 0x0A2A5E, 0xFFFFFF, 0x0F172A, 0x475569, 0x1D4ED8, 0xFFFFFF, 0x15803D, 0xB45309, 0xB91C1C},
    {"Deep blue", 0x060B16, 0x0F1A30, 0x33486B, 0x0A1428, 0xE2E8F0, 0xF8FAFC, 0xA3B1C6, 0x4DA8FF, 0x041021, 0x4ADE80, 0xFBBF24, 0xF87171},
    {"Silver", 0xE2E8F0, 0xF1F5F9, 0x8F98A3, 0x475569, 0xFFFFFF, 0x0F172A, 0x334155, 0x0369A1, 0xFFFFFF, 0x166534, 0x92400E, 0x991B1B},
    {"Graphite", 0x111418, 0x1C2128, 0x3A424E, 0x0B0D10, 0xEBEFF3, 0xEBEFF3, 0x9AA4B1, 0x7DD3FC, 0x08131C, 0x86EFAC, 0xFCD34D, 0xFCA5A5},
    {"High contrast", 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFD400, 0x000000, 0x00FF66, 0xFFD400, 0xFF5050},
};

// The theme of a stored number; a number out of range gives the default one.
inline const Theme& theme_of(int index) { return kThemes[index >= 0 && index < kThemeCount ? index : kDefaultTheme]; }

}  // namespace nexuswave
