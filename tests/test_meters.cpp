// NEXUSWAVE-HMI-LOCAL - host tests of the level meters.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "../core/meters.hpp"
#include <cmath>
#include <cstdio>
#include <string>

static int g_failed = 0;
#define CHECK(x) \
    do { \
        if (!(x)) { \
            std::printf("line %d: %s\n", __LINE__, #x); \
            ++g_failed; \
        } \
    } while (0)

using namespace nexuswave;

static std::string answer(const std::string& meters, const std::string& updated = "5") {
    return "{\"simulated\":true,\"nodes\":[{\"node_id\":\"ip-mpx\",\"simulated\":true,\"updated_ms\":" + updated + (meters.empty() ? "" : ",\"meters\":" + meters) + "}]}";
}

static const std::string kInput =
    "\"input\":{\"left\":{\"peak_dbfs\":-3.5,\"rms_dbfs\":-14},\"right\":{\"peak_dbfs\":-5,\"rms_dbfs\":-16},\"silence\":false,\"clipped_samples\":0}";

int main() {
    const MeterFrame full = parse_meters(answer("{\"window_ms\":500," + kInput + ",\"mpx\":{\"deviation_khz\":72,\"pilot_percent\":9,\"clipped_samples\":2}}"));
    CHECK(full.ok && full.any() && full.nodes.size() == 1);
    CHECK(full.nodes[0].id == "ip-mpx" && full.nodes[0].simulated && full.nodes[0].has_input && full.nodes[0].has_mpx && full.nodes[0].clipped && !full.nodes[0].silence);
    CHECK(full.nodes[0].left.peak == -3.5 && full.nodes[0].right.rms == -16 && full.nodes[0].deviation_khz == 72);
    CHECK(std::isnan(full.nodes[0].rds_percent));   // left out: not there, not zero

    // a server without meters answers the node without them
    const MeterFrame old = parse_meters(answer(""));
    CHECK(old.ok && !old.any() && !old.missing);

    // what does not follow the contract is refused
    CHECK(!parse_meters("<html>").ok && !parse_meters("{}").ok && !parse_meters("{\"nodes\":[{}]}").ok);
    CHECK(!parse_meters(answer("{}")).ok && !parse_meters(answer("7")).ok);
    CHECK(!parse_meters(answer("{\"window_ms\":500,\"input\":{\"silence\":false}}")).ok);
    CHECK(!parse_meters(answer("{\"window_ms\":500,\"mpx\":{\"deviation_khz\":\"72\"}}")).ok);
    CHECK(!parse_meters(answer("{\"window_ms\":500,\"input\":{\"left\":{\"peak_dbfs\":1,\"rms_dbfs\":-14},\"right\":{\"peak_dbfs\":-5,\"rms_dbfs\":-16},"
                                "\"silence\":false,\"clipped_samples\":0}}")).ok);

    // readings grow old: the frame stops coming, or the node keeps saying the same moment
    MeterFeed feed;
    CHECK(feed.current("ip-mpx", 0) == nullptr);
    feed.take(full, 1000);
    CHECK(feed.current("ip-mpx", 1000) != nullptr && feed.current("other", 1000) == nullptr);
    CHECK(feed.current("ip-mpx", 1000 + kMeterStaleMs + 1) == nullptr);
    feed.take(full, 6000);
    CHECK(feed.current("ip-mpx", 6000) == nullptr);   // same updated_ms for more than the limit
    feed.take(parse_meters(answer("{\"window_ms\":500," + kInput + "}", "6")), 6500);
    CHECK(feed.current("ip-mpx", 6500) != nullptr);
    feed.take(MeterFrame{}, 7000);   // a failed request changes nothing
    CHECK(feed.current("ip-mpx", 7000) != nullptr);
    feed.take(old, 7500);
    CHECK(feed.current("ip-mpx", 7500) == nullptr);
    feed.clear();
    CHECK(feed.current("ip-mpx", 7500) == nullptr);

    CHECK(std::isnan(reading_of(nullptr, Channel::kLeft).value));
    CHECK(reading_of(&full.nodes[0], Channel::kLeft).value == -14 && reading_of(&full.nodes[0], Channel::kLeft).peak == -3.5);
    CHECK(std::isnan(reading_of(&full.nodes[0], Channel::kRds).peak));

    CHECK(position(kDbfsScale, -60) == 0 && position(kDbfsScale, 0) == 1 && position(kDbfsScale, -30) == 0.5 && position(kDbfsScale, -100) == 0);
    CHECK(position(kDbfsScale, NAN) == 0);
    CHECK(zone_of(kDbfsScale, -30) == Zone::kOk && zone_of(kDbfsScale, -10) == Zone::kWarn && zone_of(kDbfsScale, -1) == Zone::kOver);
    CHECK(zone_of(scale_of(Channel::kDeviation), 76) == Zone::kOver && zone_of(scale_of(Channel::kPilot), 9) == Zone::kOk);
    CHECK(zone_of(scale_of(Channel::kRds), 1) == Zone::kWarn);

    CHECK(fall_or_rise(0, 1, 40) == 1);
    CHECK(std::fabs(fall_or_rise(1, 0, 1000) - 0.65) < 1e-9);
    Needle needle;
    hold(needle, 0.8, 100, 40);
    hold(needle, 0.2, 1000, 40);
    CHECK(needle.held == 0.8);
    hold(needle, 0.2, 100 + kHoldMs + 100, 1000);
    CHECK(std::fabs(needle.held - 0.45) < 1e-9);

    Settings s;
    CHECK(s.meter_refresh_ms == 500 && meter_wait_ms(200, true, s) == 500);
    CHECK(meter_wait_ms(200, false, s) == 2000 && meter_wait_ms(404, false, s) == 30000 && meter_wait_ms(429, false, s) == 10000 && meter_wait_ms(0, false, s) == 2000);
    s.poll_seconds = 1;
    CHECK(meter_wait_ms(200, true, s) == 1000);
    CHECK(settings_from_json("{\"meter_refresh_ms\":250}").meter_refresh_ms == 250);
    CHECK(settings_from_json("{\"meter_refresh_ms\":100}").meter_refresh_ms == 500 && settings_from_json("{\"meter_refresh_ms\":9000}").meter_refresh_ms == 500);
    return g_failed == 0 ? 0 : 1;
}
