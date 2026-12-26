// NEXUSWAVE-HMI-LOCAL - the start of the firmware and the glue between the screen, the network, the server and the updates. NOT RUN ON A BOARD.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The screen reads the server. It gives an order only when the operator actions are switched on, an account that may give orders has signed in and the order was
// touched twice; nothing here switches RF on by itself. Operator actions and both ways of updating start off.
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <strings.h>

#include "alarm_text.hpp"
#include "board.h"
#include "chain_status.hpp"
#include "contract_version.hpp"
#include "driver/usb_serial_jtag.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "speaker.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "meters.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nexus_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "ota.hpp"
#include "sd_card.hpp"
#include "server_api.hpp"
#include "ui.hpp"
#include "upload_server.hpp"
#include "upload_window.hpp"
#include "station_api.hpp"
#include "usb_link.hpp"

namespace {

using namespace nexuswave;

constexpr const char* TAG = "nexuswave";
constexpr const char* kNamespace = "nexuswave";
constexpr const char* kKey = "settings";
constexpr std::uint64_t kJudgeImageEveryMs = 5000;

std::mutex g_lock;        // over g_state, g_window and g_release
ui::State g_state;
UploadWindow g_window;
std::string g_release;    // the tag of the newer release that was found
QueueHandle_t g_work = nullptr;
std::string g_token;          // the session of the operator: only in memory, never stored, never drawn
std::string g_token_server;   // the server that gave it: it is sent nowhere else
cable::Door g_door;           // the PIN of the cable; with g_lock held
constexpr const char* kCableToken = "cable";   // stands for "no account" in the session of the cable: it never leaves the screen
constexpr std::uint64_t kOrderTooOldMs = 3000;   // an order that could not leave soon after its second touch is dropped, never sent later

std::uint64_t now_ms() { return static_cast<std::uint64_t>(esp_timer_get_time()) / 1000u; }

// ---- the USB cable to the computer of the server (the native USB Serial/JTAG port; the console stays on the UART) ----
// Writes in pieces and waits 50 ms at most for room: without a reader the bytes are dropped.
bool usb_write(const std::string& data) {
    for (std::size_t sent = 0; sent < data.size();) {
        const std::size_t piece = data.size() - sent < 1024 ? data.size() - sent : 1024;
        const int took = usb_serial_jtag_write_bytes(data.data() + sent, piece, pdMS_TO_TICKS(50));
        if (took <= 0) return false;
        sent += static_cast<std::size_t>(took);
    }
    return true;
}

usb::Link g_usb{usb_write};

void usb_task(void*) {
    static char buffer[512];
    for (;;) {
        const int got = usb_serial_jtag_read_bytes(buffer, sizeof buffer, pdMS_TO_TICKS(20));
        if (got > 0) g_usb.feed(buffer, static_cast<std::size_t>(got), now_ms());
        g_usb.tick(now_ms());
    }
}

void start_usb() {
    usb_serial_jtag_driver_config_t config = {};
    config.rx_buffer_size = 32768;  // an answer comes in many frames, one after another
    config.tx_buffer_size = 8192;
    if (usb_serial_jtag_driver_install(&config) != ESP_OK) {
        ESP_LOGE(TAG, "the USB link did not start");
        return;
    }
    xTaskCreate(usb_task, "usb", 8192, nullptr, 6, nullptr);
}

// Slow work (network, flash) runs in one task of its own, never in the drawing task.
bool post(std::function<void()> job) {
    auto* boxed = new std::function<void()>(std::move(job));
    if (xQueueSend(g_work, &boxed, 0) == pdTRUE) return true;
    delete boxed;
    return false;
}

void worker(void*) {
    for (;;) {
        std::function<void()>* job = nullptr;
        if (xQueueReceive(g_work, &job, portMAX_DELAY) != pdTRUE) continue;
        (*job)();
        delete job;
    }
}

template <typename Change>
void change(Change apply) {
    const std::lock_guard<std::mutex> hold(g_lock);
    apply(g_state);
}

// ---- settings ----
bool start_storage() {
    esp_err_t error = nvs_flash_init();
    if (error == ESP_ERR_NVS_NO_FREE_PAGES || error == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // the partition holds the settings of another firmware in a shape this one cannot use
        if (nvs_flash_erase() == ESP_OK) error = nvs_flash_init();
    }
    return error == ESP_OK;
}

Settings load_settings() {
    nvs_handle_t handle;
    if (nvs_open(kNamespace, NVS_READONLY, &handle) != ESP_OK) return Settings{};
    std::size_t size = 0;
    std::string text;
    if (nvs_get_str(handle, kKey, nullptr, &size) == ESP_OK && size > 0 && size <= 2048) {
        text.resize(size);
        if (nvs_get_str(handle, kKey, &text[0], &size) != ESP_OK) text.clear();
    }
    nvs_close(handle);
    return settings_from_json(text.c_str());
}

void store_settings(const Settings& settings) {
    nvs_handle_t handle;
    if (nvs_open(kNamespace, NVS_READWRITE, &handle) != ESP_OK) return;
    if (nvs_set_str(handle, kKey, settings_to_json(settings).c_str()) != ESP_OK || nvs_commit(handle) != ESP_OK) ESP_LOGE(TAG, "the settings could not be saved");
    nvs_close(handle);
}

bool same_address(const Address& a, const Address& b) {
    return a.fixed == b.fixed && a.ip == b.ip && a.mask == b.mask && a.gateway == b.gateway && a.dns == b.dns;
}

void close_window() {
    upload::stop();
    const std::lock_guard<std::mutex> hold(g_lock);
    g_window.close();
    g_state.window_open = false;
}

struct EditWanted {
    edit::Target target = edit::Target::kNone;
    std::string node;
};

struct Answer {
    int status = 0;   // 0: no answer
    std::string body;
    std::int64_t server_ms = 0;   // the `Date` of the answer, 0 without one
    bool cut = false;             // the answer did not fit
};
Answer post_json(const std::string& url, const std::string& authorization, const std::string& body);

// Called with g_lock held.
void forget_session(ui::State& s) {
    g_token.clear();
    g_token_server.clear();
    s.cable = false;
    s.station = ui::StationView{};
    s.session = ui::Session::kSignedOut;
    s.operator_name.clear();
    s.operator_role.clear();
    s.system = SystemFigures{};
    s.orders = Orders{};
    s.notice = ui::Notice::kNone;
    s.notice_reason.clear();
    s.edit.doc = edit::Doc{};
    s.edit.save = ui::SaveState::kIdle;
}

// What a form sent goes through the same limits as what is read from the flash. A change of the network is applied by restarting.
void save(const Settings& wanted) {
    const Settings next = settings_from_json(settings_to_json(wanted));
    bool restart = false, close = false;
    std::string ended_token, ended_server;   // a session that these settings end, to sign it out where it was given
    change([&](ui::State& s) {
        const Settings& old = s.settings;
        const bool relocked = old.usb_lock != next.usb_lock || old.usb_pin != next.usb_pin;
        if (relocked) g_door.close();
        if ((!next.operator_actions && !s.cable) || (relocked && s.cable) || server_url(old, "") != server_url(next, "")) {
            if (g_token != kCableToken) ended_token = g_token;
            ended_server = g_token_server;
            forget_session(s);
        }
        restart = old.wifi_ssid != next.wifi_ssid || old.wifi_password != next.wifi_password || !same_address(old.wifi_address, next.wifi_address) ||
                  !same_address(old.cable_address, next.cable_address);
        close = s.window_open && !next.update_package;
        if (!next.update_github && s.update == ui::Update::kAvailable) s.update = ui::Update::kIdle;
        if (!next.update_package && s.update == ui::Update::kReceived) s.update = ui::Update::kIdle;
        s.settings = next;
    });
    board_backlight(next.brightness);
    if (!ended_token.empty()) post([ended_token, ended_server] { post_json(ended_server + "/api/v1/logout", "Bearer " + ended_token, "{}"); });
    post([next, restart, close] {
        if (close) close_window();
        store_settings(next);
        bool installing = false;
        change([&](ui::State& s) { installing = s.update == ui::Update::kInstalling; });
        if (restart && !installing) {
            vTaskDelay(pdMS_TO_TICKS(500));
            esp_restart();
        }
    });
}

// ---- the microSD card: mounted only while the work task reads or writes it ----
Settings g_card_base;   // what the preview was compared with; under g_lock

void card_say(T note, bool failed, std::shared_ptr<const card::Loaded> preview = nullptr) {
    change([&](ui::State& s) {
        s.card.busy = false;
        s.card.note = note;
        s.card.failed = failed;
        s.card.preview = std::move(preview);
        ++s.card.serial;
    });
}

// Takes the card for one export or import: false while it is off or another one runs.
bool card_begin() {
    bool taken = false;
    change([&](ui::State& s) {
        if (!s.settings.card_enabled || s.card.busy) return;
        s.card.busy = taken = true;
        s.card.note = T::kCount;
        s.card.preview.reset();
        ++s.card.serial;
    });
    return taken;
}

T card_word(card::Why why) {
    switch (why) {
        case card::Why::Family: return T::kCardFamily;
        case card::Why::Version: return T::kCardVersion;
        case card::Why::Damaged: return T::kCardDamaged;
        case card::Why::NeedsPassphrase: return T::kCardNeedsPass;
        case card::Why::WrongPassphrase: return T::kCardWrongPass;
        case card::Why::Unchanged: return T::kCardUnchanged;
        case card::Why::None:
        case card::Why::Invalid: break;
    }
    return T::kCardInvalid;
}

// Not inlined: tools/check_task_stacks.py counts these two on the work task, which reaches them through a std::function.
__attribute__((noinline)) void card_export_job(const std::string& passphrase) {
    Settings settings;
    change([&](ui::State& s) { settings = s.settings; });
    std::uint8_t salt[card::kSaltBytes];
    std::uint8_t nonce[cardcrypto::kNonceBytes];
    esp_fill_random(salt, sizeof salt);
    esp_fill_random(nonce, sizeof nonce);
    const std::string text = card::export_text(settings, passphrase, salt, nonce);
    bool written = false;
    const sdcard::Open opened = sdcard::with_card([&](const std::string& root) { written = !text.empty() && card::write_file(root + card::kFileName, text); });
    if (opened != sdcard::Open::Ok) {
        card_say(opened == sdcard::Open::NoCard ? T::kCardNoCard : T::kCardUnreadable, true);
    } else if (!written) {
        card_say(T::kCardWriteFailed, true);
    } else {
        card_say(passphrase.empty() ? T::kCardExported : T::kCardExportedPass, false);
    }
}

__attribute__((noinline)) void card_import_job(const std::string& passphrase) {
    std::string text;
    card::Read read = card::Read::NoFile;
    const sdcard::Open opened = sdcard::with_card([&](const std::string& root) { read = card::read_file(root + card::kFileName, text); });
    if (opened != sdcard::Open::Ok) {
        card_say(opened == sdcard::Open::NoCard ? T::kCardNoCard : T::kCardUnreadable, true);
        return;
    }
    if (read != card::Read::Ok) {
        card_say(read == card::Read::NoFile ? T::kCardNoFile : read == card::Read::TooBig ? T::kCardInvalid : T::kCardUnreadable, true);
        return;
    }
    Settings base;
    change([&](ui::State& s) {
        base = s.settings;
        g_card_base = base;
    });
    auto loaded = std::make_shared<card::Loaded>(card::load(base, text, passphrase));
    if (loaded->why != card::Why::None) {
        card_say(card_word(loaded->why), loaded->why != card::Why::Unchanged);
        return;
    }
    card_say(T::kCount, false, std::move(loaded));
}

void card_export(const std::string& passphrase) {
    bool passwords = false;
    change([&](ui::State& s) { passwords = s.settings.card_passwords; });
    if (!passphrase.empty() && !passwords) return card_say(T::kCardSecretsOff, true);
    if (!passphrase.empty() && !card::passphrase_usable(passphrase)) return card_say(T::kCardShortPass, true);
    if (card_begin() && !post([passphrase] { card_export_job(passphrase); })) card_say(T::kCardWriteFailed, true);
}

void card_import(const std::string& passphrase) {
    if (card_begin() && !post([passphrase] { card_import_job(passphrase); })) card_say(T::kCardUnreadable, true);
}

// Applies what the preview showed, only over the settings it was compared with.
void card_apply() {
    std::shared_ptr<const card::Loaded> preview;
    bool same = false;
    change([&](ui::State& s) {
        preview = s.card.preview;
        same = preview != nullptr && card::same_settings(s.settings, g_card_base);
    });
    if (preview == nullptr) return;
    if (!same) return card_say(T::kCardChangedMeanwhile, true);
    card_say(T::kCardImported, false);
    save(preview->next);
}

// ---- network ----
void start_network(const Settings& settings) {
    const Address& cable = settings.cable_address;
    const board_static_ip_t cable_fixed = {cable.ip.c_str(), cable.mask.c_str(), cable.gateway.c_str(), cable.dns.c_str()};
    const esp_err_t wired = board_ethernet_start(cable.fixed ? &cable_fixed : nullptr);
    if (wired != ESP_OK) ESP_LOGW(TAG, "cable network not started (%s)", esp_err_to_name(wired));
    if (settings.wifi_ssid.empty()) return;
    const Address& radio = settings.wifi_address;
    const nexus_wifi_fixed_t radio_fixed = {radio.ip.c_str(), radio.mask.c_str(), radio.gateway.c_str(), radio.dns.c_str()};
    const esp_err_t joined = nexus_wifi_start(settings.wifi_ssid.c_str(), settings.wifi_password.c_str(), radio.fixed ? &radio_fixed : nullptr);
    if (joined != ESP_OK) ESP_LOGW(TAG, "Wi-Fi not started (%s)", esp_err_to_name(joined));
}

void scan() {
    change([](ui::State& s) { s.scanning = true; });
    post([] {
        std::vector<nexus_wifi_network_t> found(12);
        const int count = nexus_wifi_scan(found.data(), static_cast<int>(found.size()));
        change([&](ui::State& s) {
            s.networks.clear();
            for (int i = 0; i < count; ++i) s.networks.push_back({found[static_cast<std::size_t>(i)].ssid, found[static_cast<std::size_t>(i)].rssi});
            s.scanning = false;
            s.scanned = true;
        });
    });
}

// ---- server ----
std::atomic<bool> g_processor_shown{false};   // its page is on the glass

// One request. No redirect is followed, so a token is never carried to another address, and at most `limit` bytes of the answer are kept.
esp_err_t on_header(esp_http_client_event_t* event) {
    if (event->event_id == HTTP_EVENT_ON_HEADER && event->user_data != nullptr && strcasecmp(event->header_key, "Date") == 0) {
        *static_cast<std::int64_t*>(event->user_data) = edit::http_date_ms(event->header_value);
    }
    return ESP_OK;
}

Answer request(const std::string& url, const std::string& authorization, const std::string* body, std::size_t limit,
               esp_http_client_method_t method = HTTP_METHOD_POST) {
    Answer answer;
    if (url.compare(0, kUsbScheme.size(), kUsbScheme) == 0) {
        const char* verb = body == nullptr ? "GET" : method == HTTP_METHOD_PUT ? "PUT" : "POST";
        // the computer of the cable brings what authorizes a request of the session of the cable
        const std::string& brought = authorization == std::string("Bearer ") + kCableToken ? std::string() : authorization;
        usb::Reply reply = g_usb.request(verb, url.substr(kUsbScheme.size()), brought, body, limit, now_ms(),
                                         body == nullptr ? usb::kReadTimeoutMs : usb::kWriteTimeoutMs);
        answer.status = reply.status;
        answer.body = std::move(reply.body);
        answer.server_ms = reply.date_ms;
        answer.cut = reply.cut;
        return answer;
    }
    esp_http_client_config_t config{};
    config.url = url.c_str();
    config.timeout_ms = 4000;
    config.disable_auto_redirect = true;
    config.event_handler = on_header;
    config.user_data = &answer.server_ms;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) return answer;
    if (!authorization.empty()) esp_http_client_set_header(client, "Authorization", authorization.c_str());
    if (body != nullptr) {
        esp_http_client_set_method(client, method);
        esp_http_client_set_header(client, "Content-Type", "application/json");
    }
    const int length = body == nullptr ? 0 : static_cast<int>(body->size());
    bool sent = esp_http_client_open(client, length) == ESP_OK;
    if (sent && body != nullptr) sent = esp_http_client_write(client, body->data(), length) == length;
    if (sent && esp_http_client_fetch_headers(client) >= 0) {
        answer.status = esp_http_client_get_status_code(client);
        char buffer[512];
        while (answer.body.size() < limit) {
            const int got = esp_http_client_read(client, buffer, sizeof buffer);
            if (got <= 0) break;
            answer.body.append(buffer, static_cast<std::size_t>(got));
        }
        answer.cut = answer.body.size() >= limit;
    }
    esp_http_client_cleanup(client);
    return answer;
}

