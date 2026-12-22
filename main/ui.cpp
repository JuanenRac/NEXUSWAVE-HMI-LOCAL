// NEXUSWAVE-HMI-LOCAL - the screen (see ui.hpp). One header, and under it the status of the chain or a page of the settings.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "ui.hpp"

#include <cstdio>
#include <cstdlib>
#include <utility>

#include "confirm_action.hpp"
#include "screen_text.hpp"
#include "themes.hpp"
#include "fonts/fonts.h"

namespace nexuswave::ui {
namespace {

constexpr int kWidth = 1024;
constexpr int kHeight = 600;
constexpr int kHeaderHeight = 72;
constexpr int kMenuWidth = 230;
constexpr std::uint32_t kConfirmWindowMs = 5000;

State g_state;
Actions g_actions;
Settings g_draft;          // what the forms hold until Save
Page g_page = Page::kStatus;
lv_obj_t* g_keyboard = nullptr;
lv_obj_t* g_area = nullptr;   // the page under the header
std::string g_drawn;          // what the drawn page was made from
int g_address_of = 1;         // which fixed address the network page edits: 0 cable, 1 Wi-Fi
ConfirmAction g_confirm(kConfirmWindowMs);

void draw();

const Theme& theme() { return theme_of(g_state.settings.theme); }
int language() { return g_state.settings.language; }
const char* text(T key) { return tr(key, language()); }
lv_color_t color(std::uint32_t value) { return lv_color_hex(value); }

enum Size { kSmall, kMedium, kLarge };

const lv_font_t* font(Size size) {
    const int l = language();
    if (l == 5) return size == kSmall ? &nw_font_ja_s : size == kMedium ? &nw_font_ja_m : &nw_font_ja_l;
    if (l == 6) return size == kSmall ? &nw_font_zh_s : size == kMedium ? &nw_font_zh_m : &nw_font_zh_l;
    return size == kSmall ? &nw_font_latin_s : size == kMedium ? &nw_font_latin_m : &nw_font_latin_l;
}

lv_obj_t* box(lv_obj_t* parent, std::uint32_t background, bool border) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, color(background), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    if (border) {
        lv_obj_set_style_border_color(o, color(theme().border), 0);
        lv_obj_set_style_border_width(o, 1, 0);
        lv_obj_set_style_radius(o, 10, 0);
    }
    return o;
}

lv_obj_t* label(lv_obj_t* parent, const std::string& words, Size size, std::uint32_t ink) {
    lv_obj_t* o = lv_label_create(parent);
    lv_label_set_text(o, words.c_str());
    lv_obj_set_style_text_font(o, font(size), 0);
    lv_obj_set_style_text_color(o, color(ink), 0);
    return o;
}

lv_obj_t* wrapped(lv_obj_t* parent, const std::string& words, Size size, std::uint32_t ink, int width) {
    lv_obj_t* o = label(parent, words, size, ink);
    lv_obj_set_width(o, width);
    lv_label_set_long_mode(o, LV_LABEL_LONG_WRAP);
    return o;
}

using Handler = std::function<void()>;

void on_delete(lv_event_t* e) { delete static_cast<Handler*>(lv_event_get_user_data(e)); }
void on_click(lv_event_t* e) {
    const Handler handler = *static_cast<Handler*>(lv_event_get_user_data(e));   // a copy: the handler may delete the button
    handler();
}

// A redraw asked from the button that is being pressed waits until its event ends.
void redraw_later() {
    g_drawn.clear();
    lv_async_call([](void*) { draw(); }, nullptr);
}

lv_obj_t* button(lv_obj_t* parent, const std::string& words, bool strong, Handler handler, Size size = kMedium) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_style_bg_color(b, color(strong ? theme().accent : theme().card), 0);
    lv_obj_set_style_border_color(b, color(theme().accent), 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_hor(b, 18, 0);
    lv_obj_set_style_pad_ver(b, 10, 0);
    lv_obj_t* l = label(b, words, size, strong ? theme().accent_text : theme().text);
    lv_obj_center(l);
    Handler* stored = new Handler(std::move(handler));
    lv_obj_add_event_cb(b, on_click, LV_EVENT_CLICKED, stored);
    lv_obj_add_event_cb(b, on_delete, LV_EVENT_DELETE, stored);
    return b;
}

void hide_keyboard() {
    if (g_keyboard != nullptr) lv_obj_add_flag(g_keyboard, LV_OBJ_FLAG_HIDDEN);
}

bool keyboard_open() { return g_keyboard != nullptr && !lv_obj_has_flag(g_keyboard, LV_OBJ_FLAG_HIDDEN); }

struct Field {
    std::function<void(const char*)> changed;
};

void on_field(lv_event_t* e) {
    const lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* area = static_cast<lv_obj_t*>(lv_event_get_target(e));
    Field* field = static_cast<Field*>(lv_event_get_user_data(e));
    if (code == LV_EVENT_VALUE_CHANGED) {
        field->changed(lv_textarea_get_text(area));
    } else if (code == LV_EVENT_CLICKED || code == LV_EVENT_FOCUSED) {
        lv_keyboard_set_textarea(g_keyboard, area);
        lv_obj_remove_flag(g_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(g_keyboard);
        // the field stays above the keyboard
        lv_obj_scroll_to_view_recursive(area, LV_ANIM_OFF);
    } else if (code == LV_EVENT_DELETE) {
        if (g_keyboard != nullptr && lv_keyboard_get_textarea(g_keyboard) == area) {
            lv_keyboard_set_textarea(g_keyboard, nullptr);
            hide_keyboard();
        }
        delete field;
    }
}

// A label and under it a one-line field.
void field(lv_obj_t* parent, T name, const std::string& value, int width, bool secret, std::uint32_t max, std::function<void(const char*)> changed) {
    lv_obj_t* holder = lv_obj_create(parent);
    lv_obj_remove_style_all(holder);
    lv_obj_set_size(holder, width, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(holder, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(holder, 4, 0);
    wrapped(holder, text(name), kSmall, theme().muted, width);
    lv_obj_t* area = lv_textarea_create(holder);
    lv_textarea_set_one_line(area, true);
    lv_textarea_set_password_mode(area, secret);
    lv_textarea_set_max_length(area, max);
    lv_textarea_set_text(area, value.c_str());
    lv_obj_set_width(area, width);
    lv_obj_set_style_text_font(area, font(kMedium), 0);
    lv_obj_set_style_text_color(area, color(theme().text), 0);
    lv_obj_set_style_bg_color(area, color(theme().card), 0);
    lv_obj_set_style_border_color(area, color(theme().border), 0);
    Field* stored = new Field{std::move(changed)};
    lv_obj_add_event_cb(area, on_field, LV_EVENT_ALL, stored);
}

lv_obj_t* row(lv_obj_t* parent, int gap = 14) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(o, gap, 0);
    lv_obj_set_style_pad_row(o, gap, 0);
    return o;
}

void column(lv_obj_t* o, int padding, int gap) {
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(o, padding, 0);
    lv_obj_set_style_pad_row(o, gap, 0);
}

void save_draft() {
    hide_keyboard();
    if (g_actions.save) g_actions.save(g_draft);
}

// ---- header ----
std::uint32_t view_color(StageView view) {
    switch (view) {
        case StageView::kOk: return theme().good;
        case StageView::kDegraded: return theme().warning;
        case StageView::kFault: return theme().bad;
        case StageView::kNoData: break;
    }
    return theme().muted;
}

T view_text(StageView view) {
    switch (view) {
        case StageView::kOk: return T::kChainOk;
        case StageView::kDegraded: return T::kChainDegraded;
        case StageView::kFault: return T::kChainFault;
        case StageView::kNoData: break;
    }
    return T::kChainNoData;
}

T link_text(Link link) {
    switch (link) {
        case Link::kNotSet: return T::kNotConfigured;
        case Link::kOk: return T::kConnected;
        case Link::kNoAnswer: return T::kNoAnswer;
        case Link::kRefused: return T::kRefused;
        case Link::kBad: break;
    }
    return T::kBadAnswer;
}

void header(lv_obj_t* screen) {
    lv_obj_t* bar = box(screen, theme().header, false);
    lv_obj_set_size(bar, kWidth, kHeaderHeight);
    lv_obj_t* name = label(bar, "NEXUSWAVE", kLarge, theme().header_text);
    lv_obj_align(name, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t* state = label(bar, text(link_text(g_state.link)), kSmall, theme().header_text);
    lv_obj_align(state, LV_ALIGN_LEFT_MID, 300, 0);
    lv_obj_t* settings = button(bar, text(T::kSettings), g_page != Page::kStatus, [] { show(Page::kLanguage); }, kSmall);
    lv_obj_align(settings, LV_ALIGN_RIGHT_MID, -16, 0);
    lv_obj_update_layout(settings);
    lv_obj_t* status = button(bar, text(T::kStatus), g_page == Page::kStatus, [] { show(Page::kStatus); }, kSmall);
    lv_obj_align_to(status, settings, LV_ALIGN_OUT_LEFT_MID, -12, 0);
}

// ---- status of the chain ----
void node_card(lv_obj_t* parent, const Node& node, StageView view) {
    lv_obj_t* card = box(parent, theme().card, true);
    lv_obj_set_size(card, 486, 188);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_color(card, color(view_color(view)), 0);
    lv_obj_set_style_border_width(card, 3, 0);
    lv_obj_t* name = label(card, node.id, kMedium, theme().text);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
    lv_obj_set_width(name, 280);
    lv_obj_align(name, LV_ALIGN_TOP_LEFT, 14, 10);
    lv_obj_t* state = label(card, text(view_text(view)), kSmall, view_color(view));
    lv_obj_align(state, LV_ALIGN_TOP_RIGHT, -14, 14);
    char line[160];
    std::snprintf(line, sizeof line, "%s  %.1f dBFS      %s  %+.1f ppm", text(T::kLevel), node.level_dbfs, text(T::kDrift), node.clock_drift_ppm);
    lv_obj_align(label(card, line, kSmall, theme().text), LV_ALIGN_TOP_LEFT, 14, 52);
    std::snprintf(line, sizeof line, "%s  %.0f      %s  %.0f", text(T::kReceived), node.received, text(T::kLost), node.lost);
    lv_obj_align(label(card, line, kSmall, theme().text), LV_ALIGN_TOP_LEFT, 14, 84);
    std::snprintf(line, sizeof line, "RDS  %s  %s", node.rds_pi.c_str(), node.rds_ps.c_str());
    lv_obj_align(label(card, line, kSmall, theme().text), LV_ALIGN_TOP_LEFT, 14, 116);
    const T limiter = node.limiter_active ? T::kLimiterActing : node.limiter_enabled ? T::kLimiterOn : T::kLimiterOff;
    lv_obj_align(label(card, text(limiter), kSmall, node.limiter_active ? theme().warning : theme().muted), LV_ALIGN_TOP_LEFT, 14, 148);
}

void status_page(lv_obj_t* area) {
    column(area, 16, 10);
    lv_obj_t* top = row(area, 24);
    label(top, text(view_text(g_state.overall)), kLarge, view_color(g_state.overall));
    if (g_state.chain.ok && g_state.chain.simulated) label(top, text(T::kSimulated), kMedium, theme().warning);
    if (g_state.link != Link::kOk) {
        wrapped(area, text(link_text(g_state.link)), kMedium, theme().text, 960);
    } else if (g_state.chain.nodes.empty()) {
        wrapped(area, text(T::kNoNodes), kMedium, theme().muted, 960);
    } else {
        lv_obj_t* cards = row(area, 16);
        for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) node_card(cards, g_state.chain.nodes[i], g_state.node_views[i]);
        if (g_state.chain.total > g_state.chain.nodes.size()) {
            label(area, std::to_string(g_state.chain.total - g_state.chain.nodes.size()) + " " + text(T::kMoreNodes), kSmall, theme().muted);
        }
    }
    label(area, text(T::kReadOnly), kSmall, theme().muted);
}

// ---- settings ----
void language_page(lv_obj_t* panel) {
    label(panel, text(T::kLanguage), kLarge, theme().text);
    lv_obj_t* list = row(panel);
    for (int i = 0; i < kLanguageCount; ++i) {
        // every name is drawn with the Latin font, which also carries the glyphs of the Japanese and Chinese names
        lv_obj_t* b = button(list, "", i == language(), [i] {
            g_draft = g_state.settings;
            g_draft.language = i;
            save_draft();
        });
        lv_obj_set_size(b, 340, 74);
        lv_obj_t* l = lv_obj_get_child(b, 0);
        lv_obj_set_style_text_font(l, &nw_font_latin_m, 0);
        lv_label_set_text(l, kLanguageNames[static_cast<std::size_t>(i)]);
    }
}

void screen_page(lv_obj_t* panel) {
    label(panel, text(T::kTheme), kLarge, theme().text);
    lv_obj_t* list = row(panel);
    for (int i = 0; i < kThemeCount; ++i) {
        lv_obj_t* b = button(list, kThemes[i].name, false, [i] {
            g_draft = g_state.settings;
            g_draft.theme = i;
            save_draft();
        }, kSmall);
        lv_obj_set_size(b, 230, 96);
        lv_obj_set_style_bg_color(b, color(kThemes[i].background), 0);
        lv_obj_set_style_border_color(b, color(i == g_state.settings.theme ? theme().accent : kThemes[i].accent), 0);
        lv_obj_set_style_border_width(b, i == g_state.settings.theme ? 6 : 2, 0);
        lv_obj_t* l = lv_obj_get_child(b, 0);
        lv_obj_set_style_text_color(l, color(kThemes[i].text), 0);
    }
    label(panel, text(T::kBrightness), kMedium, theme().text);
    lv_obj_t* slider = lv_slider_create(panel);
    lv_obj_set_size(slider, 700, 22);
    lv_slider_set_range(slider, 10, 100);
    lv_slider_set_value(slider, g_state.settings.brightness, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, color(theme().border), LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, color(theme().accent), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, color(theme().accent), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, [](lv_event_t* e) {
        g_draft = g_state.settings;
        g_draft.brightness = static_cast<int>(lv_slider_get_value(static_cast<lv_obj_t*>(lv_event_get_target(e))));
        save_draft();
    }, LV_EVENT_RELEASED, nullptr);
}

void network_page(lv_obj_t* panel) {
    lv_obj_t* head = row(panel, 24);
    label(head, text(T::kNetwork), kLarge, theme().text);
    const std::string none = text(T::kNotConnected);
    label(head, std::string(text(T::kCable)) + ": " + (g_state.cable_address.empty() ? none : g_state.cable_address), kSmall, theme().muted);
    label(head, std::string(text(T::kWifi)) + ": " + (g_state.wifi_address.empty() ? none : g_state.wifi_address), kSmall, theme().muted);

    lv_obj_t* wifi = row(panel);
    field(wifi, T::kWifiName, g_draft.wifi_ssid, 320, false, 32, [](const char* v) { g_draft.wifi_ssid = v; });
    field(wifi, T::kPassword, g_draft.wifi_password, 320, true, 63, [](const char* v) { g_draft.wifi_password = v; });
    button(wifi, text(g_state.scanning ? T::kSearching : T::kSearch), false, [] {
        if (g_actions.scan) g_actions.scan();
    }, kSmall);
    if (g_state.scanned && !g_state.scanning) {
        lv_obj_t* found = row(panel, 8);
        if (g_state.networks.empty()) label(found, text(T::kNoNetworks), kSmall, theme().muted);
        for (std::size_t i = 0; i < g_state.networks.size() && i < 6; ++i) {
            const std::string name = g_state.networks[i].name;
            button(found, name, name == g_draft.wifi_ssid, [name] {
                g_draft.wifi_ssid = name;
                redraw_later();
            }, kSmall);
        }
    }

    lv_obj_t* which = row(panel, 8);
    label(which, text(T::kFixedAddress), kMedium, theme().text);
    for (int i = 0; i < 2; ++i) {
        button(which, text(i == 0 ? T::kCable : T::kWifi), g_address_of == i, [i] {
            g_address_of = i;
            redraw_later();
        }, kSmall);
    }
    Address& a = g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address;
    button(which, text(a.fixed ? T::kOn : T::kOff), a.fixed, [] {
        Address& chosen = g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address;
        chosen.fixed = !chosen.fixed;
        redraw_later();
    }, kSmall);
    if (a.fixed) {
        lv_obj_t* fields = row(panel);
        field(fields, T::kAddress, a.ip, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).ip = v; });
        field(fields, T::kMask, a.mask, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).mask = v; });
        field(fields, T::kGateway, a.gateway, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).gateway = v; });
        field(fields, T::kDns, a.dns, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).dns = v; });
    }
    button(panel, text(T::kSave), true, save_draft);
}

