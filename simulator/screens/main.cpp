// NEXUSWAVE-HMI-LOCAL screen simulator - draws the real screen with made-up data.   nexuswave_screens OUTPUT_DIR
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "screen_text.hpp"
#include "themes.hpp"
#include "ui.hpp"

namespace {

using namespace nexuswave;

constexpr int kWidth = 1024;
constexpr int kHeight = 600;
std::uint16_t g_buffer[kWidth * kHeight];   // what LVGL draws into
std::uint32_t g_ticks = 0;
int g_failures = 0;

std::uint32_t tick_cb() { return g_ticks; }
void flush_cb(lv_display_t* display, const lv_area_t*, std::uint8_t*) { lv_display_flush_ready(display); }

void run() {
    for (int i = 0; i < 20; ++i) {
        g_ticks += 20;
        lv_timer_handler();
    }
}

void wait_ms(std::uint32_t ms) { g_ticks += ms; lv_timer_handler(); }

bool g_feed_meters = false;   // the pictures show the meters with a reading that just arrived
void feed_meters();

void expect(bool condition, const char* what) {
    if (condition) return;
    std::printf("CHECK FAILED: %s\n", what);
    ++g_failures;
}

// What is on the glass must not spill out of what holds it, nor lie on its neighbour. Texts cut with dots are listed to be looked at.
bool words_in(const lv_obj_t* o) {
    if (lv_obj_check_type(o, &lv_label_class)) return true;
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        if (words_in(lv_obj_get_child(o, static_cast<std::int32_t>(i)))) return true;
    }
    return false;
}

std::string first_words(const lv_obj_t* o) {
    if (lv_obj_check_type(o, &lv_label_class)) return lv_label_get_text(o);
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        const std::string found = first_words(lv_obj_get_child(o, static_cast<std::int32_t>(i)));
        if (!found.empty()) return found;
    }
    return {};
}

void check_layout(const lv_obj_t* parent, const std::string& name) {
    lv_area_t outer;
    lv_obj_get_coords(parent, &outer);
    std::vector<std::pair<const lv_obj_t*, lv_area_t>> worded;
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(parent); ++i) {
        const lv_obj_t* child = lv_obj_get_child(parent, static_cast<std::int32_t>(i));
        if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
        lv_area_t at;
        lv_obj_get_coords(child, &at);
        if (words_in(child)) {
            if (at.x1 < outer.x1 - 1 || at.x2 > outer.x2 + 1) {
                std::printf("LAYOUT %s: spills: %s\n", name.c_str(), first_words(child).c_str());
                ++g_failures;
            }
            for (const auto& other : worded) {
                const lv_area_t& b = other.second;
                if (at.x1 < b.x2 && b.x1 < at.x2 && at.y1 < b.y2 && b.y1 < at.y2) {
                    std::printf("LAYOUT %s: overlap: %s / %s\n", name.c_str(), first_words(child).c_str(), first_words(other.first).c_str());
                    ++g_failures;
                }
            }
            worded.emplace_back(child, at);
        }
        if (lv_obj_check_type(child, &lv_label_class) && lv_label_get_long_mode(child) == LV_LABEL_LONG_DOT) {
            const std::string words = lv_label_get_text(child);
            if (words.size() > 3 && words.compare(words.size() - 3, 3, "...") == 0) std::printf("CUT %s: %s\n", name.c_str(), words.c_str());
        }
        // the keyboard of LVGL and the widgets that draw themselves have no words of ours inside
        if (!lv_obj_check_type(child, &lv_textarea_class) && !lv_obj_check_type(child, &lv_keyboard_class)) check_layout(child, name);
    }
}

// Scrolls the page of the screen to its end, to picture what lies below the fold (the graphs).
void scroll_to_end() {
    run();
    lv_obj_t* area = lv_obj_get_child(lv_screen_active(), static_cast<std::int32_t>(lv_obj_get_child_count(lv_screen_active())) - 2);
    lv_obj_t* panel = lv_obj_get_child(area, static_cast<std::int32_t>(lv_obj_get_child_count(area)) - 1);
    lv_obj_scroll_to_y(panel, lv_obj_get_scroll_y(panel) + lv_obj_get_scroll_bottom(panel), LV_ANIM_OFF);
}

// How many visible texts on the glass say that the data are simulated.
int simulated_marks(const lv_obj_t* o) {
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return 0;
    int found = 0;
    if (lv_obj_check_type(o, &lv_label_class)) {
        const std::string words = lv_label_get_text(o);
        for (int l = 0; l < kLanguageCount; ++l) {
            if (words == tr(T::kSimulated, l) || words == tr(T::kSimulatedShort, l)) {
                ++found;
                break;
            }
        }
    }
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) found += simulated_marks(lv_obj_get_child(o, static_cast<std::int32_t>(i)));
    return found;
}

void picture(const std::string& directory, const std::string& name) {
    run();
    if (g_feed_meters) {
        feed_meters();
        run();
    }
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(nullptr);
    check_layout(lv_screen_active(), name);
    if (simulated_marks(lv_screen_active()) > 1) {
        std::printf("MARK %s: the mark of simulated data is repeated\n", name.c_str());
        ++g_failures;
    }
    const std::string path = directory + "/" + name + ".ppm";
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) {
        ++g_failures;
        return;
    }
    std::fprintf(file, "P6\n%d %d\n255\n", kWidth, kHeight);
    for (const std::uint16_t pixel : g_buffer) {
        const unsigned char rgb[3] = {static_cast<unsigned char>(((pixel >> 11) & 31) * 255 / 31), static_cast<unsigned char>(((pixel >> 5) & 63) * 255 / 63),
                                      static_cast<unsigned char>((pixel & 31) * 255 / 31)};
        std::fwrite(rgb, 1, 3, file);
    }
    std::fclose(file);
}