Answer get(const std::string& url, const std::string& authorization, std::size_t limit = json::kMaxText) { return request(url, authorization, nullptr, limit); }

Answer post_json(const std::string& url, const std::string& authorization, const std::string& body) { return request(url, authorization, &body, json::kMaxText); }

// The RDS settings of the station of a node, once for each node: what is being typed is not read over.
void read_station(const Settings& settings, const std::string& token, const std::string& node) {
    bool wanted = false;
    change([&](ui::State& s) { wanted = !s.station.loaded || s.station.node != node; });
    if (!wanted) return;
    const Answer answer = get(server_url(settings, station::path_of(node)), "Bearer " + token, json::kMaxText);
    std::string text;
    if (answer.status != 200 || answer.cut || !station::parse_answer(answer.body, text)) return;
    change([&](ui::State& s) { s.station = {node, true, text}; });
}

// What the page that changes something is about: read with the session of the operator, the only one that may see it.
void read_edit(const Settings& settings) {
    EditWanted wanted;
    std::string token;
    change([&](ui::State& s) {
        wanted = {s.edit.target, s.edit.node};
        const bool on = ui::actions_on(s) && (wanted.target == edit::Target::kRds ? s.settings.edit_rds : s.settings.edit_power);
        if (on && edit::role_may_edit(s.operator_role) && g_token_server == server_url(s.settings, "")) token = g_token;
    });
    const std::string path = edit::path_of(wanted.target, wanted.node);
    if (path.empty() || token.empty()) return;
    if (wanted.target == edit::Target::kRds) read_station(settings, token, wanted.node);
    const Answer answer = get(server_url(settings, path), "Bearer " + token, json::kMaxText);
    const edit::Doc doc = answer.status == 200 && !answer.cut ? edit::parse_doc(answer.body, wanted.target) : edit::Doc{};
    change([&](ui::State& s) {
        if (s.edit.target != wanted.target || s.edit.node != wanted.node) return;
        s.edit.doc = doc;
        s.edit.too_large = answer.status == 200 && !doc.ok;
        if (answer.server_ms > 0) s.edit.server_now_ms = answer.server_ms;
    });
}

