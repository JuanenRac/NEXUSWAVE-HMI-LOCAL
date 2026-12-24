// NEXUSWAVE-HMI-LOCAL - the screen (see ui.hpp). One header, and under it the status of the chain or a page of the settings.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <utility>

#include "confirm_action.hpp"
#include "operator_action.hpp"
#include "screen_text.hpp"
#include "themes.hpp"
#include "fonts/fonts.h"

namespace nexuswave::ui {
namespace {

constexpr int kWidth = 1024;
constexpr int kHeight = 600;
constexpr int kHeaderHeight = 72;
constexpr int kMenuWidth = 200;
constexpr int kPageWidth = kWidth - kMenuWidth;
constexpr int kContentWidth = kPageWidth - 32;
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
PendingOrder g_pending;
std::string g_node;                      // the node the transmitter page acts on
std::string g_login_name, g_login_password, g_login_code;   // what is being typed; cleared on leaving the page
lv_obj_t* g_panel = nullptr;             // the scrolling part of the page
Page g_panel_page = Page::kStatus;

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

lv_obj_t* row(lv_obj_t* parent, int gap = 14) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(o, gap, 0);
    lv_obj_set_style_pad_row(o, gap, 0);
    return o;
}

constexpr int kEyeWidth = 52;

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
    if (!secret) return;
    // a button that shows what is typed, and hides it again
    lv_obj_set_width(area, width - kEyeWidth - 6);
    lv_obj_update_layout(area);
    lv_obj_t* line = row(holder, 6);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_parent(area, line);
    lv_obj_t* eye = button(line, LV_SYMBOL_EYE_OPEN, false, [area] {
        const bool hidden = !lv_textarea_get_password_mode(area);
        lv_textarea_set_password_mode(area, hidden);
    }, kSmall);
    lv_obj_set_size(eye, kEyeWidth, lv_obj_get_height(area));
    lv_obj_set_style_pad_all(eye, 0, 0);
    lv_obj_t* symbol = lv_obj_get_child(eye, 0);
    lv_obj_set_style_text_font(symbol, &lv_font_montserrat_24, 0);
    lv_obj_center(symbol);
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

// ---- shared pieces ----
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

std::uint32_t severity_color(Severity severity) {
    return severity == Severity::kCritical ? theme().bad : severity == Severity::kWarning ? theme().warning : theme().muted;
}

T severity_text(Severity severity) { return severity == Severity::kCritical ? T::kCritical : severity == Severity::kWarning ? T::kWarning : T::kInfo; }

// "21-09 14:03:22 UTC" from the milliseconds of the server; the screen has no clock of its own.
std::string utc(double epoch_ms) {
    if (!(epoch_ms > 0) || epoch_ms > 4e12) return "-";
    const std::time_t seconds = static_cast<std::time_t>(epoch_ms / 1000.0);
    std::tm parts{};
    gmtime_r(&seconds, &parts);
    char line[32];
    if (std::strftime(line, sizeof line, "%d-%m %H:%M:%S UTC", &parts) == 0) return "-";
    return line;
}

std::string duration(double seconds) {
    const long long s = seconds > 0 ? static_cast<long long>(seconds) : 0;
    char line[64];
    std::snprintf(line, sizeof line, "%lld d %02lld:%02lld", s / 86400, (s / 3600) % 24, (s / 60) % 60);
    return line;
}

std::string gigabytes(double bytes) {
    char line[32];
    std::snprintf(line, sizeof line, "%.1f GB", bytes / 1073741824.0);
    return line;
}

void title(lv_obj_t* panel, T name) {
    lv_obj_t* head = row(panel, 24);
    label(head, text(name), kLarge, theme().text);
    if (g_state.chain.ok && g_state.link == Link::kOk && g_state.chain.simulated) label(head, text(T::kSimulated), kMedium, theme().warning);
}

lv_obj_t* note(lv_obj_t* panel, T words) { return wrapped(panel, text(words), kSmall, theme().muted, kContentWidth); }

// A card of the full width of the page, its lines one under the other.
lv_obj_t* card(lv_obj_t* panel, std::uint32_t edge) {
    lv_obj_t* o = box(panel, theme().card, true);
    lv_obj_set_size(o, kContentWidth, LV_SIZE_CONTENT);
    lv_obj_set_style_border_color(o, color(edge), 0);
    lv_obj_set_style_border_width(o, 2, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    column(o, 12, 6);
    return o;
}

lv_obj_t* card_line(lv_obj_t* parent, const std::string& words, std::uint32_t ink, Size size = kSmall) {
    return wrapped(parent, words, size, ink, kContentWidth - 30);
}

// Whether there is a server to show; when there is not, says why.
bool connected(lv_obj_t* panel) {
    if (g_state.link == Link::kOk) return true;
    wrapped(panel, text(link_text(g_state.link)), kMedium, theme().text, kContentWidth);
    return false;
}

// The head of the card of a node of the chain: its name and how it is.
lv_obj_t* node_card(lv_obj_t* panel, std::size_t index) {
    const StageView view = g_state.node_views[index];
    lv_obj_t* o = card(panel, view_color(view));
    lv_obj_t* head = row(o, 24);
    label(head, g_state.chain.nodes[index].id, kMedium, theme().text);
    label(head, text(view_text(view)), kSmall, view_color(view));
    return o;
}

bool chain_list(lv_obj_t* panel) {
    if (!connected(panel)) return false;
    if (g_state.chain.nodes.empty()) {
        note(panel, T::kNoNodes);
        return false;
    }
    return true;
}

void more_nodes(lv_obj_t* panel) {
    if (g_state.chain.total > g_state.chain.nodes.size()) {
        label(panel, std::to_string(g_state.chain.total - g_state.chain.nodes.size()) + " " + text(T::kMoreNodes), kSmall, theme().muted);
    }
}

std::string level_line(const Node& node) {
    char line[160];
    std::snprintf(line, sizeof line, "%s  %.1f dBFS      %s  %+.1f ppm", text(T::kLevel), node.level_dbfs, text(T::kDrift), node.clock_drift_ppm);
    return line;
}

std::string packet_line(const Node& node) {
    char line[200];
    std::snprintf(line, sizeof line, "%s  %.0f      %s  %.0f      %s  %.0f", text(T::kReceived), node.received, text(T::kLost), node.lost, text(T::kReordered), node.reordered);
    return line;
}

void limiter_line(lv_obj_t* parent, const Node& node) {
    const T limiter = node.limiter_active ? T::kLimiterActing : node.limiter_enabled ? T::kLimiterOn : T::kLimiterOff;
    card_line(parent, text(limiter), node.limiter_active ? theme().warning : theme().muted);
}

// -60..0 dBFS
void level_bar(lv_obj_t* parent, double dbfs) {
    lv_obj_t* bar = lv_bar_create(parent);
    lv_obj_set_size(bar, kContentWidth - 30, 18);
    lv_bar_set_range(bar, -600, 0);
    lv_bar_set_value(bar, static_cast<int>(std::max(-60.0, std::min(0.0, dbfs)) * 10.0), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, color(theme().border), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color(dbfs > -3.0 ? theme().warning : theme().accent), LV_PART_INDICATOR);
}

// ---- orders ----
// The button of an order: its second touch says what it is going to do.
void order_button(lv_obj_t* parent, T name, const Order& order) {
    const bool armed = g_pending.armed(order_key(order), lv_tick_get());
    const T words = !armed ? name : order.kind == OrderKind::kStartRf ? T::kConfirmRf : T::kTouchAgain;
    lv_obj_t* b = button(parent, text(words), armed, [order] { touch_order(order); }, kSmall);
    if (order.kind == OrderKind::kStartRf) {
        lv_obj_set_style_border_color(b, color(theme().bad), 0);
        if (armed) lv_obj_set_style_bg_color(b, color(theme().bad), 0);
    }
}

// Why there are no buttons, when there are none.
bool orders_open(lv_obj_t* panel) {
    if (!g_state.settings.operator_actions) {
        note(panel, T::kActionsOff);
        return false;
    }
    if (g_state.session != Session::kSignedIn) {
        note(panel, T::kSignInFirst);
        return false;
    }
    if (!role_may_order(g_state.operator_role)) {
        note(panel, T::kRoleCannot);
        return false;
    }
    note(panel, T::kActionsNote);
    return true;
}

void notice_line(lv_obj_t* panel) {
    if (g_state.notice == Notice::kSent) wrapped(panel, text(T::kOrderSent), kMedium, theme().good, kContentWidth);
    if (g_state.notice == Notice::kRefused) wrapped(panel, std::string(text(T::kOrderRefused)) + ": " + g_state.notice_reason, kMedium, theme().bad, kContentWidth);
}

// ---- status ----
void status_page(lv_obj_t* panel) {
    lv_obj_t* head = row(panel, 24);
    label(head, text(view_text(g_state.overall)), kLarge, view_color(g_state.overall));
    if (g_state.chain.ok && g_state.link == Link::kOk && g_state.chain.simulated) label(head, text(T::kSimulated), kMedium, theme().warning);
    if (!connected(panel)) return;
    lv_obj_t* summary = row(panel, 32);
    if (g_state.alarms.ok) {
        const bool none = g_state.alarms.active_total == 0;
        const std::uint32_t ink = none ? theme().good : severity_color(g_state.alarms.active.empty() ? Severity::kInfo : g_state.alarms.active.front().severity);
        label(summary, none ? std::string(text(T::kNoAlarms)) : std::string(text(T::kAlarms)) + ": " + std::to_string(g_state.alarms.active_total), kMedium, ink);
    }
    if (g_state.nodes.ok) {
        const std::size_t online = static_cast<std::size_t>(std::count_if(g_state.nodes.nodes.begin(), g_state.nodes.nodes.end(), [](const ListedNode& n) { return n.online; }));
        label(summary, std::string(text(T::kNodes)) + ": " + std::to_string(online) + " / " + std::to_string(g_state.nodes.total) + "  " + text(T::kOnline), kMedium, theme().text);
    }
    if (g_state.chain.nodes.empty()) {
        note(panel, T::kNoNodes);
        return;
    }
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        card_line(o, level_line(node), theme().text);
        card_line(o, "RDS  " + node.rds_pi + "  " + node.rds_ps, theme().text);
    }
    more_nodes(panel);
}

// ---- audio, MPX, RDS ----
void audio_page(lv_obj_t* panel) {
    title(panel, T::kAudio);
    if (!chain_list(panel)) return;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        level_bar(o, node.level_dbfs);
        card_line(o, level_line(node), theme().text);
        card_line(o, packet_line(node), theme().text);
    }
    more_nodes(panel);
}

