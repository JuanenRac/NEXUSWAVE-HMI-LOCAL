// NEXUSWAVE-HMI-LOCAL - the two touches that an order needs. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <string>

namespace nexuswave {

// Whether a signed in operator has left the screen alone long enough to be signed out; 0 minutes: never.
inline bool operator_idle_expired(std::uint32_t inactive_ms, int idle_minutes) {
    return idle_minutes > 0 && inactive_ms >= static_cast<std::uint32_t>(idle_minutes) * 60000u;
}

// The first touch arms one order (its kind and its target); a second touch on the same one confirms it. A second touch that comes too soon is a bounce of the glass
// and is ignored; one that comes too late, or that falls on another order, arms again and confirms nothing.
class PendingOrder {
public:
    static constexpr std::uint64_t kMinGapMs = 400;
    static constexpr std::uint64_t kWindowMs = 5000;

    bool touch(const std::string& key, std::uint64_t now_ms) {
        if (armed(key, now_ms)) {
            if (now_ms - at_ms_ < kMinGapMs) return false;
            clear();
            return true;
        }
        key_ = key;
        at_ms_ = now_ms;
        return false;
    }

    bool armed(const std::string& key, std::uint64_t now_ms) const {
        return !key_.empty() && key == key_ && now_ms >= at_ms_ && now_ms - at_ms_ <= kWindowMs;
    }

    // Whether anything is armed and still in time.
    bool waiting(std::uint64_t now_ms) const { return armed(key_, now_ms); }

    void clear() { key_.clear(); }

private:
    std::string key_;
    std::uint64_t at_ms_ = 0;
};

}  // namespace nexuswave
