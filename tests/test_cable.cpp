// NEXUSWAVE-HMI-LOCAL - host tests of the changes over the cable with no account, the RDS station, the frequency and the adjustments of the processor.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "../core/operator_api.hpp"
#include "../core/processor_api.hpp"
#include "../core/settings.hpp"
#include "../core/station_api.hpp"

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

int main() {
    using namespace nexuswave;

    // no password as shipped; only over the cable and only while the computer offers it
    CHECK(Settings{}.usb_lock == cable::kLockNone && Settings{}.usb_pin.empty());
    CHECK(cable::free(cable::kLockNone, true, true, false));
    CHECK(!cable::free(cable::kLockNone, false, true, false) && !cable::free(cable::kLockNone, true, false, false));
    CHECK(!cable::free(cable::kLockPin, true, true, false) && cable::free(cable::kLockPin, true, true, true));
    CHECK(!cable::free(cable::kLockAccount, true, true, true));
    CHECK(settings_from_json("{\"usb_lock\":1}").usb_lock == cable::kLockAccount);   // a lost PIN does not open
    CHECK(settings_from_json("{\"usb_lock\":1,\"usb_pin\":\"2468\"}").usb_lock == cable::kLockPin);
    CHECK(!cable::valid_pin("123") && !cable::valid_pin("12345678a") && cable::valid_pin("1234"));

    cable::Door door;
    CHECK(!door.open() && !door.try_pin("1111", "2468", 0) && door.refused());
    CHECK(door.try_pin("2468", "2468", 1) && door.open() && !door.refused());
    door.close();
    for (int i = 0; i < cable::kTries; ++i) CHECK(!door.try_pin("0000", "2468", 100));
    CHECK(!door.try_pin("2468", "2468", 200));   // blocked for a while
    CHECK(door.try_pin("2468", "2468", 100 + cable::kBlockedMs));

    // the frequency as it is sent
    CHECK(frequency_code("98,5") == "98.50" && frequency_code("101.35") == "101.35" && frequency_code("108") == "108.00" && frequency_code("90.05") == "90.05");
    CHECK(frequency_code("").empty() && frequency_code("87.4").empty() && frequency_code("108.01").empty() && frequency_code("9x").empty() &&
          frequency_code("98.123").empty());
    const Order tune{OrderKind::kFrequency, "tx-1", "98.50"};
    CHECK(valid_order(tune) && order_path(tune) == "/api/v1/nodes/tx-1/frequency");
    CHECK(order_body(tune) == "{\"frequency_mhz\":98.50,\"confirm\":true}");
    CHECK(!valid_order({OrderKind::kFrequency, "tx-1", "98"}) && !role_may_send("operator", OrderKind::kFrequency) &&
          role_may_send("technician", OrderKind::kFrequency));

    // the RDS station: the lines it knows change, the others stay
    std::string text = "nexuswave-rds=1\npi=1234\nps=ONE\nclock=1\neon.pi=2222\neon.ps=OTHER\n";
    station::set(text, "ps", "TWO\nx");
    CHECK(station::get(text, "ps") == "TWOx");
    station::set(text, "ps", "TWO");
    station::set(text, "tp", "1");
    CHECK(text == "nexuswave-rds=1\ntp=1\npi=1234\nps=TWO\nclock=1\neon.pi=2222\neon.ps=OTHER\n");
    station::set(text, "pi", "");
    CHECK(station::get(text, "pi").empty() && station::problem_of(text) == station::Problem::kPi);
    station::set(text, "pi", "C1A2");
    CHECK(station::problem_of(text) == station::Problem::kNone);
    station::set(text, "af", "87.6,101.5");
    CHECK(station::problem_of(text) == station::Problem::kNone);
    station::set(text, "af", "87.6,87.6");
    CHECK(station::problem_of(text) == station::Problem::kAf);
    CHECK(!station::valid_af("87.5") && !station::valid_af("98") && !station::valid_af("98.1,") && station::valid_af(""));
    std::string sent;
    CHECK(station::parse_answer("{\"settings\":null}", sent) && sent.empty());
    CHECK(station::parse_answer("{\"settings\":\"nexuswave-rds=1\\npi=1234\\n\"}", sent) && station::get(sent, "pi") == "1234");
    CHECK(!station::parse_answer("{\"settings\":\"other\"}", sent) && !station::parse_answer("[]", sent));
    CHECK(station::problem_of(station::blank()) == station::Problem::kPi);

    // the adjustments of the processor
    std::array<double, processor::kParamCount> changed{};
    changed.fill(NAN);
    CHECK(processor::params_body(changed).empty());
    changed[0] = processor::stepped(processor::kParams[0], 0.0, 3);
    CHECK(processor::params_body(changed) == "{\"settings\":{\"input_gain_db\":1.5}}");
    CHECK(processor::stepped(processor::kParams[0], 23.5, 10) == 24.0);

    if (g_failed == 0) std::printf("cable: ok\n");
    return g_failed == 0 ? 0 : 1;
}
