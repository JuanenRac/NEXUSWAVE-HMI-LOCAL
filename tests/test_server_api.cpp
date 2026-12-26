// NEXUSWAVE-HMI-LOCAL - host tests of what the screen reads of the server.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "../core/server_api.hpp"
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
    Settings s;
    // as shipped the data travel over the USB cable: no address and no token of the screen
    CHECK(s.use_usb && server_url(s, "/api/v1/chain") == "usb:///api/v1/chain" && authorization(s).empty());
    s.read_token = "abcdefghijklmnopqrstuvwxyz";
    CHECK(authorization(s).empty());
    s.read_token.clear();
    s.use_usb = false;
    CHECK(server_url(s, "/api/v1/chain").empty() && authorization(s).empty());
    // a stored record from before the choice keeps the network when it names a server
    CHECK(!settings_from_json("{\"server_host\":\"192.0.2.10\"}").use_usb);
    CHECK(settings_from_json("{}").use_usb);
    CHECK(!settings_from_json(settings_to_json(s)).use_usb);
    s.server_host = "192.0.2.10";
    CHECK(server_url(s, "/api/v1/chain") == "http://192.0.2.10:18190/api/v1/chain");
    s.server_host = "evil.example/path";
    CHECK(server_url(s, "/x").empty());
    s.read_token = "abcdefghijklmnopqrstuvwxyz";
    CHECK(authorization(s) == "Bearer abcdefghijklmnopqrstuvwxyz");

    const std::string node =
        "{\"node_id\":\"ip-mpx\",\"level_dbfs\":-9.5,\"clock_drift_ppm\":-2,\"rtp\":{\"received\":10,\"lost\":1,\"reordered\":0},"
        "\"peak_limiter\":{\"enabled\":true,\"active\":false},\"rds\":{\"pi\":\"C201\",\"ps\":\"NEXUS\"},\"updated_ms\":5}";
    const Chain one = parse_chain("{\"simulated\":true,\"nodes\":[" + node + "]}");
    CHECK(one.ok && one.simulated && one.nodes.size() == 1 && one.total == 1);
    CHECK(one.nodes[0].id == "ip-mpx" && one.nodes[0].lost == 1 && one.nodes[0].limiter_enabled && one.nodes[0].rds_ps == "NEXUS");
    CHECK(parse_chain("{\"simulated\":false,\"nodes\":[]}").ok);
    CHECK(!parse_chain("{\"nodes\":[]}").ok && !parse_chain("<html>").ok && !parse_chain("{\"simulated\":false,\"nodes\":[{}]}").ok);
    CHECK(!parse_chain("{\"simulated\":false,\"nodes\":[7]}").ok);

    std::string many = "{\"simulated\":false,\"nodes\":[" + node;
    for (int i = 0; i < 9; ++i) many += "," + node;
    const Chain ten = parse_chain(many + "]}");
    CHECK(ten.ok && ten.nodes.size() == kMaxShownNodes && ten.total == 10);

    Chain before = one;
    Node now = one.nodes[0];
    CHECK(node_health(now, before) == Health::kOk);
    now.lost = 2;
    CHECK(node_health(now, before) == Health::kDegraded && node_health(now, Chain{}) == Health::kOk);

    CHECK(parse_server_version("{\"name\":\"nexuswave-server\",\"version\":\"0.0.2\"}") == "0.0.2");
    CHECK(parse_server_version("[]").empty());
    return g_failed == 0 ? 0 : 1;
}