void watch_edit(edit::Target target, const std::string& node) {
    change([&](ui::State& s) {
        if (s.edit.target == target && s.edit.node == node) return;
        s.edit = ui::EditView{};
        s.edit.target = target;
        s.edit.node = node;
    });
    if (target != edit::Target::kNone) {
        post([] {
            Settings settings;
            change([&](ui::State& s) { settings = s.settings; });
            read_edit(settings);
        });
    }
}

// Called only after the two touches of the screen. The server's copy is read again just before: what somebody else changed meanwhile is not written over.
void save_edit(edit::Target target, const std::string& node, const std::string& base, const std::string& body) {
    const std::string path = edit::path_of(target, node);
    bool allowed = false;
    change([&](ui::State& s) {
        allowed = !path.empty() && ui::actions_on(s) && (target == edit::Target::kRds ? s.settings.edit_rds : s.settings.edit_power) &&
                  s.session == ui::Session::kSignedIn && edit::role_may_edit(s.operator_role) && g_token_server == server_url(s.settings, "") &&
                  s.edit.save != ui::SaveState::kSending;
        if (allowed) s.edit.save = ui::SaveState::kSending;
    });
    if (!allowed) return;
    const std::uint64_t touched = now_ms();
    const auto done = [](ui::SaveState what, const std::string& reason) {
        change([&](ui::State& s) {
            s.edit.save = what;
            s.edit.reason = reason;
        });
    };
    const bool queued = post([target, path, base, body, touched, done] {
        std::string token, server;
        change([&](ui::State& s) {
            if (g_token_server == server_url(s.settings, "")) {
                token = g_token;
                server = g_token_server;
            }
        });
        if (token.empty() || now_ms() - touched > kOrderTooOldMs) return done(ui::SaveState::kRefused, "not_sent");
        const Answer before = get(server + path, "Bearer " + token, json::kMaxText);
        const edit::Doc now = before.status == 200 && !before.cut ? edit::parse_doc(before.body, target) : edit::Doc{};
        if (!now.ok) return done(ui::SaveState::kRefused, before.status == 0 ? "no_answer" : std::to_string(before.status));
        if (now.written != base) return done(ui::SaveState::kChanged, "");
        const Answer answer = request(server + path, "Bearer " + token, &body, json::kMaxText, HTTP_METHOD_PUT);
        if (answer.status == 200) {
            const edit::Doc after = edit::parse_doc(answer.body, target);
            change([&](ui::State& s) {
                if (after.ok) s.edit.doc = after;
                s.edit.save = ui::SaveState::kSaved;
                s.edit.reason.clear();
            });
            return;
        }
        if (answer.status == 401) {
            change([&](ui::State& s) {
                if (g_token == token) forget_session(s);
            });
        }
        const std::string word = parse_error(answer.body);
        // no answer does not say that nothing happened
        if (answer.status == 0) return done(ui::SaveState::kNoAnswer, "");
        done(ui::SaveState::kRefused, word.empty() ? std::to_string(answer.status) : word);
    });
    if (!queued) done(ui::SaveState::kRefused, "not_sent");
}