// Made-up answer of the audio processor, in the shape of the server.
processor::State made_up_processor(bool enabled, bool bypass) {
    const std::string on = enabled ? "true" : "false", by = bypass ? "true" : "false", acting = enabled && !bypass ? "true" : "false";
    std::string spectrum;
    for (int i = 0; i < 24; ++i) spectrum += (i > 0 ? "," : "") + std::to_string(-14 - i - (i % 3) * 4);
    processor::State made = processor::parse("{\"available\":true,\"simulated\":true,\"enabled\":" + on + ",\"bypass\":" + by + ",\"processing\":" + acting +
        ",\"preset\":\"music\",\"settings\":{\"agc\":true,\"multiband\":true,\"limiter\":true,\"true_peak\":false},"
        "\"presets\":[{\"name\":\"safe\"},{\"name\":\"speech\"},{\"name\":\"music\"}],"
        "\"meters\":{\"input\":{\"left\":{\"peak_dbfs\":-9.0,\"rms_dbfs\":-19.0},\"right\":{\"peak_dbfs\":-7.5,\"rms_dbfs\":-18.0}},"
        "\"output\":{\"left\":{\"peak_dbfs\":-1.0,\"rms_dbfs\":-11.0},\"right\":{\"peak_dbfs\":-0.8,\"rms_dbfs\":-10.5}},"
        "\"agc_gain_db\":3.5,\"band_reduction_db\":[4.0,2.5,1.0],\"limiter_reduction_db\":1.8,"
        "\"lufs\":{\"momentary\":-10.2,\"short_term\":-10.8},\"mpx\":{\"deviation_khz\":68.0,\"pilot_percent\":9.0,\"rds_percent\":2.6},"
        "\"spectrum_db\":[" + spectrum + "]}}");
    made.values = {0.0, -18.0, 9.0, 12.0, -55.0, 500.0, 3000.0, 200.0, 3500.0, -18.0, 3.0, 20.0, 200.0, 3.0,
                   -18.0, 2.5, 15.0, 150.0, 2.0, -20.0, 2.0, 5.0, 100.0, 2.0, 0.0, -1.0, 1.5, 100.0};
    return made;
}

ui::State made_up() {
    ui::State s;
    s.version = "0.0.0";
    s.contract = "0.0.0";
    s.board = "hmi-local-jc1060-rev3-newpanel";
    s.cable_address = "192.0.2.20";
    s.link = ui::Link::kOk;
    s.server_version = "0.0.0";
    s.clock.ok = s.clock.synced = s.clock.internet = true;
    s.clock.utc_ms = 1780309800000;
    s.clock.zone = s.clock.zone_chosen = "Europe/Madrid";
    s.clock.machine_zone = "Europe/London";
    s.clock.ntp_server = "pool.ntp.org";
    s.clock_minute = 12 * 60 + 30;
    s.zones = std::make_shared<const std::vector<std::string>>(std::vector<std::string>{"UTC", "Europe/Madrid", "Europe/Paris", "America/Lima"});
    s.settings.use_usb = false;
    s.settings.server_host = "nexuswave.local";
    s.chain.ok = true;
    s.chain.simulated = true;
    s.chain.nodes = {{"audio-dsp-sim", "C201", "NEXUS", -17.4, 1.25, 12400, 0, 0, false, false},
                     {"ip-mpx-sim", "C201", "", -1.5, -3.10, 12398, 4, 1, true, true}};
    s.chain.total = 2;
    s.node_views[0] = StageView::kOk;
    s.node_views[1] = StageView::kDegraded;
    s.overall = StageView::kDegraded;
    s.networks = {{"Station", -48}, {"Workshop", -67}};
    s.scanned = true;
    s.uptime_seconds = 93784;
    s.free_memory_kb = 28640;
    s.nodes.ok = true;
    s.nodes.nodes = {{"audio-dsp-sim", true, 1700000000000.0}, {"ip-mpx-sim", true, 1700000001000.0}, {"tx-control-sim", false, 1699999000000.0}};
    s.nodes.total = 3;
    s.alarms.ok = true;
    s.alarms.active = {{"ip-mpx-sim", "rtp_loss_high", "Packets lost on the input (made up) [simulated]", Severity::kWarning, false},
                       {"tx-control-sim", "telemetry_lost", "", Severity::kInfo, true}};
    s.alarms.active_total = 2;
    s.alarms.history = {{"ip-mpx-sim", "rtp_loss_high", Severity::kWarning, Change::kRaised, 1700000000000.0},
                        {"tx-control-sim", "telemetry_lost", Severity::kInfo, Change::kAcknowledged, 1699999500000.0},
                        {"audio-dsp-sim", "level_silence", Severity::kCritical, Change::kCleared, 1699998000000.0}};
    s.alarms.history_total = 3;
    s.redundancy.ok = true;
    s.redundancy.simulated = true;
    s.redundancy.chains = {{"fm-1", false, false, {}, {{false, "ok", true, {}}, {true, "degraded", true, {"low_level"}}}}};
    s.redundancy.total = 1;
    s.processor = made_up_processor(true, false);
    return s;
}

