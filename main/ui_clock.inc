// NEXUSWAVE-HMI-LOCAL - the page of the clock, reached from the time in the corner: the time zone, the internet time of the server and its time server.
// The server keeps them and decides; the screen only asks.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

std::string g_clock_region;   // chosen and waiting for the place
std::string g_clock_server;   // as typed

void send_clock(const std::string& body) {
    if (g_actions.change_clock) g_actions.change_clock(body);
}

bool dropdown_open(lv_obj_t* parent) {
    if (parent == nullptr) return false;
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(parent); ++i) {
        lv_obj_t* child = lv_obj_get_child(parent, static_cast<std::int32_t>(i));
        if ((lv_obj_check_type(child, &lv_dropdown_class) && lv_dropdown_is_open(child)) || dropdown_open(child)) return true;
    }
    return false;
}

std::string clock_print() {
    const clock::State& c = g_state.clock;
    return std::to_string(c.ok * 8 + c.synced * 4 + c.internet * 2 + (g_state.clock_minute >= 0)) + c.zone_chosen + c.zone + c.machine_zone + c.ntp_server +
           std::to_string(g_state.zones == nullptr ? 0 : g_state.zones->size()) + g_clock_region + std::to_string(static_cast<int>(g_state.session)) +
           g_state.operator_role + std::to_string(static_cast<int>(g_state.notice));
}

lv_obj_t* clock_choice(lv_obj_t* parent, const std::vector<std::string>& options, std::size_t chosen, bool may) {
    std::string all;
    for (const std::string& option : options) all += all.empty() ? option : "\n" + option;
    lv_obj_t* pick = lv_dropdown_create(parent);
    lv_dropdown_set_options(pick, all.c_str());
    lv_dropdown_set_selected(pick, static_cast<std::uint32_t>(chosen));
    lv_obj_set_width(pick, (kContentWidth - 14) / 2);
    lv_obj_set_style_text_font(pick, font(kMedium), LV_PART_MAIN);
    lv_obj_set_style_text_font(pick, &lv_font_montserrat_24, LV_PART_INDICATOR);
    lv_obj_set_style_text_font(lv_dropdown_get_list(pick), font(kMedium), 0);
    for (lv_obj_t* part : {pick, lv_dropdown_get_list(pick)}) {
        lv_obj_set_style_bg_color(part, color(theme().card), 0);
        lv_obj_set_style_text_color(part, color(theme().text), 0);
        lv_obj_set_style_border_color(part, color(theme().border), 0);
    }
    if (!may) lv_obj_add_state(pick, LV_STATE_DISABLED);
    return pick;
}

struct ClockChoices {
    std::vector<std::string> names;
};

void on_clock_choice(lv_event_t* e) {
    const ClockChoices* choices = static_cast<const ClockChoices*>(lv_event_get_user_data(e));
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        delete choices;
        return;
    }
    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return;
    const std::uint32_t chosen = lv_dropdown_get_selected(static_cast<lv_obj_t*>(lv_event_get_target(e)));
    if (chosen > choices->names.size()) return;
    const std::string value = chosen == 0 ? std::string() : choices->names[chosen - 1];
    if (!value.empty() && value != "UTC") {
        g_clock_region = value;   // a region: the place is chosen next
    } else {
        g_clock_region.clear();
        send_clock("{\"zone\":" + json::quote(value) + "}");
    }
    redraw_later();
}

