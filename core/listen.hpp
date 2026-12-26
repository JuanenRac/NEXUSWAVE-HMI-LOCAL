// NEXUSWAVE-HMI-LOCAL - the measuring points of the audio path (GET /api/v1/audio/points) and the listening at one of them on the speaker of the screen.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Pure: nothing of the board. Listening is off from the factory, needs a signed in account and the switch of the server, and its loudness has a top.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "meters.hpp"

namespace nexuswave {

inline constexpr const char* kPointsPath = "/api/v1/audio/points";
inline constexpr std::uint32_t kPointsWaitMs = 1000;
inline constexpr std::uint32_t kPieceMs = 2000;
// Two seconds of 16-bit stereo at 24 kHz and its header fit well inside; a longer answer is not played.
inline constexpr std::size_t kPieceMaxBytes = 220 * 1024;
// A point is kept among the meters under a name no node can have.
inline constexpr const char* kPointProcessorIn = "@processor_input";
inline constexpr const char* kPointProcessorOut = "@processor_output";
inline constexpr const char* kPointCoderIn = "@coder_input";
inline constexpr const char* kPointCoderOut = "@coder_output";

enum class ListenPoint { kNone, kStream, kProcessor, kCoder };

struct PointsFrame {
    bool ok = false;   // the answer was understood
    bool simulated = false;
    bool listen_enabled = false, listen_available = false;
    MeterFrame meters;   // one entry for each point that has a reading
};

inline const char* listen_name(ListenPoint point) {
    switch (point) {
        case ListenPoint::kStream: return "stream";
        case ListenPoint::kProcessor: return "processor";
        case ListenPoint::kCoder: return "coder";
        case ListenPoint::kNone: break;
    }
    return "";
}

// `from` 0: from now, as the server counts it. "" for no point.
inline std::string listen_path(ListenPoint point, std::int64_t from) {
    if (point == ListenPoint::kNone) return {};
    std::string path = std::string("/api/v1/audio/listen/") + listen_name(point);
    if (from > 0) path += "?from=" + std::to_string(from);
    return path;
}

// An account that only looks does not listen.
inline bool role_may_listen(std::string_view role) { return role == "admin" || role == "technician" || role == "operator"; }

inline PointsFrame parse_points(std::string_view text, double stamp) {
    PointsFrame frame;
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return frame;
    const json::Value* listen = root.get("listen");
    const json::Value* points = root.get("points");
    if (listen == nullptr || !listen->is_object() || points == nullptr || !points->is_array()) return frame;
    frame.simulated = root.bool_or("simulated", false);
    frame.listen_enabled = listen->bool_or("enabled", false);
    frame.listen_available = listen->bool_or("available", false);
    for (const json::Value& item : points->items) {
        const json::Value* id = item.get("id");
        if (id == nullptr || !id->is_string() || id->text.empty() || id->text.size() > 32) return PointsFrame{};
        NodeMeters node;
        node.id = "@" + id->text;
        node.updated_ms = stamp;
        node.simulated = frame.simulated;
        if (const json::Value* channels = item.get("channels")) {
            if (!channels->is_array()) return PointsFrame{};
            bool left = false, right = false;
            for (const json::Value& channel : channels->items) {
                const json::Value* name = channel.get("name");
                if (name == nullptr || !name->is_string()) return PointsFrame{};
                if (name->text == "left") left = detail::level_of(&channel, node.left);
                if (name->text == "right") right = detail::level_of(&channel, node.right);
            }
            node.has_input = left && right;
        }
        if (const json::Value* mpx = item.get("mpx")) {
            if (!mpx->is_object() || !detail::optional_figure(*mpx, "deviation_khz", node.deviation_khz) ||
                !detail::optional_figure(*mpx, "pilot_percent", node.pilot_percent) || !detail::optional_figure(*mpx, "rds_percent", node.rds_percent)) {
                return PointsFrame{};
            }
            node.has_mpx = true;
        }
        if ((node.has_input || node.has_mpx) && frame.meters.nodes.size() < 4) frame.meters.nodes.push_back(std::move(node));
    }
    frame.meters.ok = true;
    frame.ok = true;
    return frame;
}

// The sound of a piece: where the samples are inside the file that arrived.
struct Sound {
    bool ok = false;
    int rate = 0;
    int channels = 0;
    const std::uint8_t* samples = nullptr;
    std::size_t bytes = 0;
};

// Only what the server sends: a WAV file of 16-bit samples, its format right before them. Anything else is not played.
inline Sound parse_wav(const std::uint8_t* data, std::size_t size) {
    Sound sound;
    if (data == nullptr || size < 44 || std::memcmp(data, "RIFF", 4) != 0 || std::memcmp(data + 8, "WAVEfmt ", 8) != 0 || std::memcmp(data + 36, "data", 4) != 0) return sound;
    const auto two = [data](std::size_t at) { return static_cast<std::uint32_t>(data[at]) | (static_cast<std::uint32_t>(data[at + 1]) << 8); };
    const auto four = [&two](std::size_t at) { return two(at) | (two(at + 2) << 16); };
    const std::uint32_t rate = four(24), bytes = four(40);
    const std::uint32_t channels = two(22);
    if (four(16) != 16 || two(20) != 1 || two(34) != 16 || channels < 1 || channels > 2 || rate < 8000 || rate > 48000) return sound;
    if (bytes == 0 || bytes > size - 44 || bytes % (channels * 2) != 0) return sound;
    return {true, static_cast<int>(rate), static_cast<int>(channels), data + 44, bytes};
}

}  // namespace nexuswave
