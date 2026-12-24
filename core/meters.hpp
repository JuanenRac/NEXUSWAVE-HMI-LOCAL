// NEXUSWAVE-HMI-LOCAL - the level meters: what GET /api/v1/chain?detail=meters says, the scales, the movement of the bars and how often to ask. Pure: the time is always given.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// A figure that the server did not send is not there (NaN, or a part that is off): it is never guessed. Readings that stop coming stop being shown.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "server_api.hpp"

namespace nexuswave {

inline constexpr const char* kMetersPath = "/api/v1/chain?detail=meters";
// Readings of a node whose time has not changed for this long, or that have not arrived for this long, are not shown.
constexpr std::uint32_t kMeterStaleMs = 4000;

struct ChannelLevel {
    double peak = NAN, rms = NAN;   // dBFS
};

struct NodeMeters {
    std::string id;
    double updated_ms = 0;
    bool simulated = false;
    bool has_input = false, has_mpx = false;
    ChannelLevel left, right;
    bool silence = false;
    bool clipped = false;
    double deviation_khz = NAN, pilot_percent = NAN, rds_percent = NAN;
};

struct MeterFrame {
    bool ok = false;        // the answer was understood
    bool missing = false;   // the server has no such reading (404)
    std::vector<NodeMeters> nodes;   // at most kMaxShownNodes

    bool any() const {
        for (const NodeMeters& n : nodes) {
            if (n.has_input || n.has_mpx) return true;
        }
        return false;
    }
};

namespace detail {

inline bool level_of(const json::Value* v, ChannelLevel& out) {
    if (v == nullptr || !v->is_object()) return false;
    const json::Value* peak = v->get("peak_dbfs");
    const json::Value* rms = v->get("rms_dbfs");
    for (const json::Value* figure : {peak, rms}) {
        if (figure == nullptr || !figure->is_number() || figure->number < -120 || figure->number > 0) return false;
    }
    out = {peak->number, rms->number};
    return true;
}

inline bool count_of(const json::Value* v) { return v != nullptr && v->is_number() && v->number >= 0 && v->number == std::floor(v->number); }

// A figure of the composite may be left out; one that is there must be a number that is not negative.
inline bool optional_figure(const json::Value& of, const char* name, double& out) {
    const json::Value* v = of.get(name);
    if (v == nullptr) return true;
    if (!v->is_number() || v->number < 0) return false;
    out = v->number;
    return true;
}

inline bool meters_of(const json::Value& meters, NodeMeters& out) {
    if (!meters.is_object() || !count_of(meters.get("window_ms"))) return false;
    if (const json::Value* input = meters.get("input")) {
        const json::Value* silence = input->get("silence");
        const json::Value* clipped = input->get("clipped_samples");
        if (!level_of(input->get("left"), out.left) || !level_of(input->get("right"), out.right)) return false;
        if (silence == nullptr || !silence->is_bool() || !count_of(clipped)) return false;
        out.has_input = true;
        out.silence = silence->boolean;
        out.clipped = clipped->number > 0;
    }
    if (const json::Value* mpx = meters.get("mpx")) {
        if (!mpx->is_object()) return false;
        if (!optional_figure(*mpx, "deviation_khz", out.deviation_khz) || !optional_figure(*mpx, "pilot_percent", out.pilot_percent) ||
            !optional_figure(*mpx, "rds_percent", out.rds_percent)) {
            return false;
        }
        if (const json::Value* clipped = mpx->get("clipped_samples")) {
            if (!count_of(clipped)) return false;
            out.clipped = out.clipped || clipped->number > 0;
        }
        out.has_mpx = true;
    }
    return true;
}

}  // namespace detail

inline MeterFrame parse_meters(std::string_view text) {
    MeterFrame frame;
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return frame;
    const json::Value* nodes = root.get("nodes");
    if (nodes == nullptr || !nodes->is_array()) return frame;
    for (const json::Value& item : nodes->items) {
        NodeMeters node;
        const json::Value* id = item.get("node_id");
        const json::Value* updated = item.get("updated_ms");
        if (id == nullptr || !id->is_string() || id->text.empty() || id->text.size() > 63 || updated == nullptr || !updated->is_number()) return MeterFrame{};
        node.id = id->text;
        node.updated_ms = updated->number;
        node.simulated = item.bool_or("simulated", false);
        if (const json::Value* meters = item.get("meters")) {
            if (!detail::meters_of(*meters, node)) return MeterFrame{};
        }
        if (frame.nodes.size() < kMaxShownNodes) frame.nodes.push_back(std::move(node));
    }
    frame.ok = true;
    return frame;
}

// The readings that arrived last, and since when each node says the same moment.
class MeterFeed {
public:
    void clear() {
        frame_ = MeterFrame{};
        seen_.clear();
    }

    void take(const MeterFrame& frame, std::uint32_t now_ms) {
        if (!frame.ok) return;   // a failed request says nothing: what there is grows old on its own
        std::vector<Seen> next;
        for (const NodeMeters& node : frame.nodes) {
            Seen seen{node.id, node.updated_ms, now_ms};
            for (const Seen& old : seen_) {
                if (old.id == node.id && old.updated_ms == node.updated_ms) seen.changed_ms = old.changed_ms;
            }
            next.push_back(std::move(seen));
        }
        seen_ = std::move(next);
        frame_ = frame;
        arrived_ms_ = now_ms;
    }

