// NEXUSWAVE-HMI-LOCAL - the emergency warnings and traffic messages of NEXUSWAVE-SERVER: its three switches and the warnings that are on. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// GET /api/v1/rds-alerts, readable as every other figure. Changing a switch and ending a warning are orders (operator_api.hpp). A warning is not started from the
// screen: it needs the RDS settings of the node, which the screen does not hold. Nothing here switches RF on, and nothing was checked against a receiver.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "json.hpp"
#include "operator_api.hpp"

namespace nexuswave {

constexpr std::size_t kMaxWarningsShown = 8;

struct Warning {
    std::string node_id;
    bool test = false;          // a test, not an alarm
    double start_ms = 0;        // time of the server
    double max_s = 0;           // how long it may last; 0: no limit
    bool answered = false;      // the node acknowledged the order that started it
    bool simulated = false;
};

struct Alerts {
    bool ok = false;
    bool tmc = false, ews = false;
    bool has_operator_start = false;   // a server from before this switch does not say it
    bool operator_start = false;
    std::vector<Warning> active;       // the newest first, as the server sends them
    std::size_t total = 0;
};

inline Alerts parse_alerts(std::string_view text) {
    std::vector<std::size_t> totals;
    const std::string cut = cut_lists(text, kMaxWarningsShown, &totals);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object()) return {};
    const json::Value* tmc = root.get("tmc");
    const json::Value* ews = root.get("ews");
    const json::Value* active = root.get("active");
    if (tmc == nullptr || !tmc->is_bool() || ews == nullptr || !ews->is_bool() || active == nullptr || !active->is_array() || totals.empty()) return {};
    Alerts out;
    out.tmc = tmc->boolean;
    out.ews = ews->boolean;
    if (const json::Value* starts = root.get("operator_start"); starts != nullptr && starts->is_bool()) {
        out.has_operator_start = true;
        out.operator_start = starts->boolean;
    }
    for (const json::Value& item : active->items) {
        Warning w;
        w.node_id = item.string_or("node_id", "");
        const std::string state = item.string_or("state", "");
        const json::Value* answered = item.get("answered");
        const json::Value* simulated = item.get("simulated");
        if (!valid_node_id(w.node_id) || (state != "test" && state != "alarm") || !detail::count_of(item, "start_ms", w.start_ms) ||
            !detail::count_of(item, "max_s", w.max_s) || answered == nullptr || !answered->is_bool() || simulated == nullptr || !simulated->is_bool()) {
            return {};
        }
        w.test = state == "test";
        w.answered = answered->boolean;
        w.simulated = simulated->boolean;
        out.active.push_back(std::move(w));
    }
    out.total = totals.front();
    out.ok = true;
    return out;
}

}  // namespace nexuswave