void server_page(lv_obj_t* panel) {
    label(panel, text(T::kServer), kLarge, theme().text);
    lv_obj_t* first = row(panel);
    field(first, T::kServerHost, g_draft.server_host, 400, false, 63, [](const char* v) { g_draft.server_host = v; });
    field(first, T::kPort, std::to_string(g_draft.server_port), 130, false, 5, [](const char* v) { g_draft.server_port = std::atoi(v); });
    field(first, T::kRefresh, std::to_string(g_draft.poll_seconds), 190, false, 2, [](const char* v) { g_draft.poll_seconds = std::atoi(v); });
    field(panel, T::kReadToken, g_draft.read_token, 720, true, 128, [](const char* v) { g_draft.read_token = v; });
    button(panel, text(T::kSave), true, save_draft);
    std::string state = text(link_text(g_state.link));
    if (g_state.link == Link::kOk && !g_state.server_version.empty()) state += "  (NEXUSWAVE-SERVER " + g_state.server_version + ")";
    wrapped(panel, state, kMedium, g_state.link == Link::kOk ? theme().good : theme().muted, 720);
    wrapped(panel, text(T::kReadOnly), kSmall, theme().muted, 720);
}

void install_button(lv_obj_t* parent) {
    button(parent, text(g_confirm.armed() ? T::kTouchAgain : T::kInstall), true, [] {
        if (g_confirm.touch(lv_tick_get())) {
            if (g_actions.install) g_actions.install();
        }
        redraw_later();
    });
}

