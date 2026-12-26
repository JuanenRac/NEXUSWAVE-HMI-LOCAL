// NEXUSWAVE-HMI-LOCAL - the pins of the Guition JC1060P470C (ESP32-P4 with ESP32-C6, 7-inch 1024 x 600).
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The same numbers as the solar screen of A.R.M.O.R. of the same author, which runs on this board. The ones the maker's documents disagree about (the reset of the
// screen, the interrupt and reset of the touch) and the backlight are settings of the build (main/Kconfig.projbuild).
#pragma once

// I2C: the touch controller, the audio codec and the clock
#define NW_PIN_I2C_SDA 7
#define NW_PIN_I2C_SCL 8

// The speaker: ES8311 codec on I2S, its amplifier enabled by one pin (schematic and audio example of the maker)
#define NW_PIN_I2S_MCLK 13
#define NW_PIN_I2S_BCLK 12
#define NW_PIN_I2S_WS 10
#define NW_PIN_I2S_DOUT 9
#define NW_PIN_SPEAKER_AMP 11

// Ethernet: IP101 on RMII; the data pins are the default ones of the chip
#define NW_PIN_ETH_MDC 31
#define NW_PIN_ETH_MDIO 52
#define NW_PIN_ETH_PHY_RST 51
#define NW_PIN_ETH_REF_CLK 50
#define NW_ETH_PHY_ADDR 1
#define NW_PIN_ETH_TXD0 34
#define NW_PIN_ETH_TXD1 35
#define NW_PIN_ETH_TX_EN 49
#define NW_PIN_ETH_RXD0 29
#define NW_PIN_ETH_RXD1 30
#define NW_PIN_ETH_CRS_DV 28

// the power of the MIPI-DSI interface: internal regulator
#define NW_DSI_LDO_CHANNEL 3
#define NW_DSI_LDO_MV 2500

#define NW_SCREEN_WIDTH 1024
#define NW_SCREEN_HEIGHT 600
