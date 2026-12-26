// NEXUSWAVE-HMI-LOCAL - the clock of the screen. The server gives the time, the time zone and where the time comes from (GET /api/v1/time); the screen only counts
// on from the last answer. The source is the internet
// time or the clock of the computer as it is; a time of the computer that is not synchronised is shown with a mark. With no time at all, or once the answer is old,
// none is shown.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "json.hpp"

namespace nexuswave::clock {

constexpr const char* kPath = "/api/v1/time";
constexpr const char* kZonesPath = "/api/v1/time/zones";
constexpr std::uint64_t kReadMs = 30000;
constexpr std::uint64_t kOldMs = 150000;   // after this without an answer the time is not shown

struct State {
    bool ok = false;   // the server answered; one without a clock leaves this false
    bool synced = false;
    std::int64_t utc_ms = 0;
    int offset_minutes = 0;   // of the zone, summer time included
    std::string zone;
    std::string zone_chosen;   // "": the one of the computer
    std::string machine_zone;
    std::string ntp_server;
    bool internet = true;
    std::uint64_t read_ms = 0;   // of the screen, when the answer came
};

inline State parse(std::string_view text, std::uint64_t read_ms) {
    json::Value root;
    if (!json::parse(text, root) || root.get("synced") == nullptr) return {};
    State s;
    s.ok = true;
    const double utc = root.number_or("utc_ms", 0);
    const bool given = utc > 0 && utc < 1e14;
    s.synced = given && root.bool_or("synced", false);
    s.utc_ms = given ? static_cast<std::int64_t>(utc) : 0;
    s.offset_minutes = static_cast<int>(root.integer_or("offset_minutes", 0, -1440, 1440));
    s.zone = root.string_or("zone", "");
    s.zone_chosen = root.string_or("zone_chosen", "");
    s.machine_zone = root.string_or("machine_zone", "");
    s.ntp_server = root.string_or("ntp_server", "");
    s.internet = root.bool_or("internet", false);
    s.read_ms = read_ms;
    return s;
}

// Minutes since midnight in the zone, or -1 when there is no time to show.
inline int minute(const State& s, std::uint64_t now_ms) {
    if (!s.ok || s.utc_ms <= 0 || now_ms < s.read_ms || now_ms - s.read_ms > kOldMs) return -1;
    const std::int64_t local = s.utc_ms + static_cast<std::int64_t>(now_ms - s.read_ms) + s.offset_minutes * 60000LL;
    return static_cast<int>((local / 60000) % 1440);
}

inline std::string words(int minute_of_day) {
    if (minute_of_day < 0 || minute_of_day >= 1440) return {};
    char out[8];
    std::snprintf(out, sizeof out, "%02d:%02d", minute_of_day / 60, minute_of_day % 60);
    return out;
}

inline std::vector<std::string> parse_zones(std::string_view text) {
    json::Value root;
    std::vector<std::string> out;
    if (!json::parse(text, root)) return out;
    const json::Value* zones = root.get("zones");
    if (zones == nullptr || !zones->is_array()) return out;
    for (const json::Value& zone : zones->items) {
        if (zone.is_string() && !zone.text.empty() && zone.text.size() <= 64 && zone.text.find('\n') == std::string::npos) out.push_back(zone.text);
    }
    return out;
}

// "Europe/Madrid" is chosen in two steps: the region and then the place. A zone without a region is its own.
inline std::string region_of(std::string_view zone) { return std::string(zone.substr(0, zone.find('/'))); }

inline std::vector<std::string> regions(const std::vector<std::string>& zones) {
    std::vector<std::string> out;
    for (const std::string& zone : zones) {
        const std::string region = region_of(zone);
        bool known = false;
        for (const std::string& one : out) known = known || one == region;
        if (!known) out.push_back(region);
    }
    return out;
}

inline std::vector<std::string> zones_of(const std::vector<std::string>& zones, std::string_view region) {
    std::vector<std::string> out;
    for (const std::string& zone : zones) if (region_of(zone) == region) out.push_back(zone);
    return out;
}

// What is shown of a zone inside its region.
inline std::string place(std::string_view zone) {
    const std::size_t at = zone.find('/');
    std::string out(at == std::string_view::npos ? zone : zone.substr(at + 1));
    for (char& c : out) if (c == '_') c = ' ';
    return out;
}

}  // namespace nexuswave::clock