void updates_page(lv_obj_t* panel) {
    lv_obj_t* head = row(panel, 24);
    label(head, text(T::kUpdates), kLarge, theme().text);
    label(head, std::string(text(T::kVersion)) + " " + g_state.version, kMedium, theme().muted);
    wrapped(panel, std::string(text(T::kUpdateOffNote)) + " " + text(T::kSigned), kSmall, theme().muted, 720);

    lv_obj_t* github = row(panel);
    button(github, std::string(text(T::kFromGithub)) + ": " + text(g_state.settings.update_github ? T::kOn : T::kOff), g_state.settings.update_github, [] {
        g_draft = g_state.settings;
        g_draft.update_github = !g_draft.update_github;
        save_draft();
    }, kSmall);
    if (g_state.settings.update_github) {
        button(github, text(T::kCheckNow), false, [] {
            if (g_actions.check_update) g_actions.check_update();
        }, kSmall);
    }
    button(panel, std::string(text(T::kFromPackage)) + ": " + text(g_state.settings.update_package ? T::kOn : T::kOff), g_state.settings.update_package, [] {
        g_draft = g_state.settings;
        g_draft.update_package = !g_draft.update_package;
        save_draft();
    }, kSmall);

    if (g_state.settings.update_package) {
        if (g_state.window_open) {
            const std::string address = !g_state.cable_address.empty() ? g_state.cable_address : g_state.wifi_address;
            wrapped(panel, std::string(text(T::kSendTo)) + "  http://" + (address.empty() ? std::string("?") : address) + "/", kMedium, theme().text, 720);
            lv_obj_t* code = row(panel, 24);
            label(code, std::string(text(T::kCode)) + "  " + g_state.window_code, kLarge, theme().accent);
            label(code, std::to_string(g_state.window_seconds) + " " + text(T::kSecondsLeft), kSmall, theme().muted);
            button(panel, text(T::kCloseWindow), false, [] {
                if (g_actions.window) g_actions.window(false);
            }, kSmall);
        } else {
            button(panel, text(T::kOpenWindow), false, [] {
                if (g_actions.window) g_actions.window(true);
            }, kSmall);
        }
    }

    switch (g_state.update) {
        case Update::kIdle: break;
        case Update::kChecking: label(panel, text(T::kChecking), kMedium, theme().text); break;
        case Update::kUpToDate: label(panel, text(T::kUpToDate), kMedium, theme().good); break;
        case Update::kAvailable:
        case Update::kReceived: {
            lv_obj_t* ready = row(panel, 24);
            label(ready, std::string(text(g_state.update == Update::kAvailable ? T::kAvailable : T::kReceivedOk)) + "  " + g_state.update_version, kMedium, theme().good);
            install_button(ready);
            break;
        }
        case Update::kInstalling:
            label(panel, std::string(text(T::kInstalling)) + "  " + std::to_string(g_state.update_percent) + " %", kMedium, theme().warning);
            break;
        case Update::kRestarting: label(panel, text(T::kRestarting), kMedium, theme().warning); break;
        case Update::kFailed: wrapped(panel, std::string(text(T::kUpdateFailed)) + ": " + g_state.update_reason, kMedium, theme().bad, 720); break;
    }
}

