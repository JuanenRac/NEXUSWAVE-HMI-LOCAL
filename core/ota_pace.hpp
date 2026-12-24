// NEXUSWAVE-HMI-LOCAL - the pace of an image written to the flash (a pause and a watchdog feed after every block) and a breadcrumb of the last step and byte that survives
// a restart. The way the screens of A.R.M.O.R. of the same author write an update. Pure: the pause, the feed and the breadcrumb are hooks, tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace nexuswave::ota_pace {

// The pause as RTOS ticks: rounded up, and never less than one tick, so that a pause of 0 still hands the processor over.
inline std::uint32_t pause_ticks(std::uint32_t pause_ms, std::uint32_t tick_hz) {
    const std::uint64_t ticks = (static_cast<std::uint64_t>(pause_ms) * tick_hz + 999u) / 1000u;
    return ticks < 1 ? 1u : static_cast<std::uint32_t>(ticks);
}

enum class Step : std::uint8_t { kNone = 0, kBegin = 1, kWrite = 2, kPause = 3, kVerify = 4 };

constexpr std::uint32_t kCrumbMagic = 0x4E570AC5u;

// Plain data: it lives in memory that a restart without power loss does not erase.
struct Crumb {
    std::uint32_t magic;
    std::uint32_t step;     // a Step
    std::uint32_t bytes;    // bytes of the image when the step began
    std::uint32_t blocks;   // blocks written
    std::uint32_t check;
};

inline std::uint32_t crumb_check(const Crumb& c) { return (c.magic ^ (c.step * 2654435761u) ^ (c.bytes * 40503u) ^ (c.blocks * 7919u)) + 0x5Au; }

inline Crumb make_crumb(Step step, std::uint32_t bytes, std::uint32_t blocks) {
    Crumb c{kCrumbMagic, static_cast<std::uint32_t>(step), bytes, blocks, 0};
    c.check = crumb_check(c);
    return c;
}

// Memory that was never written, was cleared or is damaged does not hold a crumb.
inline bool valid(const Crumb& c) { return c.magic == kCrumbMagic && c.step >= 1 && c.step <= 4 && c.check == crumb_check(c); }

inline const char* step_name(std::uint32_t step) {
    switch (static_cast<Step>(step)) {
        case Step::kBegin: return "begin";
        case Step::kWrite: return "write";
        case Step::kPause: return "pause";
        case Step::kVerify: return "verify";
        default: return "none";
    }
}

// Short plain ASCII for the log and the Updates page: "write, 1310720 bytes, block 320". "" without a crumb.
inline std::string describe(const Crumb& c) {
    if (!valid(c)) return "";
    return std::string(step_name(c.step)) + ", " + std::to_string(c.bytes) + " bytes, block " + std::to_string(c.blocks);
}

// What the pace needs from the board.
struct Hooks {
    virtual ~Hooks() = default;
    virtual void delay_ticks(std::uint32_t ticks) = 0;   // gives the processor to the other tasks
    virtual void feed() = 0;                             // tells the watchdog of this task that it lives
    virtual void keep(const Crumb& crumb) = 0;           // writes the breadcrumb
};

// One install. `begin`, then `writing` and `written` around every block, `verifying`, and `ended` on every way out, good or refused: only a restart leaves a crumb.
class Pacer {
public:
    Pacer(Hooks& hooks, std::uint32_t pause_ms, std::uint32_t tick_hz) : hooks_(hooks), ticks_(pause_ticks(pause_ms, tick_hz)) {}

    void begin() {
        total_ = 0;
        blocks_ = 0;
        keep(Step::kBegin);
    }
    void writing() { keep(Step::kWrite); }
    void written(std::size_t size) {
        total_ += static_cast<std::uint32_t>(size);
        ++blocks_;
        keep(Step::kPause);
        hooks_.feed();
        hooks_.delay_ticks(ticks_);
        hooks_.feed();
    }
    void verifying() { keep(Step::kVerify); }
    void ended() { hooks_.keep(Crumb{}); }

private:
    void keep(Step step) { hooks_.keep(make_crumb(step, total_, blocks_)); }

    Hooks& hooks_;
    std::uint32_t ticks_;
    std::uint32_t total_ = 0;
    std::uint32_t blocks_ = 0;
};

}  // namespace nexuswave::ota_pace
