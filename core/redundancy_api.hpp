// NEXUSWAVE-HMI-LOCAL - the main and backup chains of NEXUSWAVE-SERVER (GET /api/v1/redundancy), read only. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The screen only shows them: choosing a leg by hand stays in Studio.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "json.hpp"
#include "operator_api.hpp"

namespace nexuswave {

constexpr std::size_t kMaxRedundancyShown = 4;
constexpr std::size_t kMaxReasonsShown = 4;

struct RedundancyLeg {
    bool backup = false;
    std::string health;                 // ok, degraded, failed or unknown
    bool usable = false;
    std::vector<std::string> reasons;   // codes of the catalogue
};

struct RedundancyChain {
    std::string id;
    bool on_backup = false;
    bool manual = false;
    std::vector<std::string> locks;
    std::vector<RedundancyLeg> legs;
};

struct Redundancy {
    bool ok = false;
    bool simulated = false;
    std::vector<RedundancyChain> chains;
    std::size_t total = 0;
};

namespace detail {
// The codes of a list, the first `keep` of them; false when one is not a code.
inline bool codes_of(const json::Value* list, std::size_t keep, std::vector<std::string>& out) {
    if (list == nullptr || !list->is_array()) return false;
    for (const json::Value& item : list->items) {
        if (!item.is_string() || !valid_alarm_code(item.text)) return false;
        if (out.size() < keep) out.push_back(item.text);
    }
    return true;
}
}  // namespace detail

inline Redundancy parse_redundancy(std::string_view text) {
    std::vector<std::size_t> totals;
    const std::string cut = cut_lists(text, kMaxRedundancyShown, &totals);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object() || totals.empty()) return {};
    const json::Value* chains = root.get("chains");
    const json::Value* simulated = root.get("simulated");
    if (chains == nullptr || !chains->is_array() || simulated == nullptr || !simulated->is_bool()) return {};
    Redundancy out;
    out.simulated = simulated->boolean;
    for (const json::Value& item : chains->items) {
        RedundancyChain chain;
        chain.id = item.string_or("chain_id", "");
        const std::string active = item.string_or("active", ""), mode = item.string_or("mode", "");
        const json::Value* legs = item.get("legs");
        if (!valid_node_id(chain.id) || (active != "main" && active != "backup") || (mode != "automatic" && mode != "manual") ||
            !detail::codes_of(item.get("locks"), 2, chain.locks) || legs == nullptr || !legs->is_array() || legs->items.size() > 2) {
            return {};
        }
        chain.on_backup = active == "backup";
        chain.manual = mode == "manual";
        for (const json::Value& entry : legs->items) {
            RedundancyLeg leg;
            const std::string name = entry.string_or("leg", "");
            leg.health = entry.string_or("health", "");
            const json::Value* usable = entry.get("usable");
            if ((name != "main" && name != "backup") || (leg.health != "ok" && leg.health != "degraded" && leg.health != "failed" && leg.health != "unknown") ||
                usable == nullptr || !usable->is_bool() || !detail::codes_of(entry.get("reasons"), kMaxReasonsShown, leg.reasons)) {
                return {};
            }
            leg.backup = name == "backup";
            leg.usable = usable->boolean;
            chain.legs.push_back(std::move(leg));
        }
        out.chains.push_back(std::move(chain));
    }
    out.total = totals.front();
    out.ok = true;
    return out;
}

}  // namespace nexuswave