void about_page(lv_obj_t* panel) {
    label(panel, text(T::kAbout), kLarge, theme().text);
    label(panel, "NEXUSWAVE-HMI-LOCAL", kMedium, theme().text);
    label(panel, std::string(text(T::kVersion)) + "  " + g_state.version, kMedium, theme().text);
    label(panel, std::string(text(T::kBoard)) + "  " + g_state.board, kMedium, theme().text);
    label(panel, "JuanenRac (Electro Hobby 3D)", kMedium, theme().muted);
    label(panel, text(T::kLicense), kSmall, theme().muted);
    button(panel, text(g_confirm.armed() ? T::kTouchAgain : T::kRestart), false, [] {
        if (g_confirm.touch(lv_tick_get())) {
            if (g_actions.restart) g_actions.restart();
        }
        redraw_later();
    });
}

void settings_page(lv_obj_t* area) {
    struct Entry { Page page; T name; };
    static constexpr Entry kEntries[] = {{Page::kLanguage, T::kLanguage}, {Page::kScreen, T::kDevice}, {Page::kNetwork, T::kNetwork},
                                         {Page::kServer, T::kServer}, {Page::kUpdates, T::kUpdates}, {Page::kAbout, T::kAbout}};
    lv_obj_t* menu = box(area, theme().card, false);
    lv_obj_set_size(menu, kMenuWidth, kHeight - kHeaderHeight);
    column(menu, 12, 10);
    for (const Entry& entry : kEntries) {
        const Page page = entry.page;
        lv_obj_t* b = button(menu, text(entry.name), g_page == page, [page] { show(page); }, kSmall);
        lv_obj_set_size(b, kMenuWidth - 24, 68);
    }
    lv_obj_t* panel = box(area, theme().background, false);
    lv_obj_set_size(panel, kWidth - kMenuWidth, kHeight - kHeaderHeight);
    lv_obj_set_pos(panel, kMenuWidth, 0);
    column(panel, 20, 14);
    lv_obj_add_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    switch (g_page) {
        case Page::kLanguage: language_page(panel); break;
        case Page::kScreen: screen_page(panel); break;
        case Page::kNetwork: network_page(panel); break;
        case Page::kServer: server_page(panel); break;
        case Page::kUpdates: updates_page(panel); break;
        case Page::kAbout: about_page(panel); break;
        case Page::kStatus: break;
    }
}

