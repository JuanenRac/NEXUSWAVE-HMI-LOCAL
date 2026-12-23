// NEXUSWAVE-HMI-LOCAL - host tests of the orders, their two touches and the lists read from the server.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "../core/operator_action.hpp"
#include "../core/operator_api.hpp"
#include "../core/settings.hpp"
#include <cstdio>
#include <string>
#include <vector>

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

    // two touches, apart in time, on the same order
    PendingOrder pending;
    CHECK(!pending.touch("a", 1000));
    CHECK(!pending.touch("a", 1000 + PendingOrder::kMinGapMs - 1));   // a bounce
    CHECK(pending.armed("a", 1500) && !pending.armed("b", 1500));
    CHECK(pending.touch("a", 1000 + PendingOrder::kMinGapMs));
    CHECK(!pending.waiting(1500));
    CHECK(!pending.touch("a", 2000));
    CHECK(!pending.touch("a", 2000 + PendingOrder::kWindowMs + 1));   // too late: armed again, not confirmed
    CHECK(!pending.touch("b", 8000));                                 // another order
    CHECK(pending.touch("b", 8500));
    CHECK(!pending.touch("c", 9000));
    CHECK(!pending.armed("c", 8000));   // a clock that went backwards arms nothing
    pending.clear();
    CHECK(!pending.touch("c", 9500));

    // fifteen minutes without a touch end the session, unless the time is set to 0
    CHECK(Settings{}.operator_idle_minutes == 15);
    CHECK(!operator_idle_expired(15 * 60000 - 1, 15) && operator_idle_expired(15 * 60000, 15));
    CHECK(!operator_idle_expired(4000000000u, 0));
    CHECK(settings_from_json("{\"operator_idle_minutes\":0}").operator_idle_minutes == 0);
    CHECK(settings_from_json("{\"operator_idle_minutes\":30}").operator_idle_minutes == 30);
    CHECK(settings_from_json("{\"operator_idle_minutes\":241}").operator_idle_minutes == 15);
    CHECK(settings_from_json("{\"operator_idle_minutes\":-1}").operator_idle_minutes == 15);
    Settings idle;
    idle.operator_idle_minutes = 45;
    CHECK(settings_from_json(settings_to_json(idle)).operator_idle_minutes == 45);

    // an operator does everything but restart a node
    for (const OrderKind kind : {OrderKind::kAcknowledge, OrderKind::kIdentify, OrderKind::kStartRf, OrderKind::kStopRf}) {
        CHECK(role_may_send("operator", kind));
    }
    CHECK(!role_may_send("operator", OrderKind::kRestartNode));
    CHECK(role_may_send("admin", OrderKind::kRestartNode) && role_may_send("technician", OrderKind::kRestartNode));
    CHECK(!role_may_send("observer", OrderKind::kIdentify));

    // only the order that starts RF says `confirm`
    const Order start{OrderKind::kStartRf, "tx-1", ""};
    CHECK(order_path(start) == "/api/v1/nodes/tx-1/commands");
    CHECK(order_body(start) == "{\"name\":\"transmitter.start\",\"confirm\":true}");
    for (const OrderKind kind : {OrderKind::kIdentify, OrderKind::kRestartNode, OrderKind::kStopRf}) {
        CHECK(order_body({kind, "tx-1", ""}).find("confirm") == std::string::npos);
        CHECK(order_body({kind, "tx-1", ""}).find("transmitter.start") == std::string::npos);
    }
    const Order ack{OrderKind::kAcknowledge, "tx-1", "rtp_loss"};
    CHECK(order_path(ack) == "/api/v1/alarms/acknowledge");
    CHECK(order_body(ack) == "{\"node_id\":\"tx-1\",\"code\":\"rtp_loss\"}");
    CHECK(order_key(ack) != order_key({OrderKind::kAcknowledge, "tx-1", "other"}));
    CHECK(order_key(start) != order_key({OrderKind::kStopRf, "tx-1", ""}));
    // nothing can be added to the address
    for (const char* id : {"", "../x", "a/b", "A", "a?b", "-a", "a b"}) {
        CHECK(order_path({OrderKind::kStartRf, id, ""}).empty());
        CHECK(order_body({OrderKind::kStartRf, id, ""}).empty());
    }
    CHECK(order_path({OrderKind::kAcknowledge, "tx-1", ""}).empty());

    // the lists are cut before the bounded reader sees them
    std::vector<std::size_t> totals;
    CHECK(cut_lists("{\"a\":[1,[2,3],\"],\"],\"b\":[]}", 2, &totals) == "{\"a\":[1,[2,3]],\"b\":[]}");
    CHECK(totals.size() == 2 && totals[0] == 3 && totals[1] == 0);
    CHECK(cut_lists("{\"a\":[ {\"x\":\"\\\"}]\"} ]}", 1) == "{\"a\":[ {\"x\":\"\\\"}]\"} ]}");

    std::string history;
    for (int i = 0; i < 500; ++i) {
        if (i > 0) history += ',';
        history += "{\"node_id\":\"n\",\"code\":\"c\",\"severity\":\"info\",\"kind\":\"raised\",\"at_ms\":" + std::to_string(i) + "}";
    }
    const Alarms many = parse_alarms("{\"active\":[{\"node_id\":\"n\",\"code\":\"c\",\"severity\":\"critical\",\"acknowledged\":false,\"since_ms\":1,\"updated_ms\":1}],"
                                     "\"history\":[" + history + "]}");
    CHECK(many.ok && many.active.size() == 1 && many.active_total == 1);
    CHECK(many.history.size() == kMaxHistoryShown && many.history_total == 500);
    CHECK(parse_alarms("{\"active\":[],\"history\":[]}").ok);
    CHECK(!parse_alarms("{\"active\":[{\"node_id\":\"n\"}],\"history\":[]}").ok);
    CHECK(!parse_alarms("{\"active\":[],\"history\":[]").ok);

    const NodeList nodes = parse_nodes("{\"nodes\":[{\"node_id\":\"a\",\"last_seen_ms\":5,\"last_message\":\"state.heartbeat\",\"online\":true}]}");
    CHECK(nodes.ok && nodes.total == 1 && nodes.nodes[0].online);
    CHECK(!parse_nodes("{\"nodes\":[{\"node_id\":\"a\"}]}").ok && !parse_nodes("[]").ok);

    CHECK(parse_orders("{\"commands\":[{\"node_id\":\"a\",\"name\":\"identify\",\"status\":\"done\"}]}").list.size() == 1);
    CHECK(!parse_orders("{}").ok);

    CHECK(login_body("u", "p\"", "") == "{\"name\":\"u\",\"password\":\"p\\\"\"}");
    CHECK(login_body("u", "p", "123456").find("\"code\":\"123456\"") != std::string::npos);
    const Login login = parse_login("{\"token\":\"abc\",\"name\":\"u\",\"role\":\"operator\",\"totp\":false}");
    CHECK(login.ok && role_may_order(login.role) && !role_may_see_system(login.role));
    CHECK(!role_may_order("observer") && !role_may_order(""));
    CHECK(!parse_login("{\"token\":\"a b\",\"name\":\"u\",\"role\":\"admin\"}").ok);   // a token cannot split a header
    CHECK(parse_error("{\"error\":\"code_required\"}") == "code_required");

    const SystemFigures f = parse_system("{\"system\":{\"uptime_s\":10,\"load\":null,\"memory\":{\"total\":2,\"free\":1},\"disk\":null,\"temperature_c\":null},"
                                         "\"health\":{\"storage\":\"on\",\"mqtt\":\"off\",\"updates\":\"off\"}}");
    CHECK(f.ok && f.load < 0 && std::isnan(f.temperature_c) && f.broker == "off");
    CHECK(!parse_system("{}").ok);

    // orders start off, and only a real `true` switches them on
    CHECK(!Settings{}.operator_actions);
    CHECK(!settings_from_json("{\"operator_actions\":1}").operator_actions);
    CHECK(settings_from_json("{\"operator_actions\":true}").operator_actions);

    if (g_failed == 0) std::printf("operator: ok\n");
    return g_failed == 0 ? 0 : 1;
}
