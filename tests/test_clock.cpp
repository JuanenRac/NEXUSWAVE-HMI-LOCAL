// NEXUSWAVE-HMI-LOCAL - the clock of the screen: no time without a trustworthy source, the time of the zone and the zones.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdio>
#include <string>

#include "../core/clock_api.hpp"

namespace {

int g_failures = 0;

void check(bool good, const char* what) {
    if (!good) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main() {
    namespace clock = nexuswave::clock;
    // 2026-06-01 10:30:00 UTC, two hours ahead with summer time
    const clock::State good = clock::parse(
        "{\"synced\":true,\"utc_ms\":1780309800000,\"zone\":\"Europe/Madrid\",\"zone_chosen\":\"\",\"machine_zone\":\"Europe/Madrid\","
        "\"offset_minutes\":120,\"internet\":true,\"ntp_server\":\"pool.ntp.org\"}",
        5000);
    check(good.ok && good.synced && good.internet, "the answer is read");
    check(clock::words(clock::minute(good, 5000)) == "12:30", "the time of the zone");
    check(clock::words(clock::minute(good, 65000)) == "12:31", "the screen counts on");
    check(clock::minute(good, 5000 + clock::kOldMs + 1) == -1, "an old answer gives no time");

    const clock::State lost = clock::parse("{\"synced\":false,\"utc_ms\":null,\"offset_minutes\":0}", 0);
    check(lost.ok && !lost.synced && clock::minute(lost, 0) == -1, "no time is made up");
    check(!clock::parse("", 0).ok && !clock::parse("{\"error\":\"x\"}", 0).ok, "a server without a clock");
    const clock::State own = clock::parse("{\"synced\":false,\"utc_ms\":1780309800000,\"offset_minutes\":0,\"internet\":false}", 0);
    check(!own.synced && !own.internet && clock::words(clock::minute(own, 0)) == "10:30", "the time of the computer is shown and said not to be synchronised");
    check(clock::words(-1).empty(), "nothing is written without a time");

    const auto zones = clock::parse_zones("{\"zones\":[\"UTC\",\"Europe/Madrid\",\"Europe/Paris\",\"America/Argentina/Salta\",4]}");
    check(zones.size() == 4, "the zones");
    check(clock::regions(zones).size() == 3, "the regions");
    check(clock::zones_of(zones, "Europe").size() == 2, "the places of a region");
    check(clock::place("America/Argentina/Salta") == "Argentina/Salta" && clock::place("UTC") == "UTC", "the place");
    return g_failures == 0 ? 0 : 1;
}