    // The readings of a node while they are current, else nullptr.
    const NodeMeters* current(std::string_view id, std::uint32_t now_ms) const {
        if (!frame_.ok || now_ms - arrived_ms_ > kMeterStaleMs) return nullptr;
        for (std::size_t i = 0; i < frame_.nodes.size(); ++i) {
            const NodeMeters& node = frame_.nodes[i];
            if (node.id != id) continue;
            if (now_ms - seen_[i].changed_ms > kMeterStaleMs || (!node.has_input && !node.has_mpx)) return nullptr;
            return &node;
        }
        return nullptr;
    }

private:
    struct Seen {
        std::string id;
        double updated_ms;
        std::uint32_t changed_ms;
    };
    MeterFrame frame_;
    std::vector<Seen> seen_;
    std::uint32_t arrived_ms_ = 0;
};

// How long to wait before the next question. The server allows 300 requests a minute to one address, shared with the other readings.
inline std::uint32_t meter_wait_ms(int status, bool has_meters, const Settings& s) {
    if (status == 404) return 30000;   // a server without meters: asked again now and then, in case it is updated
    if (status == 429) return 10000;
    if (status != 200 || !has_meters) return 2000;
    const std::uint32_t wanted = static_cast<std::uint32_t>(s.meter_refresh_ms);
    return s.poll_seconds < 2 ? std::max<std::uint32_t>(wanted, 1000u) : wanted;
}

// ---- scales and movement, as the meters of NEXUSWAVE-STUDIO ----
enum class Zone { kOk, kWarn, kOver };
enum class Channel { kLeft, kRight, kDeviation, kPilot, kRds };

struct ZoneFrom {
    double from;
    Zone zone;
};

struct Scale {
    double min, max;
    ZoneFrom zones[4];   // from the bottom up; `count` of them
    int count;
    bool target;         // a value with a right range and not a level: the whole bar takes the colour of its zone
    int decimals;
    const char* unit;
};

// Audio: green up to -18 dBFS, amber up to -6, red above.
inline constexpr Scale kDbfsScale{-60, 0, {{-60, Zone::kOk}, {-18, Zone::kWarn}, {-6, Zone::kOver}}, 3, false, 1, "dBFS"};
// Peak deviation: 75 kHz is the limit of the broadcast.
inline constexpr Scale kDeviationScale{0, 100, {{0, Zone::kOk}, {70, Zone::kWarn}, {75, Zone::kOver}}, 3, false, 1, "kHz"};
// Pilot in percent of 75 kHz: 8 to 10 is right.
inline constexpr Scale kPilotScale{0, 12, {{0, Zone::kWarn}, {8, Zone::kOk}, {10, Zone::kWarn}, {11, Zone::kOver}}, 4, true, 1, "%"};
// RDS in percent of 75 kHz: 1.3 to 8 is right.
inline constexpr Scale kRdsScale{0, 10, {{0, Zone::kWarn}, {1.3, Zone::kOk}, {8, Zone::kWarn}}, 3, true, 1, "%"};

inline const Scale& scale_of(Channel channel) {
    switch (channel) {
        case Channel::kDeviation: return kDeviationScale;
        case Channel::kPilot: return kPilotScale;
        case Channel::kRds: return kRdsScale;
        case Channel::kLeft:
        case Channel::kRight: break;
    }
    return kDbfsScale;
}

// What a bar shows: `value` is the solid part, `peak` the faint one above it, held, and the figure written. NaN: not there.
struct Reading {
    double value = NAN, peak = NAN;
};

inline Reading reading_of(const NodeMeters* node, Channel channel) {
    if (node == nullptr) return {};
    switch (channel) {
        case Channel::kLeft: return node->has_input ? Reading{node->left.rms, node->left.peak} : Reading{};
        case Channel::kRight: return node->has_input ? Reading{node->right.rms, node->right.peak} : Reading{};
        case Channel::kDeviation: return {node->deviation_khz, node->deviation_khz};
        case Channel::kPilot: return {node->pilot_percent, node->pilot_percent};
        case Channel::kRds: return {node->rds_percent, node->rds_percent};
    }
    return {};
}

// Where a value falls on the scale, 0 at the bottom and 1 at the top; nothing is 0.
inline double position(const Scale& scale, double value) {
    if (!std::isfinite(value)) return 0;
    return std::min(1.0, std::max(0.0, (value - scale.min) / (scale.max - scale.min)));
}

inline Zone zone_of(const Scale& scale, double value) {
    Zone zone = scale.zones[0].zone;
    for (int i = 0; i < scale.count; ++i) {
        if (value >= scale.zones[i].from) zone = scale.zones[i].zone;
    }
    return zone;
}

constexpr std::uint32_t kHoldMs = 1500;
constexpr double kFallPerSecond = 0.35;   // in heights of the scale
constexpr double kAttackMs = 40;

struct Needle {
    double shown = 0, held = 0;
    std::uint32_t held_at = 0;
};

// The bar a moment later: it rises almost at once, falls slowly, and its highest point stays for a while.
inline double fall_or_rise(double shown, double target, std::uint32_t elapsed_ms) {
    if (target >= shown) return shown + (target - shown) * std::min(1.0, elapsed_ms / kAttackMs);
    return std::max(target, shown - kFallPerSecond * elapsed_ms / 1000.0);
}

inline void hold(Needle& needle, double target, std::uint32_t now_ms, std::uint32_t elapsed_ms) {
    if (target >= needle.held) {
        needle.held = target;
        needle.held_at = now_ms;
    } else if (now_ms - needle.held_at > kHoldMs) {
        needle.held = std::max(target, needle.held - kFallPerSecond * elapsed_ms / 1000.0);
    }
}

}  // namespace nexuswave