// Made-up meter readings of the two simulated nodes; `moment` is what the node says its time is and `swing` moves the figures a little.
MeterFrame made_up_meters(double moment, double swing = 0) {
    return parse_meters("{\"simulated\":true,\"nodes\":["
                        "{\"node_id\":\"audio-dsp-sim\",\"simulated\":true,\"updated_ms\":" + std::to_string(moment) +
                        ",\"meters\":{\"window_ms\":500,\"input\":{\"left\":{\"peak_dbfs\":" + std::to_string(-8.4 + swing) + ",\"rms_dbfs\":-17.2},\"right\":{\"peak_dbfs\":" + std::to_string(-10.1 + swing) + ",\"rms_dbfs\":-19.5},"
                        "\"silence\":false,\"clipped_samples\":0}}},"
                        "{\"node_id\":\"ip-mpx-sim\",\"simulated\":true,\"updated_ms\":" + std::to_string(moment) +
                        ",\"meters\":{\"window_ms\":500,\"input\":{\"left\":{\"peak_dbfs\":-1.8,\"rms_dbfs\":-11.5},\"right\":{\"peak_dbfs\":-3.0,\"rms_dbfs\":-13.0},"
                        "\"silence\":false,\"clipped_samples\":3},\"mpx\":{\"deviation_khz\":" + std::to_string(66.0 + swing) + ",\"pilot_percent\":9.0,\"rds_percent\":2.6,\"clipped_samples\":0}}}]}");
}

// A minute of made-up readings, one a second, so that the graphs of the pictures have a past; a few seconds are missing on purpose.
void feed_minute() {
    double moment = 1600000000000.0;
    for (int i = 0; i < 62; ++i) {
        if (i < 40 || i > 44) ui::meters(made_up_meters(moment += 500, 3.5 * std::sin(i * 0.35) + 1.5 * std::sin(i * 1.3)));
        for (int k = 0; k < 25; ++k) wait_ms(40);
    }
}

// Feeds the meters as a person would see them settled.
void feed_meters() {
    static double moment = 1700000000000.0;
    ui::meters(made_up_meters(moment += 500));
    wait_ms(40);
    wait_ms(40);
}

// The meters move without drawing the page again, show nothing against a server without them and drop readings that stop.
void check_meters() {
    ui::create(made_up(), {});
    ui::show(ui::Page::kAudio);
    run();
    MeterFrame without;
    without.missing = true;
    ui::meters(without);
    run();
    feed_meters();
    run();
    const std::uint32_t drawn = ui::redraws();
    for (int i = 0; i < 20; ++i) feed_meters();
    expect(ui::redraws() == drawn, "a meter reading drew the page again");
    wait_ms(kMeterStaleMs + 1000);
    run();
    expect(ui::redraws() == drawn, "stale meter readings drew the page again");
    // the measuring points and the listening appear once the server answers about them
    ui::points(parse_points("{\"simulated\":true,\"listen\":{\"enabled\":true,\"available\":true},\"points\":[{\"id\":\"processor_input\",\"channels\":"
                            "[{\"name\":\"left\",\"peak_dbfs\":-6,\"rms_dbfs\":-18},{\"name\":\"right\",\"peak_dbfs\":-7,\"rms_dbfs\":-19}]}]}",
                            1));
    run();
    expect(ui::redraws() > drawn, "the measuring points did not draw the page");
}

// The same, with the operator actions on and an operator signed in.
ui::State signed_in(ui::State s) {
    s.settings.operator_actions = true;
    s.session = ui::Session::kSignedIn;
    s.operator_name = "operator";
    s.operator_role = "admin";
    s.orders.ok = true;
    s.orders.list = {{"tx-control-sim", "identify", "done"}, {"ip-mpx-sim", "restart", "timed_out"}};
    s.system.ok = true;
    s.system.uptime_s = 432000;
    s.system.load = 0.42;
    s.system.memory_total = 8589934592.0;
    s.system.memory_free = 5368709120.0;
    s.system.disk_total = 68719476736.0;
    s.system.disk_free = 42949672960.0;
    s.system.temperature_c = 48.5;
    s.system.storage = "on";
    s.system.broker = "connected";
    s.system.updates = "off";
    return s;
}

// No order leaves without two touches apart in time, on the same button, with the actions on and a signed in account.
void check_orders() {
    static int given = 0;
    static OrderKind last = OrderKind::kIdentify;
    ui::Actions actions;
    actions.order = [](const Order& o) {
        ++given;
        last = o.kind;
    };
    const Order start{OrderKind::kStartRf, "tx-control-sim", ""};
    const Order stop{OrderKind::kStopRf, "tx-control-sim", ""};
    ui::State state = made_up();
    ui::create(state, actions);
    ui::show(ui::Page::kTransmitter);
    for (const ui::State& closed : {made_up(), [] { ui::State s = signed_in(made_up()); s.settings.operator_actions = false; return s; }(),
                                    [] { ui::State s = signed_in(made_up()); s.operator_role = "observer"; return s; }(),
                                    [] { ui::State s = signed_in(made_up()); s.link = ui::Link::kNoAnswer; return s; }()}) {
        ui::update(closed);
        ui::touch_order(start);
        wait_ms(600);
        ui::touch_order(start);
        run();
    }
    expect(given == 0, "an order left without permission");
    ui::update(signed_in(made_up()));
    ui::touch_order(start);
    run();
    expect(given == 0, "one touch sent an order");
    ui::show(ui::Page::kStatus);
    ui::show(ui::Page::kTransmitter);
    ui::touch_order(start);
    expect(given == 0, "a touch counted after leaving the page");
    wait_ms(100);
    ui::touch_order(start);
    expect(given == 0, "a bounce confirmed an order");
    wait_ms(6000);
    ui::touch_order(start);
    expect(given == 0, "a late touch confirmed an order");
    wait_ms(600);
    ui::touch_order(stop);
    expect(given == 0, "a touch on another button confirmed an order");
    wait_ms(600);
    ui::touch_order(stop);
    expect(given == 1 && last == OrderKind::kStopRf, "two touches did not send the order");
    ui::State limited = signed_in(made_up());
    limited.operator_role = "operator";
    ui::update(limited);
    const Order restart{OrderKind::kRestartNode, "tx-control-sim", ""};
    ui::touch_order(restart);
    wait_ms(600);
    ui::touch_order(restart);
    expect(given == 1, "an operator restarted a node");
    run();
}