void mpx_page(lv_obj_t* panel) {
    title(panel, T::kMpx);
    note(panel, T::kMpxNote);
    if (!chain_list(panel)) return;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        level_bar(o, node.level_dbfs);
        char line[80];
        std::snprintf(line, sizeof line, "%s  %.1f dBFS", text(T::kLevel), node.level_dbfs);
        card_line(o, line, theme().text);
        limiter_line(o, node);
    }
    more_nodes(panel);
}

void rds_page(lv_obj_t* panel) {
    title(panel, T::kRds);
    note(panel, T::kRdsNote);
    if (!chain_list(panel)) return;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        card_line(o, "PI   " + node.rds_pi, theme().text, kLarge);
        card_line(o, "PS   " + (node.rds_ps.empty() ? std::string("-") : node.rds_ps), theme().text, kLarge);
    }
    more_nodes(panel);
}

// ---- transmitter ----
T order_status_text(const std::string& status) {
    if (status == "acknowledged") return T::kOrderAccepted;
    if (status == "done") return T::kOrderDone;
    if (status == "rejected") return T::kOrderRejected;
    if (status == "failed") return T::kOrderFailed;
    if (status == "timed_out") return T::kOrderTimedOut;
    return T::kOrderWaiting;
}

void transmitter_page(lv_obj_t* panel) {
    title(panel, T::kTransmitter);
    note(panel, T::kRfUnknown);
    if (!connected(panel)) return;
    const bool open = orders_open(panel);
    notice_line(panel);
    if (!g_state.nodes.ok || g_state.nodes.nodes.empty()) {
        note(panel, T::kNoNodes);
    } else {
        label(panel, text(T::kChooseNode), kSmall, theme().muted);
        lv_obj_t* list = row(panel, 8);
        const ListedNode* chosen = nullptr;
        for (const ListedNode& node : g_state.nodes.nodes) {
            const bool mine = node.id == g_node;
            if (mine) chosen = &node;
            const std::string id = node.id;
            lv_obj_t* b = button(list, id, mine, [id] { choose_node(id); }, kSmall);
            if (!node.online) lv_obj_set_style_border_color(b, color(theme().border), 0);
        }
        if (chosen != nullptr) {
            lv_obj_t* o = card(panel, chosen->online ? theme().good : theme().muted);
            lv_obj_t* head = row(o, 24);
            label(head, chosen->id, kMedium, theme().text);
            label(head, text(chosen->online ? T::kOnline : T::kOffline), kSmall, chosen->online ? theme().good : theme().muted);
            card_line(o, std::string(text(T::kLastMessage)) + "  " + utc(chosen->last_seen_ms), theme().muted);
            if (open) {
                lv_obj_t* first = row(o, 12);
                order_button(first, T::kIdentify, {OrderKind::kIdentify, chosen->id, ""});
                if (role_may_send(g_state.operator_role, OrderKind::kRestartNode)) order_button(first, T::kRestartNode, {OrderKind::kRestartNode, chosen->id, ""});
                lv_obj_t* second = row(o, 12);
                order_button(second, T::kStopRf, {OrderKind::kStopRf, chosen->id, ""});
                order_button(second, T::kStartRf, {OrderKind::kStartRf, chosen->id, ""});
            }
        }
    }
    if (g_state.orders.ok && !g_state.orders.list.empty()) {
        label(panel, text(T::kOrders), kMedium, theme().text);
        for (const SentOrder& o : g_state.orders.list) wrapped(panel, o.node_id + "   " + o.name + "   " + text(order_status_text(o.status)), kSmall, theme().text, kContentWidth);
    }
}

