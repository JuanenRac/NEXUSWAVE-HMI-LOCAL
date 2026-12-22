// NEXUSWAVE-HMI-LOCAL - whether an image may be installed: the signature file, the key of the releases and the checks. Pure: tested on a computer.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Beside each image a `<image>.sig.json` says schema, component, version, sha256 and signature, the same shape the update packages of NEXUSWAVE-SERVER use
// (tools/sign_firmware.mjs writes it). The signature is Ed25519 over "nexuswave-pkg/1|<component>|<version>|<sha256>", and the component names the screen AND its board,
// so an image signed for another program or board is refused even though the key is the right one. The hash, the version and the program inside the image are checked
// against what arrived, never taken on trust. Without a signature nothing is installed, and no setting changes that.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "ed25519_verify.hpp"
#include "json.hpp"
#include "semver.hpp"

namespace nexuswave {

// The public key of the releases (the private one stays on the computer of the maintainer, outside every repository).
constexpr const char* kUpdatePublicKey = "a777a12723994e0d2f83a29465e18007fc63d88770dbc5220d1c3d52654f7da6";
constexpr const char* kImageProject = "nexuswave_hmi";      // project() of CMakeLists.txt, written inside every image
constexpr std::size_t kMinImageBytes = 100u * 1024u;
constexpr std::size_t kMaxSignatureBytes = 1024;

// The name of the build for a board: the images of two boards are not interchangeable.
inline std::string component_of(bool chip_revision3, bool old_panel) {
    return std::string("hmi-local-jc1060-") + (chip_revision3 ? "rev3" : "rev1") + (old_panel ? "-oldpanel" : "-newpanel");
}

inline bool parse_hex(std::string_view text, std::uint8_t* out, std::size_t bytes) {
    if (text.size() != bytes * 2) return false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        int digit = 0;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else return false;
        out[i / 2] = static_cast<std::uint8_t>((i % 2) == 0 ? digit << 4 : out[i / 2] | digit);
    }
    return true;
}

struct Signature {
    bool ok = false;
    std::string component, version, sha256, signature;
};

inline Signature parse_signature_file(std::string_view text) {
    Signature s;
    json::Value root;
    if (text.size() > kMaxSignatureBytes || !json::parse(text, root) || !root.is_object()) return s;
    if (root.string_or("schema", "") != "nexuswave-update/1") return s;
    s.component = root.string_or("component", "");
    s.version = root.string_or("version", "");
    s.sha256 = root.string_or("sha256", "");
    s.signature = root.string_or("signature", "");
    std::uint8_t bytes[64];
    s.ok = !s.component.empty() && semver::parse(s.version).ok && parse_hex(s.sha256, bytes, 32) && parse_hex(s.signature, bytes, 64);
    return s;
}

inline std::string signed_message(const Signature& s) { return "nexuswave-pkg/1|" + s.component + "|" + s.version + "|" + s.sha256; }

// "" when the signature file is for this build, is newer than what runs and carries the signature of `public_key`. Asked BEFORE anything is written.
inline std::string signature_refusal(const Signature& s, std::string_view component, std::string_view running_version, std::string_view public_key = kUpdatePublicKey) {
    if (!s.ok) return "bad_signature_file";
    if (s.component != component) return "other_board";
    if (!semver::is_newer(s.version, running_version)) return "not_newer";
    std::uint8_t key[32], signature[64];
    if (!parse_hex(public_key, key, 32) || !parse_hex(s.signature, signature, 64)) return "bad_signature";
    const std::string message = signed_message(s);
    if (!ed25519::verify(signature, reinterpret_cast<const std::uint8_t*>(message.data()), message.size(), key)) return "bad_signature";
    return "";
}

// Asked AFTER the image is written, with what really arrived: its hash and what it says of itself.
inline std::string image_refusal(const Signature& s, std::string_view arrived_sha256, std::string_view image_project, std::string_view image_version) {
    if (arrived_sha256 != s.sha256) return "hash_differs";
    if (image_project != kImageProject) return "other_program";
    if (image_version != s.version) return "version_differs";
    return "";
}

}  // namespace nexuswave