// The audio processor of the server; an answer that fails or is not understood leaves it not ok.
processor::State read_processor(const Settings& settings) {
    const Answer answer = get(server_url(settings, processor::kPath), authorization(settings), json::kMaxText);
    return answer.status == 200 && !answer.cut ? processor::parse(answer.body) : processor::State{};
}

void notice(ui::Notice what, const std::string& reason);

// The clock of the server and, once, the time zones that can be chosen. An answer that fails keeps the last one: it grows old by itself.
void read_clock(const Settings& settings) {
    const Answer answer = get(server_url(settings, clock::kPath), authorization(settings), json::kMaxText);
    if (answer.status != 200 || answer.cut) return;
    const clock::State read = clock::parse(answer.body, now_ms());
    if (!read.ok) return;
    bool wanted = false;
    change([&](ui::State& s) {
        s.clock = read;
        wanted = s.zones == nullptr;
    });
    if (!wanted) return;
    const Answer list = get(server_url(settings, clock::kZonesPath), authorization(settings), json::kMaxText);
    if (list.status != 200 || list.cut) return;
    auto zones = std::make_shared<const std::vector<std::string>>(clock::parse_zones(list.body));
    if (!zones->empty()) change([&](ui::State& s) { s.zones = zones; });
}

// A change of the clock, by an account that may: the server decides.
void change_clock(const std::string& body) {
    change([](ui::State& s) { s.notice = ui::Notice::kNone; });
    const bool queued = post([body] {
        std::string token, server;
        change([&](ui::State& s) {
            if (s.session != ui::Session::kSignedIn || !edit::role_may_edit(s.operator_role) || g_token_server != server_url(s.settings, "")) return;
            token = g_token;
            server = g_token_server;
        });
        if (token.empty()) return notice(ui::Notice::kRefused, "not_sent");
        const Answer answer = request(server + clock::kPath, "Bearer " + token, &body, json::kMaxText, HTTP_METHOD_PUT);
        if (answer.status != 200) return notice(ui::Notice::kRefused, std::to_string(answer.status));
        const clock::State after = clock::parse(answer.body, now_ms());
        if (after.ok) change([&](ui::State& s) { s.clock = after; });
    });
    if (!queued) notice(ui::Notice::kRefused, "not_sent");
}

