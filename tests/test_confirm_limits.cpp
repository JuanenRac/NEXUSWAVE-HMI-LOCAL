// NEXUSWAVE-HMI-LOCAL - limit and failure tests of the two-touch confirmation.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdint>
#include <cstdio>

#include "../core/confirm_action.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

int main() {
    // A new action is not armed.
    {
        nexuswave::ConfirmAction action(2000);
        CHECK(!action.armed());
    }
    // A second touch exactly at the end of the window still confirms.
    {
        nexuswave::ConfirmAction action(2000);
        CHECK(!action.touch(100));
        CHECK(action.touch(2100));
        CHECK(!action.armed());
    }
    // One millisecond after the window it does not confirm and arms again.
    {
        nexuswave::ConfirmAction action(2000);
        CHECK(!action.touch(100));
        CHECK(!action.touch(2101));
        CHECK(action.armed());
        // The late touch became the new first touch: its own window applies.
        CHECK(action.touch(4101));
    }
    // A confirmed action needs a new first touch before it confirms again.
    {
        nexuswave::ConfirmAction action(2000);
        CHECK(!action.touch(0));
        CHECK(action.touch(10));
        CHECK(!action.touch(20));
        CHECK(action.armed());
        CHECK(action.touch(30));
    }
    // A zero window only confirms a touch at the very same instant.
    {
        nexuswave::ConfirmAction action(0);
        CHECK(!action.touch(500));
        CHECK(action.touch(500));
        CHECK(!action.touch(600));
        CHECK(!action.touch(601));
    }
    // A clock that goes backwards never confirms (no unsigned wrap-around).
    {
        nexuswave::ConfirmAction action(2000);
        CHECK(!action.touch(5000));
        CHECK(!action.touch(4000));
        CHECK(action.armed());
    }
    // The first touch at time zero arms, and the largest window confirms far later.
    {
        nexuswave::ConfirmAction action(UINT32_MAX);
        CHECK(!action.touch(0));
        CHECK(action.touch(UINT32_MAX));
    }
    // Large 64-bit times do not overflow.
    {
        nexuswave::ConfirmAction action(2000);
        const std::uint64_t far = UINT64_MAX - 1000;
        CHECK(!action.touch(far));
        CHECK(action.touch(far + 1000));
    }
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
