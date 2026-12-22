// NEXUSWAVE-HMI-LOCAL - Wi-Fi as a station through the ESP32-C6 (see include/nexus_wifi.h). The join, retry and search code of the screens of A.R.M.O.R. of the same author.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "nexus_wifi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_timer.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"

static const char* TAG = "nexus-wifi";
static volatile uint32_t s_failures = 0;       // cuts in a row since the radio last held an address
static esp_timer_handle_t s_retry_timer = NULL;
static char s_address[20];
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_radio_ready = false;   // the driver and its handlers exist
static bool s_started = false;       // esp_wifi_start was called
static volatile bool s_join = false; // a network was asked for: keep trying to join it
static volatile bool s_scanning = false;
static esp_netif_t* s_station = NULL;
static char s_fixed_address[20];   // "" with DHCP

// At once at the first cut, then 1, 2, 4 and 8 seconds and at most 15.
static uint32_t retry_delay_ms(uint32_t failures) {
  if (failures <= 1) return 250;
  uint32_t shift = failures - 2;
  if (shift > 4) shift = 4;
  const uint32_t delay = 1000u << shift;
  return delay > 15000u ? 15000u : delay;
}

static void set_address(const char* text) {
  portENTER_CRITICAL(&s_lock);
  strlcpy(s_address, text, sizeof s_address);
  portEXIT_CRITICAL(&s_lock);
}

// The next try to join, after the wait above (the timer task runs it, so that the event task never waits).
static void retry_join(void* arg) {
  (void)arg;
  if (s_join && !s_scanning) esp_wifi_connect();
}

static void on_event(void* arg, esp_event_base_t base, int32_t id, void* data) {
  (void)arg;
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
    esp_wifi_set_ps(WIFI_PS_NONE);   // a screen on the wall with mains power: a steady link
    if (s_join) esp_wifi_connect();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) {
    if (s_fixed_address[0] != '\0') {   // a fixed address needs no lease to be there
      set_address(s_fixed_address);
      s_failures = 0;
    }
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    set_address("");
    if (s_join && !s_scanning) {   // while the networks are searched the radio is left alone
      s_failures = s_failures + 1;
      const uint32_t wait = retry_delay_ms(s_failures);
      ESP_LOGW(TAG, "network cut: joining again in %u ms", (unsigned)wait);
      bool waiting = false;
      if (s_retry_timer != NULL) {
        esp_timer_stop(s_retry_timer);
        waiting = esp_timer_start_once(s_retry_timer, (uint64_t)wait * 1000u) == ESP_OK;
      }
      if (!waiting) esp_wifi_connect();
    }
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const ip_event_got_ip_t* event = (const ip_event_got_ip_t*)data;
    char text[20];
    snprintf(text, sizeof text, IPSTR, IP2STR(&event->ip_info.ip));
    set_address(text);
    s_failures = 0;
    ESP_LOGI(TAG, "address %s", text);
  }
}

// The driver, once: it is the same for joining a network and for searching them.
static esp_err_t radio_ready(void) {
  if (s_radio_ready) return ESP_OK;
  esp_err_t error = esp_netif_init();
  if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) return error;
  error = esp_event_loop_create_default();
  if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) return error;
  // below the priority of the cable network, so that the cable keeps the default route while it has an address
  esp_netif_inherent_config_t base = ESP_NETIF_INHERENT_DEFAULT_WIFI_STA();
  base.route_prio = 20;
  // A setup that failed further down is tried again by the next search or join: the interface exists then, and making a second one of the same name stops the chip.
  if (s_station == NULL) s_station = esp_netif_create_wifi(WIFI_IF_STA, &base);
  else ESP_LOGW(TAG, "the radio is set up again after a setup that did not finish");
  if (s_station == NULL) return ESP_ERR_NO_MEM;
  ESP_RETURN_ON_ERROR(esp_wifi_set_default_wifi_sta_handlers(), TAG, "the station handlers");

  const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_RETURN_ON_ERROR(esp_wifi_init(&init), TAG, "the ESP32-C6 does not answer");
  ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL), TAG, "the radio events");
  ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL), TAG, "the address events");
  if (s_retry_timer == NULL) {
    const esp_timer_create_args_t timer = {.callback = retry_join, .arg = NULL, .dispatch_method = ESP_TIMER_TASK, .name = "wifi-retry"};
    if (esp_timer_create(&timer, &s_retry_timer) != ESP_OK) {
      s_retry_timer = NULL;
      ESP_LOGW(TAG, "no timer for the wait before joining again: the radio joins again at once");
    }
  }
  ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "the storage");
  ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "station mode");
  s_radio_ready = true;
  return ESP_OK;
}

