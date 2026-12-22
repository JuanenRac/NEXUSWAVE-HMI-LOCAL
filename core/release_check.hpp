// NEXUSWAVE-HMI-LOCAL - the latest release on GitHub: its tag, the addresses of the files of THIS board and the redirects a download may follow. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Nothing is trusted from the answer but the tag (plain digits and dots); every address is built here, never taken from the answer.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "semver.hpp"

namespace nexuswave::release {

inline constexpr const char* kLatestUrl = "https://api.github.com/repos/JuanenRac/NEXUSWAVE-HMI-LOCAL/releases/latest";
inline constexpr const char* kDownloadBase = "https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL/releases/download/";
constexpr std::size_t kMaxTag = 24;
constexpr int kMaxRedirects = 3;

// The value of "tag_name" of the answer of GitHub, or "" when it is missing or is not a plain version (digits and dots, an optional leading "v").
inline std::string tag_of(std::string_view json) {
    const std::string_view key = "\"tag_name\"";
    const std::size_t at = json.find(key);
    if (at == std::string_view::npos) return "";
    std::size_t i = at + key.size();
    while (i < json.size() && (json[i] == ' ' || json[i] == ':')) ++i;
    if (i >= json.size() || json[i] != '"') return "";
    ++i;
    std::string tag;
    while (i < json.size() && json[i] != '"') {
        const char c = json[i++];
        if (!((c >= '0' && c <= '9') || c == '.' || (c == 'v' && tag.empty()))) return "";
        if (tag.size() >= kMaxTag) return "";
        tag += c;
    }
    if (i >= json.size() || !semver::parse(tag).ok) return "";
    return tag;
}

// The image of a release for this build: nexuswave-hmi-local-X.Y.Z-<board>.bin, with its .sig.json beside it.
inline std::string image_name(std::string_view tag, std::string_view component) {
    std::string version(tag);
    if (!version.empty() && version[0] == 'v') version.erase(0, 1);
    const std::string_view prefix = "hmi-local-";
    const std::string_view board = component.substr(0, prefix.size()) == prefix ? component.substr(prefix.size()) : component;
    return "nexuswave-hmi-local-" + version + "-" + std::string(board) + ".bin";
}

inline std::string image_url(std::string_view tag, std::string_view component) {
    return std::string(kDownloadBase) + std::string(tag) + "/" + image_name(tag, component);
}

inline std::string_view host_of(std::string_view url) {
    const std::string_view scheme = "https://";
    if (url.substr(0, scheme.size()) != scheme) return {};
    url.remove_prefix(scheme.size());
    return url.substr(0, url.find_first_of("/?#"));
}

// A download follows only https to GitHub's own hosts.
inline bool redirect_allowed(std::string_view url) {
    const std::string_view host = host_of(url);
    const std::string_view suffix = ".githubusercontent.com";
    if (host.find_first_of("@:") != std::string_view::npos) return false;
    if (host == "github.com") return true;
    return host.size() > suffix.size() && host.substr(host.size() - suffix.size()) == suffix;
}

inline bool is_redirect(int status) { return status == 301 || status == 302 || status == 303 || status == 307 || status == 308; }

}  // namespace nexuswave::release