void server_task(void*) {
    ChainStatus status(0, {});
    Chain last;
    std::string asked;   // the server the readings above belong to
    std::string server_version;
    Alerts alerts;       // kept over an answer that fails: a warning that is on does not blink away
    std::string clock_of;
    std::uint64_t clock_at = 0;
    for (;;) {
        Settings settings;
        change([&](ui::State& s) { settings = s.settings; });
        const std::string url = server_url(settings, "/api/v1/chain");
        if (url != asked) {
            asked = url;
            last = Chain{};
            status = ChainStatus(0, {});
            server_version.clear();
            alerts = Alerts{};
            change([](ui::State& s) {
                s.clock = clock::State{};
                s.zones.reset();
            });
        }
        ui::Link link = ui::Link::kNotSet;
        if (!url.empty()) {
            const Answer chain_answer = get(url, authorization(settings));
            link = chain_answer.status == 0 ? ui::Link::kNoAnswer
                   : chain_answer.status == 401 || chain_answer.status == 429 ? ui::Link::kRefused
                                                                              : ui::Link::kBad;
            if (chain_answer.status == 200) {
                const Chain chain = parse_chain(chain_answer.body);
                if (chain.ok) {
                    link = ui::Link::kOk;
                    // a report stays current for at least two readings and a bit
                    const std::uint32_t stale = std::max<std::uint32_t>(static_cast<std::uint32_t>(settings.stale_after_ms),
                                                                        static_cast<std::uint32_t>(settings.poll_seconds) * 2000u + 1000u);
                    status = ChainStatus(chain.nodes.size(), ChainViewConfig{stale});
                    for (std::size_t i = 0; i < chain.nodes.size(); ++i) status.report(i, node_health(chain.nodes[i], last), now_ms());
                    last = chain;
                    if (server_version.empty()) {
                        const Answer info = get(server_url(settings, "/api/v1/info"), authorization(settings));
                        if (info.status == 200) server_version = parse_server_version(info.body);
                    }
                }
            }
        }
        const bool healthy = link == ui::Link::kOk && get(server_url(settings, "/healthz"), "").status == 200;
        // the rest of what the pages show; an answer that fails or is not understood shows as no data
        NodeList nodes;
        Alarms alarms;
        Network network;
        Redundancy redundancy;
        Orders orders;
        SystemFigures figures;
        processor::State processor_now;
        // the clock: now and then, the screen counts on by itself in between
        if (url != clock_of || clock_at == 0 || now_ms() - clock_at >= clock::kReadMs) {
            clock_of = url;
            clock_at = now_ms();
            if (link == ui::Link::kOk) read_clock(settings);
        }
        std::string token, role;
        change([&](ui::State& s) {
            if (g_token_server == server_url(settings, "")) token = g_token;
            role = s.operator_role;
        });
        if (link == ui::Link::kOk) {
            const std::string reader = authorization(settings);
            const Answer node_answer = get(server_url(settings, "/api/v1/nodes"), reader, kMaxListBytes);
            if (node_answer.status == 200) nodes = parse_nodes(node_answer.body);
            const Answer alarm_answer = get(server_url(settings, alarms_route(settings.language)), reader, kMaxListBytes);
            if (alarm_answer.status == 200) alarms = parse_alarms(alarm_answer.body);
            const Answer network_answer = get(server_url(settings, "/api/v1/network"), reader, kMaxListBytes);
            if (network_answer.status == 200) network = parse_network(network_answer.body);
            if (settings.show_redundancy) {
                const Answer redundancy_answer = get(server_url(settings, "/api/v1/redundancy"), reader, kMaxListBytes);
                if (redundancy_answer.status == 200) redundancy = parse_redundancy(redundancy_answer.body);
            }
            processor_now = read_processor(settings);
            const Answer alert_answer = get(server_url(settings, "/api/v1/rds-alerts"), reader, kMaxListBytes);
            if (alert_answer.status == 200) alerts = parse_alerts(alert_answer.body);
            if (alert_answer.status == 404) alerts = Alerts{};   // a server without these functions
            if (!token.empty() && role_may_order(role)) {
                const Answer order_answer = get(server_url(settings, "/api/v1/commands"), "Bearer " + token, kMaxListBytes);
                if (order_answer.status == 200) orders = parse_orders(order_answer.body);
                if (order_answer.status == 401) {
                    change([&](ui::State& s) {
                        if (g_token == token) forget_session(s);
                    });
                }
            }
            if (!token.empty() && role_may_see_system(role)) {
                const Answer system_answer = get(server_url(settings, "/api/v1/system"), "Bearer " + token, json::kMaxText);
                if (system_answer.status == 200) figures = parse_system(system_answer.body);
            }
        }
        if (link == ui::Link::kOk) read_edit(settings);
        const std::uint64_t now = now_ms();
        change([&](ui::State& s) {
            s.link = link;
            s.server_healthy = healthy;
            s.nodes = nodes;
            s.alarms = alarms;
            s.network = network;
            s.redundancy = redundancy;
            s.processor = processor_now;
            s.alerts = link == ui::Link::kOk ? alerts : Alerts{};
            // a session that ended while these were being read gets none of them back
            const bool same = !token.empty() && g_token == token;
            s.orders = same ? orders : Orders{};
            s.system = same ? figures : SystemFigures{};
            s.server_version = server_version;
            s.chain = last;
            s.overall = status.overall(now);
            for (std::size_t i = 0; i < kMaxShownNodes; ++i) s.node_views[i] = status.stage(i, now);
        });
        vTaskDelay(pdMS_TO_TICKS(static_cast<std::uint32_t>(settings.poll_seconds) * 1000u));
    }
}

// The level meters have a task and a pace of their own, apart from the readings that redraw the pages.
void meter_task(void*) {
    std::uint32_t points_at = 0;
    for (;;) {
        Settings settings;
        bool linked = false;
        change([&](ui::State& s) {
            settings = s.settings;
            linked = s.link == ui::Link::kOk;
        });
        std::uint32_t wait = 500;
        // the bars of the audio processor move while its page is on the glass
        if (linked && g_processor_shown) {
            const processor::State read = read_processor(settings);
            change([&](ui::State& s) {
                if (server_url(s.settings, "") == server_url(settings, "")) s.processor = read;
            });
        }
        const std::string url = server_url(settings, kMetersPath);
        // the measuring points are asked for only while their page is on the glass, once a second: the server limits the requests of one address
        const std::uint32_t now = static_cast<std::uint32_t>(esp_timer_get_time() / 1000);
        if (linked && !url.empty() && now - points_at >= kPointsWaitMs) {
            bool on_audio = false;
            if (lvgl_port_lock(0)) {
                on_audio = ui::current_page() == ui::Page::kAudio;
                lvgl_port_unlock();
            }
            if (on_audio) {
                points_at = now;
                const Answer answer = get(server_url(settings, kPointsPath), authorization(settings));
                // one that did not arrive leaves what there is to grow old; a server without the points takes the cards away
                if ((answer.status == 200 || answer.status == 404) && lvgl_port_lock(0)) {
                    ui::points(parse_points(answer.body, static_cast<double>(now)));
                    lvgl_port_unlock();
                }
            }
        }
        if (linked && !url.empty()) {
            const Answer answer = get(url, authorization(settings));
            MeterFrame frame = answer.status == 200 ? parse_meters(answer.body) : MeterFrame{};
            frame.missing = answer.status == 404;
            wait = meter_wait_ms(answer.status, frame.any(), settings);
            bool same = false;   // the server may have been changed while this one answered
            change([&](ui::State& s) { same = server_url(s.settings, kMetersPath) == url; });
            if (same && lvgl_port_lock(0)) {
                ui::meters(frame);
                lvgl_port_unlock();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(wait));
    }
}

// ---- listening on the speaker ----
// The point asked for; the task below follows it and nothing else starts or stops the speaker.
void listen_to(ListenPoint point) {
    change([point](ui::State& s) {
        s.listening = point;
        s.listen_failed = false;
    });
}

struct Piece {
    int status = 0;          // 0: no answer
    std::size_t size = 0;
    std::int64_t from = 0;   // the moment the piece starts, on the clock of the server
};

esp_err_t on_piece_header(esp_http_client_event_t* event) {
    if (event->event_id == HTTP_EVENT_ON_HEADER && event->user_data != nullptr && strcasecmp(event->header_key, "x-nexuswave-from") == 0) {
        *static_cast<std::int64_t*>(event->user_data) = std::strtoll(event->header_value, nullptr, 10);
    }
    return ESP_OK;
}

// One piece of sound into `buffer`. As any request here, no redirect is followed.
Piece fetch_piece(const std::string& url, const std::string& authorization, std::uint8_t* buffer, std::size_t room) {
    Piece piece;
    esp_http_client_config_t config{};
    config.url = url.c_str();
    config.timeout_ms = 4000;
    config.disable_auto_redirect = true;
    config.event_handler = on_piece_header;
    config.user_data = &piece.from;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) return piece;
    esp_http_client_set_header(client, "Authorization", authorization.c_str());
    if (esp_http_client_open(client, 0) == ESP_OK && esp_http_client_fetch_headers(client) >= 0) {
        piece.status = esp_http_client_get_status_code(client);
        while (piece.status == 200 && piece.size < room) {
            const int got = esp_http_client_read(client, reinterpret_cast<char*>(buffer) + piece.size, static_cast<int>(room - piece.size));
            if (got <= 0) break;
            piece.size += static_cast<std::size_t>(got);
        }
    }
    esp_http_client_cleanup(client);
    return piece;
}

