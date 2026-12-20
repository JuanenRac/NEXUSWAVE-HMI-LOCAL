// NEXUSWAVE-HMI-LOCAL - tests of the core.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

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
    nexuswave::ConfirmAction action(2000);
    CHECK(!action.touch(0));
    CHECK(action.armed());
    CHECK(action.touch(1000));
    CHECK(!action.armed());
    CHECK(!action.touch(5000));
    CHECK(!action.touch(9000));
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
