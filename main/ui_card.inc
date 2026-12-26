// NEXUSWAVE-HMI-LOCAL - the microSD card on the screen page: save the settings of the screen, load them, and what a file would change before it is applied. The
// work is done outside (main/app_main.cpp, core/settings_file.hpp). Part of ui.cpp.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

std::string card_name(card::Key key) {
    const auto two = [](T first, T second) { return std::string(text(first)) + " - " + text(second); };
    switch (key) {
        case card::Key::Language: return text(T::kLanguage);
        case card::Key::Theme: return text(T::kTheme);
        case card::Key::Brightness: return text(T::kBrightness);
        case card::Key::WifiName: return text(T::kWifiName);
        case card::Key::WifiAddress: return two(T::kWifi, T::kFixedAddress);
        case card::Key::CableAddress: return two(T::kCable, T::kFixedAddress);
        case card::Key::ServerHost: return text(T::kServerHost);
        case card::Key::ServerPort: return text(T::kPort);
        case card::Key::Poll: return text(T::kRefresh);
        case card::Key::Stale: return text(T::kCardStale);
        case card::Key::MeterRefresh: return text(T::kMeterRefresh);
        case card::Key::UpdateGithub: return text(T::kFromGithub);
        case card::Key::UpdatePackage: return text(T::kFromPackage);
        case card::Key::OperatorActions: return text(T::kOperatorActions);
        case card::Key::OperatorIdle: return text(T::kIdleMinutes);
        case card::Key::EditRds: return text(T::kEditRdsSwitch);
        case card::Key::EditPower: return text(T::kEditPowerSwitch);
        case card::Key::Warnings: return text(T::kBannerSwitch);
        case card::Key::Redundancy: return text(T::kRedundancy);
        case card::Key::MenuAll: return text(T::kShowAll);
        case card::Key::RdsProfile: return std::string(text(T::kRds)) + " - " + text(T::kRdsProfile);
        case card::Key::ListenOn: return text(T::kListenAllow);
        case card::Key::ListenVolume: return text(T::kVolume);
    }
    return {};
}

std::string card_value(card::Key key, const std::string& value) {
    for (const card::Field& f : card::fields()) {
        if (f.key == key && f.kind == card::Kind::kFlag) return text(value == "1" ? T::kOn : T::kOff);
    }
    if (key == card::Key::Language) return kLanguageNames[static_cast<std::size_t>(std::atoi(value.c_str()))];
    if (key == card::Key::Theme) return kThemes[static_cast<std::size_t>(std::atoi(value.c_str()))].name;
    if (key == card::Key::RdsProfile) return rds_profile_name(std::atoi(value.c_str()));
    return value.empty() ? std::string("-") : value;
}

// What a good file would change, with "Apply" and "Cancel" above the list.
void card_preview_page(lv_obj_t* panel) {
    const std::shared_ptr<const card::Loaded> loaded = g_state.card.preview;
    title(panel, T::kCardPreview);
    lv_obj_t* buttons = row(panel);
    button(buttons, text(T::kCancel), false, [] {
        if (g_actions.card_cancel) g_actions.card_cancel();
    });
    button(buttons, text(T::kCardApply), true, [] {
        if (g_actions.card_apply) g_actions.card_apply();
    });
    lv_obj_t* list = card(panel, theme().border);
    for (const card::Change& change : loaded->changes) {
        // the cable is not offered by this firmware: its stored address changes nothing, so it is not listed
        if (change.key == card::Key::CableAddress && !g_state.has_cable) continue;
        if (change.key == card::Key::Language) {
            // the names of the languages have their own letters: the Latin font carries them
            lv_obj_t* line = row(list, 8);
            label(line, card_name(change.key) + ":", kSmall, theme().text);
            lv_obj_set_style_text_font(label(line, card_value(change.key, change.before), kSmall, theme().muted), &nw_font_latin_m, 0);
            label(line, "->", kSmall, theme().muted);
            lv_obj_set_style_text_font(label(line, card_value(change.key, change.after), kSmall, theme().text), &nw_font_latin_m, 0);
            continue;
        }
        card_line(list, card_name(change.key) + ":  " + card_value(change.key, change.before) + "  ->  " + card_value(change.key, change.after), theme().text);
    }
    const auto secret = [list](const std::string& name, card::Secret what) {
        if (what == card::Secret::Same) return;
        card_line(list, name + ":  " + text(what == card::Secret::Taken ? T::kCardTaken : T::kCardForgotten),
                  what == card::Secret::Taken ? theme().text : theme().warning);
    };
    secret(std::string("Wi-Fi - ") + text(T::kPassword), loaded->wifi_password);
    secret(text(T::kReadToken), loaded->token);
    for (const card::Key key : loaded->kept) card_line(list, card_name(key) + ":  " + text(T::kCardKept), theme().warning);
}

void card_section(lv_obj_t* panel) {
    lv_obj_t* holder = card(panel, theme().border);
    card_line(holder, text(T::kCardTitle), theme().text, kMedium);
    lv_obj_t* switches = row(holder, 8);
    switch_setting(switches, T::kCardEnabled, &Settings::card_enabled);
    if (!g_state.settings.card_enabled) return;
    switch_setting(switches, T::kCardPasswords, &Settings::card_passwords);
    card_line(holder, text(T::kCardNever), theme().muted);
    field(holder, T::kCardPass, g_card_pass, 620, true, card::kMaxPassphrase, [](const char* v) { g_card_pass = v; });
    lv_obj_t* buttons = row(holder);
    lv_obj_t* out = button(buttons, text(T::kCardExport), false, [] {
        hide_keyboard();
        const std::string passphrase = std::exchange(g_card_pass, std::string());
        if (g_actions.card_export) g_actions.card_export(passphrase);
    }, kSmall);
    lv_obj_t* in = button(buttons, text(T::kCardImport), false, [] {
        hide_keyboard();
        const std::string passphrase = std::exchange(g_card_pass, std::string());
        if (g_actions.card_import) g_actions.card_import(passphrase);
    }, kSmall);
    if (g_state.card.busy) {
        lv_obj_add_state(out, LV_STATE_DISABLED);
        lv_obj_add_state(in, LV_STATE_DISABLED);
        card_line(holder, text(T::kCardWorking), theme().text);
    } else if (g_state.card.note != T::kCount) {
        card_line(holder, text(g_state.card.note), g_state.card.failed ? theme().bad : theme().good, kMedium);
    }
}
