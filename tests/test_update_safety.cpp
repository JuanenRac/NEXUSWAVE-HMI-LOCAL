// NEXUSWAVE-HMI-LOCAL - host tests of the pace of an update written to the flash, its breadcrumb and the trial of a new image, against a simulated watchdog.
// evidence=simulator: nothing here has run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "../core/ota_pace.hpp"
#include "../core/update_confirm.hpp"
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

using namespace nexuswave;

namespace {

struct SimBoard : ota_pace::Hooks {
    std::uint32_t now = 0, last_feed = 0, longest_gap = 0, delays = 0;
    ota_pace::Crumb crumb{};
    void delay_ticks(std::uint32_t ticks) override {
        ++delays;
        now += ticks;
    }
    void feed() override {
        if (now - last_feed > longest_gap) longest_gap = now - last_feed;
        last_feed = now;
    }
    void keep(const ota_pace::Crumb& c) override { crumb = c; }
};

}  // namespace

int main() {
    CHECK(ota_pace::pause_ticks(0, 1000) == 1);
    CHECK(ota_pace::pause_ticks(20, 1000) == 20);
    CHECK(ota_pace::pause_ticks(15, 100) == 2);

    // a long image: the processor is given away after every block and the watchdog is never left waiting for more than a block and its pause
    SimBoard board;
    ota_pace::Pacer pacer(board, 20, 1000);
    pacer.begin();
    CHECK(ota_pace::describe(board.crumb) == "begin, 0 bytes, block 0");
    for (int i = 0; i < 320; ++i) {
        pacer.writing();
        board.now += 40;   // the erase and the write of one block
        pacer.written(4096);
    }
    CHECK(board.delays == 320);
    CHECK(board.longest_gap <= 60);
    CHECK(ota_pace::describe(board.crumb) == "pause, 1310720 bytes, block 320");
    // cut by a restart in the middle of a block: the crumb says where
    pacer.writing();
    CHECK(ota_pace::describe(board.crumb) == "write, 1310720 bytes, block 320");
    pacer.verifying();
    CHECK(ota_pace::describe(board.crumb) == "verify, 1310720 bytes, block 320");
    // an install that ends by itself leaves nothing to tell
    pacer.ended();
    CHECK(!ota_pace::valid(board.crumb));
    CHECK(ota_pace::describe(board.crumb).empty());
    // damaged kept memory holds no crumb
    ota_pace::Crumb damaged = ota_pace::make_crumb(ota_pace::Step::kWrite, 4096, 1);
    damaged.bytes += 1;
    CHECK(ota_pace::describe(damaged).empty());

    using update_confirm::Verdict;
    const auto verdict = [](bool pending, bool needs, bool has, std::uint32_t up) { return update_confirm::judge({pending, needs, has, up}, 300); };
    CHECK(verdict(false, true, false, 1000) == Verdict::kNothing);
    CHECK(verdict(true, false, false, 59) == Verdict::kWait);
    CHECK(verdict(true, false, false, 60) == Verdict::kKeep);   // no network set up: there is no address to wait for
    CHECK(verdict(true, true, true, 60) == Verdict::kKeep);
    CHECK(verdict(true, true, false, 299) == Verdict::kWait);
    CHECK(verdict(true, true, false, 300) == Verdict::kGoBack);
    CHECK(verdict(true, true, true, 301) == Verdict::kKeep);

    std::printf(g_failed == 0 ? "PASS\n" : "FAIL\n");
    return g_failed == 0 ? 0 : 1;
}