// What the page on the glass is drawn from: when it is the same, nothing is drawn again.
std::string fingerprint() {
    std::string f = settings_to_json(g_state.settings);
    f += std::to_string(static_cast<int>(g_page)) + std::to_string(static_cast<int>(g_state.link)) + std::to_string(g_confirm.armed());
    switch (g_page) {
        case Page::kStatus:
            f += std::to_string(static_cast<int>(g_state.overall)) + std::to_string(g_state.chain.ok) + std::to_string(g_state.chain.simulated) + std::to_string(g_state.chain.total);
            for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
                const Node& n = g_state.chain.nodes[i];
                char line[200];
                std::snprintf(line, sizeof line, "|%s %.1f %.1f %.0f %.0f %s %s %d%d %d", n.id.c_str(), n.level_dbfs, n.clock_drift_ppm, n.received, n.lost, n.rds_pi.c_str(),
                              n.rds_ps.c_str(), n.limiter_enabled, n.limiter_active, static_cast<int>(g_state.node_views[i]));
                f += line;
            }
            break;
        case Page::kNetwork:
            f += g_state.cable_address + g_state.wifi_address + std::to_string(g_state.scanning) + std::to_string(g_state.scanned);
            for (const WifiNetwork& n : g_state.networks) f += n.name;
            break;
        case Page::kServer: f += g_state.server_version; break;
        case Page::kUpdates:
            f += g_state.cable_address + g_state.wifi_address + std::to_string(static_cast<int>(g_state.update)) + g_state.update_version + g_state.update_reason +
                 std::to_string(g_state.update_percent) + std::to_string(g_state.window_open) + g_state.window_code + std::to_string(g_state.window_seconds);
            break;
        default: break;
    }
    return f;
}