// Made-up warnings: one alarm and one test that are on.
ui::State warned(ui::State s) {
    s.alerts.ok = true;
    s.alerts.ews = true;
    s.alerts.has_operator_start = true;
    s.alerts.active = {{"rds-sim", false, 1700000000000.0, 1800, true, true}, {"rds-sim-2", true, 1699999000000.0, 0, false, true}};
    s.alerts.total = 2;
    return s;
}

// The buttons on the glass that go somewhere, by what they carry.
void targets(lv_obj_t* o, std::vector<std::pair<std::uintptr_t, lv_obj_t*>>& found) {
    const auto tag = reinterpret_cast<std::uintptr_t>(lv_obj_get_user_data(o));
    if (tag != 0 && lv_obj_check_type(o, &lv_button_class) && !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) found.emplace_back(tag, o);
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) targets(lv_obj_get_child(o, static_cast<std::int32_t>(i)), found);
}

std::vector<std::pair<std::uintptr_t, lv_obj_t*>> targets_of(ui::Page page) {
    ui::show(page);
    run();
    std::vector<std::pair<std::uintptr_t, lv_obj_t*>> found;
    targets(lv_screen_active(), found);
    return found;
}

// The pages that can be reached from the status page by touching buttons, each touch checked to arrive where it says.
std::set<int> walk() {
    std::vector<int> queue{static_cast<int>(ui::Page::kStatus)};
    std::set<int> seen{queue.front()};
    for (std::size_t next = 0; next < queue.size(); ++next) {
        const auto from = static_cast<ui::Page>(queue[next]);
        for (const auto& target : targets_of(from)) {
            if (target.first == ui::kShowAllTag) continue;
            const int to = static_cast<int>(target.first) - 1;
            if (seen.count(to) != 0) continue;
            bool touched = false;
            for (const auto& again : targets_of(from)) {
                if (again.first != target.first) continue;
                lv_obj_send_event(again.second, LV_EVENT_CLICKED, nullptr);
                touched = true;
                break;
            }
            // the equipment entry of the menu goes to the page looked at last, so its target may have changed since it was listed
            if (!touched) continue;
            run();
            expect(static_cast<int>(ui::current_page()) == to, "a button did not go where it says");
            seen.insert(to);
            queue.push_back(to);
        }
    }
    return seen;
}

// Says which pages the walk did not reach.
std::set<int> all_reached(std::set<int> seen) {
    if (seen.size() != static_cast<std::size_t>(ui::kPageCount)) {
        for (int page = 0; page < ui::kPageCount; ++page) {
            if (seen.count(page) == 0) std::printf("NOT REACHED: page %d\n", page);
        }
    }
    return seen;
}

// An equipment that reports only the audio input of one node and no station name.
MeterFrame audio_only_meters(double moment) {
    return parse_meters("{\"nodes\":[{\"node_id\":\"audio-dsp-sim\",\"simulated\":true,\"updated_ms\":" + std::to_string(moment) +
                        ",\"meters\":{\"window_ms\":500,\"input\":{\"left\":{\"peak_dbfs\":-8.4,\"rms_dbfs\":-17.2},\"right\":{\"peak_dbfs\":-10.1,\"rms_dbfs\":-19.5},"
                        "\"silence\":false,\"clipped_samples\":0}}}]}");
}

ui::State audio_only(ui::State s) {
    s.chain.nodes.resize(1);
    s.chain.nodes[0].rds_ps.clear();
    s.chain.total = 1;
    return s;
}

// No page is ever out of reach: with everything at work, with the equipment unknown and, after "show all", with part of it at work.
void check_menu() {
    static ui::State held;
    ui::Actions actions;
    actions.save = [](const Settings& next) {
        held.settings = next;   // drawn after the touch, as the drawing task of the screen does
    };
    held = made_up();
    ui::create(held, actions);
    feed_meters();
    expect(all_reached(walk()).size() == static_cast<std::size_t>(ui::kPageCount), "a page cannot be reached with everything at work");
    lv_obj_clean(lv_screen_active());
    held = made_up();
    ui::create(held, actions);
    expect(all_reached(walk()).size() == static_cast<std::size_t>(ui::kPageCount), "a page cannot be reached while the equipment is unknown");
    lv_obj_clean(lv_screen_active());
    held = audio_only(made_up());
    ui::create(held, actions);
    ui::meters(audio_only_meters(1800000000000.0));
    run();
    const std::set<int> narrow = walk();
    expect(narrow.count(static_cast<int>(ui::Page::kMpx)) == 0 && narrow.count(static_cast<int>(ui::Page::kRds)) == 0, "a page of something that is not there is listed");
    expect(narrow.count(static_cast<int>(ui::Page::kAlarms)) == 1 && narrow.count(static_cast<int>(ui::Page::kAudio)) == 1, "alarms or audio are not listed");
    bool touched = false;
    for (const auto& target : targets_of(ui::Page::kStatus)) {
        if (target.first != ui::kShowAllTag || touched) continue;
        touched = true;
        lv_obj_send_event(target.second, LV_EVENT_CLICKED, nullptr);
    }
    ui::update(held);
    run();
    expect(touched && held.settings.show_all_menu, "show all was not offered or not kept");
    expect(all_reached(walk()).size() == static_cast<std::size_t>(ui::kPageCount), "a page cannot be reached after show all");
}

