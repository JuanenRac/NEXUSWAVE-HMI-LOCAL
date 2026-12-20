// NEXUSWAVE-HMI-LOCAL - an operator action needs a second touch.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <cstdint>

namespace nexuswave {

// The first touch arms the action; a second touch within the window confirms it.
class ConfirmAction {
public:
    explicit ConfirmAction(std::uint32_t window_ms) : window_ms_(window_ms) {}

    bool touch(std::uint64_t now_ms) {
        const bool confirmed = armed_ && now_ms - armed_at_ <= window_ms_;
        armed_ = !confirmed;
        armed_at_ = now_ms;
        return confirmed;
    }

    bool armed() const { return armed_; }

private:
    std::uint32_t window_ms_;
    std::uint64_t armed_at_ = 0;
    bool armed_ = false;
};

}  // namespace nexuswave
