// NEXUSWAVE-HMI-LOCAL - what the screen changes as Studio does (included by ui.cpp): the protection of the cable, the RDS station and the FM frequency.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

std::string g_pin_new, g_pin_try;                              // being typed
std::string g_mhz;                                             // being typed
std::string g_station_node, g_station_base, g_station_text;    // the station being edited: what the server sent last and what is typed

// Who may change things over the USB cable: chosen here, none from the factory.
void protection_card(lv_obj_t* panel) {
    if (!g_state.settings.use_usb || !g_state.usb_open) return;
    const int lock = g_state.settings.usb_lock;
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kLockTitle), theme().text, kMedium);
    const bool may = lock == cable::kLockNone ||
                     (g_state.session == Session::kSignedIn && (g_state.cable || edit::role_may_edit(g_state.operator_role)));
    if (may) {
        lv_obj_t* choice = row(o, 8);
        static constexpr T kNames[cable::kLockCount] = {T::kLockNone, T::kLockPin, T::kLockAccount};
        for (int i = 0; i < cable::kLockCount; ++i) {
            button(choice, text(kNames[i]), lock == i, [i] {
                if (i == cable::kLockPin && !cable::valid_pin(g_pin_new)) return redraw_later();
                g_draft = g_state.settings;
                g_draft.usb_lock = i;
                if (i == cable::kLockPin) g_draft.usb_pin = g_pin_new;
                g_pin_new.clear();
                save_draft();
            }, kSmall);
        }
        field(o, T::kPinDigits, g_pin_new, 320, true, 8, [](const char* v) { g_pin_new = v; });
    }
    if (lock == cable::kLockPin && !g_state.cable) {
        lv_obj_t* line = row(o, 12);
        field(line, T::kPinDigits, g_pin_try, 320, true, 8, [](const char* v) { g_pin_try = v; });
        button(line, text(T::kUnlock), true, [] {
            hide_keyboard();
            if (g_actions.unlock) g_actions.unlock(g_pin_try);
            g_pin_try.clear();
        }, kSmall);
        if (g_state.pin_refused) card_line(o, text(T::kWrongPin), theme().bad);
    }
    if (lock == cable::kLockPin && g_state.cable) {
        button(o, text(T::kLockNow), false, [] {
            if (g_actions.sign_out) g_actions.sign_out();
        }, kSmall);
    }
}

void station_field(lv_obj_t* parent, T name, const char* key, int width, std::uint32_t max) {
    field(parent, name, station::get(g_station_text, key), width, false, max, [key](const char* v) { station::set(g_station_text, key, v); });
}

T station_problem(station::Problem problem) {
    switch (problem) {
        case station::Problem::kPi: return T::kPiField;
        case station::Problem::kPs: return T::kPsField;
        case station::Problem::kPty: return T::kPtyField;
        case station::Problem::kRadiotext: return T::kRadiotextField;
        case station::Problem::kPtyn: return T::kPtynField;
        case station::Problem::kAf: return T::kAfField;
        default: return T::kBadText;
    }
}

// The RDS settings of the station of the chosen node, as the RDS editor of Studio sends them.
void station_card(lv_obj_t* panel) {
    const StationView& s = g_state.station;
    if (!s.loaded || s.node != g_node) return;
    const std::string from = s.text.empty() ? station::blank() : s.text;
    const bool typed = g_station_node == g_node && g_station_text != (g_station_base.empty() ? station::blank() : g_station_base);
    if (g_station_node != g_node || (!typed && g_station_base != s.text)) {
        g_station_node = g_node;
        g_station_base = s.text;
        g_station_text = from;
    }
    lv_obj_t* o = card(panel, theme().border);
    lv_obj_t* head = head_row(o, 8);
    lv_image_set_src(lv_image_create(head), rds_logo());
    label(head, text(T::kStation), kMedium, theme().text);
    if (s.text.empty()) card_line(o, text(T::kStationNew), theme().warning);
    lv_obj_t* first = row(o, 12);
    station_field(first, T::kPiField, "pi", 300, 4);
    station_field(first, T::kPsField, "ps", 300, 8);
    station_field(o, T::kRadiotextField, "radiotext", 720, 64);
    lv_obj_t* second = row(o, 12);
    station_field(second, T::kPtyField, "pty", 300, 2);
    station_field(second, T::kPtynField, "ptyn", 300, 8);
    station_field(o, T::kAfField, "af", 720, 150);
    static constexpr struct { const char* key; T name; } kFlags[] = {
        {"tp", T::kTrafficProgramme}, {"ta", T::kTrafficAnnouncement}, {"music", T::kMusic}, {"stereo", T::kStereo}};
    lv_obj_t* flags = row(o, 8);
    for (const auto& flag : kFlags) {
        const char* key = flag.key;
        const bool on = station::get(g_station_text, key) == "1";
        button(flags, std::string(text(flag.name)) + ": " + text(on ? T::kOn : T::kOff), on, [key, on] {
            station::set(g_station_text, key, on ? "0" : "1");
            changed();
        }, kSmall);
    }
    const station::Problem problem = station::problem_of(g_station_text);
    if (problem != station::Problem::kNone) card_line(o, std::string(text(T::kBadText)) + ": " + text(station_problem(problem)), theme().bad);
    notice_line(o);
    const bool armed = g_pending.armed("station", lv_tick_get());
    button(row(o, 8), text(armed ? T::kTouchAgain : T::kSendChanges), true, [] {
        if (station::problem_of(g_station_text) != station::Problem::kNone) return redraw_later();
        if (g_pending.touch("station", lv_tick_get()) && g_actions.send_station) g_actions.send_station(g_station_node, g_station_text);
        redraw_later();
    }, kSmall);
}

// The FM frequency of the transmitter of a node: two touches, as what starts or stops it.
void frequency_card(lv_obj_t* panel, const std::string& node) {
    if (!role_may_send(g_state.operator_role, OrderKind::kFrequency)) return;
    lv_obj_t* o = caution_card(panel);
    field(o, T::kFmFrequency, g_mhz, 300, false, 6, [](const char* v) { g_mhz = v; });
    const Order order{OrderKind::kFrequency, node, frequency_code(g_mhz)};
    if (!g_mhz.empty() && order.code.empty()) card_line(o, text(T::kBadFrequency), theme().bad);
    order_button(row(o, 8), T::kSendFrequency, order);
}