// With simulated data every page carries the mark, once; with measured data none does.
void check_simulated_mark() {
    ui::create(warned(signed_in(made_up())), {});
    feed_meters();
    for (int page = 0; page < ui::kPageCount; ++page) {
        ui::show(static_cast<ui::Page>(page));
        run();
        expect(simulated_marks(lv_screen_active()) == 1, "a page does not carry exactly one mark of simulated data");
    }
    lv_obj_clean(lv_screen_active());
    ui::State measured = made_up();
    measured.chain.simulated = false;
    measured.redundancy.simulated = false;
    measured.alarms = Alarms{};
    measured.processor.simulated = false;
    ui::create(measured, {});
    for (int page = 0; page < ui::kPageCount; ++page) {
        ui::show(static_cast<ui::Page>(page));
        run();
        expect(simulated_marks(lv_screen_active()) == 0, "measured data are marked as simulated");
    }
}

// The start screen at each of its stages, gone when the start ends.
void draw_splash(const std::string& directory, const std::string& prefix, int language) {
    ui::splash(language, "0.0.0");
    expect(ui::splash_layers() == 15, "a picture of the start screen could not be unpacked");
    ui::boot_step(ui::Boot::kPages);
    wait_ms(1000);
    picture(directory, prefix + "splash");
    if (language == 0) {   // the movement, at three more moments
        for (int frame = 1; frame <= 3; ++frame) {
            wait_ms(700);
            picture(directory, prefix + "splash-frame" + std::to_string(frame));
        }
    }
    ui::boot_step(ui::Boot::kReady);
    if (language != 0) {   // a quick start: the screen is still there after less than 3 s
        for (int i = 0; i < 80; ++i) wait_ms(20);
        expect(ui::splash_shown(), "the start screen left before 3 s");
    }
    for (int i = 0; i < 100; ++i) wait_ms(20);
    expect(!ui::splash_shown(), "the start screen stayed");
}

// The profiles of the RDS pages: basic hides what the others add, rds2 adds its part.
void draw_rds_profiles(const std::string& directory, const std::string& prefix, ui::State state) {
    for (const int profile : {0, kRds2Profile}) {
        state.settings.rds_profile = profile;
        ui::update(state);
        ui::show(ui::Page::kRds);
        picture(directory, prefix + (profile == 0 ? "rds-basic" : "rds-rds2"));
        ui::show(ui::Page::kRdsEdit);
        picture(directory, prefix + (profile == 0 ? "rds-edit-basic" : "rds-edit-rds2"));
        scroll_to_end();
        picture(directory, prefix + (profile == 0 ? "rds-edit-basic-end" : "rds-edit-rds2-end"));
    }
}

// The microSD card on the screen page: off, on, what is said and what a file would change.
void draw_card(const std::string& directory, const std::string& prefix, ui::State state) {
    std::uint32_t serial = 100;
    const auto show = [&](const char* name) {
        state.card.serial = ++serial;
        ui::update(state);
        ui::show(ui::Page::kScreen);
        scroll_to_end();
        picture(directory, prefix + name);
    };
    show("card-off");
    state.settings.card_enabled = true;
    show("card-on");
    state.settings.card_passwords = true;
    const struct { T note; bool failed; const char* name; } said[] = {
        {T::kCardExportedPass, false, "card-saved"}, {T::kCardNoCard, true, "card-no-card"}, {T::kCardDamaged, true, "card-damaged"},
        {T::kCardFamily, true, "card-family"}, {T::kCardNeedsPass, true, "card-needs-pass"}, {T::kCardSecretsOff, true, "card-secrets-off"}};
    for (const auto& one : said) {
        state.card.note = one.note;
        state.card.failed = one.failed;
        show(one.name);
    }
    Settings now = state.settings;
    now.wifi_ssid = "studio";
    now.wifi_password = "password1";
    Settings other = now;
    other.language = (now.language + 1) % kLanguageCount;
    other.theme = 2;
    other.brightness = 55;
    other.wifi_ssid = "outside";
    other.server_host = "nexuswave.example";
    other.cable_address = {true, "192.0.2.5", "255.255.255.0", "192.0.2.1", ""};
    other.operator_actions = true;
    now.operator_actions = false;
    now.cable_address = {};
    const std::uint8_t salt[card::kSaltBytes] = {1};
    const std::uint8_t nonce[cardcrypto::kNonceBytes] = {2};
    auto loaded = std::make_shared<card::Loaded>(card::load(now, card::export_text(other, "", salt, nonce), ""));
    expect(loaded->why == card::Why::None && !loaded->changes.empty(), "the file of the preview was not taken");
    state.card.note = T::kCount;
    state.card.preview = loaded;
    state.card.serial = ++serial;
    ui::update(state);
    ui::show(ui::Page::kScreen);
    picture(directory, prefix + "card-preview");
    state.card.preview.reset();
    state.card.note = T::kCardImported;
    state.card.failed = false;
    show("card-after");
    state.card = {};
    state.settings.card_enabled = state.settings.card_passwords = false;
    state.card.serial = ++serial;
    ui::update(state);
}

// The menu with part of the equipment at work, and with everything listed.
void draw_menu(const std::string& directory, const std::string& prefix, const ui::State& state) {
    lv_obj_clean(lv_screen_active());
    ui::State part = audio_only(state);
    ui::create(part, {});
    ui::meters(audio_only_meters(1900000000000.0));
    run();
    picture(directory, prefix + "menu-active-only");
    part.settings.show_all_menu = true;
    ui::update(part);
    picture(directory, prefix + "menu-show-all");
    ui::show(ui::Page::kSystem);
    picture(directory, prefix + "menu-equipment");
}

