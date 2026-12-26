// NEXUSWAVE-HMI-LOCAL - host tests of the side menu: no entry is ever out of reach.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdio>

#include "../core/menu_model.hpp"
#include "../core/settings.hpp"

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

    // every mix of what may be at work: "show all" and an unknown equipment list everything
    for (int bits = 0; bits < 64; ++bits) {
        const Activity a{(bits & 1) != 0, (bits & 2) != 0, (bits & 4) != 0, (bits & 8) != 0, (bits & 16) != 0, (bits & 32) != 0};
        for (const Menu entry : kMenuOrder) {
            CHECK(listed(entry, a, true));
            if (!a.known) CHECK(listed(entry, a, false));
        }
        CHECK(listed(Menu::kStatus, a, false) && listed(Menu::kAlarms, a, false) && listed(Menu::kEquipment, a, false));
        if (!a.known) CHECK(!hides_something(a));
    }

    const Activity audio_only{true, true, false, false, true};
    CHECK(listed(Menu::kAudio, audio_only, false) && listed(Menu::kTransmitter, audio_only, false));
    CHECK(!listed(Menu::kMpx, audio_only, false) && !listed(Menu::kRds, audio_only, false));
    CHECK(hides_something(audio_only));
    const Activity composite{true, false, true, false, false};
    CHECK(listed(Menu::kMpx, composite, false) && listed(Menu::kRds, composite, false));
    CHECK(!listed(Menu::kAudio, composite, false) && !listed(Menu::kTransmitter, composite, false));

    const Activity with_processor{true, false, false, false, false, true};
    CHECK(listed(Menu::kProcessor, with_processor, false) && !listed(Menu::kProcessor, audio_only, false));

    // the choice is kept, and a new screen starts with only what is at work
    CHECK(!Settings{}.show_all_menu && !settings_from_json("{}").show_all_menu);
    Settings all;
    all.show_all_menu = true;
    CHECK(settings_from_json(settings_to_json(all)).show_all_menu);

    std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}
