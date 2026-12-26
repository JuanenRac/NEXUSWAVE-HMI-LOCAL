// NEXUSWAVE-HMI-LOCAL - the RDS settings of a station as the node takes them (`key=value` lines), edited field by field. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The screen starts from what the server sent last and changes only the lines it knows: the others stay as they are. The node applies every rule.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "json.hpp"

namespace nexuswave::station {

constexpr std::size_t kMaxBytes = 8192;
constexpr std::size_t kMaxAf = 25;
inline constexpr const char* kHeader = "nexuswave-rds=1";

inline std::string path_of(std::string_view node) { return "/api/v1/nodes/" + std::string(node) + "/rds"; }

// What a new station starts from.
inline std::string blank() {
    return std::string(kHeader) + "\nps=\nradiotext=\npty=0\ntp=0\nta=0\nmusic=1\nstereo=1\naf=\n";
}

// The answer of GET: false when it is not understood; `text` is left empty when nothing was sent yet.
inline bool parse_answer(std::string_view answer, std::string& text) {
    json::Value root;
    if (!json::parse(answer, root) || !root.is_object()) return false;
    const json::Value* settings = root.get("settings");
    if (settings == nullptr) return false;
    text.clear();
    if (!settings->is_string()) return true;
    const std::string found = root.string_or("settings", "");
    if (found.size() > kMaxBytes || found.compare(0, std::string_view(kHeader).size(), kHeader) != 0) return false;
    text = found;
    return true;
}

namespace detail {
// Where the value of the first line "key=" lies; false when there is none. The lines of other networks and of the timetable carry their own prefix.
inline bool find(const std::string& text, std::string_view key, std::size_t& from, std::size_t& to) {
    for (std::size_t at = 0; at < text.size();) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        if (end - at > key.size() && text.compare(at, key.size(), key) == 0 && text[at + key.size()] == '=') {
            from = at + key.size() + 1;
            to = end;
            return true;
        }
        at = end + 1;
    }
    return false;
}
}  // namespace detail

inline std::string get(const std::string& text, std::string_view key) {
    std::size_t from = 0, to = 0;
    return detail::find(text, key, from, to) ? text.substr(from, to - from) : std::string();
}

// Writes one value. An empty PI or programme type name takes its line away: the node cannot read an empty one.
inline void set(std::string& text, std::string_view key, std::string_view value) {
    std::string clean;
    for (const char c : value) {
        if (static_cast<unsigned char>(c) >= ' ') clean += c;
    }
    const bool gone = clean.empty() && (key == "pi" || key == "ptyn");
    std::size_t from = 0, to = 0;
    if (detail::find(text, key, from, to)) {
        if (!gone) {
            text.replace(from, to - from, clean);
            return;
        }
        const std::size_t start = from - key.size() - 1;
        text.erase(start, (to < text.size() ? to + 1 : to) - start);
        return;
    }
    if (gone) return;
    // right after the header: what follows the lines of another network belongs to it
    const std::size_t first = text.find('\n');
    const std::string line = std::string(key) + "=" + clean + "\n";
    if (first == std::string::npos) text += "\n" + line;
    else text.insert(first + 1, line);
}

inline std::size_t characters(std::string_view text) {
    std::size_t n = 0;
    for (const char c : text) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80 ? 1u : 0u;
    return n;
}

inline bool valid_pi(std::string_view pi) {
    if (pi.size() != 4 || pi[0] == '0') return false;
    for (const char c : pi) {
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return false;
    }
    return true;
}

// Frequencies of 87.6 to 107.9 MHz with one decimal, separated by commas, none twice.
inline bool valid_af(std::string_view list) {
    std::size_t count = 0;
    for (std::size_t at = 0; at < list.size(); ++count) {
        std::size_t end = list.find(',', at);
        if (end == std::string_view::npos) end = list.size();
        const std::string_view item = list.substr(at, end - at);
        if (item.size() < 4 || item.size() > 5 || item[item.size() - 2] != '.') return false;
        int tenths = 0;
        for (std::size_t i = 0; i < item.size(); ++i) {
            if (i == item.size() - 2) continue;
            if (item[i] < '0' || item[i] > '9') return false;
            tenths = tenths * 10 + (item[i] - '0');
        }
        if (tenths < 876 || tenths > 1079) return false;
        for (std::size_t before = 0; before < at;) {
            const std::size_t stop = list.find(',', before);
            if (list.substr(before, stop - before) == item) return false;
            before = stop + 1;
        }
        if (end == list.size()) return count < kMaxAf;
        at = end + 1;
        if (at == list.size()) return false;
    }
    return true;
}

enum class Problem { kNone, kPi, kPs, kPty, kRadiotext, kPtyn, kAf, kTooLong };

inline Problem problem_of(const std::string& text) {
    if (text.size() > kMaxBytes) return Problem::kTooLong;
    if (!valid_pi(get(text, "pi"))) return Problem::kPi;
    if (characters(get(text, "ps")) > 8) return Problem::kPs;
    const std::string pty = get(text, "pty");
    if (!pty.empty()) {
        int value = 0;
        for (const char c : pty) {
            if (c < '0' || c > '9' || pty.size() > 2) return Problem::kPty;
            value = value * 10 + (c - '0');
        }
        if (value > 31) return Problem::kPty;
    }
    if (characters(get(text, "radiotext")) > 64) return Problem::kRadiotext;
    if (characters(get(text, "ptyn")) > 8) return Problem::kPtyn;
    if (!valid_af(get(text, "af"))) return Problem::kAf;
    return Problem::kNone;
}

// The body of POST.
inline std::string body(const std::string& text) {
    json::Writer w;
    w.begin_object().field("settings", text).end_object();
    return w.str();
}

}  // namespace nexuswave::station