void listen_task(void*) {
    std::uint8_t* buffer = nullptr;
    ListenPoint playing = ListenPoint::kNone;
    std::int64_t from = 0;
    ListenPoint asked = ListenPoint::kNone;   // over the USB cable
    std::uint32_t quiet_since = 0;
    const auto give_up = [] {
        change([](ui::State& s) {
            s.listening = ListenPoint::kNone;
            s.listen_failed = true;
        });
    };
    for (;;) {
        Settings settings;
        std::string token;
        ListenPoint wanted = ListenPoint::kNone;
        change([&](ui::State& s) {
            settings = s.settings;
            const bool may = s.settings.listen_enabled && s.session == ui::Session::kSignedIn && role_may_listen(s.operator_role) &&
                             g_token_server == server_url(s.settings, "") && s.update != ui::Update::kInstalling;
            if (!may) s.listening = ListenPoint::kNone;
            wanted = s.listening;
            if (may) token = g_token;
        });
        if (wanted != playing) {
            playing = wanted;
            from = 0;
        }
        // over the cable the computer is told when to stop
        if (asked != ListenPoint::kNone && (wanted == ListenPoint::kNone || token.empty() || !settings.use_usb)) {
            g_usb.listen("", "");
            asked = ListenPoint::kNone;
        }
        if (wanted == ListenPoint::kNone || token.empty()) {
            speaker_stop();
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (settings.use_usb) {
            const std::uint32_t now = static_cast<std::uint32_t>(esp_timer_get_time() / 1000);
            if (asked != wanted) {
                if (!g_usb.offers_sound() || !g_usb.listen(listen_name(wanted), token == kCableToken ? std::string() : "Bearer " + token)) {
                    give_up();
                    continue;
                }
                asked = wanted;
                quiet_since = now;
            }
            const std::string sound = g_usb.take_sound();
            bool failed = !g_usb.sound_end().empty() || now - quiet_since > 4000;
            if (!failed && !sound.empty()) {
                quiet_since = now;
                failed = speaker_start(usb::kSoundRate, 1, settings.listen_volume) != ESP_OK;
                if (!failed) {
                    speaker_volume(settings.listen_volume);
                    failed = speaker_write(reinterpret_cast<const std::uint8_t*>(sound.data()), sound.size()) != ESP_OK;
                }
            }
            if (failed) {
                g_usb.listen("", "");
                asked = ListenPoint::kNone;
                give_up();
            } else if (sound.empty()) {
                vTaskDelay(pdMS_TO_TICKS(20));
            }
            continue;
        }
        if (buffer == nullptr) buffer = static_cast<std::uint8_t*>(heap_caps_malloc(kPieceMaxBytes, MALLOC_CAP_SPIRAM));
        const std::string url = server_url(settings, listen_path(wanted, from).c_str());
        const Piece piece = buffer == nullptr || url.empty() ? Piece{} : fetch_piece(url, "Bearer " + token, buffer, kPieceMaxBytes);
        // the moment asked for was left behind: begin again from now
        if (piece.status == 400 && from > 0) {
            from = 0;
            continue;
        }
        const Sound sound = piece.status == 200 ? parse_wav(buffer, piece.size) : Sound{};
        bool failed = !sound.ok || piece.from <= 0 || speaker_start(sound.rate, sound.channels, settings.listen_volume) != ESP_OK;
        if (!failed) speaker_volume(settings.listen_volume);
        // in small slices, so that "stop" is heard at once
        constexpr std::size_t kSlice = 2048;
        for (std::size_t at = 0; !failed && at < sound.bytes; at += kSlice) {
            bool still = false;
            change([&](ui::State& s) { still = s.listening == wanted; });
            if (!still) break;
            failed = speaker_write(sound.samples + at, std::min(kSlice, sound.bytes - at)) != ESP_OK;
        }
        if (failed) {
            give_up();
            continue;
        }
        from = piece.from + kPieceMs;
    }
}

// ---- the operator ----
void sign_in(const std::string& name, const std::string& password, const std::string& code) {
    Settings settings;
    bool allowed = false;
    change([&](ui::State& s) {
        settings = s.settings;
        allowed = s.settings.operator_actions && s.session != ui::Session::kSigningIn && !server_url(s.settings, "").empty();
        if (allowed) s.session = ui::Session::kSigningIn;
    });
    if (!allowed) return;
    const bool queued = post([settings, name, password, code] {
        const std::string server = server_url(settings, "");
        const Answer answer = post_json(server + "/api/v1/login", "", login_body(name, password, code));
        const Login login = answer.status == 200 ? parse_login(answer.body) : Login{};
        change([&](ui::State& s) {
            // the settings may have changed while the server answered
            if (!s.settings.operator_actions || server_url(s.settings, "") != server) return forget_session(s);
            if (login.ok) {
                g_token = login.token;
                g_token_server = server;
                s.session = ui::Session::kSignedIn;
                s.operator_name = login.name;
                s.operator_role = login.role;
            } else {
                s.session = parse_error(answer.body) == "code_required" ? ui::Session::kCodeRequired : ui::Session::kRefused;
            }
        });
    });
    if (!queued) change([](ui::State& s) { s.session = ui::Session::kSignedOut; });
}

void sign_out() {
    std::string token, server;
    change([&](ui::State& s) {
        // leaving the cable is locking it: there is no account to sign out
        g_door.close();
        if (!s.cable) token = g_token;
        server = g_token_server;
        forget_session(s);
    });
    if (!token.empty()) post([token, server] { post_json(server + "/api/v1/logout", "Bearer " + token, "{}"); });
}

// The session of the cable: a technician with no account, while the computer offers it and the screen is not locked. Called with g_lock held.
void follow_cable(ui::State& s) {
    const bool may = cable::free(s.settings.usb_lock, s.settings.use_usb, s.usb_open, g_door.open()) && s.update != ui::Update::kInstalling;
    s.pin_refused = g_door.refused();
    if (!may) {
        if (s.cable) forget_session(s);
        return;
    }
    if (s.session == ui::Session::kSignedIn || s.session == ui::Session::kSigningIn) return;
    g_token = kCableToken;
    g_token_server = server_url(s.settings, "");
    s.cable = true;
    s.session = ui::Session::kSignedIn;
    s.operator_name = "USB";
    s.operator_role = "technician";
}

void unlock(const std::string& pin) {
    change([&](ui::State& s) {
        g_door.try_pin(pin, s.settings.usb_pin, now_ms());
        follow_cable(s);
    });
}

// Called only after the two touches of the screen.
void send_station(const std::string& node, const std::string& settings_of_station) {
    bool allowed = false;
    change([&](ui::State& s) {
        allowed = ui::actions_on(s) && s.settings.edit_rds && s.session == ui::Session::kSignedIn && edit::role_may_edit(s.operator_role) &&
                  g_token_server == server_url(s.settings, "") && s.update != ui::Update::kInstalling &&
                  station::problem_of(settings_of_station) == station::Problem::kNone;
        s.notice = ui::Notice::kNone;
    });
    if (!allowed) return;
    const std::uint64_t touched = now_ms();
    const bool queued = post([node, settings_of_station, touched] {
        std::string token, server;
        change([&](ui::State& s) {
            if (g_token_server == server_url(s.settings, "")) {
                token = g_token;
                server = g_token_server;
            }
        });
        if (token.empty() || now_ms() - touched > kOrderTooOldMs) return notice(ui::Notice::kRefused, "not_sent");
        const std::string sent_body = station::body(settings_of_station);
        const Answer answer = post_json(server + station::path_of(node), "Bearer " + token, sent_body);
        if (answer.status == 202) {
            change([&](ui::State& s) { s.station = {node, true, settings_of_station}; });
            return notice(ui::Notice::kSent, "");
        }
        const std::string word = parse_error(answer.body);
        notice(ui::Notice::kRefused, answer.status == 0 ? "no_answer" : word.empty() ? std::to_string(answer.status) : word);
    });
    if (!queued) notice(ui::Notice::kRefused, "not_sent");
}

void notice(ui::Notice what, const std::string& reason) {
    change([&](ui::State& s) {
        s.notice = what;
        s.notice_reason = reason;
    });
}

// Called only after the two touches of the screen.
void give_order(const Order& order) {
    bool allowed = false;
    change([&](ui::State& s) {
        allowed = ui::can_order(s) && valid_order(order) && role_may_send(s.operator_role, order.kind) && !g_token.empty() && g_token_server == server_url(s.settings, "") && s.update != ui::Update::kInstalling;
        s.notice = ui::Notice::kNone;
    });
    if (!allowed) return;
    const std::uint64_t touched = now_ms();
    const bool queued = post([order, touched] {
        std::string token, server;
        bool still = false;
        change([&](ui::State& s) {
            still = ui::can_order(s) && g_token_server == server_url(s.settings, "");
            token = g_token;
            server = g_token_server;
        });
        if (!still || now_ms() - touched > kOrderTooOldMs) return notice(ui::Notice::kRefused, "not_sent");
        const std::string sent_body = order_body(order);
        const Answer answer = request(server + order_path(order), "Bearer " + token, &sent_body, json::kMaxText,
                                      order_uses_put(order.kind) ? HTTP_METHOD_PUT : HTTP_METHOD_POST);
        if (answer.status == 200 || answer.status == 202) return notice(ui::Notice::kSent, "");
        if (answer.status == 401) {
            change([&](ui::State& s) {
                if (g_token == token) forget_session(s);
            });
        }
        const std::string word = parse_error(answer.body);
        // no answer does not say that nothing happened
        notice(ui::Notice::kRefused, answer.status == 0 ? "no_answer" : word.empty() ? std::to_string(answer.status) : word);
    });
    if (!queued) notice(ui::Notice::kRefused, "not_sent");
}

// Called only after the two touches of the screen.
void change_processor(const std::string& body) {
    const auto may = [](const ui::State& s) {
        return ui::actions_on(s) && s.session == ui::Session::kSignedIn && processor::role_may_change(s.operator_role) && s.link == ui::Link::kOk &&
               s.processor.available && !g_token.empty() && g_token_server == server_url(s.settings, "") && s.update != ui::Update::kInstalling;
    };
    bool allowed = false;
    change([&](ui::State& s) {
        allowed = may(s);
        s.notice = ui::Notice::kNone;
    });
    if (!allowed) return;
    const std::uint64_t touched = now_ms();
    const bool queued = post([body, touched, may] {
        std::string token, server;
        change([&](ui::State& s) {
            if (!may(s)) return;
            token = g_token;
            server = g_token_server;
        });
        if (token.empty() || now_ms() - touched > kOrderTooOldMs) return notice(ui::Notice::kRefused, "not_sent");
        const Answer answer = request(server + processor::kPath, "Bearer " + token, &body, json::kMaxText, HTTP_METHOD_PUT);
        if (answer.status == 200) {
            const processor::State after = processor::parse(answer.body);
            change([&](ui::State& s) {
                if (after.ok) s.processor = after;
            });
            return notice(ui::Notice::kSent, "");
        }
        if (answer.status == 401) {
            change([&](ui::State& s) {
                if (g_token == token) forget_session(s);
            });
        }
        const std::string word = parse_error(answer.body);
        // no answer does not say that nothing happened
        notice(ui::Notice::kRefused, answer.status == 0 ? "no_answer" : word.empty() ? std::to_string(answer.status) : word);
    });
    if (!queued) notice(ui::Notice::kRefused, "not_sent");
}

// ---- updates ----
void restart_soon() {
    change([](ui::State& s) { s.update = ui::Update::kRestarting; });
    vTaskDelay(pdMS_TO_TICKS(1500));
    esp_restart();
}

void failed(const std::string& reason) {
    change([&](ui::State& s) {
        s.update = ui::Update::kFailed;
        s.update_reason = reason;
    });
}

void check_update() {
    bool allowed = false;
    change([&](ui::State& s) {
        allowed = s.settings.update_github && s.update != ui::Update::kChecking && s.update != ui::Update::kInstalling;
        if (allowed) s.update = ui::Update::kChecking;
    });
    if (!allowed) return;
    post([] {
        std::string tag;
        const std::string error = ota::check(tag);
        if (!error.empty()) return failed(error);
        change([&](ui::State& s) {
            g_release = tag;
            s.update = tag.empty() ? ui::Update::kUpToDate : ui::Update::kAvailable;
            s.update_version = tag;
        });
    });
}

// Called only after the two touches of the screen.
void install() {
    ui::Update kind = ui::Update::kIdle;
    std::string tag;
    change([&](ui::State& s) {
        kind = s.update;
        tag = g_release;
        const bool allowed = (kind == ui::Update::kAvailable && s.settings.update_github) || (kind == ui::Update::kReceived && s.settings.update_package);
        if (!allowed) kind = ui::Update::kIdle;
        else s.update = ui::Update::kInstalling;
    });
    if (kind == ui::Update::kAvailable) {
        post([tag] {
            const std::string error = ota::install_release(tag, [](int percent) { change([percent](ui::State& s) { s.update_percent = percent; }); });
            if (!error.empty()) return failed(error);
            restart_soon();
        });
    } else if (kind == ui::Update::kReceived) {
        post([] {
            const std::string error = ota::activate();
            if (!error.empty()) return failed(error);
            restart_soon();
        });
    }
}

void open_window(bool open) {
    post([open] {
        if (!open) return close_window();
        bool allowed = false;
        change([&](ui::State& s) {
            allowed = s.settings.update_package && s.update != ui::Update::kInstalling;
            if (allowed) {
                g_window.open(esp_random(), now_ms());
                s.window_open = true;
                s.window_code = g_window.code();
            }
        });
        if (!allowed) return;
        upload::Hooks hooks;
        hooks.accept = [](const std::string& code) {
            const std::lock_guard<std::mutex> hold(g_lock);
            return g_state.settings.update_package && g_window.accept(code, now_ms());
        };
        hooks.language = [] {
            const std::lock_guard<std::mutex> hold(g_lock);
            return g_state.settings.language;
        };
        hooks.progress = [](int percent) {
            change([percent](ui::State& s) {
                s.update = ui::Update::kInstalling;
                s.update_percent = percent;
            });
        };
        hooks.done = [](const std::string& reason, const std::string& version) {
            if (!reason.empty()) return failed(reason);
            change([&](ui::State& s) {
                s.update = ui::Update::kReceived;
                s.update_version = version;
            });
        };
        if (!upload::start(std::move(hooks))) {
            close_window();
            failed("no_web_server");
        }
    });
}

// ---- the drawing task: a fresh copy of the state five times a second ----
void refresh(lv_timer_t*) {
    char cable[20], radio[20];
    board_ethernet_address(cable, sizeof cable);
    nexus_wifi_address(radio, sizeof radio);
    // a new image is kept once it has run a while and has the network it is set up for (only the drawing task and then the work task touch these)
    static std::atomic<bool> settled{false};
    static std::uint64_t judged_at = 0;
    if (!settled && now_ms() - judged_at >= kJudgeImageEveryMs) {
        judged_at = now_ms();
        const bool has_address = cable[0] != '\0' || radio[0] != '\0';
        bool needs_address = false;
        change([&](ui::State& s) { needs_address = !s.settings.wifi_ssid.empty() || (s.has_cable && s.settings.cable_address.fixed) || (!s.settings.use_usb && !s.settings.server_host.empty()); });
        const std::uint32_t up_s = static_cast<std::uint32_t>(now_ms() / 1000u);
        post([needs_address, has_address, up_s] {
            if (ota::judge_running_image(needs_address, has_address, up_s)) settled = true;
        });
    }
    ui::State copy;
    bool expired = false;
    {
        const std::lock_guard<std::mutex> hold(g_lock);
        g_state.cable_address = cable;
        g_state.wifi_address = radio;
        g_state.usb_up = g_usb.up(now_ms());
        g_state.usb_sound = g_usb.offers_sound();
        g_state.usb_open = g_state.usb_up && g_usb.offers_open();
        // a session given over the cable ends with it: the next computer on the cable never gets it
        if (!g_state.usb_up && g_token_server.compare(0, kUsbScheme.size(), kUsbScheme) == 0) forget_session(g_state);
        follow_cable(g_state);
        g_state.clock_minute = clock::minute(g_state.clock, now_ms());
        g_state.window_seconds = g_window.seconds_left(now_ms());
        g_state.uptime_seconds = static_cast<std::uint32_t>(now_ms() / 1000u);
        g_state.free_memory_kb = static_cast<std::uint32_t>(esp_get_free_heap_size() / 1024u);
        if (g_state.window_open && !g_window.is_open(now_ms())) {
            g_state.window_open = false;
            expired = true;
        }
        copy = g_state;
    }
    if (expired) post(close_window);
    ui::update(copy);
}

// Says on the start screen what is being done now, and gives the drawing task the time to draw it.
void boot(ui::Boot stage) {
    if (lvgl_port_lock(0)) {
        ui::boot_step(stage);
        lvgl_port_unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(40));
}

}  // namespace