// ---- alarms and history ----
void alarms_page(lv_obj_t* panel) {
    title(panel, T::kAlarms);
    if (!connected(panel)) return;
    if (!g_state.alarms.ok) {
        note(panel, T::kBadAnswer);
        return;
    }
    const bool open = orders_open(panel);
    notice_line(panel);
    label(panel, std::string(text(T::kActiveAlarms)) + "  (" + std::to_string(g_state.alarms.active_total) + ")", kMedium, theme().text);
    if (g_state.alarms.active.empty()) wrapped(panel, text(T::kNoAlarms), kSmall, theme().good, kContentWidth);
    for (const Alarm& alarm : g_state.alarms.active) {
        lv_obj_t* o = card(panel, severity_color(alarm.severity));
        lv_obj_t* head = row(o, 20);
        label(head, text(severity_text(alarm.severity)), kSmall, severity_color(alarm.severity));
        label(head, alarm.node_id, kSmall, theme().text);
        label(head, alarm.code, kSmall, theme().text);
        if (!alarm.message.empty()) card_line(o, alarm.message, theme().muted);
        if (alarm.acknowledged) {
            card_line(o, text(T::kAcknowledged), theme().muted);
        } else if (open) {
            order_button(o, T::kAcknowledge, {OrderKind::kAcknowledge, alarm.node_id, alarm.code});
        }
    }
    if (g_state.alarms.active_total > g_state.alarms.active.size()) {
        label(panel, std::to_string(g_state.alarms.active_total - g_state.alarms.active.size()) + " " + text(T::kMoreEntries), kSmall, theme().muted);
    }
    label(panel, text(T::kHistory), kMedium, theme().text);
    if (g_state.alarms.history.empty()) note(panel, T::kNoHistory);
    for (const PastAlarm& past : g_state.alarms.history) {
        const T change = past.change == Change::kRaised ? T::kRaised : past.change == Change::kCleared ? T::kCleared : T::kAcknowledged;
        wrapped(panel, utc(past.at_ms) + "   " + past.node_id + "   " + past.code + "   " + text(change), kSmall,
                past.change == Change::kRaised ? severity_color(past.severity) : theme().muted, kContentWidth);
    }
    if (g_state.alarms.history_total > g_state.alarms.history.size()) {
        label(panel, std::to_string(g_state.alarms.history_total - g_state.alarms.history.size()) + " " + text(T::kMoreEntries), kSmall, theme().muted);
    }
}

