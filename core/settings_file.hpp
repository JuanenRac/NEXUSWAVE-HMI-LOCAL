// NEXUSWAVE-HMI-LOCAL - core/settings_file.hpp: the settings of the screen as a file of the microSD card (/nexuswave-settings.json) and back.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
//   {"format":"nexuswave-hmi-settings","version":1,"settings":{...},"check":"<SHA-256 of the settings>"[,"secrets":{...}]}
//
// Without a passphrase the file holds no password and no token. With one (and the switch of the screen that allows it) the Wi-Fi password and the read token go
// in encrypted: PBKDF2-HMAC-SHA256 with a random salt, ChaCha20-Poly1305 with a random nonce, the header and the check of the settings authenticated with them.
// The passphrase is never kept or written. The account and session of an operator are never in the file, nor the switches of the card. A file is taken whole or
// not at all, and nothing is changed here: load() says what would change. Pure: tested on a computer.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "card_crypto.hpp"
#include "card_file.hpp"
#include "json.hpp"
#include "settings.hpp"

namespace nexuswave::card {

constexpr const char* kFormat = "nexuswave-hmi-settings";
constexpr int kVersion = 1;
constexpr const char* kFileName = "/nexuswave-settings.json";
constexpr std::size_t kMinPassphrase = 10;
constexpr std::size_t kMaxPassphrase = 128;
constexpr std::uint32_t kIterations = 100000;
constexpr std::uint32_t kLeastIterations = 10000;
constexpr std::uint32_t kMostIterations = 500000;
constexpr std::size_t kSaltBytes = 16;

inline bool passphrase_usable(std::string_view passphrase) { return passphrase.size() >= kMinPassphrase && passphrase.size() <= kMaxPassphrase; }

// The settings that travel, in the order of the file.
enum class Key {
    Language, Theme, Brightness, WifiName, WifiAddress, CableAddress, ServerHost, ServerPort, Poll, Stale, MeterRefresh, UpdateGithub, UpdatePackage,
    OperatorActions, OperatorIdle, EditRds, EditPower, Warnings, Redundancy, MenuAll, RdsProfile, ListenOn, ListenVolume
};

enum class Kind { kFlag, kNumber, kWords, kAddress };

struct Field {
    Key key;
    const char* name;
    Kind kind;
    bool Settings::*flag;
    int Settings::*number;
    std::string Settings::*words;
    Address Settings::*address;
    int low;
    int high;   // of a number; the longest of a text
    // something that opens an order, a change or an update, or the sign out after a while: a file may close it, never open it
    bool guarded;
};

inline const std::vector<Field>& fields() {
    static const std::vector<Field> list = {
        {Key::Language, "language", Kind::kNumber, nullptr, &Settings::language, nullptr, nullptr, 0, kLanguageCount - 1, false},
        {Key::Theme, "theme", Kind::kNumber, nullptr, &Settings::theme, nullptr, nullptr, 0, kThemeCount - 1, false},
        {Key::Brightness, "brightness", Kind::kNumber, nullptr, &Settings::brightness, nullptr, nullptr, 10, 100, false},
        {Key::WifiName, "wifi_ssid", Kind::kWords, nullptr, nullptr, &Settings::wifi_ssid, nullptr, 0, 32, false},
        {Key::WifiAddress, "wifi_address", Kind::kAddress, nullptr, nullptr, nullptr, &Settings::wifi_address, 0, 0, false},
        {Key::CableAddress, "cable_address", Kind::kAddress, nullptr, nullptr, nullptr, &Settings::cable_address, 0, 0, false},
        {Key::ServerHost, "server_host", Kind::kWords, nullptr, nullptr, &Settings::server_host, nullptr, 0, 63, false},
        {Key::ServerPort, "server_port", Kind::kNumber, nullptr, &Settings::server_port, nullptr, nullptr, 1, 65535, false},
        {Key::Poll, "poll_seconds", Kind::kNumber, nullptr, &Settings::poll_seconds, nullptr, nullptr, 1, 60, false},
        {Key::Stale, "stale_after_ms", Kind::kNumber, nullptr, &Settings::stale_after_ms, nullptr, nullptr, 1000, 60000, false},
        {Key::MeterRefresh, "meter_refresh_ms", Kind::kNumber, nullptr, &Settings::meter_refresh_ms, nullptr, nullptr, 250, 2000, false},
        {Key::UpdateGithub, "update_github", Kind::kFlag, &Settings::update_github, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::UpdatePackage, "update_package", Kind::kFlag, &Settings::update_package, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::OperatorActions, "operator_actions", Kind::kFlag, &Settings::operator_actions, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::OperatorIdle, "operator_idle_minutes", Kind::kNumber, nullptr, &Settings::operator_idle_minutes, nullptr, nullptr, 0, 240, true},
        {Key::EditRds, "edit_rds", Kind::kFlag, &Settings::edit_rds, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::EditPower, "edit_power", Kind::kFlag, &Settings::edit_power, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::Warnings, "show_warnings", Kind::kFlag, &Settings::show_warnings, nullptr, nullptr, nullptr, 0, 0, false},
        {Key::Redundancy, "show_redundancy", Kind::kFlag, &Settings::show_redundancy, nullptr, nullptr, nullptr, 0, 0, false},
        {Key::MenuAll, "show_all_menu", Kind::kFlag, &Settings::show_all_menu, nullptr, nullptr, nullptr, 0, 0, false},
        {Key::RdsProfile, "rds_profile", Kind::kNumber, nullptr, &Settings::rds_profile, nullptr, nullptr, 0, kRdsProfileCount - 1, false},
        {Key::ListenOn, "listen_enabled", Kind::kFlag, &Settings::listen_enabled, nullptr, nullptr, nullptr, 0, 0, true},
        {Key::ListenVolume, "listen_volume", Kind::kNumber, nullptr, &Settings::listen_volume, nullptr, nullptr, 0, kMaxListenVolume, false},
    };
    return list;
}

// A value as the screen compares and shows it: "1"/"0" for a switch, the number, the text, or a fixed address ("" for one from DHCP).
inline std::string value_of(const Field& f, const Settings& s) {
    switch (f.kind) {
        case Kind::kFlag: return s.*f.flag ? "1" : "0";
        case Kind::kNumber: return std::to_string(s.*f.number);
        case Kind::kWords: return s.*f.words;
        case Kind::kAddress: break;
    }
    const Address& a = s.*f.address;
    if (!a.fixed) return {};
    std::string out = a.ip + " / " + a.mask;
    if (!a.gateway.empty()) out += "  gw " + a.gateway;
    if (!a.dns.empty()) out += "  dns " + a.dns;
    return out;
}

// The settings object of the file.
inline std::string settings_text(const Settings& s) {
    json::Writer w;
    w.begin_object();
    for (const Field& f : fields()) {
        w.key(f.name);
        switch (f.kind) {
            case Kind::kFlag: w.boolean(s.*f.flag); break;
            case Kind::kNumber: w.integer(s.*f.number); break;
            case Kind::kWords: w.string(s.*f.words); break;
            case Kind::kAddress: {
                const Address& a = s.*f.address;
                w.begin_object();
                w.field("fixed", a.fixed).field("ip", a.ip).field("mask", a.mask).field("gateway", a.gateway).field("dns", a.dns);
                w.end_object();
                break;
            }
        }
    }
    w.end_object();
    return w.str();
}

namespace detail {

inline std::string check_of(const Settings& s) { return cardcrypto::to_hex(cardcrypto::sha256(settings_text(s))); }

inline std::string header(std::uint32_t iterations, const std::string& salt_hex, const std::string& check) {
    return std::string(kFormat) + ":" + std::to_string(kVersion) + ":" + std::to_string(iterations) + ":" + salt_hex + ":" + check;
}

inline cardcrypto::Key key_of(std::string_view passphrase, const std::string& salt, std::uint32_t iterations) {
    const cardcrypto::Digest digest = cardcrypto::pbkdf2_block(passphrase, reinterpret_cast<const std::uint8_t*>(salt.data()), salt.size(), iterations);
    cardcrypto::Key key{};
    for (std::size_t i = 0; i < key.size(); ++i) key[i] = digest[i];
    return key;
}

inline bool plain_text(const std::string& text, std::size_t longest) {
    if (text.size() > longest) return false;
    for (const char c : text) {
        if (static_cast<unsigned char>(c) < 0x20) return false;
    }
    return true;
}

// One value of the file into the settings; false when it is not of its kind or out of its limits.
inline bool take(const Field& f, const json::Value& v, Settings& s) {
    switch (f.kind) {
        case Kind::kFlag:
            if (!v.is_bool()) return false;
            s.*f.flag = v.boolean;
            return true;
        case Kind::kNumber:
            if (!v.is_number() || !(v.number >= f.low && v.number <= f.high) || v.number != static_cast<double>(static_cast<int>(v.number))) return false;
            s.*f.number = static_cast<int>(v.number);
            return true;
        case Kind::kWords:
            if (!v.is_string() || !plain_text(v.text, static_cast<std::size_t>(f.high))) return false;
            s.*f.words = v.text;
            return true;
        case Kind::kAddress: break;
    }
    if (!v.is_object() || v.names.size() != 5) return false;
    const json::Value* fixed = v.get("fixed");
    if (fixed == nullptr || !fixed->is_bool()) return false;
    Address a;
    a.fixed = fixed->boolean;
    const std::pair<const char*, std::string*> parts[] = {{"ip", &a.ip}, {"mask", &a.mask}, {"gateway", &a.gateway}, {"dns", &a.dns}};
    for (const auto& part : parts) {
        const json::Value* text = v.get(part.first);
        if (text == nullptr || !text->is_string() || !plain_text(text->text, 15)) return false;
        *part.second = text->text;
    }
    if (!valid_address(a)) return false;
    s.*f.address = a;
    return true;
}

// Whether the value of the file would open something the screen holds closed. A sign out after 0 minutes is never: the longest there is.
inline bool opens(const Field& f, const Settings& current, const Settings& file) {
    if (f.kind == Kind::kFlag) return file.*f.flag && !(current.*f.flag);
    const auto lasting = [](int minutes) { return minutes == 0 ? 100000 : minutes; };
    return lasting(file.*f.number) > lasting(current.*f.number);
}

}  // namespace detail

// The text of the file. Empty when a passphrase was given that cannot be used. `salt` and `nonce` must be new random bytes each time; they are only used with secrets.
inline std::string export_text(const Settings& s, std::string_view passphrase, const std::uint8_t (&salt)[kSaltBytes],
                               const std::uint8_t (&nonce)[cardcrypto::kNonceBytes], std::uint32_t iterations = kIterations) {
    const std::string check = detail::check_of(s);
    std::string out = std::string("{\"format\":\"") + kFormat + "\",\"version\":" + std::to_string(kVersion) + ",\"settings\":" + settings_text(s) +
                      ",\"check\":\"" + check + "\"";
    if (!passphrase.empty()) {
        if (!passphrase_usable(passphrase) || iterations < kLeastIterations || iterations > kMostIterations) return {};
        const std::string salt_bytes(reinterpret_cast<const char*>(salt), kSaltBytes);
        const std::string salt_hex = cardcrypto::to_hex(salt, kSaltBytes);
        const std::string plain = "{\"wifi_password\":" + json::quote(s.wifi_password) + ",\"read_token\":" + json::quote(s.read_token) + "}";
        const std::string sealed = cardcrypto::encrypt(detail::key_of(passphrase, salt_bytes, iterations), nonce, detail::header(iterations, salt_hex, check), plain);
        out += ",\"secrets\":{\"kdf\":\"pbkdf2-sha256\",\"cipher\":\"chacha20-poly1305\",\"iterations\":" + std::to_string(iterations) + ",\"salt\":\"" + salt_hex +
               "\",\"nonce\":\"" + cardcrypto::to_hex(nonce, cardcrypto::kNonceBytes) + "\",\"data\":\"" +
               cardcrypto::to_hex(reinterpret_cast<const std::uint8_t*>(sealed.data()), sealed.size()) + "\"}";
    }
    return out + "}";
}

enum class Why { None, Invalid, Family, Version, Damaged, NeedsPassphrase, WrongPassphrase, Unchanged };
enum class Secret { Same, Taken, Forgotten };

struct Change {
    Key key;
    std::string before;
    std::string after;
};

struct Loaded {
    Why why = Why::None;
    bool has_secrets = false;
    Settings next;   // the settings as they would be; the ones of now with a refused file
    std::vector<Change> changes;
    std::vector<Key> kept;   // what the file would open: left as it is
    Secret wifi_password = Secret::Same;
    Secret token = Secret::Same;
};

// Reads a file against the settings of now.
inline Loaded load(const Settings& current, std::string_view text, std::string_view passphrase) {
    Loaded out;
    out.next = current;
    const auto refused = [&out, &current](Why why) {
        out.why = why;
        out.next = current;
        out.changes.clear();
        out.kept.clear();
        out.wifi_password = out.token = Secret::Same;
        return out;
    };
    json::Value doc;
    if (text.size() > kMaxFile || !json::parse(text, doc) || !doc.is_object()) return refused(Why::Invalid);
    const std::string format = doc.string_or("format", "");
    if (format.empty()) return refused(Why::Invalid);
    if (format != kFormat) return refused(Why::Family);
    const json::Value* version = doc.get("version");
    if (version == nullptr || !version->is_number()) return refused(Why::Invalid);
    if (version->number != kVersion) return refused(Why::Version);
    const json::Value* values = doc.get("settings");
    const std::string check = doc.string_or("check", "");
    if (values == nullptr || !values->is_object() || values->names.size() != fields().size() || check.empty()) return refused(Why::Invalid);
    Settings file = current;
    for (const Field& f : fields()) {
        const json::Value* v = values->get(f.name);
        if (v == nullptr || !detail::take(f, *v, file)) return refused(Why::Invalid);
    }
    if (check != detail::check_of(file)) return refused(Why::Damaged);
    if (!file.server_host.empty() && !valid_host(file.server_host)) return refused(Why::Invalid);

    std::string wifi_password, token;
    if (const json::Value* secrets = doc.get("secrets"); secrets != nullptr) {
        out.has_secrets = true;
        if (secrets->string_or("kdf", "") != "pbkdf2-sha256" || secrets->string_or("cipher", "") != "chacha20-poly1305") return refused(Why::Invalid);
        const long long count = secrets->integer_or("iterations", 0, kLeastIterations, kMostIterations);
        const std::string salt_hex = secrets->string_or("salt", "");
        std::string salt, nonce, sealed;
        if (count == 0 || !cardcrypto::from_hex(salt_hex, salt) || salt.size() != kSaltBytes ||
            !cardcrypto::from_hex(secrets->string_or("nonce", ""), nonce) || nonce.size() != cardcrypto::kNonceBytes ||
            !cardcrypto::from_hex(secrets->string_or("data", ""), sealed)) {
            return refused(Why::Invalid);
        }
        if (passphrase.empty()) return refused(Why::NeedsPassphrase);
        const auto iterations = static_cast<std::uint32_t>(count);
        std::string plain;
        if (!passphrase_usable(passphrase) ||
            !cardcrypto::decrypt(detail::key_of(passphrase, salt, iterations), reinterpret_cast<const std::uint8_t*>(nonce.data()),
                                 detail::header(iterations, salt_hex, check), sealed, plain)) {
            return refused(Why::WrongPassphrase);
        }
        json::Value inside;
        if (!json::parse(plain, inside) || !inside.is_object()) return refused(Why::Invalid);
        wifi_password = inside.string_or("wifi_password", "");
        token = inside.string_or("read_token", "");
        if (!valid_wifi_password(wifi_password) || !valid_token(token)) return refused(Why::Invalid);
    }

    Settings& next = out.next;
    for (const Field& f : fields()) {
        if (f.guarded && detail::opens(f, current, file)) {
            out.kept.push_back(f.key);
            continue;
        }
        switch (f.kind) {
            case Kind::kFlag: next.*f.flag = file.*f.flag; break;
            case Kind::kNumber: next.*f.number = file.*f.number; break;
            case Kind::kWords: next.*f.words = file.*f.words; break;
            case Kind::kAddress: next.*f.address = file.*f.address; break;
        }
    }
    // a stored password or token never goes to another network or another server
    if (next.wifi_ssid != current.wifi_ssid || !wifi_password.empty()) next.wifi_password = wifi_password;
    if (next.server_host != current.server_host || next.server_port != current.server_port || !token.empty()) next.read_token = token;
    const auto told = [](const std::string& before, const std::string& after) {
        if (before == after) return Secret::Same;
        return after.empty() ? Secret::Forgotten : Secret::Taken;
    };
    out.wifi_password = told(current.wifi_password, next.wifi_password);
    out.token = told(current.read_token, next.read_token);
    for (const Field& f : fields()) {
        if (value_of(f, current) != value_of(f, next)) out.changes.push_back({f.key, value_of(f, current), value_of(f, next)});
    }
    if (out.changes.empty() && out.wifi_password == Secret::Same && out.token == Secret::Same) out.why = Why::Unchanged;
    return out;
}

// Whether two sets of settings are the same in all a file may move: what was shown is applied only over the settings it was compared with.
inline bool same_settings(const Settings& a, const Settings& b) {
    return settings_text(a) == settings_text(b) && a.wifi_password == b.wifi_password && a.read_token == b.read_token;
}

}  // namespace nexuswave::card
