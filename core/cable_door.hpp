// NEXUSWAVE-HMI-LOCAL - changing over the USB cable without an account: the protection chosen on the screen and its PIN. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <string_view>

namespace nexuswave::cable {

// None as shipped: whoever touches the screen on the cable changes things, with the confirmations of every change.
enum Lock { kLockNone, kLockPin, kLockAccount };
constexpr int kLockCount = 3;
constexpr int kTries = 5;                     // wrong PINs before the screen stops listening for a while
constexpr std::uint64_t kBlockedMs = 30000;

inline bool valid_pin(std::string_view pin) {
    if (pin.size() < 4 || pin.size() > 8) return false;
    for (const char c : pin) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

// Whether the PIN was given. It stays open until it is closed: by a touch, by the idle time or by a restart.
class Door {
public:
    bool try_pin(std::string_view typed, std::string_view stored, std::uint64_t now_ms) {
        refused_ = true;
        if (now_ms < blocked_until_) return false;
        if (!valid_pin(stored) || typed != stored) {
            if (++wrong_ >= kTries) {
                wrong_ = 0;
                blocked_until_ = now_ms + kBlockedMs;
            }
            return false;
        }
        refused_ = false;
        open_ = true;
        wrong_ = 0;
        return true;
    }
    void close() { open_ = refused_ = false; }
    bool open() const { return open_; }
    bool refused() const { return refused_; }

private:
    std::uint64_t blocked_until_ = 0;
    int wrong_ = 0;
    bool open_ = false, refused_ = false;
};

// Whether changes may be made with no account: only over the cable, and only while the computer offers it.
inline bool free(int lock, bool use_usb, bool offered, bool pin_given) {
    return use_usb && offered && (lock == kLockNone || (lock == kLockPin && pin_given));
}

}  // namespace nexuswave::cable
