// NEXUSWAVE-HMI-LOCAL - the speaker of the board: the ES8311 codec on the I2C bus, its samples on I2S and the amplifier of the 3 W speaker.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The pins are those of the schematic and the audio example of the maker. NOT VERIFIED ON A BOARD. Nothing of it is started until somebody listens.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// Starts the codec for 16-bit samples of `channels` at `rate` Hz; the volume is in percent. The same call with other figures starts it again.
esp_err_t speaker_start(int rate, int channels, int volume);
// Waits until the samples are queued. Only after speaker_start.
esp_err_t speaker_write(const uint8_t* samples, size_t bytes);
void speaker_volume(int volume);
// Silences the amplifier and gives the memory of the samples back. Safe when nothing was started.
void speaker_stop(void);

#ifdef __cplusplus
}
#endif
