// NEXUSWAVE-HMI-LOCAL - the screen, 1024 x 600, drawn with LVGL 9. It calls nothing of the board: what it shows comes from `State` and what a person does leaves
// through `Actions`, so the simulator on a computer draws the very same screen as the firmware.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "lvgl.h"
#include "meters.hpp"
#include "operator_api.hpp"
#include "server_api.hpp"
#include "settings.hpp"

namespace nexuswave::ui {

enum class Link { kNotSet, kOk, kNoAnswer, kRefused, kBad };
enum class Update { kIdle, kChecking, kUpToDate, kAvailable, kInstalling, kReceived, kRestarting, kFailed };

enum class Session { kSignedOut, kSigningIn, kSignedIn, kRefused, kCodeRequired };
enum class Notice { kNone, kSent, kRefused };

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
    std::string update_trace;    // what an update that a restart cut had reached, "" when none was
    bool window_open = false;
    std::string window_code;
    std::uint32_t window_seconds = 0;
    // read from the server; each one says `ok` only when its last answer was understood
    NodeList nodes;
    Alarms alarms;
    Orders orders;
    SystemFigures system;
    // the operator account: only its name and role reach the screen, never the password or the token
    Session session = Session::kSignedOut;
    std::string operator_name, operator_role;
    Notice notice = Notice::kNone;
    std::string notice_reason;   // the short word of a refusal, shown as it is
    // the screen itself
    std::uint32_t uptime_seconds = 0, free_memory_kb = 0;
};

// An order may leave only with the actions switched on, a signed in account that may give orders and a server that answers.
inline bool can_order(const State& s) {
    return s.settings.operator_actions && s.session == Session::kSignedIn && role_may_order(s.operator_role) && s.link == Link::kOk;
}

struct Actions {
    std::function<void(const Settings&)> save;
    std::function<void()> scan;
    std::function<void()> check_update;
    std::function<void()> install;        // the newest release, or the package that was received
    std::function<void(bool)> window;     // open or close the reception of a package
    std::function<void()> restart;
    std::function<void(const std::string& name, const std::string& password, const std::string& code)> sign_in;
    std::function<void()> sign_out;
    std::function<void(const Order&)> order;   // called only after two touches, and only while `can_order`
};

// The main menu goes from kStatus to kUpdates; the pages from kLanguage on are the tabs of Settings.
enum class Page { kStatus, kAudio, kMpx, kRds, kTransmitter, kAlarms, kNetwork, kSystem, kUpdates, kLanguage, kScreen, kServer, kOperator, kAbout };

void create(const State& state, Actions actions);
void update(const State& state);
// The last answer about the level meters. The bars move by themselves; the page is drawn again only when what it holds changes.
void meters(const MeterFrame& frame);
// How many times a page has been drawn: the simulator checks that the meters do not draw it again.
std::uint32_t redraws();
// For the simulator and the pictures.
void show(Page page);
// The node the transmitter page acts on, as a touch on its button does it.
void choose_node(const std::string& id);
// One touch on the button of an order, as the screen does it; the simulator uses it to check the confirmation.
void touch_order(const Order& order);

}  // namespace nexuswave::ui
