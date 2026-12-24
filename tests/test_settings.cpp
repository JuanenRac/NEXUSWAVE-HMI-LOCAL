// NEXUSWAVE-HMI-LOCAL - host tests of the stored settings, the themes and the texts.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "../core/screen_text.hpp"
#include "../core/settings.hpp"
#include "../core/themes.hpp"
#include <cstdio>
#include <string>

static int g_failed = 0;
#define CHECK(x) \
    do { \
        if (!(x)) { \
            std::printf("line %d: %s\n", __LINE__, #x); \
            ++g_failed; \
        } \
    } while (0)

int main() {
    using namespace nexuswave;
    // a new screen starts dark
    CHECK(Settings{}.theme == kDefaultTheme && theme_of(Settings{}.theme).background < 0x202020);
    // nothing that changes the program is on by default, nor after a damaged record
    CHECK(!Settings{}.update_github && !Settings{}.update_package);
    CHECK(!settings_from_json("").update_github);
    CHECK(!settings_from_json("{\"update_github\":1,\"update_package\":\"true\"}").update_github);
    CHECK(!settings_from_json("{\"update_package\":\"true\"}").update_package);

    Settings s;
    s.language = 5;
    s.theme = 3;
    s.brightness = 42;
    s.wifi_ssid = "studio \"1\"";
    s.wifi_password = "password1";
    s.wifi_address = {true, "192.0.2.5", "255.255.255.0", "192.0.2.1", ""};
    s.server_host = "nexuswave.local";
    s.server_port = 8080;
    s.read_token = "abcdefghijklmnopqrstuvwxyz";
    s.update_github = true;
    const Settings back = settings_from_json(settings_to_json(s));
    CHECK(back.language == 5 && back.theme == 3 && back.brightness == 42);
    CHECK(back.wifi_ssid == s.wifi_ssid && back.wifi_password == "password1");
    CHECK(back.wifi_address.fixed && back.wifi_address.ip == "192.0.2.5" && !back.cable_address.fixed);
    CHECK(back.server_host == "nexuswave.local" && back.server_port == 8080 && back.read_token == s.read_token);
    CHECK(back.update_github && !back.update_package);

    // out of limits: each value falls back to its default
    const Settings bad = settings_from_json(
        "{\"language\":8,\"theme\":-1,\"brightness\":0,\"server_host\":\"a/b\",\"server_port\":70000,\"read_token\":\"short\","
        "\"wifi_ssid\":\"x\",\"wifi_password\":\"123\",\"cable_address\":{\"fixed\":true,\"ip\":\"300.1.1.1\",\"mask\":\"255.0.0.0\"}}");
    CHECK(bad.language == 0 && bad.theme == kDefaultTheme && bad.brightness == 80);
    CHECK(bad.server_host.empty() && bad.server_port == kDefaultServerPort && bad.read_token.empty());
    CHECK(bad.wifi_ssid.empty() && !bad.cable_address.fixed);

    CHECK(valid_ipv4("0.0.0.0") && valid_ipv4("255.255.255.255"));
    CHECK(!valid_ipv4("1.2.3") && !valid_ipv4("1.2.3.4.5") && !valid_ipv4("1..2.3") && !valid_ipv4("1.2.3.4 ") && !valid_ipv4(""));
    CHECK(!valid_host("user@host") && !valid_host("host:80") && !valid_host("a b") && !valid_host("-x") && !valid_host(""));

    CHECK(std::string(theme_of(0).name) == "NEXUSWAVE" && theme_of(99).accent == kThemes[kDefaultTheme].accent);
    for (std::size_t key = 0; key < static_cast<std::size_t>(T::kCount); ++key) {
        for (int language = 0; language < kLanguageCount; ++language) CHECK(tr(static_cast<T>(key), language)[0] != '\0');
    }
    CHECK(std::string(tr(T::kSend, 1)) == "Enviar" && std::string(tr(T::kSettings, -1)) == "Settings");
    return g_failed == 0 ? 0 : 1;
}
