// NEXUSWAVE-HMI-LOCAL - writing a new image into the other slot, from a GitHub release or from a package sent to the screen. NOT RUN ON A BOARD.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "update_trust.hpp"

namespace nexuswave::ota {

std::string board();   // the component this build is, "hmi-local-jc1060-rev3-newpanel"

// The newest release: "" with `tag` set when it is newer than what runs, "" with an empty tag when there is nothing newer, otherwise why it could not be read.
std::string check(std::string& tag);

// Downloads, verifies and writes the image of that release; it starts at the next restart. "" on success. `percent` is told how far the download is.
std::string install_release(const std::string& tag, const std::function<void(int)>& percent);

// A package sent to the screen: the signature is checked first, the image is written while it arrives and checked whole. Nothing starts until `activate`.
class Package {
public:
    Package();
    ~Package();
    std::string begin(const std::string& signature_file, std::size_t length);
    std::string write(const char* data, std::size_t size);
    std::string finish();                      // "" when the image in the slot passed every check
    std::string version() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

std::string activate();   // the verified image of the last package starts at the next restart

// An image installed over the network starts on trial (core/update_confirm.hpp): this keeps it, or goes back to the previous one when no address came in time. A restart
// before it is kept goes back too. True once there is nothing left to decide.
bool judge_running_image(bool needs_address, bool has_address, std::uint32_t up_s);

// What an install that a restart cut had reached, "" otherwise. Read once at the start.
std::string take_trail();

}  // namespace nexuswave::ota
