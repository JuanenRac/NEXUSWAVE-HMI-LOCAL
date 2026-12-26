// NEXUSWAVE-HMI-LOCAL - tests of core/usb_link.hpp: frames, pieces, time limits and a lost cable.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "usb_link.hpp"

using namespace nexuswave;

static int failures = 0;
#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                   \
        }                                                                 \
    } while (false)

namespace {

struct Cable {
    std::mutex lock;
    std::vector<std::string> sent;
    std::size_t count() {
        const std::lock_guard<std::mutex> hold(lock);
        return sent.size();
    }
    json::Value at(std::size_t i) {
        const std::lock_guard<std::mutex> hold(lock);
        json::Value root;
        const std::string line = sent.at(i).substr(0, sent.at(i).size() - 1);
        CHECK(line.size() <= usb::kMaxLine);
        CHECK(json::parse(usb::document_of(line), root));
        return root;
    }
};

void say(usb::Link& link, const std::string& document, std::uint64_t now) {
    const std::string line = usb::line_of(document);
    link.feed(line.data(), line.size(), now);
}

void frames() {
    CHECK(usb::crc32("123456789") == 0xCBF43926u);
    const std::string line = usb::line_of("{\"t\":\"ping\"}");
    CHECK(usb::document_of(line.substr(0, line.size() - 1)) == "{\"t\":\"ping\"}");
    std::string damaged = line.substr(0, line.size() - 1);
    damaged.back() = ']';
    CHECK(usb::document_of(damaged).empty());
    CHECK(usb::document_of("I (123) boot: noise").empty());
    const std::string text = "ab\xC3\xB1" "cd";
    CHECK(usb::piece_end(text, 0, 3) == 2);   // the letter of two bytes is not cut
    CHECK(usb::piece_end(text, 2, 100) == text.size());
}

void hello_and_lost() {
    Cable cable;
    usb::Link link([&](const std::string& line) {
        const std::lock_guard<std::mutex> hold(cable.lock);
        cable.sent.push_back(line);
        return true;
    });
    CHECK(link.request("GET", "/api/v1/info", "", nullptr, 100, 10, 10).status == 0);   // not up: nothing is sent
    CHECK(cable.count() == 0);
    link.tick(10);
    link.tick(500);
    CHECK(cable.count() == 1 && cable.at(0).string_or("t", "") == "hello");
    link.tick(1100);
    CHECK(cable.count() == 2);
    say(link, "{\"t\":\"ready\",\"v\":2}", 1200);
    CHECK(!link.up(1200));
    say(link, "{\"t\":\"ready\",\"v\":1}", 1200);
    CHECK(link.up(1200));
    link.tick(3200);
    CHECK(cable.at(cable.count() - 1).string_or("t", "") == "ping");
    say(link, "{\"t\":\"pong\"}", 3300);
    CHECK(link.up(3300 + usb::kLostAfterMs));
    CHECK(!link.up(3301 + usb::kLostAfterMs));
    link.tick(3301 + usb::kLostAfterMs);
    CHECK(cable.at(cable.count() - 1).string_or("t", "") == "hello");
}

void request_and_answer() {
    Cable cable;
    usb::Link link([&](const std::string& line) {
        const std::lock_guard<std::mutex> hold(cable.lock);
        cable.sent.push_back(line);
        return true;
    });
    say(link, "{\"t\":\"ready\",\"v\":1}", 1000);
    const std::string body(1500, '"');
    usb::Reply reply;
    std::thread asking([&] { reply = link.request("PUT", "/api/v1/x", "Bearer s", &body, 8, 1000, 3000); });
    while (cable.count() < 3) std::this_thread::yield();
    const json::Value first = cable.at(0);
    CHECK(first.string_or("m", "") == "PUT" && first.string_or("p", "") == "/api/v1/x" && first.string_or("a", "") == "Bearer s" && first.bool_or("more", false));
    CHECK(first.string_or("b", "") + cable.at(1).string_or("b", "") + cable.at(2).string_or("b", "") == body);
    CHECK(!cable.at(2).bool_or("more", true));
    say(link, "{\"t\":\"res\",\"id\":99,\"s\":200,\"b\":\"other\"}", 1001);
    say(link, "{\"t\":\"res\",\"id\":1,\"s\":200,\"d\":5000,\"more\":true,\"b\":\"12345\"}", 1001);
    say(link, "{\"t\":\"res\",\"id\":1,\"s\":200,\"more\":false,\"b\":\"67890\"}", 1002);
    asking.join();
    CHECK(reply.status == 200 && reply.body == "12345678" && reply.cut && reply.date_ms == 5000);
    // no answer in time
    CHECK(link.request("GET", "/api/v1/info", "", nullptr, 100, 1002, 20).status == 0);
}

void cable_pulled_while_waiting() {
    Cable cable;
    usb::Link link([&](const std::string& line) {
        const std::lock_guard<std::mutex> hold(cable.lock);
        cable.sent.push_back(line);
        return true;
    });
    say(link, "{\"t\":\"ready\",\"v\":1}", 1000);
    usb::Reply reply;
    reply.status = 1;
    std::thread asking([&] { reply = link.request("GET", "/api/v1/chain", "", nullptr, 100, 1000, 60000); });
    while (cable.count() < 1) std::this_thread::yield();
    link.tick(1000 + usb::kLostAfterMs + 1);
    asking.join();
    CHECK(reply.status == 0);
}

}  // namespace

void sound() {
    CHECK(usb::from_base64("AQID") == std::string("\x01\x02\x03", 3));
    CHECK(usb::from_base64("AQI=") == std::string("\x01\x02", 2));
    CHECK(usb::from_base64("A?==").empty() && usb::from_base64("abc").empty());
    Cable cable;
    usb::Link link([&cable](const std::string& line) {
        const std::lock_guard<std::mutex> hold(cable.lock);
        cable.sent.push_back(line);
        return true;
    });
    say(link, "{\"t\":\"ready\",\"v\":1}", 1);
    CHECK(!link.offers_sound());
    say(link, "{\"t\":\"ready\",\"v\":1,\"audio\":1}", 2);
    CHECK(link.offers_sound());
    CHECK(link.listen("coder", "Bearer t"));
    const json::Value asked = cable.at(cable.count() - 1);
    CHECK(asked.string_or("t", "") == "listen" && asked.string_or("point", "") == "coder");
    const std::string id = std::to_string(asked.integer_or("id", 0, 0, 1000));
    say(link, "{\"t\":\"audio\",\"id\":999,\"d\":\"AQID\"}", 3);
    CHECK(link.take_sound().empty());   // of another request
    say(link, "{\"t\":\"audio\",\"id\":" + id + ",\"d\":\"AQIDBA==\"}", 3);
    CHECK(link.take_sound().size() == 4);
    CHECK(link.sound_end().empty());
    say(link, "{\"t\":\"audio_end\",\"id\":" + id + ",\"reason\":\"listen_off\"}", 4);
    CHECK(link.sound_end() == "listen_off");
    CHECK(link.listen("stream", "Bearer t"));
    link.tick(4 + usb::kLostAfterMs + 1);
    CHECK(link.sound_end() == "link_lost");
}

int main() {
    sound();
    frames();
    hello_and_lost();
    request_and_answer();
    cable_pulled_while_waiting();
    std::printf(failures == 0 ? "usb_link: all pass\n" : "usb_link: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
