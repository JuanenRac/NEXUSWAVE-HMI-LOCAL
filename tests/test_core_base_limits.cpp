// NEXUSWAVE-HMI-LOCAL - limit and failure tests of the command guard, the topic names and the health state.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdint>
#include <cstdio>
#include <string>

#include "../core/base/command_guard.hpp"
#include "../core/base/health.hpp"
#include "../core/base/topic.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using nexuswave::CommandGuard;
using nexuswave::CommandVerdict;
using nexuswave::Health;

int main() {
    // The last instant before the expiry is accepted; the expiry itself and later are not.
    {
        CommandGuard guard;
        CHECK(guard.check("a", 1000, 999) == CommandVerdict::kAccept);
        CHECK(guard.check("b", 1000, 1000) == CommandVerdict::kExpired);
        CHECK(guard.check("c", 1000, 1001) == CommandVerdict::kExpired);
    }
    // A request that expires at time zero is always expired.
    {
        CommandGuard guard;
        CHECK(guard.check("a", 0, 0) == CommandVerdict::kExpired);
    }
    // The 64-bit limits do not wrap.
    {
        CommandGuard guard;
        CHECK(guard.check("a", UINT64_MAX, UINT64_MAX - 1) == CommandVerdict::kAccept);
        CHECK(guard.check("b", UINT64_MAX, UINT64_MAX) == CommandVerdict::kExpired);
    }
    // An empty identifier is invalid, even when the request is also expired.
    {
        CommandGuard guard;
        CHECK(guard.check("", 1000, 0) == CommandVerdict::kInvalid);
        CHECK(guard.check("", 1000, 5000) == CommandVerdict::kInvalid);
    }
    // The same identifier twice is repeated, and an expired answer wins over a repeated one.
    {
        CommandGuard guard;
        CHECK(guard.check("a", 1000, 10) == CommandVerdict::kAccept);
        CHECK(guard.check("a", 1000, 20) == CommandVerdict::kRepeated);
        CHECK(guard.check("a", 1000, 1000) == CommandVerdict::kExpired);
    }
    // Refused requests are not remembered: an expired identifier is accepted once it is valid again.
    {
        CommandGuard guard;
        CHECK(guard.check("a", 100, 100) == CommandVerdict::kExpired);
        CHECK(guard.check("a", 200, 100) == CommandVerdict::kAccept);
        CHECK(guard.check("a", 200, 101) == CommandVerdict::kRepeated);
    }
    // Identifiers are compared byte by byte: a trailing newline or a different case is another identifier.
    {
        CommandGuard guard;
        CHECK(guard.check("a", 1000, 0) == CommandVerdict::kAccept);
        CHECK(guard.check("a\n", 1000, 0) == CommandVerdict::kAccept);
        CHECK(guard.check("A", 1000, 0) == CommandVerdict::kAccept);
        CHECK(guard.check(" a", 1000, 0) == CommandVerdict::kAccept);
        CHECK(guard.check("a\n", 1000, 0) == CommandVerdict::kRepeated);
    }
    // It remembers exactly the last 32 accepted identifiers; the oldest one is forgotten first.
    {
        CommandGuard guard;
        for (int index = 0; index < 32; ++index) {
            CHECK(guard.check("id" + std::to_string(index), 1000, 0) == CommandVerdict::kAccept);
        }
        // Refused requests do not use up a slot.
        CHECK(guard.check("id0", 1000, 0) == CommandVerdict::kRepeated);
        CHECK(guard.check("id31", 1000, 0) == CommandVerdict::kRepeated);
        CHECK(guard.check("late", 10, 10) == CommandVerdict::kExpired);
        CHECK(guard.check("id0", 1000, 0) == CommandVerdict::kRepeated);
        // The 33rd accepted identifier replaces the first one only.
        CHECK(guard.check("id32", 1000, 0) == CommandVerdict::kAccept);
        CHECK(guard.check("id1", 1000, 0) == CommandVerdict::kRepeated);
        CHECK(guard.check("id31", 1000, 0) == CommandVerdict::kRepeated);
        CHECK(guard.check("id32", 1000, 0) == CommandVerdict::kRepeated);
        CHECK(guard.check("id0", 1000, 0) == CommandVerdict::kAccept);
        // Accepting the forgotten identifier again replaced the next oldest one.
        CHECK(guard.check("id1", 1000, 0) == CommandVerdict::kAccept);
    }
    // Topic names: the node identifier must be a single, wildcard-free level.
    CHECK(nexuswave::topic("node", "status") == "nexuswave/node/status");
    CHECK(nexuswave::topic("node", "audio.level") == "nexuswave/node/audio/level");
    CHECK(nexuswave::topic("node", "a.b.c") == "nexuswave/node/a/b/c");
    CHECK(nexuswave::topic("node", "").empty() == false);
    CHECK(nexuswave::topic("node", "") == "nexuswave/node/");
    CHECK(nexuswave::topic("", "status").empty());
    CHECK(nexuswave::topic("a/b", "status").empty());
    CHECK(nexuswave::topic("+", "status").empty());
    CHECK(nexuswave::topic("#", "status").empty());
    CHECK(nexuswave::topic("a#", "status").empty());
    CHECK(nexuswave::topic("+a", "status").empty());
    CHECK(nexuswave::topic("a/", "status").empty());
    CHECK(nexuswave::topic("/a", "status").empty());
    // Every dot of the channel becomes a slash, including a leading, a trailing and a repeated one.
    CHECK(nexuswave::topic("node", ".x") == "nexuswave/node//x");
    CHECK(nexuswave::topic("node", "x.") == "nexuswave/node/x/");
    CHECK(nexuswave::topic("node", "a..b") == "nexuswave/node/a//b");
    // A wildcard or a control character in the node identifier or the channel gives no topic.
    CHECK(nexuswave::topic("node", "a\n").empty());
    CHECK(nexuswave::topic("node", "a+b").empty());
    CHECK(nexuswave::topic("node", "a.#").empty());
    CHECK(nexuswave::topic("node", std::string("a\0b", 3)).empty());
    CHECK(nexuswave::topic("no\tde", "status").empty());
    CHECK(nexuswave::topic("node\x7f", "status").empty());
    // Health: names, the worst-of rule and an unknown value.
    CHECK(std::string(nexuswave::health_name(Health::kOk)) == "ok");
    CHECK(std::string(nexuswave::health_name(Health::kDegraded)) == "degraded");
    CHECK(std::string(nexuswave::health_name(Health::kFault)) == "fault");
    CHECK(std::string(nexuswave::health_name(static_cast<Health>(99))) == "unknown");
    CHECK(std::string(nexuswave::health_name(static_cast<Health>(-1))) == "unknown");
    const Health all[] = {Health::kOk, Health::kDegraded, Health::kFault};
    for (const Health a : all) {
        CHECK(nexuswave::worst(a, a) == a);
        CHECK(nexuswave::worst(a, Health::kFault) == Health::kFault);
        CHECK(nexuswave::worst(Health::kFault, a) == Health::kFault);
        CHECK(nexuswave::worst(a, Health::kOk) == a);
        CHECK(nexuswave::worst(Health::kOk, a) == a);
        for (const Health b : all) {
            CHECK(nexuswave::worst(a, b) == nexuswave::worst(b, a));
        }
    }
    CHECK(nexuswave::worst(Health::kOk, Health::kDegraded) == Health::kDegraded);
    CHECK(nexuswave::worst(Health::kDegraded, Health::kFault) == Health::kFault);
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