// ---- system ----
void restart_button(lv_obj_t* panel) {
    button(panel, text(g_confirm.armed() ? T::kTouchAgain : T::kRestart), false, [] {
        if (g_confirm.touch(lv_tick_get())) {
            if (g_actions.restart) g_actions.restart();
        }
        redraw_later();
    }, kSmall);
}

void system_page(lv_obj_t* panel) {
    title(panel, T::kSystem);
    const std::string none = text(T::kNotConnected);
    lv_obj_t* own = card(panel, theme().border);
    card_line(own, text(T::kDevice), theme().text, kMedium);
    card_line(own, std::string(text(T::kVersion)) + "  " + g_state.version + "      " + text(T::kBoard) + "  " + g_state.board, theme().text);
    card_line(own, std::string(text(T::kUptime)) + "  " + duration(g_state.uptime_seconds) + "      " + text(T::kFreeMemory) + "  " + std::to_string(g_state.free_memory_kb) + " KB",
              theme().text);
    card_line(own, std::string(text(T::kCable)) + "  " + (g_state.cable_address.empty() ? none : g_state.cable_address) + "      " + text(T::kWifi) + "  " +
                       (g_state.wifi_address.empty() ? none : g_state.wifi_address), theme().text);

    lv_obj_t* server = card(panel, theme().border);
    card_line(server, text(T::kServer), theme().text, kMedium);
    card_line(server, std::string(text(link_text(g_state.link))) + (g_state.link == Link::kOk && !g_state.server_version.empty() ? "  (NEXUSWAVE-SERVER " + g_state.server_version + ")" : ""),
              g_state.link == Link::kOk ? theme().good : theme().muted);
    const SystemFigures& f = g_state.system;
    if (g_state.link == Link::kOk && g_state.session == Session::kSignedIn && role_may_see_system(g_state.operator_role) && f.ok) {
        std::string line = std::string(text(T::kUptime)) + "  " + duration(f.uptime_s);
        char number[64];
        if (f.load >= 0) {
            std::snprintf(number, sizeof number, "%.2f", f.load);
            line += std::string("      ") + text(T::kLoad) + "  " + number;
        }
        if (!std::isnan(f.temperature_c)) {
            std::snprintf(number, sizeof number, "%.1f C", f.temperature_c);
            line += std::string("      ") + text(T::kTemperature) + "  " + number;
        }
        card_line(server, line, theme().text);
        line = std::string(text(T::kMemory)) + "  " + gigabytes(f.memory_free) + " / " + gigabytes(f.memory_total);
        if (f.disk_total > 0) line += std::string("      ") + text(T::kDisk) + "  " + gigabytes(f.disk_free) + " / " + gigabytes(f.disk_total);
        card_line(server, line, theme().text);
        card_line(server, std::string(text(T::kStorage)) + "  " + f.storage + "      " + text(T::kBroker) + "  " + f.broker + "      " + text(T::kUpdates) + "  " + f.updates,
                  theme().text);
    } else {
        card_line(server, text(T::kSystemNote), theme().muted);
    }
    restart_button(panel);
}

