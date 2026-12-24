// NEXUSWAVE-HMI-LOCAL - the last minute of a meter reading, for the graphs. Pure: the time is always given.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// One place per second. A second without a current reading stays empty (NaN): a graph never joins over a gap or invents a figure.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace nexuswave {

constexpr std::size_t kHistoryPoints = 60;
constexpr std::uint32_t kHistoryStepMs = 1000;

class Trace {
public:
    Trace() { values_.fill(NAN); }

    void push(double value) {
        for (std::size_t i = 1; i < kHistoryPoints; ++i) values_[i - 1] = values_[i];
        values_[kHistoryPoints - 1] = value;
    }

    // 0 is the oldest place.
    double at(std::size_t i) const { return i < kHistoryPoints ? values_[i] : NAN; }

    bool any() const {
        for (const double v : values_) {
            if (std::isfinite(v)) return true;
        }
        return false;
    }

private:
    std::array<double, kHistoryPoints> values_{};
};

// Says how many places the traces have to move since the last time: 0 while the second is not over.
class HistoryClock {
public:
    void clear() { started_ = false; }

    std::size_t steps(std::uint32_t now_ms) {
        if (!started_) {
            started_ = true;
            last_ = now_ms;
            return 1;
        }
        const std::uint32_t whole = (now_ms - last_) / kHistoryStepMs;
        last_ += whole * kHistoryStepMs;
        return whole < kHistoryPoints ? whole : kHistoryPoints;
    }

private:
    bool started_ = false;
    std::uint32_t last_ = 0;
};

}  // namespace nexuswave
