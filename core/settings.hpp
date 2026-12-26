// NEXUSWAVE-HMI-LOCAL - what the screen keeps: its values, their limits and how they are stored. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "cable_door.hpp"
#include "json.hpp"

namespace nexuswave {

constexpr int kLanguageCount = 8;
constexpr int kThemeCount = 5;
// How much of the RDS pages is shown: basic, intermediate, advanced, complete and rds2 (complete and the RDS2 part). It grants and switches nothing.
constexpr int kRdsProfileCount = 5;
constexpr int kRds2Profile = 4;
// The white, silver and blue set ("NEXUSWAVE") is the one a new screen starts with, and the one a damaged record falls back to.
constexpr int kDefaultTheme = 0;
constexpr int kDefaultServerPort = 18190;   // NEXUSWAVE_PORT of the server
constexpr std::size_t kMinReadToken = 24;   // the server refuses a shorter one

// A fixed address. All empty (or `fixed` false): the address comes from DHCP.
struct Address {
    bool fixed = false;
    std::string ip, mask, gateway, dns;
};

// Everything that leaves the screen or changes its program starts off.
// The loudest the speaker is driven: under the top of the codec, for its 3 W.
inline constexpr int kMaxListenVolume = 70;

struct Settings {
    int language = 0;
    int theme = kDefaultTheme;
    int brightness = 80;
    std::string wifi_ssid, wifi_password;
    Address wifi_address, cable_address;
    bool use_usb = true;             // the data travels over the USB cable: no address and no token; off: over the network
    std::string server_host;
    int server_port = kDefaultServerPort;
    std::string read_token;
    int poll_seconds = 2;
    int stale_after_ms = 5000;
    int meter_refresh_ms = 500;      // between two readings of the level meters
    bool update_github = false;
    bool update_package = false;
    bool operator_actions = false;   // orders to the equipment: off until switched on, and they still need a signed in account and two touches
    int operator_idle_minutes = 15;  // the operator is signed out after this long without a touch; 0: never
    bool edit_rds = true;            // changing the live texts of the RDS from the screen; still needs the operator actions and an administrator or technician
    bool edit_power = true;          // the same for the power timetable
    int usb_lock = cable::kLockNone;   // who may change things over the USB cable: anyone at the screen, who knows the PIN, or a signed in account
    std::string usb_pin;               // 4 to 8 digits; only kept on the screen, never written to a card
    bool show_warnings = true;       // the banner of an emergency warning that is on, on every page of this screen
    bool show_redundancy = true;     // the card of the main and backup chains on the status page (read only)
    bool show_all_menu = false;      // the menu lists every page, also those for which the equipment reports nothing at work
    int rds_profile = 3;             // complete: what the screen showed before there were profiles
    bool card_enabled = false;       // the settings can be saved to and read from a microSD card
    bool card_passwords = false;     // ... and that file may carry the Wi-Fi password and the token, encrypted with a passphrase
    bool listen_enabled = false;     // listening on the speaker of the screen: off as shipped, and it still needs a signed in account and the switch of the server
    int listen_volume = 40;          // 0 to kMaxListenVolume, in percent of the codec
};

// Four numbers 0..255 separated by dots, without signs or spaces.
inline bool valid_ipv4(std::string_view text) {
    int parts = 0, digits = 0, value = 0;
    for (const char c : text) {
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            if (++digits > 3 || value > 255) return false;
        } else if (c == '.') {
            if (digits == 0 || ++parts > 3) return false;
            digits = 0;
            value = 0;
        } else {
            return false;
        }
    }
    return parts == 3 && digits > 0;
}

// A host name or an IPv4 address: nothing that could add a path, a port, a user or a line to the address built with it.
inline bool valid_host(std::string_view text) {
    if (text.empty() || text.size() > 63 || text.front() == '-' || text.front() == '.') return false;
    for (const char c : text) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-';
        if (!ok) return false;
    }
    return true;
}

// Empty (no token) or what the server accepts: 24 or more printable ASCII characters without blanks.
inline bool valid_token(std::string_view text) {
    if (text.empty()) return true;
    if (text.size() < kMinReadToken || text.size() > 128) return false;
    for (const char c : text) {
        if (c < '!' || c > '~') return false;
    }
    return true;
}

inline bool valid_ssid(std::string_view text) { return text.size() <= 32; }
inline bool valid_wifi_password(std::string_view text) { return text.empty() || (text.size() >= 8 && text.size() <= 63); }

// A fixed address needs a valid address and mask; gateway and DNS may be empty.
inline bool valid_address(const Address& a) {
    if (!a.fixed) return true;
    return valid_ipv4(a.ip) && valid_ipv4(a.mask) && (a.gateway.empty() || valid_ipv4(a.gateway)) && (a.dns.empty() || valid_ipv4(a.dns));
}

inline int clamped(long long value, int lowest, int highest) {
    return value < lowest ? lowest : value > highest ? highest : static_cast<int>(value);
}

