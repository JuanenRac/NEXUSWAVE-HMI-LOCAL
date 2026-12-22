// NEXUSWAVE-HMI-LOCAL - host tests of what may be installed, the release addresses and the reception window.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The signature below was made with tools/sign_firmware.mjs and a key generated for this test and thrown away.
#include "../core/release_check.hpp"
#include "../core/update_trust.hpp"
#include "../core/upload_window.hpp"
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
    const char* key = "dc3867a7d2abee5b1cbb5bf09ce1b102960f7d9236795b299756cbcf2609ba06";
    const std::string sha = "9355a1ac5ebe1e8b0a98c888ef592b4aa2289c7fe92bc7a4a930b23c9346a83a";
    const std::string board = "hmi-local-jc1060-rev3-newpanel";
    const std::string file = "{\n  \"schema\": \"nexuswave-update/1\",\n  \"component\": \"" + board + "\",\n  \"version\": \"0.0.9\",\n  \"sha256\": \"" + sha +
                             "\",\n  \"signature\": "
                             "\"09a43b07152683d29d5e2c7b78a52fa83745b380055136331974b6bd160acfb09d5984690f84e10d5df6f0e218c02d0532343db362e174af1a5592a794c1dd03\"\n}\n";
    const Signature s = parse_signature_file(file);
    CHECK(s.ok);
    CHECK(component_of(true, false) == board);
    CHECK(signature_refusal(s, board, "0.0.2", key).empty());
    CHECK(signature_refusal(s, board, "0.0.9", key) == "not_newer");
    CHECK(signature_refusal(s, component_of(false, false), "0.0.2", key) == "other_board");
    // the key of the releases did not sign it
    CHECK(signature_refusal(s, board, "0.0.2") == "bad_signature");
    Signature changed = s;
    changed.version = "0.1.0";
    CHECK(signature_refusal(changed, board, "0.0.2", key) == "bad_signature");
    CHECK(!parse_signature_file("").ok && !parse_signature_file("{}").ok && !parse_signature_file(file + "x").ok);
    CHECK(signature_refusal(Signature{}, board, "0.0.2", key) == "bad_signature_file");
    std::uint8_t bytes[32];
    CHECK(parse_hex(kUpdatePublicKey, bytes, 32));

    CHECK(image_refusal(s, sha, "nexuswave_hmi", "0.0.9").empty());
    CHECK(image_refusal(s, std::string(64, '0'), "nexuswave_hmi", "0.0.9") == "hash_differs");
    CHECK(image_refusal(s, sha, "armor_solar_hmi", "0.0.9") == "other_program");
    CHECK(image_refusal(s, sha, "nexuswave_hmi", "0.0.8") == "version_differs");

    CHECK(release::tag_of("{\"tag_name\": \"v0.0.3\"}") == "v0.0.3");
    CHECK(release::tag_of("{\"tag_name\": \"0.0.3/../x\"}").empty() && release::tag_of("{}").empty());
    CHECK(release::image_url("v0.0.3", board) ==
          "https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL/releases/download/v0.0.3/nexuswave-hmi-local-0.0.3-jc1060-rev3-newpanel.bin");
    CHECK(release::redirect_allowed("https://release-assets.githubusercontent.com/x") && release::redirect_allowed("https://github.com/x"));
    CHECK(!release::redirect_allowed("http://github.com/x") && !release::redirect_allowed("https://githubusercontent.com.evil.example/x"));
    CHECK(!release::redirect_allowed("https://a@github.com/x") && !release::redirect_allowed("https://evilgithubusercontent.com/x"));

    UploadWindow window;
    CHECK(!window.is_open(0) && !window.accept("", 0));
    window.open(23456, 1000);
    CHECK(window.code() == "123456" && window.is_open(1000) && window.seconds_left(1000) == 300);
    CHECK(window.accept("123456", 2000) && !window.accept("12345", 2000) && !window.accept("1234567", 2000));
    CHECK(!window.is_open(1000 + kUploadWindowMs));
    window.open(23456, 0);
    for (int i = 0; i < kUploadMaxFailures; ++i) CHECK(!window.accept("000000", 1));
    CHECK(!window.accept("123456", 2) && !window.is_open(2));
    return g_failed == 0 ? 0 : 1;
}
