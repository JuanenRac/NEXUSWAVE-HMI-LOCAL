// NEXUSWAVE-HMI-LOCAL - the nodes, alarms, orders, accounts and system figures of NEXUSWAVE-SERVER. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Reading needs at most the read token. An order (acknowledge an alarm, identify or restart a node, start or stop a transmission) needs a signed in account and leaves
// only through `order_path` and `order_body`: the one body that switches RF on is the one of `kStartRf`, and only it says `confirm`.
#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "json.hpp"

namespace nexuswave {

constexpr std::size_t kMaxListedNodes = 64;
constexpr std::size_t kMaxActiveShown = 32;
constexpr std::size_t kMaxHistoryShown = 30;
constexpr std::size_t kMaxOrdersShown = 8;
constexpr std::size_t kMaxListBytes = 512 * 1024;   // the longest answer read from the server, before it is cut down

// The same answer with at most `keep` items in every array that is a member of the root object, so that a long history still fits the bounded reader. `totals`
// receives how many items each of those arrays had, in order. A text that is not well formed stays not well formed.
inline std::string cut_lists(std::string_view text, std::size_t keep, std::vector<std::size_t>* totals = nullptr) {
    std::string out;
    int depth = 0;
    bool in_string = false, escaped = false, listing = false, seen_item = false, root_is_object = false;
    std::size_t items = 0;
    for (const char c : text) {
        bool drop = listing && items >= keep;
        if (in_string) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') in_string = false;
        } else {
            if (listing && depth == 2 && c != ' ' && c != '\t' && c != '\n' && c != '\r' && c != ']' && c != ',') seen_item = true;
            if (c == '"') {
                in_string = true;
            } else if (c == '{' || c == '[') {
                if (depth == 0) root_is_object = c == '{';
                if (depth == 1 && c == '[' && root_is_object) {
                    listing = true;
                    seen_item = false;
                    items = 0;
                    drop = false;
                }
                ++depth;
            } else if (c == '}' || c == ']') {
                --depth;
                if (listing && depth == 1) {
                    if (totals != nullptr) totals->push_back(seen_item ? items + 1 : 0);
                    listing = false;
                    drop = false;
                }
            } else if (c == ',' && listing && depth == 2) {
                ++items;
                drop = items >= keep;
            }
        }
        if (!drop) out += c;
    }
    return out;
}

inline bool valid_node_id(std::string_view id) {
    if (id.empty() || id.size() > 63 || id.front() == '-') return false;
    for (const char c : id) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    }
    return true;
}

inline bool valid_alarm_code(std::string_view code) {
    if (code.empty() || code.size() > 64) return false;
    for (const char c : code) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

namespace detail {
inline bool count_of(const json::Value& v, const char* name, double& out) {
    const json::Value* m = v.get(name);
    if (m == nullptr || !m->is_number() || !(m->number >= 0)) return false;
    out = m->number;
    return true;
}
}  // namespace detail

// ---- nodes ----
struct ListedNode {
    std::string id;
    bool online = false;
    double last_seen_ms = 0;
};

struct NodeList {
    bool ok = false;
    std::vector<ListedNode> nodes;
    std::size_t total = 0;
};

inline NodeList parse_nodes(std::string_view text) {
    std::vector<std::size_t> totals;
    const std::string cut = cut_lists(text, kMaxListedNodes, &totals);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object()) return {};
    const json::Value* nodes = root.get("nodes");
    if (nodes == nullptr || !nodes->is_array() || totals.empty()) return {};
    NodeList out;
    for (const json::Value& item : nodes->items) {
        const json::Value* online = item.get("online");
        ListedNode n;
        n.id = item.string_or("node_id", "");
        if (!valid_node_id(n.id) || online == nullptr || !online->is_bool() || !detail::count_of(item, "last_seen_ms", n.last_seen_ms)) return {};
        n.online = online->boolean;
        out.nodes.push_back(std::move(n));
    }
    out.total = totals.front();
    out.ok = true;
    return out;
}

// ---- network paths ----
// GET /api/v1/network: the readings of the nodes that take their audio from the network. A figure that is not there does not apply: it is never read as zero.
constexpr std::size_t kMaxNetworkShown = 8;

struct NetworkNode {
    std::string id;
    bool simulated = false, path_down = false;
    // below zero: the node does not report it
    int path_a = -1, path_b = -1;
    double missed_a = -1, missed_b = -1, gap_ms = -1;
    bool has_sync = false;
    double sync_us = 0;
};

