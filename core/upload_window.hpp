// NEXUSWAVE-HMI-LOCAL - the short window in which the screen takes a package sent to it. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// A person opens it on the glass; the screen shows a six-digit code that whoever sends the package has to give. It closes by itself, and after a few wrong codes.
// The code only says who may try: what is installed is decided by the signature (core/update_trust.hpp).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace nexuswave {

constexpr std::uint64_t kUploadWindowMs = 5u * 60u * 1000u;
constexpr int kUploadMaxFailures = 5;

class UploadWindow {
public:
    // `random` is a random number of the chip.
    void open(std::uint32_t random, std::uint64_t now_ms) {
        code_ = std::to_string(100000u + random % 900000u);
        opened_at_ = now_ms;
        failures_ = 0;
        open_ = true;
    }

    void close() {
        open_ = false;
        code_.clear();
    }

    bool is_open(std::uint64_t now_ms) const {
        return open_ && now_ms >= opened_at_ && now_ms - opened_at_ < kUploadWindowMs;
    }

    std::uint32_t seconds_left(std::uint64_t now_ms) const {
        return is_open(now_ms) ? static_cast<std::uint32_t>((kUploadWindowMs - (now_ms - opened_at_)) / 1000u) : 0;
    }

    const std::string& code() const { return code_; }

    // True only while open and with the right code; the fifth wrong one closes the window.
    bool accept(std::string_view code, std::uint64_t now_ms) {
        if (!is_open(now_ms)) return false;
        unsigned different = code.size() == code_.size() ? 0u : 1u;
        for (std::size_t i = 0; i < code_.size(); ++i) different |= static_cast<unsigned>(code_[i] ^ (i < code.size() ? code[i] : 0));
        if (different == 0) return true;
        if (++failures_ >= kUploadMaxFailures) close();
        return false;
    }

private:
    std::string code_;
    std::uint64_t opened_at_ = 0;
    int failures_ = 0;
    bool open_ = false;
};

}  // namespace nexuswave
