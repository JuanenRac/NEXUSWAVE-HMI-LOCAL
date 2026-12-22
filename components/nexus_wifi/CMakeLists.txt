# Wi-Fi through the ESP32-C6 (the ESP32-P4 has no radio). Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
idf_component_register(SRCS "nexus_wifi.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_wifi esp_netif esp_event esp_timer)
