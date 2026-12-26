// NEXUSWAVE-HMI-LOCAL - the audio processor of the server: what GET /api/v1/processor says, which stage acts and what a change sends. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// A figure that the server did not send is not there (NaN). A stage is only said to act while the processor processes and the stage is switched on.
#pragma once

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "json.hpp"
#include "processor_params.hpp"

namespace nexuswave::processor {

inline constexpr const char* kPath = "/api/v1/processor";
constexpr std::size_t kMaxBands = 32;     // of the spectrum
constexpr std::size_t kMaxPresets = 40;   // the built-in ones and those the server keeps

struct Level {
    double peak = NAN, rms = NAN;   // dBFS
};

struct Meters {
    bool ok = false;
    Level input_left, input_right, output_left, output_right;
    double agc_gain_db = NAN, band_reduction_db[3] = {NAN, NAN, NAN}, limiter_reduction_db = NAN;
    double lufs_momentary = NAN, lufs_short = NAN;
    double deviation_khz = NAN, pilot_percent = NAN, rds_percent = NAN;
    std::vector<double> spectrum_db;
};

struct State {
    bool ok = false;        // the answer was understood
    bool available = false, simulated = false;
    bool enabled = false, bypass = false, processing = false;
    bool agc = false, multiband = false, limiter = false, true_peak = false;
    double input_gain_db = NAN, output_gain_db = NAN, ceiling_db = NAN;
    std::array<double, kParamCount> values{};   // every adjustment, in the order of kParams; only meaningful while `ok`
    std::string preset;   // "" while the settings are those of no preset
    std::vector<std::string> presets;
    Meters meters;
};

enum class Stage { kInput, kAgc, kMultiband, kOutput, kLimiter };
enum class Acting { kActing, kNoProcessor, kOff, kBypassed, kStageOff };

inline Acting acting(const State& s, Stage stage) {
    if (!s.ok || !s.available) return Acting::kNoProcessor;
    if (!s.enabled) return Acting::kOff;
    if (s.bypass) return Acting::kBypassed;
    if ((stage == Stage::kAgc && !s.agc) || (stage == Stage::kMultiband && !s.multiband) || (stage == Stage::kLimiter && !s.limiter)) return Acting::kStageOff;
    return s.processing ? Acting::kActing : Acting::kNoProcessor;
}

// The server's rule for the name of a preset; only such a name is shown and sent.
inline bool preset_name(std::string_view name) {
    if (name.empty() || name.size() > 32) return false;
    for (const char c : name) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    return true;
}

// Settings of the processor are changed by these accounts only; the server refuses the others.
inline bool role_may_change(std::string_view role) { return role == "admin" || role == "technician"; }

// The bodies of PUT /api/v1/processor. `name` is one of the switches written here, never a text of somebody.
inline std::string switch_body(const char* name, bool on) { return std::string("{\"") + name + "\":" + (on ? "true" : "false") + "}"; }
inline std::string stage_body(const char* name, bool on) { return "{\"settings\":" + switch_body(name, on) + "}"; }
inline std::string preset_body(std::string_view name) { return preset_name(name) ? "{\"preset\":\"" + std::string(name) + "\"}" : std::string(); }

namespace detail {

inline double figure(const json::Value& of, const char* name, double lowest, double highest) {
    const double v = of.number_or(name, NAN);
    return std::isfinite(v) && v >= lowest && v <= highest ? v : NAN;
}

inline bool level(const json::Value* sides, const char* side, Level& out) {
    const json::Value* v = sides == nullptr ? nullptr : sides->get(side);
    if (v == nullptr) return false;
    out = {figure(*v, "peak_dbfs", -120, 0), figure(*v, "rms_dbfs", -120, 0)};
    return std::isfinite(out.peak) && std::isfinite(out.rms);
}

inline Meters meters_of(const json::Value& m) {
    Meters out;
    const json::Value* input = m.get("input");
    const json::Value* output = m.get("output");
    if (!level(input, "left", out.input_left) || !level(input, "right", out.input_right) || !level(output, "left", out.output_left) ||
        !level(output, "right", out.output_right)) {
        return Meters{};
    }
    out.agc_gain_db = figure(m, "agc_gain_db", -24, 18);
    out.limiter_reduction_db = figure(m, "limiter_reduction_db", 0, 120);
    if (const json::Value* bands = m.get("band_reduction_db"); bands != nullptr && bands->is_array() && bands->items.size() == 3) {
        for (std::size_t i = 0; i < 3; ++i) {
            const json::Value& v = bands->items[i];
            if (v.is_number() && v.number >= 0 && v.number <= 120) out.band_reduction_db[i] = v.number;
        }
    }
    if (const json::Value* lufs = m.get("lufs")) {
        out.lufs_momentary = figure(*lufs, "momentary", -120, 10);
        out.lufs_short = figure(*lufs, "short_term", -120, 10);
    }
    if (const json::Value* mpx = m.get("mpx")) {
        out.deviation_khz = figure(*mpx, "deviation_khz", 0, 200);
        out.pilot_percent = figure(*mpx, "pilot_percent", 0, 100);
        out.rds_percent = figure(*mpx, "rds_percent", 0, 100);
    }
    if (const json::Value* spectrum = m.get("spectrum_db"); spectrum != nullptr && spectrum->is_array() && spectrum->items.size() <= kMaxBands) {
        for (const json::Value& v : spectrum->items) {
            out.spectrum_db.push_back(v.is_number() && v.number >= -120 && v.number <= 0 ? v.number : -120.0);
        }
    }
    out.ok = true;
    return out;
}

}  // namespace detail

inline State parse(std::string_view text) {
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return {};
    for (const char* name : {"available", "simulated", "enabled", "bypass", "processing"}) {
        const json::Value* v = root.get(name);
        if (v == nullptr || !v->is_bool()) return {};
    }
    const json::Value* settings = root.get("settings");
    const json::Value* presets = root.get("presets");
    if (settings == nullptr || !settings->is_object() || presets == nullptr || !presets->is_array()) return {};
    State s;
    s.ok = true;
    s.available = root.bool_or("available", false);
    s.simulated = root.bool_or("simulated", false);
    s.enabled = root.bool_or("enabled", false);
    s.bypass = root.bool_or("bypass", false);
    // never more than the switches allow, whatever the answer claims
    s.processing = root.bool_or("processing", false) && s.available && s.enabled && !s.bypass;
    s.agc = settings->bool_or("agc", false);
    s.multiband = settings->bool_or("multiband", false);
    s.limiter = settings->bool_or("limiter", false);
    s.true_peak = settings->bool_or("true_peak", false);
    s.input_gain_db = detail::figure(*settings, "input_gain_db", -24, 24);
    s.output_gain_db = detail::figure(*settings, "output_gain_db", -24, 12);
    s.ceiling_db = detail::figure(*settings, "ceiling_db", -12, 0);
    for (std::size_t i = 0; i < kParamCount; ++i) s.values[i] = detail::figure(*settings, kParams[i].name, kParams[i].low, kParams[i].high);
    const std::string preset = root.string_or("preset", "");
    if (preset_name(preset)) s.preset = preset;
    for (const json::Value& item : presets->items) {
        const std::string name = item.string_or("name", "");
        if (preset_name(name) && s.presets.size() < kMaxPresets) s.presets.push_back(name);
    }
    if (const json::Value* meters = root.get("meters"); meters != nullptr && meters->is_object()) s.meters = detail::meters_of(*meters);
    return s;
}

}  // namespace nexuswave::processor
