// NEXUSWAVE-HMI-LOCAL screen simulator - draws the real screen with made-up data.   nexuswave_screens OUTPUT_DIR
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdint>
#include <cstdio>
#include <string>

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

void picture(const std::string& directory, const std::string& name) {
    run();
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(nullptr);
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

ui::State made_up() {
    ui::State s;
    s.version = "0.0.0";
    s.board = "hmi-local-jc1060-rev3-newpanel";
    s.cable_address = "192.0.2.20";
    s.link = ui::Link::kOk;
    s.server_version = "0.0.0";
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
    return s;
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

    ui::State state = made_up();
    ui::create(state, {});
    const struct { ui::Page page; const char* name; } pages[] = {{ui::Page::kStatus, "status"}, {ui::Page::kLanguage, "language"}, {ui::Page::kScreen, "theme"},
                                                                 {ui::Page::kNetwork, "network"}, {ui::Page::kServer, "server"}, {ui::Page::kUpdates, "updates"},
                                                                 {ui::Page::kAbout, "about"}};
    for (int l = 0; l < kLanguageCount; ++l) {
        const std::string prefix = std::string(kLanguages[static_cast<std::size_t>(l)]) + "_";
        state.settings.language = l;
        ui::update(state);
        for (const auto& page : pages) {
            ui::show(page.page);
            picture(directory, prefix + page.name);
        }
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
    std::printf("SCREENS=%s languages=%d themes=%d\n", g_failures == 0 ? "PASS" : "FAIL", kLanguageCount, kThemeCount);
    return g_failures == 0 ? 0 : 1;
}