struct Network {
    bool ok = false;
    std::vector<NetworkNode> nodes;
};

inline Network parse_network(std::string_view text) {
    const std::string cut = cut_lists(text, kMaxNetworkShown);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object()) return {};
    const json::Value* nodes = root.get("nodes");
    if (nodes == nullptr || !nodes->is_array()) return {};
    Network out;
    for (const json::Value& item : nodes->items) {
        const json::Value* metrics = item.get("metrics");
        const json::Value* down = item.get("path_down");
        const json::Value* simulated = item.get("simulated");
        NetworkNode n;
        n.id = item.string_or("node_id", "");
        if (!valid_node_id(n.id) || metrics == nullptr || !metrics->is_object() || down == nullptr || !down->is_bool() || simulated == nullptr || !simulated->is_bool()) return {};
        n.path_down = down->boolean;
        n.simulated = simulated->boolean;
        const auto figure = [&](const char* name, double& value) {
            const json::Value* m = metrics->get(name);
            if (m == nullptr || !m->is_number()) return false;
            value = m->number;
            return true;
        };
        double v = 0;
        if (figure("path_a_up", v)) n.path_a = v != 0 ? 1 : 0;
        if (figure("path_b_up", v)) n.path_b = v != 0 ? 1 : 0;
        if (figure("path_a_missed", v) && v >= 0) n.missed_a = v;
        if (figure("path_b_missed", v) && v >= 0) n.missed_b = v;
        if (figure("path_differential_ms", v) && v >= 0) n.gap_ms = v;
        n.has_sync = figure("sync_error_us", n.sync_us);
        out.nodes.push_back(std::move(n));
    }
    out.ok = true;
    return out;
}

// ---- alarms ----
enum class Severity { kInfo, kWarning, kCritical };
enum class Change { kRaised, kAcknowledged, kCleared };

struct Alarm {
    std::string node_id, code, message;
    Severity severity = Severity::kInfo;
    bool acknowledged = false;
};

struct PastAlarm {
    std::string node_id, code;
    Severity severity = Severity::kInfo;
    Change change = Change::kRaised;
    double at_ms = 0;
};

struct Alarms {
    bool ok = false;
    std::vector<Alarm> active;        // the worst first, as the server orders them
    std::vector<PastAlarm> history;   // the newest first
    std::size_t active_total = 0, history_total = 0;
};

inline bool parse_severity(std::string_view word, Severity& out) {
    if (word == "info") out = Severity::kInfo;
    else if (word == "warning") out = Severity::kWarning;
    else if (word == "critical") out = Severity::kCritical;
    else return false;
    return true;
}

inline Alarms parse_alarms(std::string_view text) {
    std::vector<std::size_t> totals;
    const std::string cut = cut_lists(text, kMaxActiveShown, &totals);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object() || root.names.size() != 2 || totals.size() != 2) return {};
    const json::Value* active = root.get("active");
    const json::Value* history = root.get("history");
    if (active == nullptr || !active->is_array() || history == nullptr || !history->is_array()) return {};
    Alarms out;
    for (const json::Value& item : active->items) {
        Alarm a;
        a.node_id = item.string_or("node_id", "");
        a.code = item.string_or("code", "");
        a.message = item.string_or("message", "");
        const json::Value* acked = item.get("acknowledged");
        if (!valid_node_id(a.node_id) || !valid_alarm_code(a.code) || !parse_severity(item.string_or("severity", ""), a.severity) || acked == nullptr ||
            !acked->is_bool() || a.message.size() > 1024) {
            return {};
        }
        a.acknowledged = acked->boolean;
        out.active.push_back(std::move(a));
    }
    for (const json::Value& item : history->items) {
        if (out.history.size() >= kMaxHistoryShown) break;
        PastAlarm p;
        p.node_id = item.string_or("node_id", "");
        p.code = item.string_or("code", "");
        const std::string kind = item.string_or("kind", "");
        if (kind == "raised") p.change = Change::kRaised;
        else if (kind == "acknowledged") p.change = Change::kAcknowledged;
        else if (kind == "cleared") p.change = Change::kCleared;
        else return {};
        if (!valid_node_id(p.node_id) || !valid_alarm_code(p.code) || !parse_severity(item.string_or("severity", ""), p.severity) ||
            !detail::count_of(item, "at_ms", p.at_ms)) {
            return {};
        }
        out.history.push_back(std::move(p));
    }
    // the root holds `active` and `history` in the order the server wrote them
    const bool active_first = root.names.front() == "active";
    out.active_total = totals[active_first ? 0 : 1];
    out.history_total = totals[active_first ? 1 : 0];
    out.ok = true;
    return out;
}