// A warning is ended and a switch of the server changed only with two touches and by who may.
void check_warnings() {
    static int given = 0;
    ui::Actions actions;
    actions.order = [](const Order&) { ++given; };
    const Order end{OrderKind::kEndWarning, "rds-sim", ""};
    const Order ews{OrderKind::kSwitchEws, "", "off"};
    const auto twice = [](const Order& order) {
        ui::touch_order(order);
        wait_ms(600);
        ui::touch_order(order);
        wait_ms(6000);
    };
    ui::create(warned(made_up()), actions);
    run();
    twice(end);
    expect(given == 0, "a warning was ended without permission");
    ui::State operating = warned(signed_in(made_up()));
    operating.operator_role = "operator";
    ui::update(operating);
    twice(ews);
    expect(given == 0, "an operator changed a switch of the server");
    ui::touch_order(end);
    expect(given == 0, "one touch ended a warning");
    wait_ms(600);
    ui::touch_order(end);
    expect(given == 1, "two touches did not end the warning");
    ui::update(warned(signed_in(made_up())));
    twice(ews);
    expect(given == 2, "the administrator could not change a switch of the server");
    run();
}

// A signed in operator who does not touch the screen is signed out after the time of the settings.
void check_idle() {
    static int signed_out = 0;
    ui::Actions actions;
    actions.sign_out = [] { ++signed_out; };
    ui::create(made_up(), actions);
    lv_display_trigger_activity(nullptr);
    wait_ms(14 * 60000);
    ui::update(signed_in(made_up()));
    expect(signed_out == 0, "signed out before the time was up");
    wait_ms(60000);
    ui::State never = signed_in(made_up());
    never.settings.operator_idle_minutes = 0;
    ui::update(never);
    expect(signed_out == 0, "signed out although the time is switched off");
    ui::update(signed_in(made_up()));
    expect(signed_out == 1, "an idle operator stayed signed in");
    lv_display_trigger_activity(nullptr);
    run();
}

// The pages that change something, with made-up answers in the shape of the server.
ui::State editing(ui::State s, edit::Target target) {
    s = signed_in(s);
    s.settings.edit_rds = s.settings.edit_power = true;
    s.edit.target = target;
    s.edit.node = "tx-control-sim";
    s.edit.server_now_ms = 1700000000000;
    s.edit.doc = edit::parse_doc(target == edit::Target::kRds
        ? R"({"clock_ok":true,"slot":"Night","ps":["NEXUS","WAVE"],"radiotext":"Laboratory test signal","programme":{"enabled":true,"off":["frequency"],
"settings":"nexuswave-rds=1\n","radiotext":[{"text":"Laboratory test signal","by":"time","amount":30,"every":1,"enabled":true},{"text":"Call 000 000 000","by":"count","amount":3,"every":2,"enabled":false}],
"ps":[{"enabled":true,"text":"NEXUS","seconds":5,"align":"left"},{"enabled":false,"text":"{time}","seconds":3,"align":"center"}],"language":"en","frequency_mhz":100.5,
"slots":[{"name":"Night","enabled":true,"days":[1,2,3],"from":"22:00","to":"06:00","priority":0,"ps":[],"radiotext":[],"sources":[]}],"override":{"slot":"Night","until_ms":1700003600000},
"sources":[{"id":"playout","enabled":true,"type":"http","priority":0,"url":"https://playout.example/now","refresh_s":15,"max_age_s":300,"blocked":[]}],
"interrupts":[{"enabled":false,"from":"12:00","to":"12:05","days":[],"ps":"NEWS"}],"text_case":"keep","replace":[],"delay_s":0}})"
        : R"({"clock_ok":true,"level_w":250,"reason":"slot","programme":{"enabled":true,"max_w":1000,"default_w":500,"ramp_s":30,
"slots":[{"enabled":true,"days":[0,6],"from":"22:00","to":"06:00","priority":0,"power_w":250},{"enabled":false,"days":[],"from":"00:00","to":"23:59","date_from":"2030-12-25","date_to":"2030-12-25","priority":1,"power_w":100}],
"override":{"power_w":300,"until_ms":1700003600000}}})", target);
    return s;
}

void draw_editing(const std::string& directory, const std::string& prefix, const ui::State& state) {
    const auto down = [&](const std::string& name) {
        picture(directory, prefix + name);
        scroll_to_end();
        picture(directory, prefix + name + "-end");
    };
    const ui::State rds = editing(state, edit::Target::kRds);
    expect(rds.edit.doc.ok, "the made-up RDS programme is not understood");
    ui::update(rds);
    ui::choose_node("tx-control-sim");
    ui::show(ui::Page::kRdsEdit);
    ui::update(rds);
    down("rds-edit");
    ui::open_editor("ps", 0, -1);
    down("rds-edit-name");
    ui::open_editor("radiotext", 1, -1);
    down("rds-edit-text");
    ui::open_editor("", -1, 0);
    down("rds-edit-slot");
    ui::open_editor("", -1, -1);
    ui::State refused = rds;
    refused.edit.save = ui::SaveState::kRefused;
    refused.edit.reason = "rejected";
    ui::update(refused);
    down("rds-edit-refused");
    ui::State closed = rds;
    closed.settings.edit_rds = false;
    ui::update(closed);
    picture(directory, prefix + "rds-edit-off");
    const ui::State power = editing(state, edit::Target::kPower);
    expect(power.edit.doc.ok, "the made-up power timetable is not understood");
    ui::show(ui::Page::kPowerEdit);
    ui::update(power);
    down("power-edit");
    ui::open_editor("", -1, 1);
    down("power-edit-slot");
    ui::open_editor("", -1, -1);
    ui::show(ui::Page::kStatus);
    ui::update(state);
}

