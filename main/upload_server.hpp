// NEXUSWAVE-HMI-LOCAL - the small web page that takes a signed package while the reception is open (core/upload_window.hpp). It serves nothing else. NOT RUN ON A BOARD.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once

#include <functional>
#include <string>

namespace nexuswave::upload {

struct Hooks {
    std::function<bool(const std::string&)> accept;        // is this the code of the open window?
    std::function<int()> language;
    std::function<void(int)> progress;                     // percent while a package arrives
    std::function<void(const std::string&, const std::string&)> done;   // reason ("" when verified) and version
};

bool start(Hooks hooks);
void stop();

}  // namespace nexuswave::upload
