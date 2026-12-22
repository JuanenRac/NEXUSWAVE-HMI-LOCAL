// NEXUSWAVE-HMI-LOCAL - the screen, 1024 x 600, drawn with LVGL 9. It calls nothing of the board: what it shows comes from `State` and what a person does leaves
// through `Actions`, so the simulator on a computer draws the very same screen as the firmware.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "lvgl.h"
#include "server_api.hpp"
#include "settings.hpp"

namespace nexuswave::ui {

enum class Link { kNotSet, kOk, kNoAnswer, kRefused, kBad };
enum class Update { kIdle, kChecking, kUpToDate, kAvailable, kInstalling, kReceived, kRestarting, kFailed };

struct WifiNetwork {
    std::string name;
    int rssi = 0;
};

struct State {
    Settings settings;   // what is saved now
    std::string version, board;
    std::string cable_address, wifi_address;   // "" while there is none
    Link link = Link::kNotSet;
    std::string server_version;
    Chain chain;
    StageView node_views[kMaxShownNodes] = {};
    StageView overall = StageView::kNoData;
    std::vector<WifiNetwork> networks;
    bool scanning = false;
    bool scanned = false;
    Update update = Update::kIdle;
    std::string update_version;
    std::string update_reason;   // the short word of a refusal, shown as it is
    int update_percent = 0;
    bool window_open = false;
    std::string window_code;
    std::uint32_t window_seconds = 0;
};

struct Actions {
    std::function<void(const Settings&)> save;
    std::function<void()> scan;
    std::function<void()> check_update;
    std::function<void()> install;        // the newest release, or the package that was received
    std::function<void(bool)> window;     // open or close the reception of a package
    std::function<void()> restart;
};

enum class Page { kStatus, kLanguage, kScreen, kNetwork, kServer, kUpdates, kAbout };

void create(const State& state, Actions actions);
void update(const State& state);
// For the simulator and the pictures.
void show(Page page);

}  // namespace nexuswave::ui