// What the screen changes as Studio does: the FM frequency, the RDS station, and the cable that needs no account.
void draw_as_studio(const std::string& directory, const std::string& prefix, const ui::State& state) {
    ui::State admin = signed_in(state);
    ui::update(admin);
    ui::show(ui::Page::kTransmitter);
    ui::choose_node("tx-control-sim");
    scroll_to_end();
    picture(directory, prefix + "transmitter-frequency");
    ui::State station = editing(state, edit::Target::kRds);
    station.station = {"tx-control-sim", true,
                       "nexuswave-rds=1\npi=C201\nps=NEXUS\nradiotext=Laboratory test signal\npty=10\ntp=1\nta=0\nmusic=1\nstereo=1\naf=89.1,100.5\n"};
    ui::update(station);
    ui::show(ui::Page::kRdsEdit);
    ui::update(station);
    picture(directory, prefix + "station");
    ui::State cabled = signed_in(state);
    cabled.settings.use_usb = cabled.usb_up = cabled.usb_open = cabled.cable = true;
    cabled.operator_name.clear();
    cabled.operator_role = "technician";
    ui::show(ui::Page::kStatus);
    ui::update(cabled);
    ui::show(ui::Page::kOperator);
    picture(directory, prefix + "operator-cable");
    ui::show(ui::Page::kStatus);
    ui::update(state);
}

