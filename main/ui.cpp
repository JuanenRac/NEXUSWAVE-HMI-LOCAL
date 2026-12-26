// NEXUSWAVE-HMI-LOCAL - the screen (see ui.hpp). A top bar with the state, a menu with icons by areas, and the page of cards.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <utility>

#include "alarm_text.hpp"
#include "cable_door.hpp"
#include "confirm_action.hpp"
#include "history.hpp"
#include "menu_model.hpp"
#include "operator_action.hpp"
#include "processor_text.hpp"
#include "screen_text.hpp"
#include "station_api.hpp"
#include "themes.hpp"
#include "fonts/fonts.h"
#include "splash/art.h"
#include "rds_logo.hpp"
#include "src/draw/lv_image_decoder_private.h"   // the decoded picture of a PNG

namespace nexuswave::ui {
namespace {

constexpr int kWidth = 1024;
constexpr int kHeight = 600;
constexpr int kHeaderHeight = 64;
constexpr int kMenuWidth = 196;
constexpr int kPageWidth = kWidth - kMenuWidth;
constexpr int kContentWidth = kPageWidth - 32;
constexpr int kCardPad = 14;
constexpr int kInnerWidth = kContentWidth - 2 * kCardPad - 2;   // what a card holds
constexpr const char* kDash = "\xE2\x80\x94";               // a reading that is not there
constexpr std::uint32_t kConfirmWindowMs = 5000;
constexpr std::uint32_t kSplashShortestMs = 3000;

State g_state;
Actions g_actions;
lv_obj_t* g_clock_label = nullptr;   // the time in the corner, written again in place
lv_obj_t* g_clock_mark = nullptr;    // over it, when the computer has not synchronised that time
Settings g_draft;          // what the forms hold until Save
Page g_page = Page::kStatus;
lv_obj_t* g_keyboard = nullptr;
lv_obj_t* g_area = nullptr;   // the page under the header
std::string g_drawn;          // what the drawn page was made from
int g_address_of = 1;         // which fixed address the network page edits: 0 cable, 1 Wi-Fi
ConfirmAction g_confirm(kConfirmWindowMs);
PendingOrder g_pending;
int g_history_filter = 0;                  // the alarm history: 0 everything, else one severity
std::string g_node;                      // the node the transmitter page acts on
std::string g_login_name, g_login_password, g_login_code;   // what is being typed; cleared on leaving the page
std::string g_card_pass;                  // the passphrase of the card file, while it is typed
lv_obj_t* g_panel = nullptr;             // the scrolling part of the page
Page g_panel_page = Page::kStatus;
Page g_equipment = Page::kSystem;   // the page of the screen's own group that was looked at last
lv_obj_t* g_splash = nullptr;

void draw();
void switch_setting(lv_obj_t* parent, T name, bool Settings::*what);

// ---- the state of the level meters; it lives apart from the widgets, which a redraw deletes ----
constexpr std::uint32_t kMeterFrameMs = 40;
constexpr std::uint32_t kClipHeldMs = 1500;
constexpr std::uint32_t kSilver = 0xB9C4D4, kWell = 0x060D1C, kHoldMark = 0xF4F7FC;

struct Has {
    bool input = false, mpx = false;
};

// How a meter is drawn: a bar of segments, a needle over a dial or a ring.
enum class Face { kBar, kNeedle, kRing };

struct MeterView {
    Face face = Face::kBar;
    lv_obj_t* bar = nullptr;
    lv_obj_t* value = nullptr;   // the figure, or nullptr
    std::string node;
    Channel channel = Channel::kLeft;
    bool vertical = true;
    int segments = 36;
    int lit = 0, crest = 0, held = -1;
    Zone zone = Zone::kOk;
};

enum class Lamp { kSilence, kClip, kNoData };
struct LampView {
    lv_obj_t* obj;
    std::string node;
    Lamp lamp;
};

struct Movement {
    Needle body, crest;
    std::uint32_t at = 0;
};

MeterFeed g_feed;
// The measuring points of the audio path: their readings live apart from those of the nodes.
MeterFeed g_point_feed;
PointsFrame g_points;
int g_stage = 0;   // 0 the audio processor, 1 the stereo coder
int g_side = 2;    // 0 input, 1 output, 2 both
std::map<std::string, Has> g_has;   // what each node has reported since the server was set
bool g_without_meters = false;      // the server answered and had none
bool g_made_up_meters = false;      // some node says its readings are simulated
std::vector<MeterView*> g_meters;
std::vector<LampView> g_lamps;
std::map<std::string, Movement> g_movement;
std::map<std::string, std::uint32_t> g_clip_until;
std::uint32_t g_redraws = 0;

// ---- the last minute of each node, for the graphs ----
struct Past {
    Trace level, deviation;
};
enum class Graph { kLevel, kDeviation };
struct GraphView {
    lv_obj_t* chart = nullptr;
    Graph what = Graph::kLevel;
    std::vector<std::pair<std::string, lv_chart_series_t*>> series;
};
std::map<std::string, Past> g_past;
HistoryClock g_history_clock;
std::vector<GraphView*> g_graphs;

Has has_of(const std::string& node) {
    const auto found = g_has.find(node);
    return found == g_has.end() ? Has{} : found->second;
}

void forget_meters() {
    g_feed.clear();
    g_point_feed.clear();
    g_points = PointsFrame{};
    g_has.clear();
    g_without_meters = false;
    g_made_up_meters = false;
    g_movement.clear();
    g_clip_until.clear();
    g_past.clear();
    g_history_clock.clear();
}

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

// A surface with a vertical or horizontal sheen.
void shade(lv_obj_t* o, std::uint32_t from, std::uint32_t to, lv_grad_dir_t direction = LV_GRAD_DIR_VER) {
    lv_obj_set_style_bg_color(o, color(from), 0);
    lv_obj_set_style_bg_grad_color(o, color(to), 0);
    lv_obj_set_style_bg_grad_dir(o, direction, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}

// `part` of 255 of the first colour over the second.
std::uint32_t mix(std::uint32_t first, std::uint32_t second, int part) {
    std::uint32_t out = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const int a = static_cast<int>((first >> shift) & 255), b = static_cast<int>((second >> shift) & 255);
        out |= static_cast<std::uint32_t>((a * part + b * (255 - part)) / 255) << shift;
    }
    return out;
}

lv_obj_t* box(lv_obj_t* parent, std::uint32_t background, bool border) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, color(background), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    if (border) {
        lv_obj_set_style_border_color(o, color(theme().border), 0);
        lv_obj_set_style_border_width(o, 1, 0);
        lv_obj_set_style_radius(o, 12, 0);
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

lv_obj_t* button(lv_obj_t* parent, const std::string& words, bool strong, Handler handler, Size size = kMedium,
                 lv_event_code_t when = LV_EVENT_CLICKED) {
    lv_obj_t* b = lv_button_create(parent);
    if (strong) {
        shade(b, mix(0xFFFFFF, theme().accent, 36), theme().accent);
    } else {
        shade(b, theme().card, theme().card_to);
    }
    lv_obj_set_style_border_color(b, color(strong ? theme().accent : mix(theme().accent, theme().border, 110)), 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_hor(b, 18, 0);
    lv_obj_set_style_pad_ver(b, 11, 0);
    lv_obj_t* l = label(b, words, size, strong ? theme().accent_text : theme().text);
    lv_obj_center(l);
    Handler* stored = new Handler(std::move(handler));
    lv_obj_add_event_cb(b, on_click, when, stored);
    lv_obj_add_event_cb(b, on_delete, LV_EVENT_DELETE, stored);
    return b;
}

// Marks a button that goes to a page, so that the simulator can follow every one of them.
lv_obj_t* goes_to(lv_obj_t* b, Page page) {
    lv_obj_set_user_data(b, reinterpret_cast<void*>(static_cast<std::uintptr_t>(page) + 1u));
    return b;
}

// A button with a sign before its words.
lv_obj_t* icon_button(lv_obj_t* parent, const char* sign, const std::string& words, bool strong, Handler handler, Size size = kSmall,
                      lv_event_code_t when = LV_EVENT_CLICKED) {
    lv_obj_t* b = button(parent, words, strong, std::move(handler), size, when);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(b, 10, 0);
    lv_obj_t* icon = lv_label_create(b);
    lv_label_set_text(icon, sign);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(icon, color(strong ? theme().accent_text : theme().accent), 0);
    lv_obj_move_to_index(icon, 0);
    return b;
}

// The words of a button drawn as its sign alone are in sight while it is held.
void on_hold(lv_event_t* e) {
    lv_obj_t* words = lv_obj_get_child(static_cast<lv_obj_t*>(lv_event_get_current_target(e)), 1);
    if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED) {
        lv_obj_remove_flag(words, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(words, LV_OBJ_FLAG_HIDDEN);
    }
}

// A button drawn as its sign alone. A touch gives the order; holding it shows its words and gives none.
lv_obj_t* sign_button(lv_obj_t* parent, const char* sign, const std::string& words, bool strong, Handler handler) {
    lv_obj_t* b = icon_button(parent, sign, words, strong, std::move(handler), kSmall, LV_EVENT_SHORT_CLICKED);
    lv_obj_add_flag(lv_obj_get_child(b, 1), LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_min_width(b, 72, 0);
    lv_obj_add_event_cb(b, on_hold, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_add_event_cb(b, on_hold, LV_EVENT_RELEASED, nullptr);
    lv_obj_add_event_cb(b, on_hold, LV_EVENT_PRESS_LOST, nullptr);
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

// A line of one piece that ends in dots when it does not fit.
lv_obj_t* clipped(lv_obj_t* parent, const std::string& words, Size size, std::uint32_t ink, int width) {
    lv_obj_t* o = label(parent, words, size, ink);
    lv_obj_set_width(o, width);
    lv_obj_set_height(o, lv_font_get_line_height(font(size)));
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    return o;
}

lv_obj_t* plain(lv_obj_t* parent) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    return o;
}

// A small rounded mark: a dot of the colour of a state and its words, `on` the colour under it.
lv_obj_t* chip(lv_obj_t* parent, const std::string& words, std::uint32_t mark, std::uint32_t ink, std::uint32_t on) {
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(o, color(on), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, color(mark), 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_radius(o, 16, 0);
    lv_obj_set_style_pad_hor(o, 12, 0);
    lv_obj_set_style_pad_ver(o, 5, 0);
    lv_obj_set_style_pad_column(o, 8, 0);
    lv_obj_t* dot = plain(o);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, color(mark), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    label(o, words, kSmall, ink);
    return o;
}

// Whether anything of what the server says is simulated. It is said once, in the top right corner of every page.
bool made_up_data() {
    if (g_state.link != Link::kOk) return false;
    bool made_up = g_made_up_meters || (g_state.chain.ok && g_state.chain.simulated) || (g_state.redundancy.ok && g_state.redundancy.simulated) ||
                   (g_state.processor.ok && g_state.processor.simulated);
    for (const NetworkNode& node : g_state.network.nodes) made_up = made_up || node.simulated;
    for (const Warning& warning : g_state.alerts.active) made_up = made_up || warning.simulated;
    for (const Alarm& alarm : g_state.alarms.active) {
        bool marked = false;
        without_simulated_mark(alarm.message, marked);
        made_up = made_up || marked;
    }
    return made_up;
}

lv_obj_t* head_row(lv_obj_t* parent, int gap = 16) {
    lv_obj_t* o = row(parent, gap);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return o;
}

// The head of a page: a bar in blue and silver, its name, what else belongs to it and, when the figures are made up, the mark that says so.
lv_obj_t* title(lv_obj_t* panel, const char* words) {
    lv_obj_t* head = head_row(panel, 14);
    lv_obj_t* mark = plain(head);
    lv_obj_set_size(mark, 6, 34);
    lv_obj_set_style_radius(mark, 3, 0);
    shade(mark, theme().accent, mix(theme().accent, theme().border, 80));
    label(head, words, kLarge, theme().text);
    return head;
}

lv_obj_t* title(lv_obj_t* panel, T name) { return title(panel, text(name)); }

lv_obj_t* note(lv_obj_t* panel, T words) { return wrapped(panel, text(words), kSmall, theme().muted, kContentWidth); }

// A card, its lines one under the other; an edge other than the border of the theme is a stripe on the left that says how it is.
lv_obj_t* card(lv_obj_t* panel, std::uint32_t edge, int width = kContentWidth) {
    lv_obj_t* o = box(panel, theme().card, true);
    shade(o, theme().card, theme().card_to);
    lv_obj_set_size(o, width, LV_SIZE_CONTENT);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    column(o, kCardPad, 8);
    if (edge != theme().border) {
        lv_obj_set_style_border_color(o, color(edge), 0);
        lv_obj_set_style_border_side(o, static_cast<lv_border_side_t>(LV_BORDER_SIDE_LEFT), 0);
        lv_obj_set_style_border_width(o, 6, 0);
        lv_obj_set_style_outline_color(o, color(theme().border), 0);
        lv_obj_set_style_outline_width(o, 1, 0);
        lv_obj_set_style_outline_pad(o, -1, 0);
    }
    return o;
}

lv_obj_t* card_line(lv_obj_t* parent, const std::string& words, std::uint32_t ink, Size size = kSmall) {
    return wrapped(parent, words, size, ink, kInnerWidth - 6);
}

// One reading: what it is and, under it, its value. A reading that is not there is a dash. A raised one stands on the page with a blue top edge.
lv_obj_t* tile(lv_obj_t* parent, const std::string& name, const std::string& value, int width, int height, Size size = kMedium, std::uint32_t ink = 0, bool raised = false) {
    lv_obj_t* o = box(parent, theme().card, true);
    if (raised) {
        shade(o, theme().card, theme().card_to);
    } else {
        const std::uint32_t tint = mix(theme().accent, theme().card, 14);
        shade(o, theme().card, tint);
        lv_obj_set_style_border_color(o, color(mix(theme().border, theme().card, 170)), 0);
    }
    lv_obj_set_size(o, width, height);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    column(o, 8, 4);
    clipped(o, name, kSmall, theme().muted, width - 18);
    const bool there = !value.empty() && value != kDash;
    wrapped(o, there ? value : kDash, size, !there ? theme().muted : ink != 0 ? ink : theme().text, width - 18);
    return o;
}

lv_obj_t* tiles(lv_obj_t* parent) { return row(parent, 8); }

std::string number(const char* format, double value) {
    char line[48];
    std::snprintf(line, sizeof line, format, value);
    return line;
}

// A page with nothing to show: a sign, what is going on, what to do about it and, when there is something to do, the button for it.
void empty_state(lv_obj_t* panel, const char* sign, const std::string& words, const std::string& hint, const std::string& action = std::string(),
                 Page to = Page::kServer) {
    lv_obj_t* o = card(panel, theme().border);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_ver(o, 26, 0);
    lv_obj_set_style_pad_row(o, 12, 0);
    lv_obj_t* ring = plain(o);
    lv_obj_set_size(ring, 96, 96);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    shade(ring, mix(theme().accent, theme().card, 70), mix(theme().accent, theme().card, 25));
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_border_color(ring, color(theme().border), 0);
    lv_obj_t* disc = plain(ring);
    lv_obj_set_size(disc, 60, 60);
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    shade(disc, mix(0xFFFFFF, theme().accent, 36), theme().accent);
    lv_obj_center(disc);
    lv_obj_t* symbol = label(disc, sign, kSmall, theme().accent_text);
    lv_obj_set_style_text_font(symbol, &lv_font_montserrat_24, 0);
    lv_obj_center(symbol);
    constexpr int kWords = kContentWidth - 120;
    lv_obj_t* head = wrapped(o, words, kLarge, theme().text, kWords);
    lv_obj_set_style_text_align(head, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t* under = wrapped(o, hint, kSmall, theme().muted, kWords);
    lv_obj_set_style_text_align(under, LV_TEXT_ALIGN_CENTER, 0);
    if (!action.empty()) goes_to(button(o, action, true, [to] { show(to); }), to);
}

// What is wrong with the server and what to do about it.
void offline_state(lv_obj_t* panel) {
    const bool network = !g_state.cable_address.empty() || !g_state.wifi_address.empty();
    if (g_state.settings.use_usb) {
        const T hint = g_state.link == Link::kRefused ? T::kHintRefused : g_state.link == Link::kBad ? T::kHintBad : T::kUsbHint;
        empty_state(panel, LV_SYMBOL_USB, text(link_text(g_state.link)), text(hint), text(T::kServer), Page::kServer);
        return;
    }
    if (!network) {
        empty_state(panel, LV_SYMBOL_WIFI, text(T::kNotConnected), text(T::kHintNoNetwork), text(T::kNetwork), Page::kNetwork);
        return;
    }
    T hint = T::kHintBad;
    const char* sign = LV_SYMBOL_WARNING;
    if (g_state.link == Link::kNotSet) hint = T::kHintSetServer, sign = LV_SYMBOL_SETTINGS;
    if (g_state.link == Link::kNoAnswer) hint = T::kHintNoAnswer, sign = LV_SYMBOL_REFRESH;
    if (g_state.link == Link::kRefused) hint = T::kHintRefused, sign = LV_SYMBOL_CLOSE;
    empty_state(panel, sign, text(link_text(g_state.link)), text(hint), text(T::kServer), Page::kServer);
}

// Whether there is a server to show; when there is not, says why.
bool connected(lv_obj_t* panel) {
    if (g_state.link == Link::kOk) return true;
    offline_state(panel);
    return false;
}

// The head of the card of a node of the chain: a band with its name and how it is.
lv_obj_t* node_card(lv_obj_t* panel, std::size_t index, int width = kContentWidth) {
    const StageView view = g_state.node_views[index];
    lv_obj_t* o = card(panel, view_color(view), width);
    lv_obj_t* head = head_row(o, 10);
    shade(head, theme().header, theme().header_to, LV_GRAD_DIR_HOR);
    lv_obj_set_style_radius(head, 10, 0);
    lv_obj_set_style_pad_hor(head, 10, 0);
    lv_obj_set_style_pad_ver(head, 7, 0);
    if (width == kContentWidth) {
        label(head, g_state.chain.nodes[index].id, kMedium, theme().header_text);
    } else {
        clipped(head, g_state.chain.nodes[index].id, kMedium, theme().header_text, width - 2 * kCardPad - 28);
    }
    chip(head, text(view_text(view)), view_color(view), theme().text, theme().card);
    return o;
}

bool chain_list(lv_obj_t* panel) {
    if (!connected(panel)) return false;
    if (g_state.chain.nodes.empty()) {
        empty_state(panel, LV_SYMBOL_LIST, text(T::kNoNodes), text(T::kHintNoNodes));
        return false;
    }
    return true;
}

void more_nodes(lv_obj_t* panel) {
    if (g_state.chain.total > g_state.chain.nodes.size()) {
        label(panel, std::to_string(g_state.chain.total - g_state.chain.nodes.size()) + " " + text(T::kMoreNodes), kSmall, theme().muted);
    }
}

std::string level_line(const Node& node) { return number("%.1f dBFS", node.level_dbfs); }

std::string drift_line(const Node& node) { return number("%+.1f ppm", node.clock_drift_ppm); }

std::string packet_line(const Node& node) {
    return number("%.0f", node.received) + " " + number("%.0f", node.lost) + " " + number("%.0f", node.reordered);
}

void limiter_line(lv_obj_t* parent, const Node& node) {
    const T limiter = node.limiter_active ? T::kLimiterActing : node.limiter_enabled ? T::kLimiterOn : T::kLimiterOff;
    lv_obj_t* head = head_row(parent);
    const std::uint32_t mark = node.limiter_active ? theme().warning : theme().muted;
    chip(head, text(limiter), mark, theme().text, theme().card);
}

// -60..0 dBFS
void level_bar(lv_obj_t* parent, double dbfs) {
    lv_obj_t* bar = lv_bar_create(parent);
    lv_obj_set_size(bar, kInnerWidth - 6, 14);
    lv_bar_set_range(bar, -600, 0);
    lv_bar_set_value(bar, static_cast<int>(std::max(-60.0, std::min(0.0, dbfs)) * 10.0), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, color(mix(theme().border, theme().card, 150)), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color(dbfs > -3.0 ? theme().warning : theme().accent), LV_PART_INDICATOR);
}

// ---- level meters ----
std::uint32_t zone_color(Zone zone) { return zone == Zone::kOk ? 0x35D07F : zone == Zone::kWarn ? 0xFFC043 : 0xFF4D5E; }

constexpr int kDialSteps = 200;   // how finely a needle or a ring moves

void draw_arc(lv_layer_t* layer, lv_point_t centre, int radius, int width, int from, int to, std::uint32_t ink, std::uint8_t opacity) {
    if (to <= from) return;
    lv_draw_arc_dsc_t dsc;
    lv_draw_arc_dsc_init(&dsc);
    dsc.center = centre;
    dsc.radius = static_cast<std::uint16_t>(radius);
    dsc.width = width;
    dsc.start_angle = from % 360;
    dsc.end_angle = to % 360;
    dsc.color = color(ink);
    dsc.opa = opacity;
    lv_draw_arc(layer, &dsc);
}

void draw_ray(lv_layer_t* layer, lv_point_t centre, int from, int to, int degrees, int width, std::uint32_t ink, std::uint8_t opacity) {
    const double angle = degrees * 3.14159265358979 / 180.0;
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.p1.x = static_cast<lv_value_precise_t>(centre.x + from * std::cos(angle));
    dsc.p1.y = static_cast<lv_value_precise_t>(centre.y + from * std::sin(angle));
    dsc.p2.x = static_cast<lv_value_precise_t>(centre.x + to * std::cos(angle));
    dsc.p2.y = static_cast<lv_value_precise_t>(centre.y + to * std::sin(angle));
    dsc.width = width;
    dsc.color = color(ink);
    dsc.opa = opacity;
    dsc.round_start = dsc.round_end = 1;
    lv_draw_line(layer, &dsc);
}

// A needle over a dial (a VU meter) or a ring: the zones of the scale, the level, its peak and the held mark.
void paint_dial(const MeterView& view, lv_layer_t* layer, const lv_area_t& at) {
    const bool needle = view.face == Face::kNeedle;
    const int width = lv_area_get_width(&at), height = lv_area_get_height(&at);
    const int start = needle ? 215 : 135, sweep = needle ? 110 : 270;
    const int radius = needle ? std::min(height - 14, (width / 2 - 4) * 100 / 85) : std::min(width, height) / 2 - 3;
    lv_point_t centre;
    centre.x = at.x1 + width / 2;
    centre.y = needle ? at.y1 + radius + 6 : at.y1 + height / 2;
    const auto angle_of = [&](int steps) { return start + sweep * std::min(steps, view.segments) / view.segments; };
    const Scale& scale = scale_of(view.channel);
    for (int i = 0; i < scale.count; ++i) {
        const double to = i + 1 < scale.count ? scale.zones[i + 1].from : scale.max;
        draw_arc(layer, centre, radius, 4, start + static_cast<int>(sweep * position(scale, scale.zones[i].from)), start + static_cast<int>(sweep * position(scale, to)),
                 zone_color(scale.zones[i].zone), 255);
    }
    if (needle) {
        for (int k = 0; k <= 10; ++k) draw_ray(layer, centre, radius - 12, radius - 6, start + sweep * k / 10, 2, theme().muted, 255);
        if (view.held >= 0) draw_ray(layer, centre, radius - 18, radius - 2, angle_of(view.held), 4, theme().warning, 255);
        draw_ray(layer, centre, 14, radius - 8, angle_of(view.crest), 2, theme().accent, 120);
        draw_ray(layer, centre, 0, radius - 8, angle_of(view.lit), 4, theme().text, 255);
        draw_arc(layer, centre, 9, 9, 0, 359, theme().accent, 255);
    } else {
        const int ring = radius - 7;
        draw_arc(layer, centre, ring, 16, start, start + sweep, theme().border, 110);
        const std::uint32_t ink = scale.target ? zone_color(view.zone) : theme().accent;
        draw_arc(layer, centre, ring, 16, start, angle_of(view.lit), ink, 255);
        if (view.held >= 0) draw_ray(layer, centre, ring - 16, ring, angle_of(view.held), 4, theme().text, 255);
    }
}

// One bar, drawn in segments: the unlit ones faint, the solid level, the peak above it at half strength and the held mark.
void paint_meter(lv_event_t* e) {
    const MeterView& view = *static_cast<const MeterView*>(lv_event_get_user_data(e));
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t at;
    lv_obj_get_coords(view.bar, &at);
    if (view.face != Face::kBar) return paint_dial(view, layer, at);
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color(kWell);
    dsc.bg_opa = LV_OPA_COVER;
    dsc.border_color = color(kSilver);
    dsc.border_width = 1;
    dsc.radius = 3;
    lv_draw_rect(layer, &dsc, &at);
    dsc.border_width = 0;
    dsc.radius = 0;
    const Scale& scale = scale_of(view.channel);
    const int length = (view.vertical ? lv_area_get_height(&at) : lv_area_get_width(&at)) - 4;
    for (int i = 0; i < view.segments; ++i) {
        const int from = i * length / view.segments;
        const int to = std::max(from + 1, (i + 1) * length / view.segments - 1);
        const double middle = scale.min + (scale.max - scale.min) * (i + 0.5) / view.segments;
        const std::uint32_t ink = zone_color(scale.target && i < view.crest ? view.zone : zone_of(scale, middle));
        const std::uint8_t strength = i == view.held ? 255 : i < view.lit ? 255 : i < view.crest ? 128 : 40;
        dsc.bg_color = i == view.held ? color(kHoldMark) : lv_color_mix(color(ink), color(kWell), strength);
        lv_area_t segment = at;
        if (view.vertical) {
            segment.x1 += 3;
            segment.x2 -= 3;
            segment.y2 = at.y2 - 2 - from;
            segment.y1 = at.y2 - 1 - to;
        } else {
            segment.y1 += 2;
            segment.y2 -= 2;
            segment.x1 = at.x1 + 2 + from;
            segment.x2 = at.x1 + 1 + to;
        }
        lv_draw_rect(layer, &dsc, &segment);
    }
}

void meter_gone(lv_event_t* e) {
    MeterView* view = static_cast<MeterView*>(lv_event_get_user_data(e));
    g_meters.erase(std::remove(g_meters.begin(), g_meters.end(), view), g_meters.end());
    delete view;
}

MeterView* meter_bar(lv_obj_t* parent, const std::string& node, Channel channel, bool vertical, int width, int height) {
    MeterView* view = new MeterView;
    view->bar = plain(parent);
    view->node = node;
    view->channel = channel;
    view->vertical = vertical;
    view->segments = std::min(36, std::max(8, (vertical ? height : width) / 5));
    lv_obj_set_size(view->bar, width, height);
    lv_obj_add_event_cb(view->bar, paint_meter, LV_EVENT_DRAW_MAIN, view);
    lv_obj_add_event_cb(view->bar, meter_gone, LV_EVENT_DELETE, view);
    g_meters.push_back(view);
    return view;
}

// A needle meter (VU) with its name, figure and unit under the dial.
void vu_meter(lv_obj_t* parent, const std::string& node, const std::string& name, Channel channel, int width) {
    constexpr int kDial = 130;
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, width, kDial + 62);
    MeterView* view = meter_bar(o, node, channel, true, width, kDial);
    view->face = Face::kNeedle;
    view->segments = kDialSteps;
    const Scale& scale = scale_of(channel);
    lv_obj_t* lowest = label(o, number("%.0f", scale.min), kSmall, theme().muted);
    lv_obj_set_pos(lowest, 2, kDial - 26);
    lv_obj_t* highest = label(o, number("%.0f", scale.max), kSmall, theme().muted);
    lv_obj_align(highest, LV_ALIGN_TOP_RIGHT, -8, kDial - 26);
    lv_obj_t* caption = clipped(o, name + "  " + scale.unit, kSmall, theme().muted, width);
    lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(caption, 0, kDial + 2);
    view->value = label(o, kDash, kMedium, theme().text);
    lv_obj_set_width(view->value, width);
    lv_obj_set_style_text_align(view->value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(view->value, 0, kDial + 28);
}

// A ring gauge with its figure and unit inside and its name under it.
void ring_meter(lv_obj_t* parent, const std::string& node, const std::string& name, Channel channel, int size) {
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, size, size + 24);
    MeterView* view = meter_bar(o, node, channel, true, size, size);
    view->face = Face::kRing;
    view->segments = kDialSteps;
    view->value = label(o, kDash, kMedium, theme().text);
    lv_obj_set_width(view->value, size);
    lv_obj_set_style_text_align(view->value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(view->value, 0, size / 2 - 18);
    lv_obj_t* unit = label(o, scale_of(channel).unit, kSmall, theme().muted);
    lv_obj_set_width(unit, size);
    lv_obj_set_style_text_align(unit, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(unit, 0, size / 2 + 14);
    lv_obj_t* caption = clipped(o, name, kSmall, theme().text, size);
    lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(caption, 0, size);
}

// A lying meter in one line: its name, the bar and the figure with its unit.
void meter_row(lv_obj_t* parent, const std::string& node, const std::string& name, Channel channel, int width) {
    constexpr int kName = 112, kFigure = 108;
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, width, 24);
    lv_obj_t* caption = clipped(o, name, kSmall, theme().muted, kName - 6);
    lv_obj_align(caption, LV_ALIGN_LEFT_MID, 0, 0);
    MeterView* view = meter_bar(o, node, channel, false, width - kName - kFigure - 6, 16);
    lv_obj_align(view->bar, LV_ALIGN_LEFT_MID, kName, 0);
    view->value = label(o, kDash, kSmall, theme().text);
    lv_obj_set_width(view->value, kFigure);
    lv_obj_set_style_text_align(view->value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(view->value, LV_ALIGN_RIGHT_MID, 0, 0);
}

// The silver framed, blue tinted ground that the dials stand on.
lv_obj_t* meter_bank(lv_obj_t* parent, int width) {
    lv_obj_t* o = box(parent, theme().card, true);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(o, width, LV_SIZE_CONTENT);
    shade(o, mix(theme().accent, theme().card, 30), theme().card);
    lv_obj_set_style_border_color(o, color(kSilver), 0);
    lv_obj_set_style_radius(o, 12, 0);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(o, 8, 0);
    lv_obj_set_style_pad_column(o, 8, 0);
    return o;
}

// A figure that is read once, as a ring filled to its share of the whole; NaN is a dash and an empty ring.
void value_ring(lv_obj_t* parent, const std::string& name, const std::string& value, double share, std::uint32_t ink) {
    constexpr int kSize = 150, kWide = 176;
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, kWide, kSize + 26);
    lv_obj_t* arc = lv_arc_create(o);
    lv_obj_set_size(arc, kSize, kSize);
    lv_obj_set_pos(arc, (kWide - kSize) / 2, 0);
    lv_arc_set_rotation(arc, 135);
    lv_arc_set_bg_angles(arc, 0, 270);
    lv_arc_set_range(arc, 0, 1000);
    lv_arc_set_value(arc, std::isfinite(share) ? static_cast<int>(std::max(0.0, std::min(1.0, share)) * 1000) : 0);
    lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_color(arc, color(mix(theme().border, theme().card, 150)), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, color(ink), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 16, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 16, LV_PART_INDICATOR);
    lv_obj_t* figure = wrapped(o, value.empty() ? std::string(kDash) : value, kSmall, value.empty() ? theme().muted : theme().text, kSize - 40);
    lv_obj_set_style_text_align(figure, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(figure, (kWide - kSize) / 2 + 20, kSize / 2 - 22);
    lv_obj_t* caption = clipped(o, name, kSmall, theme().muted, kWide);
    lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(caption, 0, kSize + 2);
}

// The colours of the lines of a graph, one for each node in the order of the chain.
std::uint32_t line_color(std::size_t index) {
    const std::uint32_t colors[] = {theme().accent, theme().warning, theme().good, theme().bad};
    return colors[index % 4];
}

void graph_values(const GraphView& view) {
    for (const auto& line : view.series) {
        const auto found = g_past.find(line.first);
        for (std::size_t i = 0; i < kHistoryPoints; ++i) {
            double value = NAN;
            if (found != g_past.end()) value = view.what == Graph::kLevel ? found->second.level.at(i) : found->second.deviation.at(i);
            const std::int32_t point = std::isfinite(value) ? static_cast<std::int32_t>(std::lround(value * 10)) : LV_CHART_POINT_NONE;
            lv_chart_set_value_by_id(view.chart, line.second, static_cast<std::uint32_t>(i), point);
        }
    }
    lv_chart_refresh(view.chart);
}

// Adds the second that has just ended to the traces and moves the graphs on the glass.
void record_history(std::uint32_t now) {
    std::size_t steps = g_history_clock.steps(now);
    if (steps == 0) return;
    const bool live = g_state.link == Link::kOk;
    for (const Node& node : g_state.chain.nodes) {
        const Has has = has_of(node.id);
        if (!has.input && !has.mpx) continue;
        const NodeMeters* meters = live ? g_feed.current(node.id, now) : nullptr;
        Past& past = g_past[node.id];
        for (std::size_t i = 0; i < steps; ++i) {
            const bool newest = i + 1 == steps;   // the seconds that went by unseen stay empty
            double level = NAN, deviation = NAN;
            if (newest && meters != nullptr && meters->has_input) level = std::max(meters->left.peak, meters->right.peak);
            if (newest && meters != nullptr && meters->has_mpx) deviation = meters->deviation_khz;
            past.level.push(level);
            past.deviation.push(deviation);
        }
    }
    for (const GraphView* view : g_graphs) graph_values(*view);
}

void graph_gone(lv_event_t* e) {
    GraphView* view = static_cast<GraphView*>(lv_event_get_user_data(e));
    g_graphs.erase(std::remove(g_graphs.begin(), g_graphs.end(), view), g_graphs.end());
    delete view;
}

// A card with the last minute of every node that reports the reading: its figures on the left, the newest second on the right.
void graph_card(lv_obj_t* panel, Graph what) {
    std::vector<std::size_t> nodes;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Has has = has_of(g_state.chain.nodes[i].id);
        if (what == Graph::kLevel ? has.input : has.mpx) nodes.push_back(i);
    }
    if (nodes.empty()) return;
    lv_obj_t* o = card(panel, theme().border);
    lv_obj_t* head = head_row(o, 14);
    label(head, text(what == Graph::kLevel ? T::kLevelMinute : T::kDeviationMinute), kMedium, theme().text);
    lv_obj_t* keys = head_row(o, 20);
    for (const std::size_t i : nodes) {
        lv_obj_t* key = plain(keys);
        lv_obj_set_size(key, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(key, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(key, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(key, 8, 0);
        lv_obj_t* stroke = plain(key);
        lv_obj_set_size(stroke, 20, 6);
        lv_obj_set_style_radius(stroke, 3, 0);
        shade(stroke, line_color(i), line_color(i));
        label(key, g_state.chain.nodes[i].id, kSmall, theme().text);
    }
    constexpr int kAxis = 40, kHigh = 130, kPlot = kInnerWidth - kAxis - 4;
    const double low = what == Graph::kLevel ? -60 : 0, high = what == Graph::kLevel ? 0 : 100;
    lv_obj_t* frame = plain(o);
    lv_obj_set_size(frame, kInnerWidth - 2, kHigh + 16);
    for (int k = 0; k <= 2; ++k) {
        lv_obj_t* tick = label(frame, number("%.0f", high - (high - low) * k / 2), kSmall, theme().muted);
        lv_obj_set_style_text_font(tick, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(tick, 0, k * kHigh / 2);
    }
    GraphView* view = new GraphView;
    view->what = what;
    view->chart = lv_chart_create(frame);
    lv_obj_set_size(view->chart, kPlot, kHigh);
    lv_obj_set_pos(view->chart, kAxis, 8);
    lv_obj_remove_flag(view->chart, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(view->chart, LV_OBJ_FLAG_CLICKABLE);
    shade(view->chart, theme().card, mix(theme().accent, theme().card, 22));
    lv_obj_set_style_border_color(view->chart, color(theme().border), 0);
    lv_obj_set_style_border_width(view->chart, 1, 0);
    lv_obj_set_style_radius(view->chart, 8, 0);
    lv_obj_set_style_pad_all(view->chart, 4, 0);
    lv_obj_set_style_line_color(view->chart, color(mix(theme().border, theme().card, 140)), LV_PART_MAIN);
    lv_obj_set_style_line_width(view->chart, 3, LV_PART_ITEMS);
    lv_obj_set_style_size(view->chart, 0, 0, LV_PART_INDICATOR);
    lv_chart_set_type(view->chart, LV_CHART_TYPE_LINE);
    lv_chart_set_div_line_count(view->chart, 5, 7);
    lv_chart_set_point_count(view->chart, kHistoryPoints);
    lv_chart_set_range(view->chart, LV_CHART_AXIS_PRIMARY_Y, static_cast<std::int32_t>(low * 10), static_cast<std::int32_t>(high * 10));
    for (const std::size_t i : nodes) {
        view->series.emplace_back(g_state.chain.nodes[i].id, lv_chart_add_series(view->chart, color(line_color(i)), LV_CHART_AXIS_PRIMARY_Y));
    }
    lv_obj_add_event_cb(view->chart, graph_gone, LV_EVENT_DELETE, view);
    g_graphs.push_back(view);
    graph_values(*view);
}

// Marks that come and go with the readings of a node: silent, clipping, or nothing current.
void node_lamps(lv_obj_t* head, const std::string& node) {
    const auto add = [head, &node](Lamp lamp, T words, std::uint32_t mark) {
        lv_obj_t* o = chip(head, text(words), mark, theme().text, theme().card);
        lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
        g_lamps.push_back({o, node, lamp});
    };
    add(Lamp::kSilence, T::kSilence, theme().warning);
    add(Lamp::kClip, T::kClip, theme().bad);
    add(Lamp::kNoData, T::kChainNoData, theme().muted);
}

// Moves every bar on the glass one step; only the bars that changed are painted again.
void animate_meters() {
    const std::uint32_t now = lv_tick_get();
    const bool live = g_state.link == Link::kOk;
    record_history(now);
    for (MeterView* view : g_meters) {
        const MeterFeed& feed = !view->node.empty() && view->node.front() == '@' ? g_point_feed : g_feed;
        const NodeMeters* node = live ? feed.current(view->node, now) : nullptr;
        const Reading reading = reading_of(node, view->channel);
        const Scale& scale = scale_of(view->channel);
        Movement& movement = g_movement[view->node + "|" + std::to_string(static_cast<int>(view->channel))];
        if (!std::isfinite(reading.peak)) {
            movement = Movement{};   // what is not there is not left falling on the glass
            movement.at = now;
        } else if (movement.at != now) {
            const std::uint32_t elapsed = std::min<std::uint32_t>(now - movement.at, 1000u);
            movement.at = now;
            movement.body.shown = fall_or_rise(movement.body.shown, position(scale, reading.value), elapsed);
            movement.crest.shown = fall_or_rise(movement.crest.shown, position(scale, reading.peak), elapsed);
            hold(movement.crest, position(scale, reading.peak), now, elapsed);
        }
        const int lit = static_cast<int>(std::lround(movement.body.shown * view->segments));
        const int crest = static_cast<int>(std::lround(movement.crest.shown * view->segments));
        const int held = movement.crest.held > 0 ? std::max(0, static_cast<int>(std::lround(movement.crest.held * view->segments)) - 1) : -1;
        const Zone zone = std::isfinite(reading.peak) ? zone_of(scale, reading.peak) : Zone::kOk;
        if (lit != view->lit || crest != view->crest || held != view->held || zone != view->zone) {
            view->lit = lit;
            view->crest = crest;
            view->held = held;
            view->zone = zone;
            lv_obj_invalidate(view->bar);
        }
        if (view->value == nullptr) continue;
        std::string words = kDash;
        if (std::isfinite(reading.peak)) {
            words = number("%.1f", reading.peak);
            if (!view->vertical) words += std::string(" ") + scale.unit;
        }
        if (words != lv_label_get_text(view->value)) {
            lv_label_set_text(view->value, words.c_str());
            const bool over = std::isfinite(reading.peak) && zone == Zone::kOver;
            lv_obj_set_style_text_color(view->value, color(over ? theme().bad : theme().text), 0);
        }
    }
    for (const LampView& lamp : g_lamps) {
        const NodeMeters* node = live ? g_feed.current(lamp.node, now) : nullptr;
        bool on = false;
        switch (lamp.lamp) {
            case Lamp::kSilence: on = node != nullptr && node->silence; break;
            case Lamp::kClip: {
                const auto until = g_clip_until.find(lamp.node);
                on = node != nullptr && until != g_clip_until.end() && now < until->second;
                break;
            }
            case Lamp::kNoData: {
                const Has has = has_of(lamp.node);
                on = (has.input || has.mpx) && node == nullptr;
                break;
            }
        }
        if (on == lv_obj_has_flag(lamp.obj, LV_OBJ_FLAG_HIDDEN)) {
            if (on) lv_obj_remove_flag(lamp.obj, LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(lamp.obj, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// The small L and R of the bar on top, on every page: the first node of the chain that reports its input, named.
// Over the bars stands `caption`, or the name of the node without one. Says whether there was a meter to put there.
bool header_meter(lv_obj_t* parent, const std::string& caption) {
    if (g_state.link != Link::kOk) return false;
    for (const Node& node : g_state.chain.nodes) {
        if (!has_of(node.id).input) continue;
        constexpr int kWide = 100;   // a long node name ends in dots
        lv_obj_t* o = plain(parent);
        lv_obj_set_size(o, kWide, 48);
        clipped(o, caption.empty() ? node.id : caption, kSmall, theme().header_text, kWide);
        lv_obj_t* left = meter_bar(o, node.id, Channel::kLeft, false, kWide, 10)->bar;
        lv_obj_set_pos(left, 0, 25);
        lv_obj_t* right = meter_bar(o, node.id, Channel::kRight, false, kWide, 10)->bar;
        lv_obj_set_pos(right, 0, 37);
        return true;
    }
    return false;
}

// The lying input and deviation meters of a node, for the cards that are not about the signal alone.
void meter_lines(lv_obj_t* parent, const std::string& node, int width) {
    const Has has = has_of(node);
    if (has.input) {
        meter_row(parent, node, "L", Channel::kLeft, width);
        meter_row(parent, node, "R", Channel::kRight, width);
    }
    if (has.mpx) meter_row(parent, node, text(T::kDeviation), Channel::kDeviation, width);
}

// ---- orders ----
// A card of its own, edged in the colour of a fault, for what must not be touched by the way.
lv_obj_t* caution_card(lv_obj_t* panel) {
    lv_obj_t* o = card(panel, theme().bad);
    lv_obj_t* head = head_row(o, 8);
    lv_obj_t* sign = label(head, LV_SYMBOL_WARNING, kSmall, theme().bad);
    lv_obj_set_style_text_font(sign, &lv_font_montserrat_24, 0);
    label(head, text(T::kCaution), kSmall, theme().muted);
    return o;
}

// The button of an order: its second touch says what it is going to do.
void order_button(lv_obj_t* parent, T name, const Order& order) {
    const bool armed = g_pending.armed(order_key(order), lv_tick_get());
    const T words = !armed ? name : order.kind == OrderKind::kStartRf ? T::kConfirmRf : T::kTouchAgain;
    const char* sign = order.kind == OrderKind::kStartRf       ? LV_SYMBOL_PLAY
                       : order.kind == OrderKind::kStopRf       ? LV_SYMBOL_STOP
                       : order.kind == OrderKind::kRestartNode  ? LV_SYMBOL_REFRESH
                       : order.kind == OrderKind::kIdentify     ? LV_SYMBOL_EYE_OPEN
                                                                : LV_SYMBOL_OK;
    lv_obj_t* b = icon_button(parent, sign, text(words), armed, [order] { touch_order(order); });
    lv_obj_set_style_min_height(b, 60, 0);
    if (order.kind == OrderKind::kStartRf) {
        lv_obj_set_style_border_color(b, color(theme().bad), 0);
        if (armed) lv_obj_set_style_bg_color(b, color(theme().bad), 0);
    }
}

// What to do to be let in: on a cable locked with a PIN, give the PIN.
T sign_note() {
    return g_state.settings.use_usb && g_state.usb_open && g_state.settings.usb_lock == cable::kLockPin ? T::kPinFirst : T::kSignInFirst;
}

// Why there are no buttons, when there are none.
bool orders_open(lv_obj_t* panel) {
    if (!actions_on(g_state)) {
        note(panel, T::kActionsOff);
        return false;
    }
    if (g_state.session != Session::kSignedIn) {
        note(panel, sign_note());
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
// The large panel of the state of the chain, filled with the colour of that state.
void hero(lv_obj_t* parent, int width, int height) {
    const StageView view = g_state.overall;
    // dark enough for white words in every theme
    const std::uint32_t fill = view == StageView::kOk ? 0x16A34A : view == StageView::kDegraded ? 0xD97706 : view == StageView::kFault ? 0xDC2626 : 0x475569;
    lv_obj_t* o = box(parent, fill, true);
    shade(o, fill, mix(fill, 0x000000, 196), LV_GRAD_DIR_HOR);
    lv_obj_set_style_border_color(o, color(mix(0xFFFFFF, fill, 90)), 0);
    lv_obj_set_size(o, width, height);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* disc = plain(o);
    lv_obj_set_size(disc, 56, 56);
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    shade(disc, 0xFFFFFF, 0xD6DEEA);
    lv_obj_align(disc, LV_ALIGN_LEFT_MID, 12, 0);
    const char* sign = view == StageView::kOk ? LV_SYMBOL_OK : view == StageView::kNoData ? LV_SYMBOL_MINUS : LV_SYMBOL_WARNING;
    lv_obj_t* symbol = label(disc, sign, kSmall, fill);
    lv_obj_set_style_text_font(symbol, &lv_font_montserrat_24, 0);
    lv_obj_center(symbol);
    lv_obj_t* words = wrapped(o, text(view_text(view)), kMedium, 0xFFFFFF, width - 92);
    lv_obj_align(words, LV_ALIGN_LEFT_MID, 80, 0);
}

// The key readings at a glance, one card per node of the chain and the last minute of their level.
// The words of a code of the main and backup catalogue; an unknown one is shown as it is.
std::string reason_words(const std::string& code) {
    const char* words = reason_text(code, language());
    return words != nullptr ? std::string(words) : code;
}

// The main and backup chains of the server, to look at: which leg is on air, how each one is and why. Nothing is drawn without chains or when switched off.
void redundancy_card(lv_obj_t* panel) {
    const Redundancy& r = g_state.redundancy;
    if (!g_state.settings.show_redundancy || !r.ok || r.chains.empty()) return;
    lv_obj_t* o = card(panel, theme().border);
    lv_obj_t* head = head_row(o, 16);
    label(head, text(T::kRedundancy), kMedium, theme().text);
    for (const RedundancyChain& chain : r.chains) {
        std::string line = chain.id + "   " + text(chain.manual ? T::kModeManual : T::kModeAuto);
        for (const std::string& lock : chain.locks) line += "   " + reason_words(lock);
        card_line(o, line, chain.locks.empty() ? theme().text : theme().warning);
        for (const RedundancyLeg& leg : chain.legs) {
            const bool on_air = leg.backup == chain.on_backup;
            std::string words = std::string(text(leg.backup ? T::kLegBackup : T::kLegMain)) + (on_air ? std::string(" (") + text(T::kLegOnAir) + ")" : std::string()) +
                                ": " + reason_words(leg.health);
            for (const std::string& reason : leg.reasons) words += "  -  " + reason_words(reason);
            const std::uint32_t ink = leg.health == "failed" ? theme().bad : leg.health == "degraded" ? theme().warning : leg.health == "ok" ? theme().good : theme().muted;
            card_line(o, words, ink);
        }
    }
    if (r.total > r.chains.size()) card_line(o, std::to_string(r.total - r.chains.size()) + " " + text(T::kMoreEntries), theme().muted);
}

// What the equipment has at work, from what the server has said.
Activity activity() {
    Activity a;
    a.known = g_state.link == Link::kOk && g_state.chain.ok && !g_has.empty();
    for (const auto& entry : g_has) {
        a.input = a.input || entry.second.input;
        a.mpx = a.mpx || entry.second.mpx;
    }
    for (const Node& node : g_state.chain.nodes) a.rds = a.rds || !node.rds_ps.empty();
    a.nodes = !g_state.nodes.ok || !g_state.nodes.nodes.empty();
    a.processor = g_state.processor.ok && g_state.processor.available;
    return a;
}

bool shown(Menu entry) { return listed(entry, activity(), g_state.settings.show_all_menu); }

// One stage of the chain as a block to touch: its sign, name, how it is and its live meter; it opens the page about it.
lv_obj_t* stage_block(lv_obj_t* parent, const char* sign, T name, Page to, int width, std::uint32_t edge) {
    lv_obj_t* b = goes_to(button(parent, "", false, [to] { show(to); }, kSmall), to);
    lv_obj_set_size(b, width, 128);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_set_style_border_color(b, color(edge), 0);
    lv_obj_set_style_border_width(b, 3, 0);
    lv_obj_delete(lv_obj_get_child(b, 0));
    lv_obj_t* icon = nullptr;
    if (sign == nullptr) {   // the RDS symbol
        icon = lv_image_create(b);
        lv_image_set_src(icon, rds_logo());
    } else {
        icon = label(b, sign, kSmall, theme().accent);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_48, 0);
    }
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 2);
    lv_obj_t* words = clipped(b, text(name), kSmall, theme().text, width - 16);
    lv_obj_set_style_text_align(words, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(words, 5, 54);
    return b;
}

void stage_meter(lv_obj_t* block, const std::string& node, Channel channel, int width) {
    MeterView* view = meter_bar(block, node, channel, false, width - 24, 12);
    lv_obj_remove_flag(view->bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(view->bar, 9, 80);
    view->value = label(block, kDash, kSmall, theme().text);
    lv_obj_set_width(view->value, width - 16);
    lv_obj_set_style_text_align(view->value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(view->value, 5, 94);
}

void chain_diagram(lv_obj_t* panel) {
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kSignalChain), theme().text, kMedium);
    lv_obj_t* line = row(o, 10);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);   // fewer stages stay together
    constexpr int kBlock = 158;   // the RDS one is 24 wider, and the row is as wide as four of 164
    // the first node that reports each reading stands for its stage
    std::size_t input = kMaxShownNodes, mpx = kMaxShownNodes;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Has has = has_of(g_state.chain.nodes[i].id);
        if (has.input && input == kMaxShownNodes) input = i;
        if (has.mpx && mpx == kMaxShownNodes) mpx = i;
    }
    bool first = true;
    const auto arrow = [&] {
        if (!first) {
            lv_obj_t* a = label(line, LV_SYMBOL_RIGHT, kSmall, theme().accent);
            lv_obj_set_style_text_font(a, &lv_font_montserrat_24, 0);
        }
        first = false;
    };
    const auto edge = [](std::size_t node) { return node < kMaxShownNodes ? view_color(g_state.node_views[node]) : theme().border; };
    if (shown(Menu::kAudio)) {
        arrow();
        lv_obj_t* b = stage_block(line, LV_SYMBOL_AUDIO, T::kAudio, Page::kAudio, kBlock, edge(input));
        if (input < kMaxShownNodes) stage_meter(b, g_state.chain.nodes[input].id, Channel::kLeft, kBlock);
    }
    if (shown(Menu::kMpx)) {
        arrow();
        lv_obj_t* b = stage_block(line, LV_SYMBOL_SHUFFLE, T::kMpx, Page::kMpx, kBlock, edge(mpx));
        if (mpx < kMaxShownNodes) stage_meter(b, g_state.chain.nodes[mpx].id, Channel::kDeviation, kBlock);
    }
    if (shown(Menu::kRds)) {
        arrow();
        lv_obj_t* b = stage_block(line, nullptr, T::kMuxRds, Page::kRds, kBlock + 24, edge(mpx));
        if (mpx < kMaxShownNodes) stage_meter(b, g_state.chain.nodes[mpx].id, Channel::kRds, kBlock + 24);
    }
    if (shown(Menu::kTransmitter)) {
        arrow();
        std::size_t online = 0;
        for (const ListedNode& n : g_state.nodes.nodes) online += n.online ? 1u : 0u;
        const bool known = g_state.nodes.ok && !g_state.nodes.nodes.empty();
        lv_obj_t* b = stage_block(line, LV_SYMBOL_POWER, T::kModulator, Page::kTransmitter, kBlock,
                                  !known ? theme().border : online == g_state.nodes.nodes.size() ? theme().good : theme().warning);
        // the server does not say whether RF is on: what is shown is how many nodes answer
        lv_obj_t* figure = label(b, known ? std::to_string(online) + " / " + std::to_string(g_state.nodes.total) : std::string(kDash), kMedium, theme().text);
        lv_obj_align(figure, LV_ALIGN_BOTTOM_MID, 0, -8);
    }
}

void status_page(lv_obj_t* panel) {
    title(panel, T::kStatus);
    constexpr int kHero = 316;
    constexpr int kTile = (kContentWidth - kHero - 3 * 8) / 3;
    constexpr int kHigh = 100;
    if (g_state.link != Link::kOk) {
        offline_state(panel);
        return;
    }
    lv_obj_t* summary = tiles(panel);
    hero(summary, kHero, kHigh);
    std::string alarms = kDash;
    std::uint32_t alarm_ink = theme().good;
    if (g_state.alarms.ok) {
        alarms = std::to_string(g_state.alarms.active_total);
        if (g_state.alarms.active_total > 0) alarm_ink = severity_color(g_state.alarms.active.empty() ? Severity::kInfo : g_state.alarms.active.front().severity);
    }
    tile(summary, text(T::kAlarms), alarms, kTile, kHigh, kLarge, alarm_ink, true);
    std::string online = kDash;
    if (g_state.nodes.ok) {
        const std::size_t count = static_cast<std::size_t>(std::count_if(g_state.nodes.nodes.begin(), g_state.nodes.nodes.end(), [](const ListedNode& n) { return n.online; }));
        online = std::to_string(count) + " / " + std::to_string(g_state.nodes.total);
    }
    tile(summary, text(T::kOnline), online, kTile, kHigh, kLarge, theme().accent, true);
    tile(summary, text(T::kServer), text(link_text(g_state.link)), kTile, kHigh, kSmall, theme().good, true);
    if (g_state.chain.nodes.empty()) {
        empty_state(panel, LV_SYMBOL_LIST, text(T::kNoNodes), text(T::kHintNoNodes));
        return;
    }
    chain_diagram(panel);
    constexpr int kHalf = (kContentWidth - 8) / 2;
    constexpr int kHalfInner = kHalf - 2 * kCardPad - 6;
    lv_obj_t* grid = row(panel, 8);
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(grid, i, kHalf);
        node_lamps(lv_obj_get_child(o, 0), node.id);
        meter_lines(o, node.id, kHalfInner);
        lv_obj_t* readings = tiles(o);
        constexpr int kLevelWide = 140;   // the longest words for the drift need the rest
        tile(readings, text(T::kLevel), level_line(node), kLevelWide, 74);
        tile(readings, text(T::kDrift), drift_line(node), kHalfInner - 8 - kLevelWide, 74);
        clipped(o, "RDS  " + node.rds_pi + "  " + (node.rds_ps.empty() ? std::string(kDash) : node.rds_ps), kSmall, theme().text, kHalfInner);
    }
    more_nodes(panel);
    redundancy_card(panel);
    graph_card(panel, Graph::kLevel);
}

// ---- audio, MPX, RDS ----
// The two network paths of the nodes that report them; nothing is drawn when no node does.
void network_card(lv_obj_t* panel) {
    if (!g_state.network.ok || g_state.network.nodes.empty()) return;
    bool down = false;
    for (const NetworkNode& node : g_state.network.nodes) down = down || node.path_down;
    lv_obj_t* o = card(panel, down ? theme().warning : theme().border);
    card_line(o, text(T::kNetPaths), theme().text, kMedium);
    if (down) card_line(o, text(T::kPathDown), theme().warning);
    for (const NetworkNode& node : g_state.network.nodes) {
        card_line(o, node.id, theme().text);
        lv_obj_t* readings = tiles(o);
        const auto path = [&](T name, int state) {
            if (state < 0) return;
            tile(readings, text(name), text(state != 0 ? T::kPathUp : T::kPathSilent), 150, 74, kMedium, state != 0 ? theme().good : theme().warning);
        };
        path(T::kPathA, node.path_a);
        path(T::kPathB, node.path_b);
        if (node.missed_a >= 0) tile(readings, text(T::kMissedA), number("%.0f", node.missed_a), 232, 74);
        if (node.missed_b >= 0) tile(readings, text(T::kMissedB), number("%.0f", node.missed_b), 232, 74);
        if (node.gap_ms >= 0) tile(readings, text(T::kPathGap), number("%.1f", node.gap_ms), 270, 74);
        if (node.has_sync) tile(readings, text(T::kSyncError), number("%+.0f", node.sync_us), 320, 74);
    }
}

// A button that shows only a sign; the one in use is filled, one that cannot be used is faint.
lv_obj_t* sign_button(lv_obj_t* parent, const char* sign, bool in_use, bool usable, Handler handler) {
    lv_obj_t* b = icon_button(parent, sign, std::string(), in_use, std::move(handler));
    if (!usable) {
        lv_obj_add_state(b, LV_STATE_DISABLED);
        lv_obj_set_style_opa(b, LV_OPA_40, 0);
    }
    return b;
}

// The meters at the input and the output of the audio processor and of the stereo coder.
void points_card(lv_obj_t* panel) {
    lv_obj_t* o = card(panel, theme().border);
    lv_obj_t* choice = row(o, 8);
    const auto stage = [choice](const char* sign, int which) {
        sign_button(choice, sign, g_stage == which, true, [which] {
            g_stage = which;
            redraw_later();
        });
    };
    const auto side = [choice](const char* sign, int which) {
        sign_button(choice, sign, g_side == which, true, [which] {
            g_side = which;
            redraw_later();
        });
    };
    stage(LV_SYMBOL_SETTINGS, 0);
    stage(LV_SYMBOL_SHUFFLE, 1);
    side(LV_SYMBOL_DOWNLOAD, 0);
    side(LV_SYMBOL_UPLOAD, 1);
    side(LV_SYMBOL_LOOP, 2);
    const T sides[] = {T::kPointInput, T::kPointOutput, T::kPointBoth};
    card_line(o, std::string(text(g_stage == 0 ? T::kPointProcessor : T::kPointCoder)) + " - " + text(sides[g_side]), theme().text);
    constexpr int kWide = kInnerWidth - 6;
    if (g_side != 1) {
        // what enters the coder is what left the processor
        const char* point = g_stage == 0 ? kPointProcessorIn : kPointCoderIn;
        card_line(o, text(g_stage == 0 ? T::kPointInput : T::kPointCoderIn), theme().muted);
        meter_row(o, point, "L", Channel::kLeft, kWide);
        meter_row(o, point, "R", Channel::kRight, kWide);
    }
    if (g_side != 0) {
        card_line(o, text(T::kPointOutput), theme().muted);
        if (g_stage == 0) {
            meter_row(o, kPointProcessorOut, "L", Channel::kLeft, kWide);
            meter_row(o, kPointProcessorOut, "R", Channel::kRight, kWide);
        } else {   // after the coder there is one composite signal
            meter_row(o, kPointCoderOut, text(T::kDeviation), Channel::kDeviation, kWide);
            meter_row(o, kPointCoderOut, text(T::kPilot), Channel::kPilot, kWide);
            meter_row(o, kPointCoderOut, "RDS", Channel::kRds, kWide);
        }
    }
}

// Listening on the speaker of the screen.
void listen_card(lv_obj_t* panel) {
    lv_obj_t* o = card(panel, theme().border);
    card_line(o, text(T::kListenTitle), theme().text, kMedium);
    const bool allowed = g_state.settings.listen_enabled;
    const bool signed_in = g_state.session == Session::kSignedIn && role_may_listen(g_state.operator_role);
    // over the USB cable the program on the computer has to carry the sound
    const bool cable_silent = g_state.settings.use_usb && !g_state.usb_sound;
    const bool usable = allowed && g_points.listen_enabled && g_points.listen_available && signed_in && !cable_silent;
    lv_obj_t* line = row(o, 8);
    sign_button(line, LV_SYMBOL_POWER, allowed, true, [] {
        g_draft = g_state.settings;
        g_draft.listen_enabled = !g_draft.listen_enabled;
        save_draft();
    });
    const auto source = [line, usable](const char* sign, ListenPoint point) {
        const bool playing = g_state.listening == point;
        sign_button(line, sign, playing, usable, [point, playing] {
            if (g_actions.listen) g_actions.listen(playing ? ListenPoint::kNone : point);
        });
    };
    source(LV_SYMBOL_WIFI, ListenPoint::kStream);
    source(LV_SYMBOL_SETTINGS, ListenPoint::kProcessor);
    source(LV_SYMBOL_SHUFFLE, ListenPoint::kCoder);
    sign_button(line, LV_SYMBOL_STOP, false, g_state.listening != ListenPoint::kNone, [] {
        if (g_actions.listen) g_actions.listen(ListenPoint::kNone);
    });
    const auto volume = [line](const char* sign, int step) {
        sign_button(line, sign, false, true, [step] {
            g_draft = g_state.settings;
            g_draft.listen_volume = clamped(g_draft.listen_volume + step, 0, kMaxListenVolume);
            save_draft();
        });
    };
    volume(LV_SYMBOL_MINUS, -10);
    volume(LV_SYMBOL_PLUS, 10);
    card_line(o, std::string(text(T::kVolume)) + " " + std::to_string(g_state.settings.listen_volume) + " %", theme().muted);
    std::string state;
    if (!allowed) state = std::string(text(T::kListenAllow)) + ": " + text(T::kOff);
    else if (cable_silent) state = text(T::kListenNoCableSound);
    else if (!g_points.listen_enabled) state = text(T::kListenServerOff);
    else if (!g_points.listen_available) state = text(T::kListenNothing);
    else if (!signed_in) state = text(T::kListenSignIn);
    else if (g_state.listen_failed) state = text(T::kListenFailed);
    else if (g_state.listening == ListenPoint::kStream) state = std::string(text(T::kListenPlaying)) + ": " + text(T::kListenStream);
    else if (g_state.listening == ListenPoint::kProcessor) state = std::string(text(T::kListenPlaying)) + ": " + text(T::kListenAfterProc);
    else if (g_state.listening == ListenPoint::kCoder) state = std::string(text(T::kListenPlaying)) + ": " + text(T::kListenAfterCoder);
    else state = text(T::kListenPick);
    card_line(o, state, theme().muted);
}

void audio_page(lv_obj_t* panel) {
    title(panel, T::kAudio);
    if (g_points.ok && g_state.link == Link::kOk) {
        points_card(panel);
        listen_card(panel);
    }
    if (!chain_list(panel)) return;
    if (g_without_meters) note(panel, T::kNoMeters);
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        node_lamps(lv_obj_get_child(o, 0), node.id);
        if (has_of(node.id).input) {
            lv_obj_t* bank = meter_bank(o, kInnerWidth - 6);
            vu_meter(bank, node.id, "L", Channel::kLeft, 300);
            vu_meter(bank, node.id, "R", Channel::kRight, 300);
            lv_obj_t* figures = tiles(o);
            constexpr int kThirdWide = (kInnerWidth - 6 - 2 * 8) / 3;
            tile(figures, text(T::kLevel), level_line(node), kThirdWide, 74);
            tile(figures, text(T::kDrift), drift_line(node), kThirdWide, 74);
            tile(figures, text(T::kReceived), number("%.0f", node.received), kThirdWide, 74);
            tile(figures, text(T::kLost), number("%.0f", node.lost), kThirdWide, 74);
            tile(figures, text(T::kReordered), number("%.0f", node.reordered), kThirdWide, 74);
            continue;
        }
        level_bar(o, node.level_dbfs);
        lv_obj_t* readings = tiles(o);
        tile(readings, text(T::kLevel), level_line(node), 150, 74);
        tile(readings, text(T::kDrift), drift_line(node), 170, 74);
        tile(readings, text(T::kReceived), number("%.0f", node.received), 126, 74);
        tile(readings, text(T::kLost), number("%.0f", node.lost), 126, 74);
        tile(readings, text(T::kReordered), number("%.0f", node.reordered), 150, 74);
    }
    more_nodes(panel);
    network_card(panel);
    graph_card(panel, Graph::kLevel);
}

void mpx_page(lv_obj_t* panel) {
    title(panel, T::kMpx);
    note(panel, T::kMpxNote);
    if (!chain_list(panel)) return;
    constexpr int kTile = (kInnerWidth - 6 - 3 * 8) / 4;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        node_lamps(lv_obj_get_child(o, 0), node.id);
        if (has_of(node.id).mpx) {
            lv_obj_t* bank = meter_bank(o, kInnerWidth - 6);
            ring_meter(bank, node.id, text(T::kDeviation), Channel::kDeviation, 200);
            ring_meter(bank, node.id, text(T::kPilot), Channel::kPilot, 200);
            ring_meter(bank, node.id, "RDS", Channel::kRds, 200);
            lv_obj_t* figures = tiles(o);
            constexpr int kHalfWide = (kInnerWidth - 6 - 8) / 2;
            tile(figures, text(T::kLevel), level_line(node), kHalfWide, 74);
            tile(figures, text(T::kMpxPower), kDash, kHalfWide, 74);
            limiter_line(o, node);
            continue;
        }
        level_bar(o, node.level_dbfs);
        lv_obj_t* readings = tiles(o);
        tile(readings, text(T::kLevel), level_line(node), kTile, 74);
        // without meter readings these are not published: they stay a dash, never a made-up figure
        for (const T name : {T::kPilot, T::kDeviation, T::kMpxPower}) tile(readings, text(name), kDash, kTile, 74);
        limiter_line(o, node);
    }
    more_nodes(panel);
    graph_card(panel, Graph::kDeviation);
}

std::string rds_profile_name(int profile) {
    static constexpr T kNames[kRds2Profile] = {T::kRdsBasic, T::kRdsIntermediate, T::kRdsAdvanced, T::kRdsComplete};
    return profile >= 0 && profile < kRds2Profile ? std::string(text(kNames[profile])) : std::string("RDS2");
}

// The profile of the RDS pages, chosen on the screen and kept with its settings.
void rds_profile_row(lv_obj_t* panel) {
    lv_obj_t* line = head_row(panel, 8);
    label(line, text(T::kRdsProfile), kSmall, theme().muted);
    for (int i = 0; i < kRdsProfileCount; ++i) {
        button(line, rds_profile_name(i), g_state.settings.rds_profile == i, [i] {
            g_draft = g_state.settings;
            g_draft.rds_profile = i;
            save_draft();
        }, kSmall);
    }
}

// The RDS2 part, shown with the rds2 profile only. No node takes it yet: it says so and offers nothing.
void rds2_card(lv_obj_t* panel) {
    if (g_state.settings.rds_profile != kRds2Profile) return;
    lv_obj_t* o = card(panel, theme().muted);
    card_line(o, text(T::kRds2Title), theme().text, kMedium);
    card_line(o, "66.5 kHz   71.25 kHz   76 kHz", theme().muted);
    card_line(o, text(T::kRds2Off), theme().muted);
}

void changed();   // ui_edit.inc: the page is drawn again
#include "ui_studio.inc"
#include "ui_edit.inc"

void rds_page(lv_obj_t* panel) {
    title(panel, T::kRds);
    lv_image_set_src(lv_image_create(panel), rds_logo());
    note(panel, T::kRdsNote);
    rds_profile_row(panel);
    rds2_card(panel);
    goes_to(icon_button(panel, LV_SYMBOL_EDIT, text(T::kEditLive), false, [] { show(Page::kRdsEdit); }), Page::kRdsEdit);
    if (!chain_list(panel)) return;
    for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
        const Node& node = g_state.chain.nodes[i];
        lv_obj_t* o = node_card(panel, i);
        lv_obj_t* readings = tiles(o);
        tile(readings, "PI", node.rds_pi, 200, 86, kLarge);
        tile(readings, "PS", node.rds_ps, kInnerWidth - 6 - 208, 86, kLarge);
        if (has_of(node.id).mpx) {
            node_lamps(lv_obj_get_child(o, 0), node.id);
            meter_row(o, node.id, "RDS", Channel::kRds, kInnerWidth - 6);
        }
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
    goes_to(icon_button(panel, LV_SYMBOL_EDIT, text(T::kPowerPlan), false, [] { show(Page::kPowerEdit); }), Page::kPowerEdit);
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
            lv_obj_t* head = head_row(o);
            label(head, chosen->id, kMedium, theme().text);
            chip(head, text(chosen->online ? T::kOnline : T::kOffline), chosen->online ? theme().good : theme().muted, theme().text, theme().card);
            card_line(o, std::string(text(T::kLastMessage)) + "  " + utc(chosen->last_seen_ms), theme().muted);
            node_lamps(head, chosen->id);
            meter_lines(o, chosen->id, kInnerWidth - 6);
            if (open) {
                lv_obj_t* first = row(o, 12);
                order_button(first, T::kIdentify, {OrderKind::kIdentify, chosen->id, ""});
                // what stops or starts something stays apart from what only asks
                lv_obj_t* danger = caution_card(panel);
                lv_obj_t* second = row(danger, 12);
                order_button(second, T::kStopRf, {OrderKind::kStopRf, chosen->id, ""});
                order_button(second, T::kStartRf, {OrderKind::kStartRf, chosen->id, ""});
                if (role_may_send(g_state.operator_role, OrderKind::kRestartNode)) order_button(second, T::kRestartNode, {OrderKind::kRestartNode, chosen->id, ""});
                frequency_card(panel, chosen->id);
            }
        }
    }
    if (g_state.orders.ok && !g_state.orders.list.empty()) {
        lv_obj_t* latest = card(panel, theme().border);
        card_line(latest, text(T::kOrders), theme().text, kMedium);
        for (const SentOrder& o : g_state.orders.list) card_line(latest, o.node_id + "   " + o.name + "   " + text(order_status_text(o.status)), theme().text);
    }
}

// ---- emergency warnings and traffic messages ----
constexpr int kBannerHeight = 70;

#include "ui_processor.inc"
#include "ui_clock.inc"

bool banner_shown() { return g_state.settings.show_warnings && g_state.link == Link::kOk && g_state.alerts.ok && !g_state.alerts.active.empty(); }

std::string warning_line(const Warning& warning) {
    std::string out = std::string(text(T::kWarnSince)) + " " + utc(warning.start_ms) + "   ";
    out += warning.max_s > 0 ? std::string(text(T::kWarnLimit)) + " " + number("%.0f", warning.max_s / 60.0) + " min" : std::string(text(T::kWarnNoLimit));
    if (!warning.answered) out += std::string("   ") + text(T::kWarnUnconfirmed);
    return out;
}

// The warning that is on, above every page: the newest one, how many more there are and the button that ends it.
void warning_banner(lv_obj_t* screen) {
    const Warning& warning = g_state.alerts.active.front();
    const std::uint32_t fill = warning.test ? 0xB45309 : 0xB91C1C;   // dark enough for white words in every theme
    lv_obj_t* bar = box(screen, fill, false);
    lv_obj_set_size(bar, kPageWidth, kBannerHeight);
    lv_obj_set_pos(bar, kMenuWidth, kHeaderHeight);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    const bool may_end = can_order(g_state) && role_may_send(g_state.operator_role, OrderKind::kEndWarning);
    const int width = kPageWidth - 24 - (may_end ? 232 : 0);
    std::string head = std::string(text(warning.test ? T::kWarnTest : T::kWarnAlarm)) + "   " + warning.node_id;
    if (g_state.alerts.total > 1) head += "   +" + std::to_string(g_state.alerts.total - 1);
    lv_obj_t* first = clipped(bar, head, kMedium, 0xFFFFFF, width);
    lv_obj_set_pos(first, 12, 8);
    const bool refused = g_state.notice == Notice::kRefused;
    lv_obj_t* second = clipped(bar, refused ? std::string(text(T::kOrderRefused)) + ": " + g_state.notice_reason : warning_line(warning), kSmall, 0xFFFFFF, width);
    lv_obj_set_pos(second, 12, 41);
    if (!may_end) return;
    const Order end{OrderKind::kEndWarning, warning.node_id, ""};
    const bool armed = g_pending.armed(order_key(end), lv_tick_get());
    lv_obj_t* stop = button(bar, text(armed ? T::kTouchAgain : T::kEndWarning), armed, [end] { touch_order(end); }, kSmall);
    lv_obj_set_width(stop, 220);
    lv_obj_align(stop, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_t* words = lv_obj_get_child(stop, 0);
    lv_obj_set_width(words, 196);   // a long confirmation text takes a second line instead of being cut
    lv_label_set_long_mode(words, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(words, LV_TEXT_ALIGN_CENTER, 0);
}

// The three switches of the server, the banner of this screen and what is true about the time limit.
void warning_card(lv_obj_t* panel) {
    const Alerts& alerts = g_state.alerts;
    if (!alerts.ok) return;   // a server without these functions, or no answer yet
    lv_obj_t* o = card(panel, alerts.active.empty() ? theme().border : theme().bad);
    card_line(o, text(T::kWarnCard), theme().text, kMedium);
    const bool admin = can_order(g_state) && role_may_send(g_state.operator_role, OrderKind::kSwitchEws);
    lv_obj_t* switches = row(o, 8);
    const struct { T name; OrderKind kind; bool on, known; } list[] = {{T::kEwsSwitch, OrderKind::kSwitchEws, alerts.ews, true},
                                                                       {T::kTmcSwitch, OrderKind::kSwitchTmc, alerts.tmc, true},
                                                                       {T::kOperatorStart, OrderKind::kSwitchOperatorStart, alerts.operator_start, alerts.has_operator_start}};
    for (const auto& s : list) {
        if (!s.known) continue;
        const std::string words = std::string(text(s.name)) + ": " + text(s.on ? T::kOn : T::kOff);
        if (!admin) {
            chip(switches, words, s.on ? theme().warning : theme().muted, theme().text, theme().card);
            continue;
        }
        const Order order{s.kind, "", s.on ? "off" : "on"};
        const bool armed = g_pending.armed(order_key(order), lv_tick_get());
        button(switches, armed ? std::string(text(T::kTouchAgain)) : words, armed || s.on, [order] { touch_order(order); }, kSmall);
    }
    if (!admin) card_line(o, text(T::kWarnAdmin), theme().muted);
    lv_obj_t* local = row(o, 8);
    switch_setting(local, T::kBannerSwitch, &Settings::show_warnings);
    card_line(o, text(T::kWarnNote), theme().muted);
}

// ---- alarms and history ----
// The title of an alarm of the catalogue in the language of the screen; any other code is shown as it is.
std::string alarm_name(const std::string& code) {
    const char* title = alarm_title(code, language());
    return title != nullptr ? std::string(title) : code;
}

// How many of the active alarms on the screen are of each severity; "+" when the server holds more than are listed.
void severity_counts(lv_obj_t* parent) {
    lv_obj_t* counts = row(parent, 8);
    for (const Severity severity : {Severity::kCritical, Severity::kWarning, Severity::kInfo}) {
        const auto found = std::count_if(g_state.alarms.active.begin(), g_state.alarms.active.end(), [severity](const Alarm& a) { return a.severity == severity; });
        const bool more = found > 0 && g_state.alarms.active_total > g_state.alarms.active.size();
        const std::uint32_t mark = found > 0 ? severity_color(severity) : theme().muted;
        lv_obj_t* o = card(counts, mark, (kContentWidth - 2 * 8) / 3);
        lv_obj_t* head = head_row(o, 12);
        lv_obj_t* sign = label(head, severity == Severity::kCritical ? LV_SYMBOL_WARNING : severity == Severity::kWarning ? LV_SYMBOL_BELL : LV_SYMBOL_LIST, kSmall, mark);
        lv_obj_set_style_text_font(sign, &lv_font_montserrat_48, 0);
        label(head, std::to_string(found) + (more ? "+" : ""), kLarge, mark);
        clipped(o, text(severity_text(severity)), kSmall, theme().muted, (kContentWidth - 2 * 8) / 3 - 2 * kCardPad - 8);
    }
}

// The history can be narrowed to one severity; the button goes through all of them.
void history_filter(lv_obj_t* parent) {
    const char* shown = text(g_history_filter == 0 ? T::kAllAlarms : severity_text(static_cast<Severity>(g_history_filter - 1)));
    button(parent, shown, g_history_filter != 0, [] {
        g_history_filter = (g_history_filter + 1) % 4;
        redraw_later();
    }, kSmall);
}

void alarms_page(lv_obj_t* panel) {
    title(panel, T::kAlarms);
    if (!connected(panel)) return;
    const bool open = orders_open(panel);
    notice_line(panel);
    warning_card(panel);
    if (!g_state.alarms.ok) {
        note(panel, T::kBadAnswer);
        return;
    }
    label(panel, std::string(text(T::kActiveAlarms)) + "  (" + std::to_string(g_state.alarms.active_total) + ")", kMedium, theme().text);
    severity_counts(panel);
    if (g_state.alarms.active.empty()) {
        lv_obj_t* quiet = card(panel, theme().good);
        lv_obj_t* line = head_row(quiet, 12);
        lv_obj_t* sign = label(line, LV_SYMBOL_OK, kSmall, theme().good);
        lv_obj_set_style_text_font(sign, &lv_font_montserrat_24, 0);
        label(line, text(T::kNoAlarms), kLarge, theme().good);
    }
    for (const Alarm& alarm : g_state.alarms.active) {
        lv_obj_t* o = card(panel, severity_color(alarm.severity));
        lv_obj_t* head = head_row(o, 20);
        chip(head, text(severity_text(alarm.severity)), severity_color(alarm.severity), theme().text, theme().card);
        label(head, alarm.node_id, kSmall, theme().text);
        label(head, alarm_name(alarm.code), kSmall, theme().text);
        bool marked = false;   // the mark of the message is said by the corner of the screen
        const std::string message = without_simulated_mark(alarm.message, marked);
        if (!message.empty()) card_line(o, message, theme().muted);
        if (const char* advice = alarm_action(alarm.code, language())) card_line(o, advice, theme().text);
        if (alarm.acknowledged) {
            card_line(o, text(T::kAcknowledged), theme().muted);
        } else if (open) {
            order_button(o, T::kAcknowledge, {OrderKind::kAcknowledge, alarm.node_id, alarm.code});
        }
    }
    if (g_state.alarms.active_total > g_state.alarms.active.size()) {
        label(panel, std::to_string(g_state.alarms.active_total - g_state.alarms.active.size()) + " " + text(T::kMoreEntries), kSmall, theme().muted);
    }
    lv_obj_t* past_card = card(panel, theme().border);
    card_line(past_card, text(T::kHistory), theme().text, kMedium);
    if (!g_state.alarms.history.empty()) history_filter(past_card);
    if (g_state.alarms.history.empty()) card_line(past_card, text(T::kNoHistory), theme().muted);
    for (const PastAlarm& past : g_state.alarms.history) {
        if (g_history_filter != 0 && static_cast<int>(past.severity) != g_history_filter - 1) continue;
        const T change = past.change == Change::kRaised ? T::kRaised : past.change == Change::kCleared ? T::kCleared : T::kAcknowledged;
        card_line(past_card, utc(past.at_ms) + "   " + past.node_id + "   " + alarm_name(past.code) + "   " + text(change),
                  past.change == Change::kRaised ? severity_color(past.severity) : theme().muted);
    }
    if (g_state.alarms.history_total > g_state.alarms.history.size()) {
        card_line(past_card, std::to_string(g_state.alarms.history_total - g_state.alarms.history.size()) + " " + text(T::kMoreEntries), theme().muted);
    }
}

// ---- system ----
void restart_button(lv_obj_t* panel) {
    lv_obj_t* danger = caution_card(panel);
    lv_obj_t* b = icon_button(danger, LV_SYMBOL_REFRESH, text(g_confirm.armed() ? T::kTouchAgain : T::kRestart), false, [] {
        if (g_confirm.touch(lv_tick_get())) {
            if (g_actions.restart) g_actions.restart();
        }
        redraw_later();
    });
    lv_obj_set_style_border_color(b, color(theme().bad), 0);
}

void system_page(lv_obj_t* panel) {
    title(panel, T::kSystem);
    constexpr int kThird = (kInnerWidth - 6 - 2 * 8) / 3;
    lv_obj_t* own = card(panel, theme().border);
    card_line(own, text(T::kDevice), theme().text, kMedium);
    lv_obj_t* first = tiles(own);
    tile(first, text(T::kVersion), g_state.version, kThird, 74);
    tile(first, text(T::kUptime), duration(g_state.uptime_seconds), kThird, 74);
    tile(first, text(T::kFreeMemory), std::to_string(g_state.free_memory_kb) + " KB", kThird, 74);
    lv_obj_t* second = tiles(own);
    constexpr int kWide = (kInnerWidth - 6 - 8) / 2;
    if (g_state.has_cable) tile(second, text(T::kCable), g_state.cable_address, kWide, 74);
    tile(second, text(T::kWifi), g_state.wifi_address, kWide, 74);
    card_line(own, std::string(text(T::kBoard)) + "  " + g_state.board, theme().muted);

    lv_obj_t* server = card(panel, theme().border);
    card_line(server, text(T::kServer), theme().text, kMedium);
    card_line(server, std::string(text(link_text(g_state.link))) + (g_state.link == Link::kOk && !g_state.server_version.empty() ? "  (NEXUSWAVE-SERVER " + g_state.server_version + ")" : ""),
              g_state.link == Link::kOk ? theme().good : theme().muted);
    const SystemFigures& f = g_state.system;
    const bool seen = g_state.link == Link::kOk && g_state.session == Session::kSignedIn && role_may_see_system(g_state.operator_role) && f.ok;
    lv_obj_t* rings = meter_bank(server, kInnerWidth - 6);
    const double memory = seen && f.memory_total > 0 ? 1.0 - f.memory_free / f.memory_total : NAN;
    const double disk = seen && f.disk_total > 0 ? 1.0 - f.disk_free / f.disk_total : NAN;
    const auto share_ink = [](double share) { return share > 0.9 ? theme().bad : share > 0.75 ? theme().warning : theme().accent; };
    value_ring(rings, text(T::kLoad), seen && f.load >= 0 ? number("%.2f", f.load) : std::string(), seen && f.load >= 0 ? f.load / 4.0 : NAN, share_ink(f.load / 4.0));
    const bool warm = seen && !std::isnan(f.temperature_c);
    value_ring(rings, text(T::kTemperature), warm ? number("%.1f C", f.temperature_c) : std::string(), warm ? f.temperature_c / 100.0 : NAN,
               share_ink(warm ? f.temperature_c / 100.0 : 0));
    value_ring(rings, text(T::kMemory), seen ? number("%.0f %%", memory * 100) : std::string(), memory, share_ink(memory));
    value_ring(rings, text(T::kDisk), seen && f.disk_total > 0 ? number("%.0f %%", disk * 100) : std::string(), disk, share_ink(disk));
    tile(tiles(server), text(T::kUptime), seen ? duration(f.uptime_s) : std::string(), kThird, 74);
    if (seen) {
        lv_obj_t* sizes = tiles(server);
        tile(sizes, text(T::kMemory), gigabytes(f.memory_free) + " / " + gigabytes(f.memory_total), kWide, 74);
        tile(sizes, text(T::kDisk), f.disk_total > 0 ? gigabytes(f.disk_free) + " / " + gigabytes(f.disk_total) : std::string(), kWide, 74);
    }
    if (seen) {
        card_line(server, std::string(text(T::kStorage)) + "  " + f.storage + "      " + text(T::kBroker) + "  " + f.broker + "      " + text(T::kUpdates) + "  " + f.updates,
                  theme().text);
    } else {
        card_line(server, text(T::kSystemNote), theme().muted);
    }
    restart_button(panel);
}

// ---- header ----
void show_clock() {
    if (g_clock_label == nullptr) return;
    const std::string now = clock::words(g_state.clock_minute);
    lv_label_set_text(g_clock_label, now.empty() ? LV_SYMBOL_REFRESH : now.c_str());
    lv_obj_set_style_text_font(g_clock_label, now.empty() ? &lv_font_montserrat_24 : font(kMedium), 0);
    lv_obj_set_style_text_color(g_clock_label, color(now.empty() ? theme().warning : theme().text), 0);
    lv_obj_center(g_clock_label);
    if (g_clock_mark == nullptr) return;
    if (!now.empty() && !g_state.clock.synced) lv_obj_remove_flag(g_clock_mark, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(g_clock_mark, LV_OBJ_FLAG_HIDDEN);
}

// The sign of the brand: a silver tile with the bars of a wave.
void brand_sign(lv_obj_t* bar) {
    lv_obj_t* tile_of = plain(bar);
    lv_obj_set_size(tile_of, 36, 36);
    lv_obj_set_style_radius(tile_of, 9, 0);
    shade(tile_of, 0xFFFFFF, 0xC3CDDC);
    lv_obj_align(tile_of, LV_ALIGN_LEFT_MID, 10, 0);
    static constexpr int kHigh[] = {12, 24, 16, 28, 10};
    for (int i = 0; i < 5; ++i) {
        lv_obj_t* stroke = plain(tile_of);
        lv_obj_set_size(stroke, 4, kHigh[i]);
        lv_obj_set_style_radius(stroke, 2, 0);
        shade(stroke, 0x3B82F6, 0x0A2257);
        lv_obj_set_pos(stroke, 4 + i * 6, (36 - kHigh[i]) / 2);
    }
}

constexpr int kWaveBars = 9;

// The bars of a wave in silver and blue that move by themselves; the sign of the brand on the start and about screens.
void wave_step(void* object, std::int32_t at) {
    lv_obj_t* o = static_cast<lv_obj_t*>(object);
    const int height = lv_obj_get_style_height(o, LV_PART_MAIN);
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        lv_obj_t* bar = lv_obj_get_child(o, static_cast<std::int32_t>(i));
        const double swing = std::sin(at * 6.28318530718 / 1000.0 + i * 0.75);
        const int tall = static_cast<int>(height * (0.55 + 0.4 * swing));
        lv_obj_set_height(bar, tall);
        lv_obj_set_y(bar, (height - tall) / 2);
    }
}

lv_obj_t* wave(lv_obj_t* parent, int width, int height) {
    lv_obj_t* o = plain(parent);
    lv_obj_set_size(o, width, height);
    const int step = width / kWaveBars;
    for (int i = 0; i < kWaveBars; ++i) {
        lv_obj_t* bar = plain(o);
        lv_obj_set_size(bar, step * 6 / 10, height / 2);
        lv_obj_set_x(bar, i * step + step / 5);
        lv_obj_set_style_radius(bar, step * 3 / 10, 0);
        shade(bar, 0xF4F7FC, 0x3B82F6);
    }
    wave_step(o, 0);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, o);
    lv_anim_set_exec_cb(&anim, wave_step);
    lv_anim_set_values(&anim, 0, 1000);
    lv_anim_set_duration(&anim, 1600);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&anim);
    return o;
}

#include "splash_screen.inc"

// The brand and the state that matters on every page: the server, the chain, the alarms and who is signed in.
void header(lv_obj_t* screen) {
    lv_obj_t* bar = box(screen, theme().header, false);
    shade(bar, theme().header, theme().header_to, LV_GRAD_DIR_HOR);
    lv_obj_set_size(bar, kWidth, kHeaderHeight);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_color(bar, color(mix(theme().border, 0xFFFFFF, 150)), 0);
    lv_obj_set_style_border_width(bar, 3, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    brand_sign(bar);
    lv_obj_t* brand = plain(bar);
    lv_obj_set_size(brand, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(brand, LV_FLEX_FLOW_ROW);
    lv_obj_align(brand, LV_ALIGN_LEFT_MID, 54, 0);
    label(brand, "NEXUS", kMedium, theme().header_text);
    label(brand, "WAVE", kMedium, g_state.settings.theme == 4 ? theme().accent : 0x9CCBFF);
    // the brand is also the way to the menu of large tiles
    lv_obj_t* home = goes_to(button(bar, "", false, [] { show(Page::kMenu); }, kSmall), Page::kMenu);
    lv_obj_delete(lv_obj_get_child(home, 0));
    lv_obj_set_size(home, 214, kHeaderHeight - 8);
    lv_obj_set_pos(home, 4, 3);
    lv_obj_set_style_bg_opa(home, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(home, 0, 0);

    lv_obj_t* left = plain(bar);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(left, 8, 0);
    lv_obj_align(left, LV_ALIGN_LEFT_MID, 228, 0);
    const bool live = g_state.link == Link::kOk;
    const bool cable = g_state.settings.use_usb;
    const bool reached = cable ? g_state.usb_up : !g_state.cable_address.empty() || !g_state.wifi_address.empty();
    const std::uint32_t state_ink = live ? theme().good : reached ? theme().warning : theme().bad;
    lv_obj_t* link = goes_to(button(left, "", false, [] { show(Page::kServer); }, kSmall), Page::kServer);
    lv_obj_set_size(link, 56, kHeaderHeight - 20);
    lv_obj_set_style_pad_all(link, 0, 0);
    lv_obj_set_style_border_color(link, color(state_ink), 0);
    lv_obj_set_style_border_width(link, 2, 0);
    lv_obj_t* link_sign = lv_obj_get_child(link, 0);
    lv_obj_set_style_text_font(link_sign, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(link_sign, color(state_ink), 0);
    lv_label_set_text(link_sign, cable ? LV_SYMBOL_USB : LV_SYMBOL_WIFI);
    lv_obj_center(link_sign);
    if (live) chip(left, text(view_text(g_state.overall)), view_color(g_state.overall), theme().text, theme().card);

    lv_obj_t* right = plain(bar);
    lv_obj_set_size(right, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(right, 10, 0);
    lv_obj_align(right, LV_ALIGN_RIGHT_MID, -12, 0);
    const bool signed_in = g_state.session == Session::kSignedIn;
    // the name of who is signed in stands over the bars, so that both take the room of one
    const bool named = header_meter(right, signed_in ? g_state.operator_name : std::string());
    if (live && g_state.alarms.ok && g_state.alarms.active_total > 0) {
        const std::uint32_t mark = severity_color(g_state.alarms.active.empty() ? Severity::kInfo : g_state.alarms.active.front().severity);
        // a bell and the count: it fits beside the longest words of the two marks on the left
        lv_obj_t* o = chip(right, std::to_string(g_state.alarms.active_total), mark, theme().text, theme().card);
        lv_obj_t* bell = label(o, LV_SYMBOL_BELL, kSmall, mark);
        lv_obj_set_style_text_font(bell, &lv_font_montserrat_14, 0);
        lv_obj_move_to_index(bell, 1);
    }
    if (signed_in && !named) {
        lv_obj_t* who = label(right, g_state.operator_name, kSmall, theme().header_text);
        lv_obj_update_layout(who);
        if (lv_obj_get_width(who) > 100) {
            lv_obj_set_size(who, 100, lv_font_get_line_height(font(kSmall)));
            lv_label_set_long_mode(who, LV_LABEL_LONG_DOT);
        }
    }
    if (made_up_data()) chip(right, text(T::kSimulatedShort), theme().warning, theme().warning, theme().card);
    // the time, in the corner; with no time that can be trusted only the sign of it. Touching it opens the time zone and the internet time.
    lv_obj_t* time = goes_to(button(right, "", false, [] { show(Page::kClock); }, kSmall), Page::kClock);
    lv_obj_set_size(time, 78, kHeaderHeight - 20);
    lv_obj_set_style_pad_all(time, 0, 0);
    g_clock_label = lv_obj_get_child(time, 0);
    g_clock_mark = lv_label_create(time);
    lv_label_set_text(g_clock_mark, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(g_clock_mark, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(g_clock_mark, color(theme().warning), 0);
    lv_obj_align(g_clock_mark, LV_ALIGN_TOP_RIGHT, -2, 1);
    show_clock();
}

// ---- settings ----
void language_page(lv_obj_t* panel) {
    title(panel, T::kLanguage);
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

#include "ui_card.inc"

void screen_page(lv_obj_t* panel) {
    if (g_state.card.preview) return card_preview_page(panel);
    title(panel, T::kTheme);
    lv_obj_t* list = row(panel);
    for (int i = 0; i < kThemeCount; ++i) {
        lv_obj_t* b = button(list, kThemes[i].name, false, [i] {
            g_draft = g_state.settings;
            g_draft.theme = i;
            save_draft();
        }, kSmall);
        lv_obj_set_size(b, 230, 96);
        shade(b, kThemes[i].header, kThemes[i].header_to, LV_GRAD_DIR_HOR);   // each set shows its bar on top
        lv_obj_set_style_border_color(b, color(i == g_state.settings.theme ? theme().accent : kThemes[i].accent), 0);
        lv_obj_set_style_border_width(b, i == g_state.settings.theme ? 6 : 2, 0);
        lv_obj_t* l = lv_obj_get_child(b, 0);
        lv_obj_set_style_text_color(l, color(kThemes[i].header_text), 0);
    }
    lv_obj_t* light = card(panel, theme().border);
    lv_obj_set_style_pad_row(light, 20, 0);
    lv_obj_set_style_pad_bottom(light, 24, 0);
    card_line(light, text(T::kBrightness), theme().text, kMedium);
    lv_obj_t* slider = lv_slider_create(light);
    lv_obj_set_size(slider, 700, 22);
    lv_slider_set_range(slider, 10, 100);
    lv_slider_set_value(slider, g_state.settings.brightness, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, color(theme().border), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, color(theme().accent), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, color(theme().accent), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, [](lv_event_t* e) {
        g_draft = g_state.settings;
        g_draft.brightness = static_cast<int>(lv_slider_get_value(static_cast<lv_obj_t*>(lv_event_get_target(e))));
        save_draft();
    }, LV_EVENT_RELEASED, nullptr);
    switch_setting(row(panel, 8), T::kRedundancy, &Settings::show_redundancy);
    card_section(panel);
}

void network_page(lv_obj_t* panel) {
    title(panel, T::kNetwork);
    constexpr int kHalf = (kContentWidth - 8) / 2;
    lv_obj_t* addresses = tiles(panel);
    if (g_state.has_cable) tile(addresses, text(T::kCable), g_state.cable_address, kHalf, 74, kMedium, 0, true);
    tile(addresses, text(T::kWifi), g_state.wifi_address, kHalf, 74, kMedium, 0, true);

    lv_obj_t* radio = card(panel, theme().border);
    lv_obj_t* wifi = row(radio);
    lv_obj_set_flex_align(wifi, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_START);
    field(wifi, T::kWifiName, g_draft.wifi_ssid, 300, false, 32, [](const char* v) { g_draft.wifi_ssid = v; });
    field(wifi, T::kPassword, g_draft.wifi_password, 300, true, 63, [](const char* v) { g_draft.wifi_password = v; });
    button(wifi, text(g_state.scanning ? T::kSearching : T::kSearch), false, [] {
        if (g_actions.scan) g_actions.scan();
    }, kSmall);
    if (g_state.scanned && !g_state.scanning) {
        lv_obj_t* found = row(radio, 8);
        if (g_state.networks.empty()) label(found, text(T::kNoNetworks), kSmall, theme().muted);
        for (std::size_t i = 0; i < g_state.networks.size() && i < 6; ++i) {
            const std::string name = g_state.networks[i].name;
            button(found, name + "  " + std::to_string(g_state.networks[i].rssi) + " dBm", name == g_draft.wifi_ssid, [name] {
                g_draft.wifi_ssid = name;
                redraw_later();
            }, kSmall);
        }
    }

    lv_obj_t* fixed = card(panel, theme().border);
    lv_obj_t* which = head_row(fixed, 8);
    label(which, text(T::kFixedAddress), kMedium, theme().text);
    for (int i = g_state.has_cable ? 0 : 1; i < 2; ++i) {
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
        lv_obj_t* fields = row(fixed);
        field(fields, T::kAddress, a.ip, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).ip = v; });
        field(fields, T::kMask, a.mask, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).mask = v; });
        field(fields, T::kGateway, a.gateway, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).gateway = v; });
        field(fields, T::kDns, a.dns, 170, false, 15, [](const char* v) { (g_address_of == 0 ? g_draft.cable_address : g_draft.wifi_address).dns = v; });
    }
    sign_button(panel, LV_SYMBOL_SAVE, std::string(text(T::kSave)), true, save_draft);
}

void server_page(lv_obj_t* panel) {
    title(panel, T::kServer);
    std::string state = text(link_text(g_state.link));
    if (g_state.link == Link::kOk && !g_state.server_version.empty()) state += "  (NEXUSWAVE-SERVER " + g_state.server_version + ")";
    lv_obj_t* form = card(panel, g_state.link == Link::kOk ? theme().good : theme().muted);
    card_line(form, state, g_state.link == Link::kOk ? theme().good : theme().muted, kMedium);
    lv_obj_t* source = row(form, 8);
    label(source, text(T::kDataSource), kMedium, theme().text);
    for (const bool usb : {true, false}) {
        const bool chosen = g_state.settings.use_usb == usb;
        lv_obj_t* b = button(source, "", chosen, [usb] {
            g_draft = g_state.settings;
            g_draft.use_usb = usb;
            save_draft();
        }, kSmall);
        lv_obj_set_size(b, 72, 52);
        lv_obj_t* sign = lv_obj_get_child(b, 0);
        lv_obj_set_style_text_font(sign, &lv_font_montserrat_24, 0);
        lv_label_set_text(sign, usb ? LV_SYMBOL_USB : LV_SYMBOL_WIFI);
        lv_obj_center(sign);
    }
    // the words of the chosen sign, as its help
    label(source, text(g_state.settings.use_usb ? T::kByUsb : T::kByNetwork), kSmall, theme().muted);
    if (g_state.settings.use_usb) {
        card_line(form, text(g_state.usb_up ? T::kUsbLinked : T::kUsbSilent), g_state.usb_up ? theme().good : theme().warning);
        wrapped(form, text(T::kUsbNote), kSmall, theme().muted, 720);
        lv_obj_t* pace = row(form);
        field(pace, T::kRefresh, std::to_string(g_draft.poll_seconds), 190, false, 2, [](const char* v) { g_draft.poll_seconds = std::atoi(v); });
        field(pace, T::kMeterRefresh, std::to_string(g_draft.meter_refresh_ms), 390, false, 4, [](const char* v) { g_draft.meter_refresh_ms = std::atoi(v); });
        button(form, text(T::kSave), true, save_draft);
        if (!actions_on(g_state)) wrapped(panel, text(T::kReadOnly), kSmall, theme().muted, 720);
        return;
    }
    lv_obj_t* first = row(form);
    field(first, T::kServerHost, g_draft.server_host, 390, false, 63, [](const char* v) { g_draft.server_host = v; });
    field(first, T::kPort, std::to_string(g_draft.server_port), 130, false, 5, [](const char* v) { g_draft.server_port = std::atoi(v); });
    field(first, T::kRefresh, std::to_string(g_draft.poll_seconds), 190, false, 2, [](const char* v) { g_draft.poll_seconds = std::atoi(v); });
    field(form, T::kReadToken, g_draft.read_token, 720, true, 128, [](const char* v) { g_draft.read_token = v; });
    field(form, T::kMeterRefresh, std::to_string(g_draft.meter_refresh_ms), 390, false, 4, [](const char* v) { g_draft.meter_refresh_ms = std::atoi(v); });
    sign_button(form, LV_SYMBOL_SAVE, std::string(text(T::kSave)), true, save_draft);
    if (!actions_on(g_state)) wrapped(panel, text(T::kReadOnly), kSmall, theme().muted, 720);
}

void install_button(lv_obj_t* parent) {
    icon_button(parent, LV_SYMBOL_DOWNLOAD, text(g_confirm.armed() ? T::kTouchAgain : T::kInstall), true, [] {
        if (g_confirm.touch(lv_tick_get())) {
            if (g_actions.install) g_actions.install();
        }
        redraw_later();
    }, kMedium);
}

void updates_page(lv_obj_t* panel) {
    lv_obj_t* head = title(panel, T::kUpdates);
    label(head, std::string(text(T::kVersion)) + " " + g_state.version, kMedium, theme().muted);
    wrapped(panel, std::string(text(T::kUpdateOffNote)) + " " + text(T::kSigned), kSmall, theme().muted, 720);

    lv_obj_t* form = card(panel, theme().border);

    lv_obj_t* github = row(form);
    button(github, std::string(text(T::kFromGithub)) + ": " + text(g_state.settings.update_github ? T::kOn : T::kOff), g_state.settings.update_github, [] {
        g_draft = g_state.settings;
        g_draft.update_github = !g_draft.update_github;
        save_draft();
    }, kSmall);
    if (g_state.settings.update_github) {
        sign_button(github, LV_SYMBOL_REFRESH, std::string(text(T::kCheckNow)), false, [] {
            if (g_actions.check_update) g_actions.check_update();
        });
    }
    button(form, std::string(text(T::kFromPackage)) + ": " + text(g_state.settings.update_package ? T::kOn : T::kOff), g_state.settings.update_package, [] {
        g_draft = g_state.settings;
        g_draft.update_package = !g_draft.update_package;
        save_draft();
    }, kSmall);

    if (g_state.settings.update_package) {
        if (g_state.window_open) {
            const std::string address = !g_state.cable_address.empty() ? g_state.cable_address : g_state.wifi_address;
            wrapped(form, std::string(text(T::kSendTo)) + "  http://" + (address.empty() ? std::string("?") : address) + "/", kMedium, theme().text, 720);
            lv_obj_t* code = row(form, 24);
            label(code, std::string(text(T::kCode)) + "  " + g_state.window_code, kLarge, theme().accent);
            label(code, std::to_string(g_state.window_seconds) + " " + text(T::kSecondsLeft), kSmall, theme().muted);
            button(form, text(T::kCloseWindow), false, [] {
                if (g_actions.window) g_actions.window(false);
            }, kSmall);
        } else {
            button(form, text(T::kOpenWindow), false, [] {
                if (g_actions.window) g_actions.window(true);
            }, kSmall);
        }
    }

    if (!g_state.update_trace.empty()) wrapped(form, std::string(text(T::kUpdateCut)) + " (" + g_state.update_trace + ")", kSmall, theme().warning, 720);

    switch (g_state.update) {
        case Update::kIdle: break;
        case Update::kChecking: label(form, text(T::kChecking), kMedium, theme().text); break;
        case Update::kUpToDate: label(form, text(T::kUpToDate), kMedium, theme().good); break;
        case Update::kAvailable:
        case Update::kReceived: {
            lv_obj_t* ready = row(form, 24);
            label(ready, std::string(text(g_state.update == Update::kAvailable ? T::kAvailable : T::kReceivedOk)) + "  " + g_state.update_version, kMedium, theme().good);
            install_button(ready);
            break;
        }
        case Update::kInstalling:
            label(form, std::string(text(T::kInstalling)) + "  " + std::to_string(g_state.update_percent) + " %", kMedium, theme().warning);
            break;
        case Update::kRestarting: label(form, text(T::kRestarting), kMedium, theme().warning); break;
        case Update::kFailed: wrapped(form, std::string(text(T::kUpdateFailed)) + ": " + g_state.update_reason, kMedium, theme().bad, 720); break;
    }
}

void about_page(lv_obj_t* panel) {
    title(panel, T::kAbout);
    lv_obj_t* hero_of = box(panel, 0x0A2257, true);
    shade(hero_of, 0x0A2257, 0x1D4ED8, LV_GRAD_DIR_HOR);
    lv_obj_set_size(hero_of, kContentWidth, 132);
    lv_obj_remove_flag(hero_of, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* sign = wave(hero_of, 180, 88);
    lv_obj_align(sign, LV_ALIGN_LEFT_MID, 22, 0);
    lv_obj_t* name = label(hero_of, "NEXUSWAVE", kLarge, 0xFFFFFF);
    lv_obj_set_pos(name, 236, 34);
    lv_obj_t* under = label(hero_of, "NEXUSWAVE-HMI-LOCAL", kSmall, 0xDDE6F6);
    lv_obj_set_pos(under, 236, 80);
    constexpr int kHalf = (kContentWidth - 8) / 2;
    lv_obj_t* figures = tiles(panel);
    tile(figures, text(T::kVersion), g_state.version, kHalf, 74, kMedium, 0, true);
    tile(figures, text(T::kContract), g_state.contract, kHalf, 74, kMedium, 0, true);
    tile(figures, text(T::kBoard), g_state.board, kContentWidth, 74, kSmall, 0, true);
    tile(figures, text(T::kAuthor), "JuanenRac (Electro Hobby 3D)", kHalf, 74, kSmall, 0, true);
    tile(figures, text(T::kSource), "github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL", kContentWidth, 74, kSmall, 0, true);
    label(panel, text(T::kEquipment), kMedium, theme().text);
    lv_obj_t* equipment = tiles(panel);
    const bool live = g_state.link == Link::kOk;
    // what cannot be shown says why
    const std::string missing = std::string(kDash) + "  (" + text(link_text(g_state.link)) + ")";
    const Settings& s = g_state.settings;
    tile(equipment, text(T::kDataSource), text(s.use_usb ? T::kByUsb : T::kByNetwork), kHalf, 74, kSmall, 0, true);
    tile(equipment, text(T::kServer), s.use_usb ? std::string("NEXUSWAVE-SERVER (USB)") : s.server_host.empty() ? missing : server_url(s, ""), kHalf, 74, kSmall, 0, true);
    tile(equipment, std::string(text(T::kServer)) + " - " + text(T::kVersion), live && !g_state.server_version.empty() ? g_state.server_version : missing, kHalf, 74, kSmall, 0, true);
    tile(equipment, text(T::kHealth), live && g_state.server_healthy ? std::string(text(T::kHealthy)) : missing, kHalf, 74, kSmall, 0, true);
    tile(equipment, text(T::kNodes), live ? std::to_string(g_state.chain.total) : missing, kHalf, 74, kSmall, 0, true);
    tile(equipment, text(T::kUptime), duration(g_state.uptime_seconds), kHalf, 74, kSmall, 0, true);
    card_line(card(panel, theme().border), text(T::kLicense), theme().muted);
    restart_button(panel);
}

void switch_setting(lv_obj_t* parent, T name, bool Settings::*what) {
    const bool on = g_state.settings.*what;
    button(parent, std::string(text(name)) + ": " + text(on ? T::kOn : T::kOff), on, [what] {
        g_draft = g_state.settings;
        g_draft.*what = !(g_draft.*what);
        save_draft();
    }, kSmall);
}

void operator_page(lv_obj_t* panel) {
    title(panel, T::kOperatorActions);
    protection_card(panel);
    // the cable needs no account: there is nothing to sign in to
    if (g_state.cable) {
        note(panel, T::kCableFree);
        return;
    }
    const bool on = g_state.settings.operator_actions;
    lv_obj_t* form = card(panel, theme().border);
    button(form, std::string(text(T::kOperatorActions)) + ": " + text(on ? T::kOn : T::kOff), on, [] {
        g_draft = g_state.settings;
        g_draft.operator_actions = !g_draft.operator_actions;
        save_draft();
    }, kSmall);
    if (!on) {
        wrapped(form, text(T::kReadOnly), kSmall, theme().muted, 720);
        return;
    }
    wrapped(form, text(T::kActionsNote), kSmall, theme().muted, 720);
    lv_obj_t* editing = row(form, 8);
    switch_setting(editing, T::kEditRdsSwitch, &Settings::edit_rds);
    switch_setting(editing, T::kEditPowerSwitch, &Settings::edit_power);
    field(form, T::kIdleMinutes, std::to_string(g_draft.operator_idle_minutes), 720, false, 3, [](const char* v) { g_draft.operator_idle_minutes = std::atoi(v); });
    sign_button(form, LV_SYMBOL_SAVE, std::string(text(T::kSave)), false, save_draft);
    if (g_state.session == Session::kSignedIn) {
        wrapped(form, std::string(text(T::kSignedInAs)) + "  " + g_state.operator_name + "  (" + g_state.operator_role + ")", kMedium, theme().good, 720);
        if (!role_may_order(g_state.operator_role)) wrapped(form, text(T::kRoleCannot), kSmall, theme().warning, 720);
        button(form, text(T::kSignOut), false, [] {
            if (g_actions.sign_out) g_actions.sign_out();
        }, kSmall);
        return;
    }
    if (g_state.link != Link::kOk) wrapped(form, text(link_text(g_state.link)), kSmall, theme().warning, 720);
    lv_obj_t* who = row(form);
    field(who, T::kUserName, g_login_name, 320, false, 64, [](const char* v) { g_login_name = v; });
    field(who, T::kPassword, g_login_password, 320, true, 128, [](const char* v) { g_login_password = v; });
    field(form, T::kSecondFactor, g_login_code, 320, false, 16, [](const char* v) { g_login_code = v; });
    button(form, text(g_state.session == Session::kSigningIn ? T::kSigningIn : T::kSignIn), true, [] {
        hide_keyboard();
        if (g_state.session != Session::kSigningIn && !g_login_name.empty() && !g_login_password.empty() && g_actions.sign_in) {
            g_actions.sign_in(g_login_name, g_login_password, g_login_code);
        }
    }, kSmall);
    if (g_state.session == Session::kRefused) wrapped(form, text(T::kWrongLogin), kMedium, theme().bad, 720);
    if (g_state.session == Session::kCodeRequired) wrapped(form, text(T::kNeedCode), kMedium, theme().warning, 720);
    if (!g_state.settings.use_usb) wrapped(form, text(T::kPlainHttp), kSmall, theme().muted, 720);
}

// ---- menu ----
bool settings_page(Page page) { return page >= Page::kLanguage && page <= Page::kAbout; }
bool equipment_page(Page page) { return page == Page::kNetwork || page == Page::kSystem || page == Page::kUpdates || settings_page(page); }

void settings_tabs(lv_obj_t* panel) {
    struct Tab { Page page; T name; const char* icon; };
    static constexpr Tab kEquipmentTabs[] = {{Page::kNetwork, T::kNetwork, LV_SYMBOL_WIFI}, {Page::kSystem, T::kSystem, LV_SYMBOL_DRIVE},
                                             {Page::kUpdates, T::kUpdates, LV_SYMBOL_DOWNLOAD}, {Page::kLanguage, T::kSettings, LV_SYMBOL_SETTINGS}};
    static constexpr Tab kSettingsTabs[] = {{Page::kLanguage, T::kLanguage, LV_SYMBOL_KEYBOARD}, {Page::kScreen, T::kDevice, LV_SYMBOL_IMAGE},
                                            {Page::kServer, T::kServer, LV_SYMBOL_DRIVE}, {Page::kOperator, T::kOperator, LV_SYMBOL_EDIT},
                                            {Page::kAbout, T::kAbout, LV_SYMBOL_FILE}};
    lv_obj_t* tabs = row(panel, 8);
    for (const Tab& tab : kEquipmentTabs) {
        const Page page = tab.page;
        const bool here = page == Page::kLanguage ? settings_page(g_page) : g_page == page;
        goes_to(icon_button(tabs, tab.icon, text(tab.name), here, [page] { show(page); }), page);
    }
    if (!settings_page(g_page)) return;
    lv_obj_t* second = row(panel, 6);
    for (const Tab& tab : kSettingsTabs) {
        const Page page = tab.page;
        goes_to(icon_button(second, tab.icon, text(tab.name), g_page == page, [page] { show(page); }), page);
    }
}

Page page_of_entry(Menu entry) {
    switch (entry) {
        case Menu::kStatus: return Page::kStatus;
        case Menu::kAlarms: return Page::kAlarms;
        case Menu::kAudio: return Page::kAudio;
        case Menu::kMpx: return Page::kMpx;
        case Menu::kRds: return Page::kRds;
        case Menu::kTransmitter: return Page::kTransmitter;
        case Menu::kProcessor: return Page::kProcessor;
        case Menu::kEquipment: break;
    }
    return g_equipment;
}

T name_of_entry(Menu entry) {
    static constexpr T kNames[] = {T::kStatus, T::kAlarms, T::kAudio, T::kCount, T::kMpx, T::kRds, T::kTransmitter, T::kEquipment};
    return kNames[static_cast<std::size_t>(entry)];
}

const char* sign_of_entry(Menu entry) {
    static constexpr const char* kSigns[] = {LV_SYMBOL_HOME, LV_SYMBOL_BELL, LV_SYMBOL_AUDIO, LV_SYMBOL_VOLUME_MAX, LV_SYMBOL_SHUFFLE, LV_SYMBOL_LIST, LV_SYMBOL_POWER, LV_SYMBOL_SETTINGS};
    return kSigns[static_cast<std::size_t>(entry)];
}

void toggle_show_all() {
    g_draft = g_state.settings;
    g_draft.show_all_menu = !g_draft.show_all_menu;
    save_draft();
}

constexpr int kItemHeight = 46;

lv_obj_t* side_button(lv_obj_t* side, const char* sign, const std::string& words, bool here, Handler handler, int height = kItemHeight) {
    lv_obj_t* b = button(side, "", here, std::move(handler), kSmall);
    lv_obj_set_size(b, kMenuWidth - 12, height);
    lv_obj_set_style_pad_all(b, 0, 0);
    if (!here) {
        lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(b, 0, 0);
    } else {
        lv_obj_set_style_border_color(b, color(mix(0xFFFFFF, theme().accent, 120)), 0);
    }
    const std::uint32_t ink = here ? theme().accent_text : theme().menu_text;
    lv_obj_t* text_of = lv_obj_get_child(b, 0);
    lv_obj_set_style_text_color(text_of, color(ink), 0);
    lv_obj_set_width(text_of, kMenuWidth - 60);
    lv_obj_set_height(text_of, lv_font_get_line_height(font(kSmall)));
    lv_label_set_long_mode(text_of, LV_LABEL_LONG_DOT);
    lv_label_set_text(text_of, words.c_str());
    lv_obj_align(text_of, LV_ALIGN_LEFT_MID, 46, 0);
    lv_obj_t* icon = label(b, sign, kSmall, ink);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 9, 0);
    return b;
}

// The side column: what is looked at every day, the signal stages that the equipment has and the group of the screen itself.
void menu(lv_obj_t* screen) {
    lv_obj_t* side = box(screen, theme().menu, false);
    lv_obj_set_style_border_color(side, color(mix(theme().border, theme().menu, 150)), 0);
    lv_obj_set_style_border_width(side, 2, 0);
    lv_obj_set_style_border_side(side, LV_BORDER_SIDE_RIGHT, 0);
    lv_obj_set_size(side, kMenuWidth, kHeight - kHeaderHeight);
    lv_obj_set_pos(side, 0, kHeaderHeight);
    lv_obj_remove_flag(side, LV_OBJ_FLAG_SCROLLABLE);
    column(side, 6, 3);
    const auto divider = [side] {
        lv_obj_t* line = plain(side);
        lv_obj_set_size(line, kMenuWidth - 24, 2);
        lv_obj_set_style_bg_color(line, color(mix(theme().border, theme().menu, 110)), 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    };
    goes_to(side_button(side, LV_SYMBOL_LIST, text(T::kMenu), false, [] { show(Page::kMenu); }), Page::kMenu);
    for (const Menu entry : kMenuOrder) {
        if (entry == Menu::kAudio || entry == Menu::kEquipment) divider();
        const Page page = page_of_entry(entry);
        const bool here = entry == Menu::kEquipment ? equipment_page(g_page)
                          : g_page == page || (page == Page::kRds && g_page == Page::kRdsEdit) || (page == Page::kTransmitter && g_page == Page::kPowerEdit);
        if (!shown(entry) && !here) continue;
        std::string words = entry == Menu::kProcessor ? ptext(P::kMenu) : text(name_of_entry(entry));
        if (entry == Menu::kAlarms && g_state.link == Link::kOk && g_state.alarms.ok && g_state.alarms.active_total > 0) {
            words += "  (" + std::to_string(g_state.alarms.active_total) + ")";
        }
        goes_to(side_button(side, sign_of_entry(entry), words, here, [page] { show(page); }), page);
    }
    if (g_state.settings.show_all_menu || hides_something(activity())) {
        const bool all = g_state.settings.show_all_menu;
        lv_obj_t* b = side_button(side, all ? LV_SYMBOL_EYE_CLOSE : LV_SYMBOL_EYE_OPEN, text(all ? T::kActiveOnly : T::kShowAll), false, toggle_show_all, 44);
        lv_obj_set_user_data(b, reinterpret_cast<void*>(kShowAllTag + 0u));
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_border_color(b, color(mix(theme().border, theme().menu, 110)), 0);
    }
}

constexpr int kLaunchWide = (kWidth - 2 * 16 - 3 * 12) / 4;
constexpr int kLaunchHigh = 156;

lv_obj_t* launch_tile(lv_obj_t* grid, const char* sign, const char* name, const std::string& figure, std::uint32_t edge, Handler handler) {
    lv_obj_t* b = button(grid, "", false, std::move(handler), kSmall);
    lv_obj_set_size(b, kLaunchWide, kLaunchHigh);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_set_style_border_color(b, color(edge), 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_delete(lv_obj_get_child(b, 0));
    lv_obj_t* icon = label(b, sign, kSmall, theme().accent);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_48, 0);
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 14);
    lv_obj_t* words = clipped(b, name, kMedium, theme().text, kLaunchWide - 16);
    lv_obj_set_style_text_align(words, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(words, 6, 74);
    lv_obj_t* small = clipped(b, figure, kSmall, theme().muted, kLaunchWide - 16);
    lv_obj_set_style_text_align(small, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(small, 6, 116);
    return b;
}

// Every page as a large tile with its sign, its name and, where there is one, a figure.
void menu_page(lv_obj_t* panel) {
    lv_obj_t* grid = row(panel, 12);
    const bool live = g_state.link == Link::kOk;
    struct Tile { Page page; Menu entry; T name; const char* sign; };
    static constexpr Tile kTiles[] = {{Page::kStatus, Menu::kStatus, T::kStatus, LV_SYMBOL_HOME},
                                      {Page::kAlarms, Menu::kAlarms, T::kAlarms, LV_SYMBOL_BELL},
                                      {Page::kAudio, Menu::kAudio, T::kAudio, LV_SYMBOL_AUDIO},
                                      {Page::kProcessor, Menu::kProcessor, T::kCount, LV_SYMBOL_VOLUME_MAX},
                                      {Page::kMpx, Menu::kMpx, T::kMpx, LV_SYMBOL_SHUFFLE},
                                      {Page::kRds, Menu::kRds, T::kRds, LV_SYMBOL_LIST},
                                      {Page::kTransmitter, Menu::kTransmitter, T::kTransmitter, LV_SYMBOL_POWER},
                                      {Page::kNetwork, Menu::kEquipment, T::kNetwork, LV_SYMBOL_WIFI},
                                      {Page::kSystem, Menu::kEquipment, T::kSystem, LV_SYMBOL_DRIVE},
                                      {Page::kUpdates, Menu::kEquipment, T::kUpdates, LV_SYMBOL_DOWNLOAD},
                                      {Page::kLanguage, Menu::kEquipment, T::kSettings, LV_SYMBOL_SETTINGS},
                                      {Page::kAbout, Menu::kEquipment, T::kAbout, LV_SYMBOL_FILE}};
    for (const Tile& t : kTiles) {
        if (!shown(t.entry)) continue;
        const Page page = t.page;
        std::string figure;
        std::uint32_t edge = theme().border;
        if (page == Page::kStatus && live) figure = text(view_text(g_state.overall)), edge = view_color(g_state.overall);
        if (page == Page::kAlarms && live && g_state.alarms.ok) {
            figure = std::to_string(g_state.alarms.active_total);
            edge = g_state.alarms.active_total == 0 ? theme().good : theme().warning;
        }
        if (page == Page::kNetwork) figure = !g_state.cable_address.empty() ? g_state.cable_address : g_state.wifi_address;
        if (page == Page::kUpdates || page == Page::kAbout) figure = g_state.version;
        goes_to(launch_tile(grid, t.sign, page == Page::kProcessor ? ptext(P::kMenu) : text(t.name), figure, edge, [page] { show(page); }), page);
    }
    if (g_state.settings.show_all_menu || hides_something(activity())) {
        const bool all = g_state.settings.show_all_menu;
        lv_obj_t* b = launch_tile(grid, all ? LV_SYMBOL_EYE_CLOSE : LV_SYMBOL_EYE_OPEN, text(all ? T::kActiveOnly : T::kShowAll), "", theme().accent, toggle_show_all);
        lv_obj_set_user_data(b, reinterpret_cast<void*>(kShowAllTag + 0u));
    }
}

void page_of(lv_obj_t* panel) {
    if (equipment_page(g_page)) settings_tabs(panel);
    switch (g_page) {
        case Page::kStatus: status_page(panel); break;
        case Page::kAudio: audio_page(panel); break;
        case Page::kMpx: mpx_page(panel); break;
        case Page::kRds: rds_page(panel); break;
        case Page::kRdsEdit:
        case Page::kPowerEdit: edit_page(panel); break;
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
        case Page::kProcessor: processor_page(panel); break;
        case Page::kMenu: menu_page(panel); break;
        case Page::kClock: clock_page(panel); break;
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
    number(made_up_data());
    const Activity at_work = activity();
    number(at_work.processor * 32 + at_work.known * 16 + at_work.input * 8 + at_work.mpx * 4 + at_work.rds * 2 + at_work.nodes);
    number(static_cast<int>(g_state.link));
    number(g_state.usb_up * 2 + g_state.server_healthy);
    number(g_state.usb_open * 4 + g_state.cable * 2 + g_state.pin_refused);
    number(g_confirm.armed());
    number(g_pending.waiting(lv_tick_get()));
    number(static_cast<int>(g_state.session));
    add(g_state.operator_name + g_state.operator_role);
    number(static_cast<int>(g_state.notice));
    add(g_state.notice_reason);
    number(g_without_meters);
    number(banner_shown());
    number(g_state.alerts.ok * 16 + g_state.alerts.ews * 8 + g_state.alerts.tmc * 4 + g_state.alerts.has_operator_start * 2 + g_state.alerts.operator_start);
    number(static_cast<double>(g_state.alerts.total));
    for (const Warning& w : g_state.alerts.active) add(w.node_id + utc(w.start_ms) + std::to_string(w.test * 4 + w.answered * 2 + w.simulated) + std::to_string(w.max_s));
    add(g_state.cable_address.empty() && g_state.wifi_address.empty() ? "off" : "net");
    for (const auto& entry : g_has) add(entry.first + std::to_string(entry.second.input * 2 + entry.second.mpx));
    number(g_state.alarms.ok);
    number(static_cast<double>(g_state.alarms.active_total));
    number(static_cast<int>(g_state.overall));
    number(g_state.chain.ok && g_state.chain.simulated);
    number(g_state.alarms.active.empty() ? -1 : static_cast<int>(g_state.alarms.active.front().severity));
    const auto chain = [&] {
        number(static_cast<int>(g_state.overall));
        number(g_state.chain.ok);
        number(g_state.chain.simulated);
        number(static_cast<double>(g_state.chain.total));
        for (std::size_t i = 0; i < g_state.chain.nodes.size(); ++i) {
            const Node& n = g_state.chain.nodes[i];
            add(n.id + " " + n.rds_pi + " " + n.rds_ps + " " + level_line(n) + " " + drift_line(n) + " " + packet_line(n));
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
            number(g_state.redundancy.ok * 2 + g_state.redundancy.simulated);
            number(static_cast<double>(g_state.redundancy.total));
            for (const RedundancyChain& c : g_state.redundancy.chains) {
                add(c.id + std::to_string(c.on_backup * 2 + c.manual));
                for (const std::string& lock : c.locks) add(lock);
                for (const RedundancyLeg& leg : c.legs) {
                    add(leg.health);
                    for (const std::string& reason : leg.reasons) add(reason);
                }
            }
            break;
        case Page::kAudio:
            chain();
            number(g_points.ok);
            number(g_points.listen_enabled * 2 + g_points.listen_available);
            number(g_stage * 3 + g_side);
            number(g_state.settings.listen_enabled * 1000 + g_state.settings.listen_volume + g_state.settings.use_usb * 100000 + g_state.usb_sound * 200000);
            number(static_cast<int>(g_state.listening) * 2 + g_state.listen_failed);
            add(g_state.session == Session::kSignedIn ? g_state.operator_role : std::string());
            break;
        case Page::kMpx:
        case Page::kRds: chain(); break;
        case Page::kRdsEdit:
        case Page::kPowerEdit:
            add(g_node);
            nodes();
            add(edit_print());
            break;
        case Page::kTransmitter:
            add(g_node);
            nodes();
            for (const SentOrder& o : g_state.orders.list) add(o.node_id + o.name + o.status);
            break;
        case Page::kAlarms:
            number(g_history_filter);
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
        case Page::kProcessor: add(processor_print()); break;
        case Page::kServer: add(g_state.server_version); break;
        case Page::kClock: add(clock_print()); break;
        case Page::kAbout:
            add(g_state.server_version);
            number(g_state.uptime_seconds / 60);
            number(static_cast<double>(g_state.chain.total));
            break;
        case Page::kMenu: add(g_state.cable_address + g_state.wifi_address); break;
        case Page::kScreen:
            number(g_state.card.serial);
            break;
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
    ++g_redraws;
    g_lamps.clear();   // their objects go with the page
    g_proc = ProcessorWidgets{};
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
    const bool launcher = g_page == Page::kMenu;
    if (!launcher) menu(g_area);
    const int below = banner_shown() ? kBannerHeight : 0;
    if (below > 0) warning_banner(g_area);
    g_panel = box(g_area, theme().background, false);   // the last child: the page
    g_panel_page = g_page;
    lv_obj_set_size(g_panel, launcher ? kWidth : kPageWidth, kHeight - kHeaderHeight - below);
    lv_obj_set_pos(g_panel, launcher ? 0 : kMenuWidth, kHeaderHeight + below);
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
    g_card_pass.clear();
}

}  // namespace

void show(Page page) {
    if (page != g_page) {
        g_draft = g_state.settings;
        g_confirm = ConfirmAction(kConfirmWindowMs);
        g_pending.clear();
        forget_typing();
        // a file that was read and not applied is dropped with the page
        if (g_state.card.preview && g_actions.card_cancel) g_actions.card_cancel();
        // what was not sent is dropped with the page
        g_work_key.clear();
        forget_open();
        // the button that stops the sound is on the audio page: leaving it stops
        if (g_page == Page::kAudio && g_actions.listen) g_actions.listen(ListenPoint::kNone);
        g_hand_watts.clear();
        g_page = page;
        if (equipment_page(page)) g_equipment = page;
        watch_page();
        take_document();
        if (g_actions.watch_processor) g_actions.watch_processor(page == Page::kProcessor);
    }
    g_page = page;
    hide_keyboard();
    redraw_later();
}

Page current_page() { return g_page; }

bool splash_shown() { return g_splash != nullptr; }

int splash_layers() {
    return static_cast<int>(std::count_if(std::begin(g_start.art), std::end(g_start.art), [](const lv_draw_buf_t* a) { return a != nullptr; }));
}

void splash(int language_of_screen, const std::string& version) {
    g_state.settings.language = language_of_screen;
    if (g_splash != nullptr) lv_obj_delete(g_splash);
    g_splash = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(g_splash);
    lv_obj_set_size(g_splash, kWidth, kHeight);
    lv_obj_remove_flag(g_splash, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g_splash, LV_OBJ_FLAG_CLICKABLE);   // a touch meant for the start screen does not reach a button under it
    lv_obj_set_style_bg_color(g_splash, color(0x020817), 0);
    lv_obj_set_style_bg_opa(g_splash, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(g_splash, [](lv_event_t* e) {
        if (lv_event_get_target(e) != g_splash) return;
        end_stage();
        g_splash = nullptr;
    }, LV_EVENT_DELETE, nullptr);
    build_stage(g_splash);
    // what is being done now lies under the logo and covers none of it
    g_start.words = label(g_splash, "", kMedium, 0xFFFFFF);
    lv_obj_align(g_start.words, LV_ALIGN_TOP_MID, 0, 546);
    lv_obj_t* bar = lv_bar_create(g_splash);
    lv_obj_set_size(bar, 620, 10);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 580);
    lv_bar_set_range(bar, 0, 100);
    lv_obj_set_style_bg_color(bar, color(0x0B1C3D), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color(0x1D6FD8), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_color(bar, color(0xBAE6FD), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
    lv_obj_set_style_anim_duration(bar, 250, LV_PART_MAIN);
    g_start.bar = bar;
    lv_obj_t* under = label(g_splash, "HMI  " + version, kSmall, 0x8EA3C7);
    lv_obj_align(under, LV_ALIGN_BOTTOM_RIGHT, -14, -8);
}

void boot_step(Boot stage) {
    if (g_splash == nullptr) return;
    static constexpr int kDone[] = {10, 30, 50, 70, 85, 100};
    static constexpr T kWords[] = {T::kBootScreen, T::kBootTouch, T::kBootPages, T::kNetwork, T::kBootLink, T::kBootReady};
    const auto at = static_cast<std::size_t>(stage);
    lv_bar_set_value(g_start.bar, kDone[at], LV_ANIM_ON);
    lv_label_set_text(g_start.words, (std::string(text(kWords[at])) + "  " + std::to_string(kDone[at]) + " %").c_str());
    lv_obj_align(g_start.words, LV_ALIGN_TOP_MID, 0, 546);
    if (stage == Boot::kReady) {
        // it stays at least kSplashShortestMs from the moment it appeared, however quick the start was; a touch does not pass through it meanwhile
        const std::uint32_t shown = lv_tick_elaps(g_start.from);
        const std::uint32_t wait = std::max<std::uint32_t>(350, shown + 350 < kSplashShortestMs ? kSplashShortestMs - 350 - shown : 0);
        lv_obj_fade_out(g_splash, 350, wait);
        lv_obj_delete_delayed(g_splash, wait + 400);
    }
}

void choose_node(const std::string& id) {
    g_node = id;
    g_pending.clear();
    redraw_later();
}

void open_editor(const std::string& list, int entry, int slot) {
    g_open_list = list;
    g_open_entry = entry;
    g_open_slot = slot;
    ++g_edit_serial;
    redraw_later();
}

void touch_order(const Order& order) {
    if (!can_order(g_state) || !valid_order(order) || !role_may_send(g_state.operator_role, order.kind)) return;
    if (g_pending.touch(order_key(order), lv_tick_get())) {
        if (g_actions.order) g_actions.order(order);
    }
    redraw_later();
}

void touch_processor(const std::string& body) {
    if (!can_change_processor(g_state) || body.empty()) return;
    if (g_pending.touch("processor:" + body, lv_tick_get()) && g_actions.change_processor) g_actions.change_processor(body);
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
    g_work_key.clear();
    forget_open();
    forget_typing();
    forget_meters();
    g_meters.clear();
    g_lamps.clear();
    static lv_timer_t* animation = nullptr;
    if (animation == nullptr) animation = lv_timer_create([](lv_timer_t*) { animate_meters(); }, kMeterFrameMs, nullptr);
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
    if (server_url(state.settings, "") != server_url(g_state.settings, "")) forget_meters();
    g_state = state;
    // An operator who walked away is signed out; reading stays open and an order needs a new sign in.
    if (state.session == Session::kSignedIn && !(state.cable && state.settings.usb_lock == cable::kLockNone) && operator_idle_expired(lv_display_get_inactive_time(nullptr), state.settings.operator_idle_minutes) && g_actions.sign_out) {
        g_pending.clear();
        g_actions.sign_out();
    }
    if (saved_changed) g_draft = state.settings;
    if (!keyboard_open()) take_document();
    if (!can_order(g_state) && !can_change_processor(g_state)) g_pending.clear();
    // while somebody types, the page stays as it is
    // nor under a list that is open
    if (saved_changed || (!keyboard_open() && !dropdown_open(g_area))) draw();
    show_clock();
    processor_refresh();
}

void meters(const MeterFrame& frame) {
    const std::uint32_t now = lv_tick_get();
    g_feed.take(frame, now);
    if (frame.missing) g_without_meters = true;
    if (frame.ok) {
        g_without_meters = !frame.any() && !frame.nodes.empty();
        for (const NodeMeters& node : frame.nodes) g_made_up_meters = g_made_up_meters || node.simulated;
        for (const NodeMeters& node : frame.nodes) {
            if (node.clipped) g_clip_until[node.id] = now + kClipHeldMs;
            if (!node.has_input && !node.has_mpx) continue;
            Has& has = g_has[node.id];
            has.input = has.input || node.has_input;
            has.mpx = has.mpx || node.has_mpx;
        }
    }
    if (!keyboard_open()) draw();
}

void points(const PointsFrame& frame) {
    g_points = frame;
    if (frame.ok) {
        g_point_feed.take(frame.meters, lv_tick_get());
        g_made_up_meters = g_made_up_meters || frame.simulated;
    }
    if (!keyboard_open()) draw();
}

std::uint32_t redraws() { return g_redraws; }

}  // namespace nexuswave::ui