// ---- orders ----
enum class OrderKind { kAcknowledge, kIdentify, kRestartNode, kStartRf, kStopRf, kEndWarning, kSwitchEws, kSwitchTmc, kSwitchOperatorStart, kFrequency };

struct Order {
    OrderKind kind = OrderKind::kIdentify;
    std::string node_id, code;   // `code`: the alarm of kAcknowledge, or "on" / "off" for a switch of the server, which has no node
};

inline bool is_switch(OrderKind kind) { return kind == OrderKind::kSwitchEws || kind == OrderKind::kSwitchTmc || kind == OrderKind::kSwitchOperatorStart; }

// The switches of the server are changed with PUT; every other order with POST.
inline bool order_uses_put(OrderKind kind) { return is_switch(kind); }

inline std::string frequency_code(std::string_view typed);

inline bool valid_order(const Order& o) {
    if (o.kind == OrderKind::kFrequency) return valid_node_id(o.node_id) && !o.code.empty() && frequency_code(o.code) == o.code;
    if (is_switch(o.kind)) return o.node_id.empty() && (o.code == "on" || o.code == "off");
    return valid_node_id(o.node_id) && (o.kind != OrderKind::kAcknowledge || valid_alarm_code(o.code));
}

// A frequency as it is sent: 87.50 to 108.00 MHz with two decimals; "" when what was typed is not one. A comma is taken as the point.
inline std::string frequency_code(std::string_view typed) {
    int hundredths = 0, decimals = -1;
    if (typed.empty() || typed.size() > 6) return "";
    for (const char c : typed) {
        if ((c == '.' || c == ',') && decimals < 0) {
            decimals = 0;
        } else if (c >= '0' && c <= '9' && decimals < 2) {
            hundredths = hundredths * 10 + (c - '0');
            if (decimals >= 0) ++decimals;
        } else {
            return "";
        }
    }
    for (int i = decimals < 0 ? 0 : decimals; i < 2; ++i) hundredths *= 10;
    if (hundredths < 8750 || hundredths > 10800) return "";
    const int cents = hundredths % 100;
    return std::to_string(hundredths / 100) + (cents < 10 ? ".0" : ".") + std::to_string(cents);
}

// What two touches must agree on.
inline std::string order_key(const Order& o) { return std::to_string(static_cast<int>(o.kind)) + " " + o.node_id + " " + o.code; }

inline const char* command_name(OrderKind kind) {
    switch (kind) {
        case OrderKind::kIdentify: return "identify";
        case OrderKind::kRestartNode: return "restart";
        case OrderKind::kStartRf: return "transmitter.start";
        case OrderKind::kStopRf: return "transmitter.stop";
        case OrderKind::kAcknowledge:
        case OrderKind::kEndWarning:
        case OrderKind::kSwitchEws:
        case OrderKind::kSwitchTmc:
        case OrderKind::kSwitchOperatorStart:
        case OrderKind::kFrequency: break;
    }
    return "";
}

// "" for an order that is not valid.
inline std::string order_path(const Order& o) {
    if (!valid_order(o)) return "";
    if (o.kind == OrderKind::kAcknowledge) return "/api/v1/alarms/acknowledge";
    if (is_switch(o.kind)) return "/api/v1/rds-alerts";
    if (o.kind == OrderKind::kEndWarning) return "/api/v1/nodes/" + o.node_id + "/rds-warning/end";
    if (o.kind == OrderKind::kFrequency) return "/api/v1/nodes/" + o.node_id + "/frequency";
    return "/api/v1/nodes/" + o.node_id + "/commands";
}

inline std::string order_body(const Order& o) {
    if (!valid_order(o)) return "";
    // the code was checked: digits and one point
    if (o.kind == OrderKind::kFrequency) return "{\"frequency_mhz\":" + o.code + ",\"confirm\":true}";
    json::Writer w;
    w.begin_object();
    if (o.kind == OrderKind::kAcknowledge) {
        w.field("node_id", o.node_id).field("code", o.code);
    } else if (is_switch(o.kind)) {
        w.field(o.kind == OrderKind::kSwitchEws ? "ews" : o.kind == OrderKind::kSwitchTmc ? "tmc" : "operator_start", o.code == "on");
    } else if (o.kind != OrderKind::kEndWarning) {
        w.field("name", command_name(o.kind));
        if (o.kind == OrderKind::kStartRf) w.field("confirm", true);
    }
    w.end_object();
    return w.str();
}