// No change of the processor leaves without permission, nor with one touch.
void check_processor() {
    static int sent = 0;
    ui::Actions actions;
    actions.change_processor = [](const std::string&) { ++sent; };
    ui::State state = made_up();
    expect(state.processor.ok && state.processor.processing, "the made-up processor is not understood");
    ui::create(state, actions);
    ui::show(ui::Page::kProcessor);
    const std::string body = processor::switch_body("enabled", false);
    ui::State observer = signed_in(state);
    observer.operator_role = "operator";
    for (const ui::State& closed : {state, observer}) {
        ui::update(closed);
        ui::touch_processor(body);
        wait_ms(600);
        ui::touch_processor(body);
        run();
    }
    expect(sent == 0, "a change of the processor left without permission");
    ui::update(signed_in(state));
    ui::touch_processor(body);
    run();
    expect(sent == 0, "one touch changed the processor");
    wait_ms(600);
    ui::touch_processor(body);
    expect(sent == 1, "two touches did not change the processor");
    run();
    const std::uint32_t drawn = ui::redraws();
    ui::State moved = signed_in(state);
    moved.processor.meters.input_left = {-4.0, -14.0};
    ui::update(moved);
    ui::update(moved);
    run();
    expect(ui::redraws() <= drawn + 1, "a reading of the processor drew the page again");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 64;
    const std::string directory = argv[1];
    lv_init();
    lv_tick_set_cb(tick_cb);
    lv_display_t* display = lv_display_create(kWidth, kHeight);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, g_buffer, nullptr, sizeof g_buffer, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush_cb);

    check_orders();
    lv_obj_clean(lv_screen_active());
    check_idle();
    lv_obj_clean(lv_screen_active());
    check_warnings();
    lv_obj_clean(lv_screen_active());
    check_meters();
    lv_obj_clean(lv_screen_active());
    check_menu();
    lv_obj_clean(lv_screen_active());
    check_simulated_mark();
    lv_obj_clean(lv_screen_active());
    check_processor();
    lv_obj_clean(lv_screen_active());
    ui::State state = made_up();
    ui::create(state, {});
    g_feed_meters = true;
    feed_minute();
    const struct { ui::Page page; const char* name; } pages[] = {
        {ui::Page::kStatus, "status"}, {ui::Page::kAudio, "audio"}, {ui::Page::kProcessor, "processor"}, {ui::Page::kMpx, "mpx"}, {ui::Page::kRds, "rds"}, {ui::Page::kTransmitter, "transmitter"},
        {ui::Page::kAlarms, "alarms"}, {ui::Page::kNetwork, "network"}, {ui::Page::kSystem, "system"}, {ui::Page::kUpdates, "updates"},
        {ui::Page::kLanguage, "language"}, {ui::Page::kScreen, "theme"}, {ui::Page::kServer, "server"}, {ui::Page::kOperator, "operator"},
        {ui::Page::kAbout, "about"}, {ui::Page::kMenu, "menu-tiles"},
        {ui::Page::kClock, "clock"}};
    for (int l = 0; l < kLanguageCount; ++l) {
        const std::string prefix = std::string(kLanguages[static_cast<std::size_t>(l)]) + "_";
        state.settings.language = l;
        ui::update(state);
        for (const auto& page : pages) {
            ui::show(page.page);
            picture(directory, prefix + page.name);
            if (page.page == ui::Page::kStatus || page.page == ui::Page::kAudio || page.page == ui::Page::kMpx) {
                scroll_to_end();
                picture(directory, prefix + page.name + "-graph");
            }
        }
        ui::show(ui::Page::kProcessor);
        scroll_to_end();
        picture(directory, prefix + "processor-end");
        ui::update(signed_in(state));
        scroll_to_end();
        picture(directory, prefix + "processor-operator");
        ui::State idle = state;
        idle.processor = made_up_processor(false, false);
        ui::show(ui::Page::kStatus);
        ui::show(ui::Page::kProcessor);
        ui::update(idle);
        picture(directory, prefix + "processor-off");
        ui::update(state);
        // signed in: the orders, the alarms with their button and the system figures of the server
        ui::State operating = signed_in(state);
        ui::update(operating);
        ui::show(ui::Page::kOperator);
        picture(directory, prefix + "operator-signed-in");
        ui::show(ui::Page::kSystem);
        picture(directory, prefix + "system-signed-in");
        ui::show(ui::Page::kAlarms);
        picture(directory, prefix + "alarms-operator");
        ui::show(ui::Page::kTransmitter);
        picture(directory, prefix + "transmitter-operator");
        // a node chosen as a person would choose it
        ui::choose_node("tx-control-sim");
        picture(directory, prefix + "transmitter-node");
        ui::touch_order({OrderKind::kStartRf, "tx-control-sim", ""});
        picture(directory, prefix + "transmitter-confirm");
        draw_card(directory, prefix, state);
        draw_rds_profiles(directory, prefix, signed_in(state));
        ui::update(state);
        // a warning that is on: the banner above the pages, the switches of the server and the longest refusal
        ui::update(warned(state));
        ui::show(ui::Page::kStatus);
        picture(directory, prefix + "warning-status");
        ui::show(ui::Page::kAlarms);
        picture(directory, prefix + "warning-alarms");
        ui::update(warned(signed_in(state)));
        picture(directory, prefix + "warning-alarms-admin");
        ui::show(ui::Page::kRds);
        picture(directory, prefix + "warning-rds-admin");
        ui::show(ui::Page::kAlarms);
        ui::touch_order({OrderKind::kEndWarning, "rds-sim", ""});
        picture(directory, prefix + "warning-end-confirm");
        ui::State hidden = warned(state);
        hidden.settings.show_warnings = false;
        ui::update(hidden);
        picture(directory, prefix + "warning-banner-off");
        ui::update(state);
        draw_editing(directory, prefix, state);
        draw_as_studio(directory, prefix, state);
        // the reception of a package, open, with one received
        state.settings.update_github = state.settings.update_package = true;
        state.window_open = true;
        state.window_code = "123456";
        state.window_seconds = 287;
        state.update = ui::Update::kReceived;
        state.update_version = "0.0.1";
        ui::update(state);
        ui::show(ui::Page::kUpdates);
        picture(directory, prefix + "updates-open");
        state.update = ui::Update::kIdle;
        state.window_open = false;
        state.update_trace = "write, 1310720 bytes, block 320";
        ui::update(state);
        picture(directory, prefix + "updates-cut");
        state.update_trace.clear();
        state.settings.update_github = state.settings.update_package = false;
        state.window_open = false;
        state.update = ui::Update::kIdle;
        ui::update(state);
    }
    state.settings.language = 0;
    for (int t = 0; t < kThemeCount; ++t) {
        state.settings.theme = t;
        ui::update(state);
        ui::show(ui::Page::kStatus);
        picture(directory, "en_status-theme" + std::to_string(t));
    }
    // readings that stopped coming: empty bars that say so
    ui::show(ui::Page::kAudio);
    picture(directory, "en_audio-meters");
    g_feed_meters = false;
    wait_ms(kMeterStaleMs + 1000);
    picture(directory, "en_audio-meters-stale");
    // nothing to show: every reason why, in every language
    g_feed_meters = false;
    state.settings.theme = kDefaultTheme;
    const struct { ui::Link link; const char* name; } broken[] = {
        {ui::Link::kNotSet, "not-set"}, {ui::Link::kNoAnswer, "no-answer"}, {ui::Link::kRefused, "refused"}, {ui::Link::kBad, "bad"}};
    for (int l = 0; l < kLanguageCount; ++l) {
        const std::string prefix = std::string(kLanguages[static_cast<std::size_t>(l)]) + "_";
        for (const auto& why : broken) {
            ui::State off = state;
            off.settings.language = l;
            off.link = why.link;
            off.chain = {};
            ui::update(off);
            ui::show(ui::Page::kStatus);
            picture(directory, prefix + "offline-" + why.name);
        }
        ui::State off = state;
        off.settings.language = l;
        off.link = ui::Link::kNoAnswer;
        off.cable_address.clear();
        ui::update(off);
        picture(directory, prefix + "offline-no-network");
        ui::State empty = state;
        empty.settings.language = l;
        empty.chain.nodes.clear();
        empty.chain.total = 0;
        empty.alarms.active.clear();
        empty.alarms.active_total = 0;
        ui::update(empty);
        ui::show(ui::Page::kAudio);
        picture(directory, prefix + "empty-nodes");
        ui::show(ui::Page::kAlarms);
        picture(directory, prefix + "empty-alarms");
    }
    for (int l = 0; l < kLanguageCount; ++l) {
        const std::string prefix = std::string(kLanguages[static_cast<std::size_t>(l)]) + "_";
        ui::State shown = made_up();
        shown.settings.language = l;
        draw_menu(directory, prefix, shown);
        draw_splash(directory, prefix, l);
    }
    state.settings.language = 0;
    // a server without meters (404): the page as before, saying so
    lv_obj_clean(lv_screen_active());
    state.settings.theme = kDefaultTheme;
    ui::create(state, {});
    MeterFrame missing;
    missing.missing = true;
    ui::meters(missing);
    ui::show(ui::Page::kAudio);
    picture(directory, "en_audio-no-meters");
    ui::show(ui::Page::kMpx);
    picture(directory, "en_mpx-no-meters");
    std::printf("SCREENS=%s languages=%d themes=%d\n", g_failures == 0 ? "PASS" : "FAIL", kLanguageCount, kThemeCount);
    return g_failures == 0 ? 0 : 1;
}
