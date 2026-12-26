// NEXUSWAVE-HMI-LOCAL - core/usb_link.hpp: the link with the computer of the server over the USB cable. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The computer runs the screen link program of NEXUSWAVE-SERVER, which asks the server for the screen: no address and no token are kept here. One frame is one
// line, "~<crc32, 8 hex digits> <json>\n"; anything else on the cable is ignored. A body travels in pieces. docs/USB_PROTOCOL.md says every frame.
#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

#include "json.hpp"

namespace nexuswave::usb {

constexpr std::size_t kMaxLine = 4096;
constexpr std::size_t kBodyPiece = 600;              // worst case, every byte escaped, still fits a line
constexpr std::size_t kMaxRequestBody = 32 * 1024;
constexpr std::size_t kMaxWaiting = 4;               // requests that wait for an answer at the same time
constexpr std::uint64_t kHelloEveryMs = 1000;
constexpr std::uint64_t kPingEveryMs = 2000;
constexpr std::uint64_t kLostAfterMs = 6000;
constexpr std::uint32_t kReadTimeoutMs = 4000;
constexpr std::uint32_t kWriteTimeoutMs = 11000;
constexpr int kSoundRate = 16000;                          // of the sound that travels: one channel, 16 bit
constexpr std::size_t kSoundHeld = kSoundRate * 2 / 2;     // half a second at most waits to be heard

inline std::uint32_t crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (const char c : data) {
        crc ^= static_cast<unsigned char>(c);
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
    }
    return ~crc;
}

inline std::string line_of(std::string_view json) {
    char head[12];
    std::snprintf(head, sizeof head, "~%08x ", static_cast<unsigned>(crc32(json)));
    return std::string(head) + std::string(json) + "\n";
}

// The document of a line without its end of line, or nothing when it is not a frame or it arrived damaged.
inline std::string_view document_of(std::string_view line) {
    if (line.size() < 11 || line[0] != '~' || line[9] != ' ') return {};
    std::uint32_t wanted = 0;
    for (std::size_t i = 1; i < 9; ++i) {
        const char c = line[i];
        const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (digit < 0) return {};
        wanted = wanted * 16u + static_cast<std::uint32_t>(digit);
    }
    const std::string_view document = line.substr(10);
    return crc32(document) == wanted ? document : std::string_view{};
}

// The bytes of a base64 text; "" for anything that is not one.
inline std::string from_base64(std::string_view text) {
    if (text.empty() || text.size() % 4 != 0) return {};
    std::string out;
    out.reserve(text.size() / 4 * 3);
    std::uint32_t held = 0;
    int bits = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '=' && i + 2 >= text.size()) break;
        const int digit = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (digit < 0) return {};
        held = ((held << 6) | static_cast<std::uint32_t>(digit)) & 0xFFFFFFu;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += static_cast<char>((held >> bits) & 0xFFu);
        }
    }
    return out;
}

// Where the piece that starts at `from` ends: `most` bytes at most and never inside a UTF-8 character.
inline std::size_t piece_end(std::string_view body, std::size_t from, std::size_t most) {
    if (body.size() - from <= most) return body.size();
    std::size_t end = from + most;
    while (end > from + 1 && (static_cast<unsigned char>(body[end]) & 0xC0u) == 0x80u) --end;
    return end;
}

struct Reply {
    int status = 0;            // 0: no answer
    std::string body;
    std::int64_t date_ms = 0;  // the time of the server when it answered, 0 without one
    bool cut = false;          // the answer did not fit
};

// `feed` and `tick` are called by the task that reads the cable; `request` waits, and is called by any other task.
class Link {
public:
    using Write = std::function<bool(const std::string&)>;
    explicit Link(Write write) : write_(std::move(write)) {}

    bool up(std::uint64_t now_ms) const {
        const std::lock_guard<std::mutex> hold(lock_);
        return up_locked(now_ms);
    }

    // Whether the program on the computer carries sound.
    bool offers_sound() const {
        const std::lock_guard<std::mutex> hold(lock_);
        return ready_ && sound_offered_;
    }

    // Whether the program on the computer lets the screen change things without signing in.
    bool offers_open() const {
        const std::lock_guard<std::mutex> hold(lock_);
        return ready_ && open_offered_;
    }

    // Asks for the sound of a point ("stream", "processor", "coder") with the authorization of the signed in account; "" stops. One at a time.
    bool listen(const std::string& point, const std::string& authorization) {
        std::uint32_t id = 0;
        {
            const std::lock_guard<std::mutex> hold(lock_);
            id = ++last_id_;
            sound_id_ = point.empty() ? 0 : id;
            sound_.clear();
            sound_end_.clear();
        }
        json::Writer w;
        w.begin_object().field("t", "listen").field("id", static_cast<long long>(id)).field("point", point).field("a", authorization).end_object();
        return send(w.str());
    }

    // The sound that arrived since the last call.
    std::string take_sound() {
        const std::lock_guard<std::mutex> hold(lock_);
        std::string out;
        out.swap(sound_);
        return out;
    }

    // Why the sound ended; "" while it goes on.
    std::string sound_end() const {
        const std::lock_guard<std::mutex> hold(lock_);
        return sound_end_;
    }

    void tick(std::uint64_t now_ms) {
        std::string frame;
        {
            const std::lock_guard<std::mutex> hold(lock_);
            if (ready_ && !up_locked(now_ms)) {
                ready_ = false;
                if (sound_id_ != 0) sound_end_ = "link_lost";
                sound_id_ = 0;
                sound_.clear();
                for (auto& entry : waiting_) entry.second.done = true, entry.second.reply = Reply{};
                changed_.notify_all();
            }
            const std::uint64_t every = ready_ ? kPingEveryMs : kHelloEveryMs;
            if (said_ == 0 || now_ms - said_ >= every) {
                said_ = now_ms == 0 ? 1 : now_ms;
                frame = ready_ ? "{\"t\":\"ping\"}" : "{\"t\":\"hello\",\"v\":1}";
            }
        }
        if (!frame.empty()) send(frame);
    }

