// NEXUSWAVE-HMI-LOCAL - model of the chain status screen.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Pure model: the caller passes the time and the reports in, nothing is drawn
// and nothing is sent. The screen only shows the state; it never controls it.

#pragma once

#include <cstddef>
#include <cstdint>

#include "base/health.hpp"

namespace nexuswave {

constexpr std::size_t kMaxChainStages = 8;
// Default of the setting `stale_after_ms` in docs/chain_view.config.json.
constexpr std::uint32_t kDefaultStaleAfterMs = 5000;

struct ChainViewConfig {
    std::uint32_t stale_after_ms = kDefaultStaleAfterMs;
};

// What the screen shows for one stage or for the whole chain.
enum class StageView { kNoData, kOk, kDegraded, kFault };

inline const char* stage_view_name(StageView view) {
    switch (view) {
        case StageView::kNoData:
            return "no_data";
        case StageView::kOk:
            return "ok";
        case StageView::kDegraded:
            return "degraded";
        case StageView::kFault:
            return "fault";
    }
    return "unknown";
}

class ChainStatus {
public:
    ChainStatus(std::size_t stages, ChainViewConfig config)
        : stages_(stages > kMaxChainStages ? kMaxChainStages : stages), config_(config) {}

    std::size_t stages() const { return stages_; }

    // Returns false for a stage that does not exist.
    bool report(std::size_t stage, Health health, std::uint64_t now_ms) {
        if (stage >= stages_) return false;
        seen_[stage] = true;
        health_[stage] = health;
        at_ms_[stage] = now_ms;
        return true;
    }

    // A report older than stale_after_ms counts as no data: old news is not shown as current.
    StageView stage(std::size_t stage, std::uint64_t now_ms) const {
        if (stage >= stages_ || !seen_[stage]) return StageView::kNoData;
        if (now_ms > at_ms_[stage] && now_ms - at_ms_[stage] > config_.stale_after_ms) return StageView::kNoData;
        switch (health_[stage]) {
            case Health::kOk:
                return StageView::kOk;
            case Health::kDegraded:
                return StageView::kDegraded;
            case Health::kFault:
                return StageView::kFault;
        }
        return StageView::kNoData;
    }

    // Worst stage wins; a missing stage never hides a fault but stops the chain from showing ok.
    StageView overall(std::uint64_t now_ms) const {
        bool any_data = false;
        bool any_missing = false;
        bool any_degraded = false;
        for (std::size_t i = 0; i < stages_; ++i) {
            switch (stage(i, now_ms)) {
                case StageView::kFault:
                    return StageView::kFault;
                case StageView::kDegraded:
                    any_degraded = true;
                    any_data = true;
                    break;
                case StageView::kOk:
                    any_data = true;
                    break;
                case StageView::kNoData:
                    any_missing = true;
                    break;
            }
        }
        if (!any_data) return StageView::kNoData;
        return (any_degraded || any_missing) ? StageView::kDegraded : StageView::kOk;
    }

private:
    std::size_t stages_;
    ChainViewConfig config_;
    bool seen_[kMaxChainStages] = {};
    Health health_[kMaxChainStages] = {};
    std::uint64_t at_ms_[kMaxChainStages] = {};
};

}  // namespace nexuswave