void draw() {
    const std::string now = fingerprint();
    if (now == g_drawn) return;
    g_drawn = now;
    lv_obj_t* screen = lv_screen_active();
    hide_keyboard();
    // the keyboard lives outside the page, so that a redraw does not delete it
    if (g_area != nullptr) lv_obj_delete(g_area);
    g_area = lv_obj_create(screen);
    lv_obj_remove_style_all(g_area);
    lv_obj_set_size(g_area, kWidth, kHeight);
    lv_obj_remove_flag(g_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, color(theme().background), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    header(g_area);
    lv_obj_t* page = box(g_area, theme().background, false);
    lv_obj_set_size(page, kWidth, kHeight - kHeaderHeight);
    lv_obj_set_pos(page, 0, kHeaderHeight);
    if (g_page == Page::kStatus) {
        status_page(page);
    } else {
        lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
        settings_page(page);
    }
    lv_obj_move_foreground(g_keyboard);
}

}  // namespace

void show(Page page) {
    if (page != g_page) {
        g_draft = g_state.settings;
        g_confirm = ConfirmAction(kConfirmWindowMs);
    }
    g_page = page;
    hide_keyboard();
    redraw_later();
}

void create(const State& state, Actions actions) {
    g_state = state;
    g_draft = state.settings;
    g_actions = std::move(actions);
    g_page = Page::kStatus;
    g_drawn.clear();
    g_area = nullptr;
    lv_obj_t* screen = lv_screen_active();
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    g_keyboard = lv_keyboard_create(screen);
    lv_obj_set_size(g_keyboard, kWidth, 280);
    lv_obj_set_style_text_font(g_keyboard, &lv_font_montserrat_24, 0);
    lv_obj_add_flag(g_keyboard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(g_keyboard, [](lv_event_t* e) {
        const lv_event_code_t code = lv_event_get_code(e);
        if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
            hide_keyboard();
            redraw_later();
        }
    }, LV_EVENT_ALL, nullptr);
    draw();
}

void update(const State& state) {
    const bool saved_changed = settings_to_json(state.settings) != settings_to_json(g_state.settings);
    g_state = state;
    if (saved_changed) g_draft = state.settings;
    // while somebody types, the page stays as it is
    if (!keyboard_open() || saved_changed) draw();
}

}  // namespace nexuswave::ui
