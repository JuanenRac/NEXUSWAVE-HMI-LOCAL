// NEXUSWAVE-HMI-LOCAL - what the screen reads of NEXUSWAVE-SERVER. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The screen only reads: GET /api/v1/info and GET /api/v1/chain (bearer read token when the server has one). It sends no message and no command, so nothing it does
// can switch anything on. An answer that does not follow the contract (ChainNode) is refused; a field is never guessed.
#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "chain_status.hpp"
#include "json.hpp"
#include "settings.hpp"

namespace nexuswave {

constexpr std::size_t kMaxShownNodes = kMaxChainStages;

struct Node {
    std::string id, rds_pi, rds_ps;
    double level_dbfs = 0;
    double clock_drift_ppm = 0;
    double received = 0, lost = 0, reordered = 0;
    bool limiter_enabled = false, limiter_active = false;
};

struct Chain {
    bool ok = false;
    bool simulated = false;
    std::vector<Node> nodes;   // at most kMaxShownNodes
    std::size_t total = 0;     // how many the server listed
};

// "http://host:port" + path, or "" without a valid server.
// Over the cable the computer knows where the server is: the address is only a mark for the one that sends it.
inline constexpr std::string_view kUsbScheme = "usb://";

inline std::string server_url(const Settings& s, std::string_view path) {
    if (s.use_usb) return std::string(kUsbScheme) + std::string(path);
    if (!valid_host(s.server_host) || s.server_port < 1 || s.server_port > 65535) return "";
    return "http://" + s.server_host + ":" + std::to_string(s.server_port) + std::string(path);
}

// The value of the Authorization header, "" without a token.
// Over the cable the screen sends no token of its own: the computer adds the one of the server.
inline std::string authorization(const Settings& s) { return s.use_usb || s.read_token.empty() ? "" : "Bearer " + s.read_token; }

inline bool parse_node(const json::Value& v, Node& out) {
    const json::Value* rtp = v.get("rtp");
    const json::Value* limiter = v.get("peak_limiter");
    const json::Value* rds = v.get("rds");
    const json::Value* id = v.get("node_id");
    const json::Value* level = v.get("level_dbfs");
    const json::Value* drift = v.get("clock_drift_ppm");
    if (id == nullptr || !id->is_string() || id->text.empty() || id->text.size() > 63) return false;
    if (level == nullptr || !level->is_number() || level->number > 0 || drift == nullptr || !drift->is_number()) return false;
    if (rtp == nullptr || !rtp->is_object() || limiter == nullptr || !limiter->is_object() || rds == nullptr || !rds->is_object()) return false;
    const json::Value* received = rtp->get("received");
    const json::Value* lost = rtp->get("lost");
    const json::Value* reordered = rtp->get("reordered");
    for (const json::Value* count : {received, lost, reordered}) {
        if (count == nullptr || !count->is_number() || count->number < 0 || count->number != std::floor(count->number)) return false;
    }
    const json::Value* enabled = limiter->get("enabled");
    const json::Value* active = limiter->get("active");
    if (enabled == nullptr || !enabled->is_bool() || active == nullptr || !active->is_bool()) return false;
    const json::Value* pi = rds->get("pi");
    const json::Value* ps = rds->get("ps");
    if (pi == nullptr || !pi->is_string() || pi->text.size() != 4 || ps == nullptr || !ps->is_string() || ps->text.size() > 32) return false;
    out = {id->text, pi->text, ps->text, level->number, drift->number, received->number, lost->number, reordered->number, enabled->boolean, active->boolean};
    return true;
}

inline Chain parse_chain(std::string_view text) {
    Chain chain;
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return chain;
    const json::Value* simulated = root.get("simulated");
    const json::Value* nodes = root.get("nodes");
    if (simulated == nullptr || !simulated->is_bool() || nodes == nullptr || !nodes->is_array()) return chain;
    for (const json::Value& item : nodes->items) {
        Node node;
        if (!item.is_object() || !parse_node(item, node)) return Chain{};
        if (chain.nodes.size() < kMaxShownNodes) chain.nodes.push_back(std::move(node));
    }
    chain.total = nodes->items.size();
    chain.simulated = simulated->boolean;
    chain.ok = true;
    return chain;
}

// The version of GET /api/v1/info, "" when the answer is not one.
inline std::string parse_server_version(std::string_view text) {
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return "";
    const std::string version = root.string_or("version", "");
    return version.size() <= 24 ? version : "";
}

// How a node is shown: degraded when it lost packets since the reading before; the server gives no fault of its own.
inline Health node_health(const Node& now, const Chain& before) {
    for (const Node& old : before.nodes) {
        if (old.id == now.id) return now.lost > old.lost ? Health::kDegraded : Health::kOk;
    }
    return Health::kOk;
}

}  // namespace nexuswave