// Stops the DHCP client of the station and gives it the fixed address. The DNS server is the one given or, without one, the gateway.
static esp_err_t apply_fixed(const nexus_wifi_fixed_t* fixed) {
  esp_netif_ip_info_t info = {0};
  if (fixed->ip == NULL || fixed->mask == NULL || esp_netif_str_to_ip4(fixed->ip, &info.ip) != ESP_OK || esp_netif_str_to_ip4(fixed->mask, &info.netmask) != ESP_OK) return ESP_ERR_INVALID_ARG;
  if (fixed->gateway != NULL && fixed->gateway[0] != '\0' && esp_netif_str_to_ip4(fixed->gateway, &info.gw) != ESP_OK) return ESP_ERR_INVALID_ARG;
  const esp_err_t stopped = esp_netif_dhcpc_stop(s_station);
  if (stopped != ESP_OK && stopped != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED) return stopped;
  esp_err_t error = esp_netif_set_ip_info(s_station, &info);
  if (error != ESP_OK) {
    esp_netif_dhcpc_start(s_station);
    return error;
  }
  esp_netif_dns_info_t dns = {0};
  dns.ip.type = ESP_IPADDR_TYPE_V4;
  const char* server = fixed->dns != NULL && fixed->dns[0] != '\0' ? fixed->dns : fixed->gateway;
  if (server != NULL && server[0] != '\0' && esp_netif_str_to_ip4(server, &dns.ip.u_addr.ip4) == ESP_OK) esp_netif_set_dns_info(s_station, ESP_NETIF_DNS_MAIN, &dns);
  strlcpy(s_fixed_address, fixed->ip, sizeof s_fixed_address);
  return ESP_OK;
}

esp_err_t nexus_wifi_start(const char* ssid, const char* password, const nexus_wifi_fixed_t* fixed) {
  if (ssid == NULL || ssid[0] == '\0') return ESP_ERR_INVALID_ARG;
  ESP_RETURN_ON_ERROR(radio_ready(), TAG, "the radio");
  if (fixed != NULL) {
    const esp_err_t error = apply_fixed(fixed);
    if (error != ESP_OK) ESP_LOGW(TAG, "the fixed address was not applied (%s), DHCP is used", esp_err_to_name(error));
    else ESP_LOGI(TAG, "fixed address %s", s_fixed_address);
  }
  wifi_config_t station = {0};
  // the two fields need no final zero when they are full
  memcpy(station.sta.ssid, ssid, strnlen(ssid, sizeof station.sta.ssid));
  if (password != NULL) memcpy(station.sta.password, password, strnlen(password, sizeof station.sta.password));
  // with several access points of the same name (a repeater, a mesh) the strongest one is joined, not the first one found
  station.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
  station.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
  ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &station), TAG, "the network");
  s_join = true;
  if (s_started) return esp_wifi_connect();
  const esp_err_t error = esp_wifi_start();
  if (error == ESP_OK) s_started = true;
  return error;
}

void nexus_wifi_address(char* out, size_t size) {
  portENTER_CRITICAL(&s_lock);
  strlcpy(out, s_address, size);
  portEXIT_CRITICAL(&s_lock);
}

static int stronger_first(const void* a, const void* b) {
  const nexus_wifi_network_t* x = (const nexus_wifi_network_t*)a;
  const nexus_wifi_network_t* y = (const nexus_wifi_network_t*)b;
  return (int)y->rssi - (int)x->rssi;
}

int nexus_wifi_scan(nexus_wifi_network_t* out, int max) {
  if (out == NULL || max <= 0) return -ESP_ERR_INVALID_ARG;
  esp_err_t error = radio_ready();
  if (error != ESP_OK) return -(int)error;
  if (!s_started) {
    error = esp_wifi_start();
    if (error != ESP_OK) return -(int)error;
    s_started = true;
  }
  s_scanning = true;
  esp_wifi_disconnect();   // a pending attempt to join would make the search fail; it is taken up again below
  wifi_scan_config_t config = {0};
  config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
  config.scan_time.active.min = 100;
  config.scan_time.active.max = 300;
  error = esp_wifi_scan_start(&config, true);
  int result = 0;
  if (error != ESP_OK) {
    result = -(int)error;
  } else {
    uint16_t count = 0;
    esp_wifi_scan_get_ap_num(&count);
    if (count > 40) count = 40;
    wifi_ap_record_t* records = (wifi_ap_record_t*)calloc(count ? count : 1, sizeof(wifi_ap_record_t));
    if (records == NULL) {
      result = -ESP_ERR_NO_MEM;
    } else {
      esp_wifi_scan_get_ap_records(&count, records);
      for (uint16_t i = 0; i < count; ++i) {
        const char* name = (const char*)records[i].ssid;
        if (name[0] == '\0') continue;   // a hidden network has no name to show
        int at = -1;
        for (int j = 0; j < result; ++j)
          if (strncmp(out[j].ssid, name, sizeof out[j].ssid) == 0) at = j;
        if (at >= 0) {   // the same name on several access points: the strongest one counts
          if (records[i].rssi > out[at].rssi) {
            out[at].rssi = records[i].rssi;
            out[at].channel = records[i].primary;
          }
          continue;
        }
        if (result >= max) continue;
        strlcpy(out[result].ssid, name, sizeof out[result].ssid);
        out[result].rssi = records[i].rssi;
        out[result].channel = records[i].primary;
        out[result].secure = records[i].authmode != WIFI_AUTH_OPEN;
        ++result;
      }
      free(records);
      qsort(out, (size_t)result, sizeof out[0], stronger_first);
    }
  }
  s_scanning = false;
  if (s_join) esp_wifi_connect();
  return result;
}
