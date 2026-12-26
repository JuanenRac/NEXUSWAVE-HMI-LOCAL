// NEXUSWAVE-HMI-LOCAL - host tests of the audio processor: what is understood of the server, which stage acts and what a change sends.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cmath>
#include <cstdio>
#include <string>

#include "../core/processor_api.hpp"

static int failures = 0;
#define CHECK(x)                                                    \
    do {                                                            \
        if (!(x)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); \
            ++failures;                                             \
        }                                                           \
    } while (0)

static std::string answer(const char* enabled, const char* bypass, const char* processing, const std::string& extra = "") {
    return std::string("{\"available\":true,\"simulated\":true,\"enabled\":") + enabled + ",\"bypass\":" + bypass + ",\"processing\":" + processing +
           ",\"preset\":null,\"settings\":{\"agc\":true,\"multiband\":false,\"limiter\":true,\"true_peak\":true,\"ceiling_db\":-1},"
           "\"presets\":[{\"name\":\"safe\"},{\"name\":\"\\\"},{}\"}]" + extra + "}";
}

int main() {
    using namespace nexuswave::processor;

    CHECK(!parse("").ok && !parse("[]").ok && !parse("{}").ok && !parse("{\"available\":true}").ok);

    const State on = parse(answer("true", "false", "true"));
    CHECK(on.ok && on.available && on.processing && on.preset.empty());
    CHECK(on.presets.size() == 1 && on.presets[0] == "safe");   // a name the server's rule refuses is not offered
    CHECK(on.ceiling_db == -1 && std::isnan(on.input_gain_db) && !on.meters.ok);
    CHECK(acting(on, Stage::kInput) == Acting::kActing && acting(on, Stage::kAgc) == Acting::kActing);
    CHECK(acting(on, Stage::kMultiband) == Acting::kStageOff && acting(on, Stage::kLimiter) == Acting::kActing);

    // nothing is said to act while the processor is off or bypassed, whatever the answer claims
    const State off = parse(answer("false", "false", "true"));
    CHECK(!off.processing && acting(off, Stage::kLimiter) == Acting::kOff);
    const State bypassed = parse(answer("true", "true", "true"));
    CHECK(!bypassed.processing && acting(bypassed, Stage::kAgc) == Acting::kBypassed);
    CHECK(acting(State{}, Stage::kInput) == Acting::kNoProcessor);

    const std::string side = "{\"peak_dbfs\":-3,\"rms_dbfs\":-12}";
    const std::string pair = "{\"left\":" + side + ",\"right\":" + side + "}";
    const State read = parse(answer("true", "false", "true", ",\"meters\":{\"input\":" + pair + ",\"output\":" + pair +
                                                                   ",\"agc_gain_db\":2,\"band_reduction_db\":[1,2,500],\"limiter_reduction_db\":-4,"
                                                                   "\"spectrum_db\":[-3,7,\"x\"]}"));
    CHECK(read.meters.ok && read.meters.output_right.peak == -3 && read.meters.agc_gain_db == 2);
    CHECK(read.meters.band_reduction_db[1] == 2 && std::isnan(read.meters.band_reduction_db[2]) && std::isnan(read.meters.limiter_reduction_db));
    CHECK(std::isnan(read.meters.lufs_momentary) && std::isnan(read.meters.deviation_khz));
    CHECK(read.meters.spectrum_db.size() == 3 && read.meters.spectrum_db[1] == -120);
    CHECK(!parse(answer("true", "false", "true", ",\"meters\":{\"input\":{}}")).meters.ok);

    CHECK(switch_body("enabled", true) == "{\"enabled\":true}");
    CHECK(stage_body("agc", false) == "{\"settings\":{\"agc\":false}}");
    CHECK(preset_body("music") == "{\"preset\":\"music\"}" && preset_body("a\"b").empty() && preset_body("").empty());
    CHECK(role_may_change("admin") && role_may_change("technician") && !role_may_change("operator") && !role_may_change(""));

    std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
