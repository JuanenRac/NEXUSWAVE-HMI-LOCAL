// NEXUSWAVE-HMI-LOCAL - the verdict on an image installed over the network that is still on trial: keep it, go on waiting, or go back to the previous one. An image that
// draws the screen but gets no address could only be rescued by cable, so it is not kept. The rule of the screens of A.R.M.O.R. of the same author. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>

namespace nexuswave::update_confirm {

constexpr std::uint32_t kMinRunS = 60;   // no image is kept before it has run this long

enum class Verdict { kNothing, kWait, kKeep, kGoBack };

struct Facts {
    bool pending = false;         // the boot loader says the running image is still on trial
    bool needs_address = false;   // a network is set up that should give the screen an address
    bool has_address = false;     // right now, from the cable or the radio
    std::uint32_t up_s = 0;       // seconds since the start
};

inline Verdict judge(const Facts& facts, std::uint32_t deadline_s) {
    if (!facts.pending) return Verdict::kNothing;
    if (facts.up_s < kMinRunS) return Verdict::kWait;
    if (facts.has_address || !facts.needs_address) return Verdict::kKeep;
    return facts.up_s >= deadline_s ? Verdict::kGoBack : Verdict::kWait;
}

}  // namespace nexuswave::update_confirm
