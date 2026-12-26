// NEXUSWAVE-HMI-LOCAL host tests: the catalogue of alarm and reason texts, the simulated mark and the reading of the main and backup chains.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdio>
#include <cstring>
#include <string>

#include "../core/alarm_text.hpp"
#include "../core/redundancy_api.hpp"
#include "../core/settings.hpp"

namespace {
int failures = 0;
#define CHECK(condition)                                               \
    do {                                                               \
        if (!(condition)) {                                            \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition);   \
            ++failures;                                                \
        }                                                              \
    } while (false)
}  // namespace

int main() {
    using namespace nexuswave;

    for (int language = 0; language < kLanguageCount; ++language) {
        for (const char* code : kAlarmCodes) {
            CHECK(alarm_title(code, language) != nullptr && std::strlen(alarm_title(code, language)) > 0);
            CHECK(alarm_action(code, language) != nullptr && std::strlen(alarm_action(code, language)) > 0);
        }
        for (const char* code : kReasonCodes) CHECK(reason_text(code, language) != nullptr && std::strlen(reason_text(code, language)) > 0);
    }
    CHECK(std::string(alarm_title("level_silence", 1)) == "Silencio en el audio");
    CHECK(std::string(alarm_title("level_silence", 99)) == "Silence on the audio");
    CHECK(alarm_title("something_else", 0) == nullptr && alarm_action("", 0) == nullptr && reason_text("something_else", 0) == nullptr);

    CHECK(alarms_route(1) == "/api/v1/alarms?lang=es" && alarms_route(7) == "/api/v1/alarms?lang=pt" && alarms_route(99) == "/api/v1/alarms?lang=en");

    bool simulated = false;
    CHECK(without_simulated_mark("Level lost [simulated]", simulated) == "Level lost" && simulated);
    CHECK(without_simulated_mark("Level lost (simulated)", simulated) == "Level lost" && simulated);
    CHECK(without_simulated_mark("[simulated]", simulated).empty() && simulated);
    CHECK(without_simulated_mark("A simulated test", simulated) == "A simulated test" && !simulated);
    CHECK(without_simulated_mark("", simulated).empty() && !simulated);

    const std::string answer =
        "{\"chains\":[{\"chain_id\":\"fm-1\",\"active\":\"backup\",\"mode\":\"manual\",\"locks\":[\"flapping\"],\"term\":3,\"time_ms\":5,"
        "\"legs\":[{\"leg\":\"main\",\"health\":\"failed\",\"usable\":false,\"reasons\":[\"silence\"]},"
        "{\"leg\":\"backup\",\"health\":\"ok\",\"usable\":true,\"reasons\":[]}]}],\"simulated\":true}";
    const Redundancy read = parse_redundancy(answer);
    CHECK(read.ok && read.simulated && read.total == 1 && read.chains.size() == 1);
    if (read.ok && !read.chains.empty()) {
        const RedundancyChain& chain = read.chains.front();
        CHECK(chain.id == "fm-1" && chain.on_backup && chain.manual && chain.locks.size() == 1 && chain.legs.size() == 2);
        CHECK(chain.legs.size() == 2 && !chain.legs[0].backup && chain.legs[0].health == "failed" && chain.legs[0].reasons.size() == 1 && chain.legs[1].backup);
    }
    CHECK(parse_redundancy("{\"chains\":[],\"simulated\":false}").ok);
    CHECK(!parse_redundancy("{\"chains\":[],\"simulated\":\"no\"}").ok);
    CHECK(!parse_redundancy("{\"chains\":[{\"chain_id\":\"fm-1\",\"active\":\"both\"}],\"simulated\":false}").ok);
    CHECK(!parse_redundancy("not a document").ok);

    Settings settings;
    CHECK(settings.show_redundancy);
    settings.show_redundancy = false;
    CHECK(!settings_from_json(settings_to_json(settings)).show_redundancy);
    CHECK(settings_from_json("{}").show_redundancy);

    if (failures == 0) std::printf("alarm_text: OK\n");
    return failures == 0 ? 0 : 1;
}
