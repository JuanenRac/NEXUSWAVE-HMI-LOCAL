// NEXUSWAVE-HMI-LOCAL - what the screen changes: the live texts of the RDS and the power timetable of a node. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// GET and PUT /api/v1/nodes/{node_id}/rds-live and .../power-schedule of NEXUSWAVE-SERVER. Both are read and written whole: what the screen does not show is
// sent back as it was. Nothing here switches RF on; the power timetable of the server is a simulation that sends nothing to any node.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "json.hpp"
#include "operator_api.hpp"

namespace nexuswave::edit {

enum class Target { kNone, kRds, kPower };

constexpr std::size_t kMaxList = 16;          // names, RadioTexts and slots of a power timetable shown and added
constexpr std::size_t kMaxRdsSlots = 32;      // as the server
constexpr double kMaxPowerW = 100000.0;       // as the server

// ---- a document that can be changed ----
inline void write(json::Writer& w, const json::Value& v) {
    switch (v.type) {
        case json::Type::kNull: w.null(); break;
        case json::Type::kBool: w.boolean(v.boolean); break;
        case json::Type::kNumber: w.number(v.number); break;
        case json::Type::kString: w.string(v.text); break;
        case json::Type::kArray:
            w.begin_array();
            for (const json::Value& item : v.items) write(w, item);
            w.end_array();
            break;
        case json::Type::kObject:
            w.begin_object();
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                w.key(v.names[i]);
                write(w, v.items[i]);
            }
            w.end_object();
            break;
    }
}

inline std::string write(const json::Value& v) {
    json::Writer w;
    write(w, v);
    return w.str();
}

inline json::Value text(std::string value) {
    json::Value v;
    v.type = json::Type::kString;
    v.text = std::move(value);
    return v;
}
inline json::Value number(double value) {
    json::Value v;
    v.type = json::Type::kNumber;
    v.number = value;
    return v;
}
inline json::Value boolean(bool value) {
    json::Value v;
    v.type = json::Type::kBool;
    v.boolean = value;
    return v;
}
inline json::Value null() { return json::Value{}; }
inline json::Value array() {
    json::Value v;
    v.type = json::Type::kArray;
    return v;
}
inline json::Value object() {
    json::Value v;
    v.type = json::Type::kObject;
    return v;
}