extern "C" void app_main(void) {
    const esp_app_desc_t* app = esp_app_get_description();
    ESP_LOGI(TAG, "NEXUSWAVE-HMI-LOCAL %s, contract %s", app->version, nexuswave::kContractVersion);
    const bool stored = start_storage();
    g_state.settings = stored ? load_settings() : Settings{};
    g_state.version = app->version;
    g_state.board = ota::board();
#if CONFIG_NW_ETHERNET
    g_state.has_cable = true;
#endif
    g_state.contract = nexuswave::kContractVersion;
    g_state.update_trace = ota::take_trail();

    g_work = xQueueCreate(8, sizeof(std::function<void()>*));
    // the task writes the flash: its stack stays in the internal memory
    xTaskCreate(worker, "work", 12288, nullptr, 4, nullptr);

    lv_display_t* display = nullptr;
    char devices[128];
    int touch = 0;
    ESP_ERROR_CHECK(board_display_start());
    ESP_ERROR_CHECK(board_lvgl_start(&display));
    if (lvgl_port_lock(0)) {
        ui::splash(g_state.settings.language, g_state.version);
        ui::boot_step(ui::Boot::kScreen);
        lvgl_port_unlock();
    }
    board_backlight(g_state.settings.brightness);
    boot(ui::Boot::kTouch);
    if (board_i2c_start(devices, sizeof devices) != ESP_OK || board_touch_start(display, &touch) != ESP_OK) ESP_LOGE(TAG, "the touch did not start");

    boot(ui::Boot::kPages);
    if (lvgl_port_lock(0)) {
        ui::Actions actions;
        actions.save = save;
        actions.scan = scan;
        actions.check_update = check_update;
        actions.install = install;
        actions.unlock = unlock;
        actions.send_station = send_station;
        actions.window = open_window;
        actions.restart = [] { post([] { esp_restart(); }); };
        actions.sign_in = sign_in;
        actions.sign_out = sign_out;
        actions.listen = listen_to;
        actions.order = give_order;
        actions.watch = watch_edit;
        actions.save_edit = save_edit;
        actions.card_export = card_export;
        actions.card_import = card_import;
        actions.card_apply = card_apply;
        actions.card_cancel = [] { card_say(T::kCount, false); };
        actions.watch_processor = [](bool shown) { g_processor_shown = shown; };
        actions.change_processor = change_processor;
        actions.change_clock = change_clock;
        ui::create(g_state, std::move(actions));
        lvgl_port_unlock();
    }
    boot(ui::Boot::kNetwork);
    start_network(g_state.settings);
    boot(ui::Boot::kLink);
    start_usb();
    // the timer starts after the network layer: it asks for the addresses
    if (lvgl_port_lock(0)) {
        lv_timer_create(refresh, 200, nullptr);
        lvgl_port_unlock();
    }
    // tools/check_task_stacks.py holds what each of these needs below their sizes: the meters task draws whole pages
    xTaskCreate(server_task, "server", 12288, nullptr, 3, nullptr);
    xTaskCreate(meter_task, "meters", 16384, nullptr, 3, nullptr);
    xTaskCreate(listen_task, "listen", 12288, nullptr, 3, nullptr);
    boot(ui::Boot::kReady);
}