    void feed(const char* data, std::size_t size, std::uint64_t now_ms) {
        for (std::size_t i = 0; i < size; ++i) {
            const char c = data[i];
            if (c != '\n') {
                if (line_.size() < kMaxLine) line_ += c;
                else dropping_ = true;
                continue;
            }
            if (!dropping_) take(document_of(line_), now_ms);
            line_.clear();
            dropping_ = false;
        }
    }

    Reply request(const std::string& method, const std::string& path, const std::string& authorization, const std::string* body, std::size_t limit,
                  std::uint64_t now_ms, std::uint32_t timeout_ms) {
        if (body != nullptr && body->size() > kMaxRequestBody) return {};
        std::uint32_t id = 0;
        {
            const std::lock_guard<std::mutex> hold(lock_);
            if (!up_locked(now_ms) || waiting_.size() >= kMaxWaiting) return {};
            id = ++last_id_;
            waiting_[id].limit = limit;
        }
        const std::string_view text = body == nullptr ? std::string_view() : std::string_view(*body);
        std::size_t from = 0;
        bool first = true;
        do {
            const std::size_t end = piece_end(text, from, kBodyPiece);
            json::Writer w;
            w.begin_object().field("t", "req").field("id", static_cast<long long>(id));
            if (first) w.field("m", method).field("p", path).field("a", authorization);
            if (body != nullptr) w.field("b", text.substr(from, end - from));
            w.field("more", end < text.size()).end_object();
            if (!send(w.str())) {
                const std::lock_guard<std::mutex> hold(lock_);
                waiting_.erase(id);
                return {};
            }
            from = end;
            first = false;
        } while (from < text.size());

        std::unique_lock<std::mutex> hold(lock_);
        changed_.wait_for(hold, std::chrono::milliseconds(timeout_ms), [this, id] { return waiting_[id].done; });
        Reply reply = waiting_[id].done ? std::move(waiting_[id].reply) : Reply{};
        waiting_.erase(id);
        return reply;
    }

private:
    struct Waiting {
        Reply reply;
        std::size_t limit = 0;
        bool done = false;
    };

    bool up_locked(std::uint64_t now_ms) const { return ready_ && (now_ms < heard_ || now_ms - heard_ <= kLostAfterMs); }

    bool send(const std::string& document) {
        const std::lock_guard<std::mutex> hold(writing_);
        return write_(line_of(document));
    }

    void take(std::string_view document, std::uint64_t now_ms) {
        json::Value root;
        if (document.empty() || !json::parse(document, root) || !root.is_object()) return;
        const std::string type = root.string_or("t", "");
        const std::lock_guard<std::mutex> hold(lock_);
        if (type == "ready") {
            if (root.integer_or("v", 0, 0, 1000) != 1) return;
            ready_ = true;
            sound_offered_ = root.integer_or("audio", 0, 0, 1) == 1;
            open_offered_ = root.integer_or("open", 0, 0, 1) == 1;
            heard_ = now_ms;
        } else if (type == "pong") {
            heard_ = now_ms;
        } else if (type == "audio" || type == "audio_end") {
            heard_ = now_ms;
            if (sound_id_ == 0 || root.integer_or("id", 0, 0, 0xFFFFFFFFll) != static_cast<long long>(sound_id_)) return;
            if (type == "audio_end") {
                sound_end_ = root.string_or("reason", "unavailable").substr(0, 40);
                sound_id_ = 0;
                sound_.clear();
                return;
            }
            const std::string piece = from_base64(root.string_or("d", ""));
            if (piece.empty() || piece.size() % 2 != 0) return;
            // what is too old to be of use is dropped
            if (sound_.size() + piece.size() > kSoundHeld) sound_.clear();
            sound_ += piece;
        } else if (type == "res") {
            heard_ = now_ms;
            const auto found = waiting_.find(static_cast<std::uint32_t>(root.integer_or("id", 0, 0, 0xFFFFFFFFll)));
            if (found == waiting_.end() || found->second.done) return;
            Waiting& wanted = found->second;
            wanted.reply.status = static_cast<int>(root.integer_or("s", 0, 0, 599));
            const long long date = root.integer_or("d", 0, 0, 1ll << 52);
            if (date > 0) wanted.reply.date_ms = date;
            const std::string piece = root.string_or("b", "");
            const std::size_t room = wanted.limit > wanted.reply.body.size() ? wanted.limit - wanted.reply.body.size() : 0;
            wanted.reply.body.append(piece, 0, room);
            if (piece.size() > room) wanted.reply.cut = true;
            if (!root.bool_or("more", false)) {
                wanted.done = true;
                changed_.notify_all();
            }
        }
    }

    Write write_;
    mutable std::mutex lock_;
    std::mutex writing_;
    std::condition_variable changed_;
    std::map<std::uint32_t, Waiting> waiting_;
    std::string line_;   // only the reading task touches these two
    bool dropping_ = false;
    bool ready_ = false;
    bool open_offered_ = false;
    std::uint64_t heard_ = 0, said_ = 0;
    std::uint32_t last_id_ = 0;
    bool sound_offered_ = false;
    std::uint32_t sound_id_ = 0;   // 0: nothing is listened to
    std::string sound_, sound_end_;
};

}  // namespace nexuswave::usb