// The member of an object; added with `fallback` when it is not there.
inline json::Value& member(json::Value& o, std::string_view name, json::Value fallback = json::Value{}) {
    for (std::size_t i = 0; i < o.names.size(); ++i) {
        if (o.names[i] == name) return o.items[i];
    }
    o.names.emplace_back(name);
    o.items.push_back(std::move(fallback));
    return o.items.back();
}
inline void set(json::Value& o, std::string_view name, json::Value value) { member(o, name) = std::move(value); }
inline void drop(json::Value& o, std::string_view name) {
    for (std::size_t i = 0; i < o.names.size(); ++i) {
        if (o.names[i] == name) {
            o.names.erase(o.names.begin() + static_cast<std::ptrdiff_t>(i));
            o.items.erase(o.items.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

// The list `name` of a document, made when it is missing.
inline json::Value& list(json::Value& o, std::string_view name) {
    json::Value& v = member(o, name, array());
    if (!v.is_array()) v = array();
    return v;
}
inline std::size_t count(const json::Value& o, std::string_view name) {
    const json::Value* v = o.get(name);
    return v != nullptr && v->is_array() ? v->items.size() : 0;
}

// A list of words or numbers that switches things on by naming them: `off` of the programme and `days` of a slot.
inline bool has_word(const json::Value& o, std::string_view name, std::string_view word) {
    const json::Value* v = o.get(name);
    if (v != nullptr) {
        for (const json::Value& item : v->items) {
            if (item.is_string() && item.text == word) return true;
        }
    }
    return false;
}
inline void toggle_word(json::Value& o, std::string_view name, const std::string& word) {
    json::Value& v = list(o, name);
    for (std::size_t i = 0; i < v.items.size(); ++i) {
        if (v.items[i].text == word) {
            v.items.erase(v.items.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
    v.items.push_back(text(word));
}
inline bool has_day(const json::Value& slot, int day) {
    const json::Value* v = slot.get("days");
    if (v != nullptr) {
        for (const json::Value& item : v->items) {
            if (item.is_number() && static_cast<int>(item.number) == day) return true;
        }
    }
    return false;
}
inline void toggle_day(json::Value& slot, int day) {
    json::Value& v = list(slot, "days");
    for (std::size_t i = 0; i < v.items.size(); ++i) {
        if (static_cast<int>(v.items[i].number) == day) {
            v.items.erase(v.items.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
    v.items.push_back(number(day));
}

// ---- new entries, with what the server takes ----
inline json::Value new_name() {
    json::Value o = object();
    set(o, "enabled", boolean(true));
    set(o, "text", text("NEXUS"));
    set(o, "seconds", number(5));
    set(o, "align", text("left"));
    return o;
}
inline json::Value new_radiotext() {
    json::Value o = object();
    set(o, "text", text("NEXUSWAVE"));
    set(o, "by", text("time"));
    set(o, "amount", number(30));
    set(o, "every", number(1));
    set(o, "enabled", boolean(true));
    return o;
}
// A slot starts switched off: it rules nothing until a person switches it on.
inline json::Value new_rds_slot(const std::string& name) {
    json::Value o = object();
    set(o, "name", text(name));
    set(o, "enabled", boolean(false));
    set(o, "days", array());
    set(o, "from", text("08:00"));
    set(o, "to", text("20:00"));
    set(o, "priority", number(0));
    set(o, "ps", array());
    set(o, "radiotext", array());
    set(o, "sources", array());
    return o;
}
inline json::Value new_power_slot() {
    json::Value o = object();
    set(o, "enabled", boolean(false));
    set(o, "days", array());
    set(o, "from", text("08:00"));
    set(o, "to", text("20:00"));
    set(o, "priority", number(0));
    set(o, "power_w", number(0));
    return o;
}

// ---- what was read ----
struct Doc {
    bool ok = false;          // the answer was understood
    json::Value programme;    // the whole of what is written back
    std::string written;      // the same as one text: two readings are compared with it
    bool clock_ok = false;
    std::string slot;         // the slot that rules now (rds), "" the default content
    std::string ps, radiotext;
    bool has_level = false;   // the power asked for now
    double level_w = 0;
    std::string reason;
};

inline Doc parse_doc(std::string_view body, Target target) {
    json::Value root;
    if (target == Target::kNone || !json::parse(body, root) || !root.is_object()) return {};
    const json::Value* programme = root.get("programme");
    const json::Value* clock = root.get("clock_ok");
    if (programme == nullptr || !programme->is_object() || clock == nullptr || !clock->is_bool()) return {};
    const json::Value* enabled = programme->get("enabled");
    if (enabled == nullptr || !enabled->is_bool()) return {};
    Doc d;
    d.programme = *programme;
    d.written = write(d.programme);
    d.clock_ok = clock->boolean;
    d.slot = root.string_or("slot", "").substr(0, 32);
    d.radiotext = root.string_or("radiotext", "").substr(0, 128);
    const json::Value* ps = root.get("ps");
    if (ps != nullptr && ps->is_array()) {
        for (const json::Value& name : ps->items) {
            if (name.is_string() && d.ps.size() < 64) d.ps += (d.ps.empty() ? "" : " | ") + name.text.substr(0, 16);
        }
    }
    const json::Value* level = root.get("level_w");
    if (level != nullptr && level->is_number()) {
        d.has_level = true;
        d.level_w = level->number;
    }
    d.reason = root.string_or("reason", "").substr(0, 16);
    d.ok = true;
    return d;
}

inline std::string path_of(Target target, std::string_view node_id) {
    if (target == Target::kNone || !valid_node_id(node_id)) return "";
    return "/api/v1/nodes/" + std::string(node_id) + (target == Target::kRds ? "/rds-live" : "/power-schedule");
}

// Who the server lets change them.
inline bool role_may_edit(std::string_view role) { return role == "admin" || role == "technician"; }

// ---- what a person types ----
inline bool valid_clock(std::string_view t) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    return t.size() == 5 && digit(t[0]) && digit(t[1]) && t[2] == ':' && digit(t[3]) && digit(t[4]) && (t[0] - '0') * 10 + (t[1] - '0') < 24 && t[3] < '6';
}
inline bool valid_date(std::string_view t) {
    if (t.size() != 10) return false;
    for (std::size_t i = 0; i < 10; ++i) {
        const bool dash = i == 4 || i == 7;
        if (dash ? t[i] != '-' : (t[i] < '0' || t[i] > '9')) return false;
    }
    return true;
}
// A number as typed, with a point or a comma; NAN when it is not one.
inline double typed_number(std::string_view t) {
    double value = 0, scale = 0;
    bool digits = false;
    for (const char c : t) {
        if (c >= '0' && c <= '9') {
            digits = true;
            if (scale > 0) {
                value += (c - '0') * scale;
                scale /= 10;
            } else {
                value = value * 10 + (c - '0');
            }
        } else if ((c == '.' || c == ',') && scale == 0) {
            scale = 0.1;
        } else {
            return NAN;
        }
    }
    return digits && t.size() <= 12 ? value : NAN;
}
inline std::string shown(double value) {
    if (!std::isfinite(value)) return "";
    json::Writer w;
    w.number(value);
    return w.str();
}

// ---- why it would be refused, said before it is sent ----
enum class Problem { kNone, kText, kSeconds, kAmount, kTime, kDate, kName, kPriority, kAboveMax, kRamp, kFrequency };

namespace detail {
inline bool whole_in(const json::Value& o, const char* name, double low, double high) {
    const json::Value* v = o.get(name);
    return v != nullptr && v->is_number() && v->number >= low && v->number <= high && v->number == std::floor(v->number);
}
inline bool text_in(const json::Value& o, const char* name, std::size_t most) {
    const json::Value* v = o.get(name);
    return v != nullptr && v->is_string() && !v->text.empty() && v->text.size() <= most;
}
inline Problem times(const json::Value& slot) {
    if (!valid_clock(slot.string_or("from", "")) || !valid_clock(slot.string_or("to", ""))) return Problem::kTime;
    for (const char* name : {"date_from", "date_to"}) {
        const json::Value* date = slot.get(name);
        if (date != nullptr && !(date->is_string() && valid_date(date->text))) return Problem::kDate;
    }
    return Problem::kNone;
}
inline Problem rds_lists(const json::Value& o) {
    if (const json::Value* names = o.get("ps")) {
        for (const json::Value& n : names->items) {
            if (!text_in(n, "text", 64)) return Problem::kText;
            if (!whole_in(n, "seconds", 2, 60)) return Problem::kSeconds;
        }
    }
    if (const json::Value* texts = o.get("radiotext")) {
        for (const json::Value& r : texts->items) {
            if (!text_in(r, "text", 128)) return Problem::kText;
            const bool timed = r.string_or("by", "") == "time";
            if (!whole_in(r, "amount", timed ? 10 : 1, timed ? 3600 : 100) || !whole_in(r, "every", 1, 10)) return Problem::kAmount;
        }
    }
    return Problem::kNone;
}
inline bool power_in(const json::Value& o, const char* name, double most) {
    const json::Value* v = o.get(name);
    return v != nullptr && v->is_number() && v->number >= 0 && v->number <= most;
}
}  // namespace detail

inline Problem problem_of(const json::Value& programme, Target target) {
    const json::Value* slots = programme.get("slots");
    if (target == Target::kRds) {
        if (const Problem p = detail::rds_lists(programme); p != Problem::kNone) return p;
        const json::Value* frequency = programme.get("frequency_mhz");
        if (frequency != nullptr && frequency->is_number() && !(frequency->number >= 87.5 && frequency->number <= 108)) return Problem::kFrequency;
        for (std::size_t i = 0; slots != nullptr && i < slots->items.size(); ++i) {
            const json::Value& s = slots->items[i];
            if (!detail::text_in(s, "name", 32)) return Problem::kName;
            for (std::size_t j = 0; j < i; ++j) {
                if (slots->items[j].string_or("name", "") == s.string_or("name", "")) return Problem::kName;
            }
            if (const Problem p = detail::times(s); p != Problem::kNone) return p;
            if (!detail::whole_in(s, "priority", 0, 9)) return Problem::kPriority;
            if (const Problem p = detail::rds_lists(s); p != Problem::kNone) return p;
        }
        return Problem::kNone;
    }
    const double most = programme.number_or("max_w", -1);
    if (!(most >= 0 && most <= kMaxPowerW)) return Problem::kAboveMax;
    if (!detail::power_in(programme, "default_w", most)) return Problem::kAboveMax;
    if (!detail::whole_in(programme, "ramp_s", 0, 600)) return Problem::kRamp;
    for (std::size_t i = 0; slots != nullptr && i < slots->items.size(); ++i) {
        const json::Value& s = slots->items[i];
        if (const Problem p = detail::times(s); p != Problem::kNone) return p;
        if (!detail::whole_in(s, "priority", 0, 9)) return Problem::kPriority;
        if (!detail::power_in(s, "power_w", most)) return Problem::kAboveMax;
    }
    const json::Value* held = programme.get("override");
    if (held != nullptr && held->is_object() && !detail::power_in(*held, "power_w", most)) return Problem::kAboveMax;
    return Problem::kNone;
}

// ---- the time of the server ----
// The `Date` header of an answer ("Thu, 24 Dec 2026 10:15:00 GMT") in milliseconds since 1970; 0 when it is not one. A choice by hand lasts from the time of
// the server, which is the one that ends it: the clock of the screen is not used.
inline std::int64_t http_date_ms(std::string_view date) {
    if (date.size() != 29 || date.substr(25) != " GMT") return 0;
    const auto digits = [&date](std::size_t at, std::size_t n) {
        int v = 0;
        for (std::size_t i = at; i < at + n; ++i) {
            if (date[i] < '0' || date[i] > '9') return -1;
            v = v * 10 + (date[i] - '0');
        }
        return v;
    };
    constexpr std::string_view months = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const std::size_t found = months.find(date.substr(8, 3));
    const int day = digits(5, 2), year = digits(12, 4), hour = digits(17, 2), minute = digits(20, 2), second = digits(23, 2);
    if (found == std::string_view::npos || found % 3 != 0 || day < 1 || year < 2020 || hour < 0 || minute < 0 || second < 0) return 0;
    const int month = static_cast<int>(found / 3) + 1;
    const int y = year - (month <= 2 ? 1 : 0);
    const int era = y / 400, yoe = y - era * 400;
    const int doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const std::int64_t days = static_cast<std::int64_t>(era) * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return (days * 86400 + hour * 3600 + minute * 60 + second) * 1000;
}

}  // namespace nexuswave::edit