struct SentOrder {
    std::string node_id, name, status;   // the words of the server
};

struct Orders {
    bool ok = false;
    std::vector<SentOrder> list;   // the newest first
};

inline Orders parse_orders(std::string_view text) {
    const std::string cut = cut_lists(text, kMaxOrdersShown);
    json::Value root;
    if (!json::parse(cut, root) || !root.is_object()) return {};
    const json::Value* commands = root.get("commands");
    if (commands == nullptr || !commands->is_array()) return {};
    Orders out;
    for (const json::Value& item : commands->items) {
        SentOrder s{item.string_or("node_id", ""), item.string_or("name", ""), item.string_or("status", "")};
        if (!valid_node_id(s.node_id) || s.name.empty() || s.name.size() > 24 || s.status.empty() || s.status.size() > 24) return {};
        out.list.push_back(std::move(s));
    }
    out.ok = true;
    return out;
}

// ---- the account ----
inline std::string login_body(std::string_view name, std::string_view password, std::string_view code) {
    json::Writer w;
    w.begin_object().field("name", name).field("password", password);
    if (!code.empty()) w.field("code", code);
    w.end_object();
    return w.str();
}

struct Login {
    bool ok = false;
    std::string token, name, role;
};

inline bool role_may_order(std::string_view role) { return role == "admin" || role == "technician" || role == "operator"; }
// Restarting a node is left to administrators and technicians and the switches of warnings to administrators; the server refuses them to the others.
inline bool role_may_send(std::string_view role, OrderKind kind) {
    if (is_switch(kind)) return role == "admin";
    return role_may_order(role) && ((kind != OrderKind::kRestartNode && kind != OrderKind::kFrequency) || role != "operator");
}
inline bool role_may_see_system(std::string_view role) { return role == "admin" || role == "technician"; }

inline Login parse_login(std::string_view text) {
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return {};
    Login l{true, root.string_or("token", ""), root.string_or("name", ""), root.string_or("role", "")};
    if (l.name.empty() || l.name.size() > 64 || l.role.empty() || l.role.size() > 16 || l.token.empty() || l.token.size() > 256) return {};
    for (const char c : l.token) {
        if (c < '!' || c > '~') return {};
    }
    return l;
}

// The short word of a refusal ({"error": "..."}), "" when the answer is not one.
inline std::string parse_error(std::string_view text) {
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return "";
    const std::string word = root.string_or("error", "");
    return word.size() <= 32 ? word : "";
}

// ---- system ----
struct SystemFigures {
    bool ok = false;
    double uptime_s = 0;
    double load = -1;             // -1: the platform does not tell
    double memory_total = 0, memory_free = 0;
    double disk_total = 0, disk_free = 0;   // 0: unknown
    double temperature_c = NAN;   // NAN: unknown
    std::string storage, broker, updates;
};

inline SystemFigures parse_system(std::string_view text) {
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return {};
    const json::Value* system = root.get("system");
    const json::Value* health = root.get("health");
    if (system == nullptr || !system->is_object() || health == nullptr || !health->is_object()) return {};
    SystemFigures f;
    const json::Value* memory = system->get("memory");
    if (memory == nullptr || !detail::count_of(*system, "uptime_s", f.uptime_s) || !detail::count_of(*memory, "total", f.memory_total) ||
        !detail::count_of(*memory, "free", f.memory_free)) {
        return {};
    }
    const json::Value* load = system->get("load");
    if (load != nullptr && load->is_array() && !load->items.empty() && load->items.front().is_number()) f.load = load->items.front().number;
    const json::Value* disk = system->get("disk");
    if (disk != nullptr && disk->is_object()) {
        f.disk_total = disk->number_or("total", 0);
        f.disk_free = disk->number_or("free", 0);
    }
    f.temperature_c = system->number_or("temperature_c", NAN);
    f.storage = health->string_or("storage", "").substr(0, 16);
    f.broker = health->string_or("mqtt", "").substr(0, 16);
    f.updates = health->string_or("updates", "").substr(0, 16);
    f.ok = true;
    return f;
}

}  // namespace nexuswave
