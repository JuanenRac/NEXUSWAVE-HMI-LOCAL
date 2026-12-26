// NEXUSWAVE-HMI-LOCAL - the screen, 1024 x 600, drawn with LVGL 9. It calls nothing of the board: what it shows comes from `State` and what a person does leaves
// through `Actions`, so the simulator on a computer draws the very same screen as the firmware.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "redundancy_api.hpp"
#include "alerts_api.hpp"
#include "clock_api.hpp"
#include "edit_api.hpp"
#include "listen.hpp"
#include "lvgl.h"
#include "meters.hpp"
#include "operator_api.hpp"
#include "processor_api.hpp"
#include "server_api.hpp"
#include "screen_text.hpp"
#include "settings.hpp"
#include "settings_file.hpp"

namespace nexuswave::ui {

enum class Link { kNotSet, kOk, kNoAnswer, kRefused, kBad };
enum class Update { kIdle, kChecking, kUpToDate, kAvailable, kInstalling, kReceived, kRestarting, kFailed };

enum class Session { kSignedOut, kSigningIn, kSignedIn, kRefused, kCodeRequired };
enum class Notice { kNone, kSent, kRefused };
enum class SaveState { kIdle, kSending, kSaved, kRefused, kChanged, kNoAnswer };

// What a page that changes something reads and what became of the last sending.
struct EditView {
    edit::Target target = edit::Target::kNone;
    std::string node;
    edit::Doc doc;
    bool too_large = false;           // the server's answer does not fit in the screen
    SaveState save = SaveState::kIdle;
    std::string reason;               // the short word of a refusal
    std::int64_t server_now_ms = 0;   // the time of the server, 0 while unknown
};

struct WifiNetwork {
    std::string name;
    int rssi = 0;
};

// The microSD card: what is being done with it, what became of it and what a file that was read would change.
struct CardView {
    std::uint32_t serial = 0;   // one more with every change of what follows
    bool busy = false;
    T note = T::kCount;         // kCount: nothing to say
    bool failed = false;
    std::shared_ptr<const card::Loaded> preview;   // a good file, waiting for "Apply"
};

// The RDS settings the server sent last to a node, as read for the page that changes them.
struct StationView {
    std::string node;       // of which node; "": none read
    bool loaded = false;    // the server answered
    std::string text;       // "" when nothing was sent yet
};

struct State {
    Settings settings;   // what is saved now
    std::string version, board;
    std::string contract;   // the version of the contract with the server
    std::string cable_address, wifi_address;   // "" while there is none
    bool has_cable = false;   // the firmware starts the cable network (CONFIG_NW_ETHERNET, off as shipped): only then is the cable offered
    Link link = Link::kNotSet;
    bool usb_up = false;          // the screen link program answers on the USB cable
    bool usb_sound = false;       // and it carries sound
    bool usb_open = false;        // and it lets the screen change things without signing in
    bool cable = false;           // the session in use is that of the cable: no account
    bool pin_refused = false;     // the last PIN typed was not taken
    StationView station;          // the RDS settings of the station being edited
    bool server_healthy = false;  // the server answered its liveness check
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
    Network network;     // the two network paths of the nodes; a server without it leaves this not ok
    Alerts alerts;       // the emergency warnings and the switches of the server
    Redundancy redundancy;   // the main and backup chains; a server without them leaves this not ok
    Orders orders;
    SystemFigures system;
    processor::State processor;   // the audio processor of the server; a server without it leaves this not ok
    clock::State clock;           // of the server
    int clock_minute = -1;        // of the day, in the zone; -1: there is no time to show
    std::shared_ptr<const std::vector<std::string>> zones;   // the time zones that can be chosen
    // the operator account: only its name and role reach the screen, never the password or the token
    Session session = Session::kSignedOut;
    std::string operator_name, operator_role;
    EditView edit;
    CardView card;
    ListenPoint listening = ListenPoint::kNone;   // the point that sounds on the speaker
    bool listen_failed = false;
    Notice notice = Notice::kNone;
    std::string notice_reason;   // the short word of a refusal, shown as it is
    // the screen itself
    std::uint32_t uptime_seconds = 0, free_memory_kb = 0;
};

// Whether this screen may change anything at all: switched on in its settings, or on the cable that needs no account.
inline bool actions_on(const State& s) { return s.settings.operator_actions || s.cable; }

// An order may leave only with the actions switched on, a signed in account that may give orders and a server that answers.
inline bool can_order(const State& s) {
    return actions_on(s) && s.session == Session::kSignedIn && role_may_order(s.operator_role) && s.link == Link::kOk;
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
    std::function<void(edit::Target, const std::string& node)> watch;   // what the screen is editing; kNone: nothing
    // Called only after two touches. `base` is what the server had when the change began: it is not written over another one.
    std::function<void(edit::Target, const std::string& node, const std::string& base, const std::string& body)> save_edit;
    std::function<void(const std::string& passphrase)> card_export;   // empty passphrase: no password goes into the file
    std::function<void(const std::string& passphrase)> card_import;   // reads the file and shows what it would change
    std::function<void()> card_apply;    // what the preview showed
    std::function<void()> card_cancel;   // drops the preview and what was said
    std::function<void(bool)> watch_processor;   // the page of the audio processor is on the glass: its readings are wanted often
    std::function<void(const std::string& body)> change_processor;   // called only after two touches, by an account that may
    std::function<void(ListenPoint)> listen;   // kNone: stop
    std::function<void(const std::string& body)> change_clock;   // the time zone or the internet time, as the JSON of what changes
    std::function<void(const std::string& pin)> unlock;   // the PIN of the cable, as typed
    // Called only after two touches: the RDS settings of a station, sent to its node.
    std::function<void(const std::string& node, const std::string& settings)> send_station;
};

// kLanguage to kAbout are the tabs of Settings; kMenu is the page of large tiles that reaches every other one.
enum class Page { kStatus, kAudio, kMpx, kRds, kRdsEdit, kTransmitter, kPowerEdit, kAlarms, kNetwork, kSystem, kUpdates, kLanguage, kScreen, kServer, kOperator, kAbout, kProcessor, kMenu, kClock };
constexpr int kPageCount = static_cast<int>(Page::kClock) + 1;

// What a button that goes to a page carries in its user data: the number of the page and one. The button that lists every page carries kShowAllTag.
constexpr std::uintptr_t kShowAllTag = 1000;

// What is being done while the screen starts, in the order it is done.
enum class Boot { kScreen, kTouch, kPages, kNetwork, kLink, kReady };

void create(const State& state, Actions actions);
// The start screen, above everything: shown before the pages are built and taken away by boot_step(Boot::kReady).
void splash(int language, const std::string& version);
void boot_step(Boot stage);
bool splash_shown();
int splash_layers();   // how many pictures of the start screen could be unpacked
// The page on the glass, for the simulator.
Page current_page();
void update(const State& state);
// The last answer about the level meters. The bars move by themselves; the page is drawn again only when what it holds changes.
void meters(const MeterFrame& frame);
// The last answer about the measuring points; one that is not ok takes their cards away.
void points(const PointsFrame& frame);
// How many times a page has been drawn: the simulator checks that the meters do not draw it again.
std::uint32_t redraws();
// For the simulator and the pictures.
void show(Page page);
// The node the transmitter page acts on, as a touch on its button does it.
void choose_node(const std::string& id);
// The editor of one entry ("ps" or "radiotext") or of one slot of a page that changes something, as touching "Edit" opens it; ("", -1, -1) closes it.
void open_editor(const std::string& list, int entry, int slot);
// One touch on the button of an order, as the screen does it; the simulator uses it to check the confirmation.
void touch_order(const Order& order);
// The same for a change of the audio processor: the body that would be sent.
void touch_processor(const std::string& body);

}  // namespace nexuswave::ui
