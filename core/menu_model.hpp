// NEXUSWAVE-HMI-LOCAL - the side menu: its entries and which of them the equipment has something to show for. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Nothing is taken away: an entry that is left out comes back with "show all", and while the screen does not know what is at work every entry is listed. The status
// page, the alarms (also those of something that is not listed) and the group of the screen itself are always there.
#pragma once

#include <array>

namespace nexuswave {

enum class Menu { kStatus, kAlarms, kAudio, kProcessor, kMpx, kRds, kTransmitter, kEquipment };
inline constexpr std::array<Menu, 8> kMenuOrder{Menu::kStatus, Menu::kAlarms, Menu::kAudio, Menu::kProcessor, Menu::kMpx, Menu::kRds, Menu::kTransmitter, Menu::kEquipment};

// What the server says is there. `known` is false until it has said so; the rest means nothing then.
struct Activity {
    bool known = false;
    bool input = false;   // a node reports the levels of its audio input
    bool mpx = false;     // a node reports its composite signal
    bool rds = false;     // a node has a station name, or a composite that carries RDS
    bool nodes = false;   // there is some node to give orders to
    bool processor = false;   // the server has an audio processor
};

inline bool listed(Menu entry, const Activity& activity, bool show_all) {
    if (show_all || !activity.known) return true;
    switch (entry) {
        case Menu::kAudio: return activity.input;
        case Menu::kProcessor: return activity.processor;
        case Menu::kMpx: return activity.mpx;
        case Menu::kRds: return activity.rds || activity.mpx;
        case Menu::kTransmitter: return activity.nodes;
        case Menu::kStatus:
        case Menu::kAlarms:
        case Menu::kEquipment: break;
    }
    return true;
}

// Whether "show all" would change anything, so that the button is only offered when it does something.
inline bool hides_something(const Activity& activity) {
    for (const Menu entry : kMenuOrder) {
        if (!listed(entry, activity, false)) return true;
    }
    return false;
}

}  // namespace nexuswave
