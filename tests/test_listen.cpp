// NEXUSWAVE-HMI-LOCAL - the measuring points and the listening: what is understood of the server and what is played.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <string>
#include <vector>

#include "../core/listen.hpp"
#include "../core/settings.hpp"

using namespace nexuswave;

static int failures = 0;
#define CHECK(x)                                                  \
    do {                                                          \
        if (!(x)) {                                               \
            std::printf("%s:%d: %s\n", __FILE__, __LINE__, #x);   \
            ++failures;                                           \
        }                                                         \
    } while (0)

static std::vector<std::uint8_t> wav(std::uint32_t data, std::uint8_t channels = 2) {
    std::vector<std::uint8_t> file(44 + data, 0);
    std::memcpy(file.data(), "RIFF", 4);
    std::memcpy(file.data() + 8, "WAVEfmt ", 8);
    std::memcpy(file.data() + 36, "data", 4);
    file[16] = 16;
    file[20] = 1;
    file[22] = channels;
    file[24] = 0xC0;   // 24000
    file[25] = 0x5D;
    file[34] = 16;
    file[40] = static_cast<std::uint8_t>(data & 0xFF);
    file[41] = static_cast<std::uint8_t>(data >> 8);
    return file;
}

int main() {
    const Settings fresh;
    CHECK(!fresh.listen_enabled && fresh.listen_volume == 40);
    Settings loud = fresh;
    loud.listen_volume = 100;
    CHECK(settings_from_json(settings_to_json(loud)).listen_volume == 40);   // over the top: the factory one
    CHECK(!settings_from_json("{}").listen_enabled);

    CHECK(listen_path(ListenPoint::kNone, 5).empty());
    CHECK(listen_path(ListenPoint::kStream, 0) == "/api/v1/audio/listen/stream");
    CHECK(listen_path(ListenPoint::kCoder, 1800000000000) == "/api/v1/audio/listen/coder?from=1800000000000");
    CHECK(role_may_listen("operator") && role_may_listen("admin") && !role_may_listen("observer") && !role_may_listen(""));

    const PointsFrame frame = parse_points(
        "{\"available\":true,\"simulated\":true,\"window_ms\":250,\"listen\":{\"enabled\":true,\"available\":true},\"points\":["
        "{\"id\":\"processor_input\",\"channels\":[{\"name\":\"left\",\"peak_dbfs\":-6,\"rms_dbfs\":-18},{\"name\":\"right\",\"peak_dbfs\":-7,\"rms_dbfs\":-19}]},"
        "{\"id\":\"coder_output\",\"channels\":[{\"name\":\"composite\",\"peak_dbfs\":-3,\"rms_dbfs\":-9}],\"mpx\":{\"deviation_khz\":70.5}},"
        "{\"id\":\"coder_input\"}]}",
        1);
    CHECK(frame.ok && frame.simulated && frame.listen_enabled && frame.listen_available);
    CHECK(frame.meters.nodes.size() == 2);
    CHECK(frame.meters.nodes[0].id == kPointProcessorIn && frame.meters.nodes[0].has_input && frame.meters.nodes[0].right.rms == -19);
    CHECK(frame.meters.nodes[1].id == kPointCoderOut && frame.meters.nodes[1].has_mpx && !frame.meters.nodes[1].has_input);
    CHECK(!parse_points("{}", 1).ok && !parse_points("[", 1).ok);

    const std::vector<std::uint8_t> good = wav(400);
    const Sound sound = parse_wav(good.data(), good.size());
    CHECK(sound.ok && sound.rate == 24000 && sound.channels == 2 && sound.bytes == 400);
    CHECK(!parse_wav(good.data(), 40).ok);
    CHECK(!parse_wav(good.data(), good.size() - 1).ok);   // shorter than it says
    const std::vector<std::uint8_t> five = wav(400, 5);
    CHECK(!parse_wav(five.data(), five.size()).ok);

    if (failures == 0) std::printf("listen: all checks pass\n");
    return failures == 0 ? 0 : 1;
}