// ---- header ----
void header(lv_obj_t* screen) {
    lv_obj_t* bar = box(screen, theme().header, false);
    lv_obj_set_size(bar, kWidth, kHeaderHeight);
    lv_obj_t* name = label(bar, "NEXUSWAVE", kLarge, theme().header_text);
    lv_obj_align(name, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t* state = label(bar, text(link_text(g_state.link)), kSmall, theme().header_text);
    lv_obj_align(state, LV_ALIGN_LEFT_MID, 300, 0);
    std::string right;
    if (g_state.link == Link::kOk && g_state.alarms.ok && g_state.alarms.active_total > 0) right = std::string(text(T::kAlarms)) + ": " + std::to_string(g_state.alarms.active_total);
    if (g_state.session == Session::kSignedIn) right += (right.empty() ? "" : "      ") + g_state.operator_name;
    if (!right.empty()) lv_obj_align(label(bar, right, kSmall, theme().header_text), LV_ALIGN_RIGHT_MID, -20, 0);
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
            button(found, name + "  " + std::to_string(g_state.networks[i].rssi) + " dBm", name == g_draft.wifi_ssid, [name] {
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
    if (!g_state.settings.operator_actions) wrapped(panel, text(T::kReadOnly), kSmall, theme().muted, 720);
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

    if (!g_state.update_trace.empty()) wrapped(panel, std::string(text(T::kUpdateCut)) + " (" + g_state.update_trace + ")", kSmall, theme().warning, 720);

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
    restart_button(panel);
}

void operator_page(lv_obj_t* panel) {
    label(panel, text(T::kOperatorActions), kLarge, theme().text);
    const bool on = g_state.settings.operator_actions;
    button(panel, std::string(text(T::kOperatorActions)) + ": " + text(on ? T::kOn : T::kOff), on, [] {
        g_draft = g_state.settings;
        g_draft.operator_actions = !g_draft.operator_actions;
        save_draft();
    }, kSmall);
    if (!on) {
        wrapped(panel, text(T::kReadOnly), kSmall, theme().muted, 720);
        return;
    }
    wrapped(panel, text(T::kActionsNote), kSmall, theme().muted, 720);
    field(panel, T::kIdleMinutes, std::to_string(g_draft.operator_idle_minutes), 720, false, 3, [](const char* v) { g_draft.operator_idle_minutes = std::atoi(v); });
    button(panel, text(T::kSave), false, save_draft, kSmall);
    if (g_state.session == Session::kSignedIn) {
        wrapped(panel, std::string(text(T::kSignedInAs)) + "  " + g_state.operator_name + "  (" + g_state.operator_role + ")", kMedium, theme().good, 720);
        if (!role_may_order(g_state.operator_role)) wrapped(panel, text(T::kRoleCannot), kSmall, theme().warning, 720);
        button(panel, text(T::kSignOut), false, [] {
            if (g_actions.sign_out) g_actions.sign_out();
        }, kSmall);
        return;
    }
    if (g_state.link != Link::kOk) wrapped(panel, text(link_text(g_state.link)), kSmall, theme().warning, 720);
    lv_obj_t* who = row(panel);
    field(who, T::kUserName, g_login_name, 320, false, 64, [](const char* v) { g_login_name = v; });
    field(who, T::kPassword, g_login_password, 320, true, 128, [](const char* v) { g_login_password = v; });
    field(panel, T::kSecondFactor, g_login_code, 320, false, 16, [](const char* v) { g_login_code = v; });
    button(panel, text(g_state.session == Session::kSigningIn ? T::kSigningIn : T::kSignIn), true, [] {
        hide_keyboard();
        if (g_state.session != Session::kSigningIn && !g_login_name.empty() && !g_login_password.empty() && g_actions.sign_in) {
            g_actions.sign_in(g_login_name, g_login_password, g_login_code);
        }
    }, kSmall);
    if (g_state.session == Session::kRefused) wrapped(panel, text(T::kWrongLogin), kMedium, theme().bad, 720);
    if (g_state.session == Session::kCodeRequired) wrapped(panel, text(T::kNeedCode), kMedium, theme().warning, 720);
    wrapped(panel, text(T::kPlainHttp), kSmall, theme().muted, 720);
}

// ---- menu ----
struct Entry { Page page; T name; };

void settings_tabs(lv_obj_t* panel) {
    static constexpr Entry kTabs[] = {{Page::kLanguage, T::kLanguage}, {Page::kScreen, T::kDevice}, {Page::kServer, T::kServer},
                                      {Page::kOperator, T::kOperator}, {Page::kAbout, T::kAbout}};
    lv_obj_t* tabs = row(panel, 6);
    for (const Entry& entry : kTabs) {
        const Page page = entry.page;
        button(tabs, text(entry.name), g_page == page, [page] { show(page); }, kSmall);
    }
}

void menu(lv_obj_t* screen) {
    static constexpr Entry kEntries[] = {{Page::kStatus, T::kStatus}, {Page::kAudio, T::kAudio}, {Page::kMpx, T::kMpx}, {Page::kRds, T::kRds},
                                         {Page::kTransmitter, T::kTransmitter}, {Page::kAlarms, T::kAlarms}, {Page::kNetwork, T::kNetwork},
                                         {Page::kSystem, T::kSystem}, {Page::kUpdates, T::kUpdates}, {Page::kLanguage, T::kSettings}};
    lv_obj_t* side = box(screen, theme().card, false);
    lv_obj_set_size(side, kMenuWidth, kHeight - kHeaderHeight);
    lv_obj_set_pos(side, 0, kHeaderHeight);
    lv_obj_remove_flag(side, LV_OBJ_FLAG_SCROLLABLE);
    column(side, 8, 5);
    for (const Entry& entry : kEntries) {
        const Page page = entry.page;
        const bool here = page == Page::kLanguage ? g_page >= Page::kLanguage : g_page == page;
        lv_obj_t* b = button(side, text(entry.name), here, [page] { show(page); }, kSmall);
        lv_obj_set_size(b, kMenuWidth - 16, 46);
    }
}

void page_of(lv_obj_t* panel) {
    if (g_page >= Page::kLanguage) settings_tabs(panel);
    switch (g_page) {
        case Page::kStatus: status_page(panel); break;
        case Page::kAudio: audio_page(panel); break;
        case Page::kMpx: mpx_page(panel); break;
        case Page::kRds: rds_page(panel); break;
        case Page::kTransmitter: transmitter_page(panel); break;
        case Page::kAlarms: alarms_page(panel); break;
        case Page::kNetwork: network_page(panel); break;
        case Page::kSystem: system_page(panel); break;
        case Page::kUpdates: updates_page(panel); break;
        case Page::kLanguage: language_page(panel); break;
        case Page::kScreen: screen_page(panel); break;
        case Page::kServer: server_page(panel); break;
        case Page::kOperator: operator_page(panel); break;
        case Page::kAbout: about_page(panel); break;
    }
}

// What the page on the glass is drawn from: when it is the same, nothing is drawn again.
std::string fingerprint() {
    std::string f = settings_to_json(g_state.settings);
    const auto add = [&f](const std::string& part) {
        f += '|';
        f += part;
    };
    const auto number = [&add](double value) { add(std::to_string(value)); };
    number(static_cast<int>(g_page));
    number(static_cast<int>(g_state.link));
    number(g_confirm.armed());
    number(g_pending.waiting(lv_tick_get()));
    number(static_cast<int>(g_state.session));
    add(g_state.operator_name + g_state.operator_role);
    number(static_cast<int>(g_state.notice));
    add(g_state.notice_reason);
    number(g_state.alarms.ok);
    number(static_cast<double>(g_state.alarms.active_total));
    const auto chain = [&] {
        number(static_cast<int>(g_state.overall));
        number(g_state.chain.ok);
        number(g_state.chain.simulated);
        number(static_cast<double>(g_state.chain.total));
        for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
            const Node& n = g_state.chain.nodes[i];
            add(n.id + " " + n.rds_pi + " " + n.rds_ps + " " + level_line(n) + " " + packet_line(n));
            number(n.limiter_enabled * 2 + n.limiter_active);
            number(static_cast<int>(g_state.node_views[i]));
        }
    };
    const auto nodes = [&] {
        number(g_state.nodes.ok);
        number(static_cast<double>(g_state.nodes.total));
        for (const ListedNode& n : g_state.nodes.nodes) add(n.id + (n.online ? "+" : "-") + (n.id == g_node ? utc(n.last_seen_ms) : ""));
    };
    switch (g_page) {
        case Page::kStatus:
            chain();
            nodes();
            break;
        case Page::kAudio:
        case Page::kMpx:
        case Page::kRds: chain(); break;
        case Page::kTransmitter:
            add(g_node);
            nodes();
            for (const SentOrder& o : g_state.orders.list) add(o.node_id + o.name + o.status);
            break;
        case Page::kAlarms:
            for (const Alarm& a : g_state.alarms.active) add(a.node_id + a.code + a.message + std::to_string(static_cast<int>(a.severity) * 2 + a.acknowledged));
            number(static_cast<double>(g_state.alarms.history_total));
            for (const PastAlarm& p : g_state.alarms.history) add(p.node_id + p.code + utc(p.at_ms) + std::to_string(static_cast<int>(p.change)));
            break;
        case Page::kNetwork:
            add(g_state.cable_address + g_state.wifi_address);
            number(g_state.scanning);
            number(g_state.scanned);
            for (const WifiNetwork& n : g_state.networks) add(n.name);
            break;
        case Page::kSystem: {
            add(g_state.cable_address + g_state.wifi_address + g_state.server_version);
            number(g_state.uptime_seconds / 60);
            number(g_state.free_memory_kb / 64);
            const SystemFigures& s = g_state.system;
            number(s.ok);
            add(duration(s.uptime_s) + gigabytes(s.memory_free) + gigabytes(s.disk_free) + s.storage + s.broker + s.updates);
            number(s.load);
            add(std::isnan(s.temperature_c) ? std::string() : std::to_string(s.temperature_c));
            break;
        }
        case Page::kServer:
        case Page::kAbout: add(g_state.server_version); break;
        case Page::kUpdates:
            add(g_state.cable_address + g_state.wifi_address + g_state.update_version + g_state.update_reason + g_state.update_trace + g_state.window_code);
            number(static_cast<int>(g_state.update));
            number(g_state.update_percent);
            number(g_state.window_open);
            number(g_state.window_seconds);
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
    // a long list stays where the person left it when only its values change
    const std::int32_t scrolled = g_panel != nullptr && g_panel_page == g_page ? lv_obj_get_scroll_y(g_panel) : 0;
    // the keyboard lives outside the page, so that a redraw does not delete it
    if (g_area != nullptr) lv_obj_delete(g_area);
    g_area = lv_obj_create(screen);
    lv_obj_remove_style_all(g_area);
    lv_obj_set_size(g_area, kWidth, kHeight);
    lv_obj_remove_flag(g_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, color(theme().background), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    header(g_area);
    menu(g_area);
    g_panel = box(g_area, theme().background, false);
    g_panel_page = g_page;
    lv_obj_set_size(g_panel, kPageWidth, kHeight - kHeaderHeight);
    lv_obj_set_pos(g_panel, kMenuWidth, kHeaderHeight);
    column(g_panel, 16, 10);
    lv_obj_add_flag(g_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(g_panel, LV_DIR_VER);
    page_of(g_panel);
    if (scrolled > 0) {
        lv_obj_update_layout(g_panel);
        lv_obj_scroll_to_y(g_panel, scrolled, LV_ANIM_OFF);
    }
    lv_obj_move_foreground(g_keyboard);
}

void forget_typing() {
    g_login_name.clear();
    g_login_password.clear();
    g_login_code.clear();
}

}  // namespace

void show(Page page) {
    if (page != g_page) {
        g_draft = g_state.settings;
        g_confirm = ConfirmAction(kConfirmWindowMs);
        g_pending.clear();
        forget_typing();
    }
    g_page = page;
    hide_keyboard();
    redraw_later();
}

void choose_node(const std::string& id) {
    g_node = id;
    g_pending.clear();
    redraw_later();
}

void touch_order(const Order& order) {
    if (!can_order(g_state) || !valid_order(order) || !role_may_send(g_state.operator_role, order.kind)) return;
    if (g_pending.touch(order_key(order), lv_tick_get())) {
        if (g_actions.order) g_actions.order(order);
    }
    redraw_later();
}

void create(const State& state, Actions actions) {
    g_state = state;
    g_draft = state.settings;
    g_actions = std::move(actions);
    g_page = Page::kStatus;
    g_drawn.clear();
    g_area = nullptr;
    g_panel = nullptr;
    g_pending.clear();
    g_node.clear();
    forget_typing();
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
    if (state.session == Session::kSignedIn && g_state.session != Session::kSignedIn) forget_typing();
    g_state = state;
    // An operator who walked away is signed out; reading stays open and an order needs a new sign in.
    if (state.session == Session::kSignedIn && operator_idle_expired(lv_display_get_inactive_time(nullptr), state.settings.operator_idle_minutes) && g_actions.sign_out) {
        g_pending.clear();
        g_actions.sign_out();
    }
    if (saved_changed) g_draft = state.settings;
    if (!can_order(g_state)) g_pending.clear();
    // while somebody types, the page stays as it is
    if (!keyboard_open() || saved_changed) draw();
}

}  // namespace nexuswave::ui
