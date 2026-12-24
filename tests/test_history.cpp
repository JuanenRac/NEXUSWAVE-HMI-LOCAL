// NEXUSWAVE-HMI-LOCAL - host tests of the last minute of the meter readings.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cmath>
#include <cstdio>

#include "../core/history.hpp"

static int failures = 0;
#define CHECK(x)                                              \
    do {                                                      \
        if (!(x)) {                                           \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); \
            ++failures;                                       \
        }                                                     \
    } while (0)

int main() {
    using namespace nexuswave;

    Trace trace;
    CHECK(!trace.any() && std::isnan(trace.at(kHistoryPoints - 1)));
    trace.push(-12.5);
    CHECK(trace.any() && trace.at(kHistoryPoints - 1) == -12.5 && std::isnan(trace.at(0)));
    trace.push(NAN);   // a second without a reading stays a gap
    CHECK(std::isnan(trace.at(kHistoryPoints - 1)) && trace.at(kHistoryPoints - 2) == -12.5);
    for (std::size_t i = 0; i < kHistoryPoints; ++i) trace.push(NAN);
    CHECK(!trace.any());
    CHECK(std::isnan(trace.at(kHistoryPoints)));

    HistoryClock clock;
    CHECK(clock.steps(5000) == 1);
    CHECK(clock.steps(5999) == 0);
    CHECK(clock.steps(6000) == 1);
    CHECK(clock.steps(8500) == 2);
    CHECK(clock.steps(9000) == 1);
    CHECK(clock.steps(900000) == kHistoryPoints);
    clock.clear();
    CHECK(clock.steps(0xFFFFFF00u) == 1);
    CHECK(clock.steps(0x00000400u) == 1);   // the tick counter wrapped

    std::printf("HISTORY=%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
