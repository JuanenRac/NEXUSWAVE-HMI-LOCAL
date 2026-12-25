// NEXUSWAVE-HMI-LOCAL - tests of what the screen changes: reading, the body sent back, the checks and the time of the server.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdio>
#include <string>

#include "../core/edit_api.hpp"
#include "../core/settings.hpp"

using namespace nexuswave;

namespace {
int g_failed = 0;
#define CHECK(condition)                                               \
    do {                                                               \
        if (!(condition)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #condition); \
            ++g_failed;                                                \
        }                                                              \
    } while (false)

const char* const kRds = R"({"clock_ok":true,"slot":null,"ps":["A","B"],"radiotext":"x","programme":{"enabled":false,"off":[],"settings":"nexuswave-rds=1\n","radiotext":[],"ps":[],
"language":"en","frequency_mhz":null,"slots":[],"override":null,"sources":[],"interrupts":[],"text_case":"keep","replace":[],"delay_s":0}})";
const char* const kPower = R"({"clock_ok":true,"level_w":null,"reason":null,"programme":{"enabled":false,"max_w":100,"default_w":50,"ramp_s":0,"slots":[],"override":null}})";

void reads_and_writes_whole() {
    const edit::Doc doc = edit::parse_doc(kRds, edit::Target::kRds);
    CHECK(doc.ok);
    CHECK(doc.ps == "A | B");
    CHECK(!doc.has_level);
    // what the screen does not show goes back as it was
    CHECK(doc.written.find(R"("settings":"nexuswave-rds=1\n")") != std::string::npos);
    CHECK(doc.written.find(R"("frequency_mhz":null)") != std::string::npos);
    CHECK(edit::write(doc.programme) == doc.written);
    CHECK(!edit::parse_doc("{}", edit::Target::kRds).ok);
    CHECK(!edit::parse_doc(kRds, edit::Target::kNone).ok);
}

void changes() {
    json::Value p = edit::parse_doc(kRds, edit::Target::kRds).programme;
    edit::toggle_word(p, "off", "ps");
    CHECK(edit::has_word(p, "off", "ps"));
    edit::toggle_word(p, "off", "ps");
    CHECK(!edit::has_word(p, "off", "ps"));
    edit::list(p, "ps").items.push_back(edit::new_name());
    edit::list(p, "radiotext").items.push_back(edit::new_radiotext());
    edit::list(p, "slots").items.push_back(edit::new_rds_slot("S1"));
    CHECK(edit::problem_of(p, edit::Target::kRds) == edit::Problem::kNone);
    // a new slot rules nothing until it is switched on
    CHECK(!edit::list(p, "slots").items[0].bool_or("enabled", true));
    json::Value& slot = edit::list(p, "slots").items[0];
    edit::toggle_day(slot, 0);
    CHECK(edit::has_day(slot, 0));
    edit::set(slot, "from", edit::text("25:00"));
    CHECK(edit::problem_of(p, edit::Target::kRds) == edit::Problem::kTime);
    edit::set(slot, "from", edit::text("07:30"));
    edit::set(slot, "date_from", edit::text("24/12"));
    CHECK(edit::problem_of(p, edit::Target::kRds) == edit::Problem::kDate);
    edit::drop(slot, "date_from");
    edit::list(p, "slots").items.push_back(edit::new_rds_slot("S1"));
    CHECK(edit::problem_of(p, edit::Target::kRds) == edit::Problem::kName);
    edit::list(p, "slots").items.pop_back();
    edit::set(edit::list(p, "ps").items[0], "seconds", edit::number(1));
    CHECK(edit::problem_of(p, edit::Target::kRds) == edit::Problem::kSeconds);
}

void power_never_over_the_maximum() {
    json::Value p = edit::parse_doc(kPower, edit::Target::kPower).programme;
    CHECK(edit::problem_of(p, edit::Target::kPower) == edit::Problem::kNone);
    edit::list(p, "slots").items.push_back(edit::new_power_slot());
    edit::set(edit::list(p, "slots").items[0], "power_w", edit::number(101));
    CHECK(edit::problem_of(p, edit::Target::kPower) == edit::Problem::kAboveMax);
    edit::list(p, "slots").items.clear();
    json::Value choice = edit::object();
    edit::set(choice, "power_w", edit::number(200));
    edit::set(p, "override", choice);
    CHECK(edit::problem_of(p, edit::Target::kPower) == edit::Problem::kAboveMax);
    edit::set(p, "override", edit::null());
    edit::set(p, "default_w", edit::null());
    CHECK(edit::problem_of(p, edit::Target::kPower) == edit::Problem::kAboveMax);
}

void paths_roles_numbers_and_time() {
    CHECK(edit::path_of(edit::Target::kRds, "rds-sim") == "/api/v1/nodes/rds-sim/rds-live");
    CHECK(edit::path_of(edit::Target::kPower, "tx-1") == "/api/v1/nodes/tx-1/power-schedule");
    CHECK(edit::path_of(edit::Target::kPower, "../x").empty());
    CHECK(edit::role_may_edit("technician"));
    CHECK(!edit::role_may_edit("operator"));
    CHECK(edit::typed_number("12,5") == 12.5);
    CHECK(!std::isfinite(edit::typed_number("1x")));
    CHECK(edit::http_date_ms("Thu, 01 Jan 2026 00:00:00 GMT") == 1767225600000);
    CHECK(edit::http_date_ms("Tue, 29 Feb 2028 12:30:15 GMT") == 1835440215000);
    CHECK(edit::http_date_ms("yesterday") == 0);
}

void the_editors_are_on_from_the_factory_and_the_orders_stay_off() {
    const Settings fresh;
    CHECK(fresh.edit_rds);
    CHECK(fresh.edit_power);
    CHECK(!fresh.operator_actions);
    // Settings saved without the two switches take the factory value; a switch turned off stays off.
    CHECK(settings_from_json("{}").edit_rds && settings_from_json("{}").edit_power);
    Settings off = fresh;
    off.edit_rds = false;
    const Settings back = settings_from_json(settings_to_json(off));
    CHECK(!back.edit_rds);
    CHECK(back.edit_power);
}
}  // namespace

int main() {
    reads_and_writes_whole();
    changes();
    power_never_over_the_maximum();
    paths_roles_numbers_and_time();
    the_editors_are_on_from_the_factory_and_the_orders_stay_off();
    std::printf(g_failed == 0 ? "edit_api: all passed\n" : "edit_api: %d failed\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