void clock_page(lv_obj_t* panel) {
    title(panel, T::kClockTitle);
    const clock::State& c = g_state.clock;
    if (!c.ok) return note(panel, T::kClockUnsynced), void();
    if (g_state.clock_minute >= 0) {
        wrapped(panel, clock::words(g_state.clock_minute) + "  " + c.zone, kMedium, theme().text, kContentWidth);
    }
    if (g_state.clock_minute < 0 || !c.synced) wrapped(panel, text(T::kClockUnsynced), kSmall, theme().warning, kContentWidth);
    const bool may = g_state.session == Session::kSignedIn && edit::role_may_edit(g_state.operator_role);
    if (!may) wrapped(panel, text(g_state.session == Session::kSignedIn ? T::kRoleCannot : T::kSignInFirst), kSmall, theme().warning, kContentWidth);
    if (g_state.notice == Notice::kRefused) wrapped(panel, text(T::kClockRefused), kSmall, theme().bad, kContentWidth);

    note(panel, T::kClockZone);
    lv_obj_t* line = row(panel);
    static const std::vector<std::string> none;
    const std::vector<std::string>& zones = g_state.zones == nullptr ? none : *g_state.zones;
    const std::vector<std::string> areas = clock::regions(zones);
    const std::string region = !g_clock_region.empty() ? g_clock_region : c.zone_chosen.empty() ? std::string() : clock::region_of(c.zone_chosen);
    // the first choice is the zone of the computer, as shipped
    std::vector<std::string> first = {std::string(text(T::kClockAuto)) + ": " + c.machine_zone};
    first.insert(first.end(), areas.begin(), areas.end());
    std::size_t at = 0;
    for (std::size_t i = 0; i < areas.size(); ++i) if (areas[i] == region) at = i + 1;
    lv_obj_add_event_cb(clock_choice(line, first, at, may), on_clock_choice, LV_EVENT_ALL, new ClockChoices{areas});
    if (at > 0 && region != "UTC") {
        const std::vector<std::string> places = clock::zones_of(zones, region);
        std::vector<std::string> names = {"..."};
        std::size_t here = 0;
        for (std::size_t i = 0; i < places.size(); ++i) {
            names.push_back(clock::place(places[i]));
            if (places[i] == c.zone_chosen) here = i + 1;
        }
        lv_obj_t* pick = clock_choice(line, names, here, may);
        lv_obj_add_event_cb(pick, [](lv_event_t* e) {
            const ClockChoices* choices = static_cast<const ClockChoices*>(lv_event_get_user_data(e));
            if (lv_event_get_code(e) == LV_EVENT_DELETE) {
                delete choices;
                return;
            }
            if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return;
            const std::uint32_t chosen = lv_dropdown_get_selected(static_cast<lv_obj_t*>(lv_event_get_target(e)));
            if (chosen < 1 || chosen > choices->names.size()) return;
            g_clock_region.clear();
            send_clock("{\"zone\":" + json::quote(choices->names[chosen - 1]) + "}");
        }, LV_EVENT_ALL, new ClockChoices{places});
    }

    // where the time comes from: the one in use is filled
    note(panel, T::kClockSource);
    lv_obj_t* sources = row(panel);
    for (const bool internet : {true, false}) {
        lv_obj_t* source = icon_button(sources, internet ? LV_SYMBOL_WIFI : LV_SYMBOL_DRIVE, text(internet ? T::kClockInternet : T::kClockComputer), c.internet == internet,
                                       [internet] { send_clock(internet ? "{\"internet\":true}" : "{\"internet\":false}"); }, kMedium);
        if (!may) lv_obj_add_state(source, LV_STATE_DISABLED);
    }
    if (!c.internet) return;
    g_clock_server = c.ntp_server;
    lv_obj_t* server = row(panel);
    field(server, T::kClockServer, c.ntp_server, 560, false, 120, [](const char* typed) { g_clock_server = typed; });
    lv_obj_t* keep = button(server, LV_SYMBOL_SAVE, false, [] {
        if (!g_clock_server.empty()) send_clock("{\"ntp_server\":" + json::quote(g_clock_server) + "}");
    }, kMedium);
    lv_obj_set_style_text_font(lv_obj_get_child(keep, 0), &lv_font_montserrat_24, 0);
    if (!may) lv_obj_add_state(keep, LV_STATE_DISABLED);
}
