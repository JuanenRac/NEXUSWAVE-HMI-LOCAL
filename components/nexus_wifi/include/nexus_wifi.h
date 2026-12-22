// NEXUSWAVE-HMI-LOCAL - Wi-Fi as a station through the ESP32-C6 of the board. The cable network keeps the default route while it has one.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// A fixed address, as texts "192.168.0.50". `gateway` and `dns` may be "" (the DNS is then the gateway).
typedef struct {
  const char* ip;
  const char* mask;
  const char* gateway;
  const char* dns;
} nexus_wifi_fixed_t;

// Starts the radio and joins the network, with DHCP when `fixed` is NULL; it keeps trying after a cut. An error leaves the rest of the screen working.
esp_err_t nexus_wifi_start(const char* ssid, const char* password, const nexus_wifi_fixed_t* fixed);
// The address, or "" while there is none.
void nexus_wifi_address(char* out, size_t size);

typedef struct {
  char ssid[33];
  int8_t rssi;       // dBm: the nearer to 0, the stronger
  uint8_t channel;
  uint8_t secure;    // 0: open, 1: it asks for a password
} nexus_wifi_network_t;

// Searches the networks around (the radio is started if it was not running) and blocks for a few seconds. Puts up to `max` in `out`, one per name, the strongest
// first. Returns how many, or a negative esp_err_t.
int nexus_wifi_scan(nexus_wifi_network_t* out, int max);

#ifdef __cplusplus
}
#endif