inline std::string settings_to_json(const Settings& s) {
    json::Writer w;
    const auto address = [&w](const char* name, const Address& a) {
        w.key(name).begin_object();
        w.field("fixed", a.fixed).field("ip", a.ip).field("mask", a.mask).field("gateway", a.gateway).field("dns", a.dns);
        w.end_object();
    };
    w.begin_object();
    w.field("language", s.language).field("theme", s.theme).field("brightness", s.brightness);
    w.field("wifi_ssid", s.wifi_ssid).field("wifi_password", s.wifi_password);
    address("wifi_address", s.wifi_address);
    address("cable_address", s.cable_address);
    w.field("use_usb", s.use_usb);
    w.field("server_host", s.server_host).field("server_port", s.server_port).field("read_token", s.read_token);
    w.field("poll_seconds", s.poll_seconds).field("stale_after_ms", s.stale_after_ms);
    w.field("meter_refresh_ms", s.meter_refresh_ms);
    w.field("update_github", s.update_github).field("update_package", s.update_package);
    w.field("operator_actions", s.operator_actions);
    w.field("operator_idle_minutes", s.operator_idle_minutes);
    w.field("edit_rds", s.edit_rds).field("edit_power", s.edit_power);
    w.field("usb_lock", s.usb_lock).field("usb_pin", s.usb_pin);
    w.field("show_warnings", s.show_warnings);
    w.field("show_redundancy", s.show_redundancy);
    w.field("show_all_menu", s.show_all_menu);
    w.field("rds_profile", s.rds_profile);
    w.field("card_enabled", s.card_enabled).field("card_passwords", s.card_passwords);
    w.field("listen_enabled", s.listen_enabled).field("listen_volume", s.listen_volume);
    w.end_object();
    return w.str();
}

// A stored text that is not a document gives the defaults; a value that is missing or out of its limits gives its own default.
inline Settings settings_from_json(std::string_view text) {
    Settings s;
    json::Value root;
    if (!json::parse(text, root) || !root.is_object()) return s;
    const auto whole = [&root](const char* name, int fallback, int lowest, int highest) {
        return static_cast<int>(root.integer_or(name, fallback, lowest, highest));
    };
    s.language = whole("language", s.language, 0, kLanguageCount - 1);
    s.theme = whole("theme", s.theme, 0, kThemeCount - 1);
    s.brightness = whole("brightness", s.brightness, 10, 100);
    const std::string ssid = root.string_or("wifi_ssid", "");
    const std::string password = root.string_or("wifi_password", "");
    if (valid_ssid(ssid) && valid_wifi_password(password)) {
        s.wifi_ssid = ssid;
        s.wifi_password = password;
    }
    const auto address = [&root](const char* name) {
        Address a;
        const json::Value* v = root.get(name);
        if (v == nullptr || !v->is_object()) return a;
        a.fixed = v->bool_or("fixed", false);
        a.ip = v->string_or("ip", "");
        a.mask = v->string_or("mask", "");
        a.gateway = v->string_or("gateway", "");
        a.dns = v->string_or("dns", "");
        return valid_address(a) ? a : Address{};
    };
    s.wifi_address = address("wifi_address");
    s.cable_address = address("cable_address");
    const std::string host = root.string_or("server_host", "");
    if (valid_host(host)) s.server_host = host;
    // a screen that already had a server keeps reaching it over the network
    s.use_usb = root.bool_or("use_usb", s.server_host.empty());
    s.server_port = whole("server_port", s.server_port, 1, 65535);
    const std::string token = root.string_or("read_token", "");
    if (valid_token(token)) s.read_token = token;
    s.poll_seconds = whole("poll_seconds", s.poll_seconds, 1, 60);
    s.stale_after_ms = whole("stale_after_ms", s.stale_after_ms, 1000, 60000);
    s.meter_refresh_ms = whole("meter_refresh_ms", s.meter_refresh_ms, 250, 2000);
    // Only a real `true` switches an update way or the orders on: a damaged record leaves them off.
    s.update_github = root.bool_or("update_github", false);
    s.update_package = root.bool_or("update_package", false);
    s.operator_actions = root.bool_or("operator_actions", false);
    s.operator_idle_minutes = whole("operator_idle_minutes", s.operator_idle_minutes, 0, 240);
    s.edit_rds = root.bool_or("edit_rds", true);
    s.edit_power = root.bool_or("edit_power", true);
    s.usb_lock = whole("usb_lock", s.usb_lock, 0, cable::kLockCount - 1);
    const std::string pin = root.string_or("usb_pin", "");
    if (cable::valid_pin(pin)) s.usb_pin = pin;
    // a PIN lock whose PIN is lost must not open: it asks for an account
    if (s.usb_lock == cable::kLockPin && s.usb_pin.empty()) s.usb_lock = cable::kLockAccount;
    s.show_warnings = root.bool_or("show_warnings", true);
    s.show_redundancy = root.bool_or("show_redundancy", true);
    s.show_all_menu = root.bool_or("show_all_menu", false);
    s.rds_profile = whole("rds_profile", s.rds_profile, 0, kRdsProfileCount - 1);
    s.card_enabled = root.bool_or("card_enabled", false);
    s.card_passwords = root.bool_or("card_passwords", false);
    s.listen_enabled = root.bool_or("listen_enabled", false);
    s.listen_volume = whole("listen_volume", s.listen_volume, 0, kMaxListenVolume);
    return s;
}

}  // namespace nexuswave
