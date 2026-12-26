// NEXUSWAVE-HMI-LOCAL - the speaker of the board (main/speaker.h).
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#include "speaker.h"

#include "board.h"
#include "board_pins.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_log.h"

static const char* TAG = "speaker";

static i2s_chan_handle_t s_tx;
static const audio_codec_data_if_t* s_data;
static const audio_codec_ctrl_if_t* s_ctrl;
static const audio_codec_gpio_if_t* s_gpio;
static const audio_codec_if_t* s_codec;
static esp_codec_dev_handle_t s_device;
static int s_rate, s_channels;

void speaker_stop(void) {
  if (s_device != NULL) {
    esp_codec_dev_close(s_device);   // the amplifier is switched off with it
    esp_codec_dev_delete(s_device);
    s_device = NULL;
  }
  if (s_codec != NULL) audio_codec_delete_codec_if(s_codec);
  if (s_data != NULL) audio_codec_delete_data_if(s_data);
  if (s_ctrl != NULL) audio_codec_delete_ctrl_if(s_ctrl);
  if (s_gpio != NULL) audio_codec_delete_gpio_if(s_gpio);
  s_codec = NULL;
  s_data = NULL;
  s_ctrl = NULL;
  s_gpio = NULL;
  if (s_tx != NULL) {
    i2s_channel_disable(s_tx);
    i2s_del_channel(s_tx);
    s_tx = NULL;
  }
  s_rate = 0;
  s_channels = 0;
}

static esp_err_t start_parts(int rate, int channels) {
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel.auto_clear = true;      // silence, not the last samples, when nothing is queued
  channel.dma_desc_num = 8;       // about a third of a second is queued: the next piece is asked for meanwhile
  channel.dma_frame_num = 960;
  esp_err_t error = i2s_new_channel(&channel, &s_tx, NULL);
  if (error != ESP_OK) return error;
  const i2s_std_config_t standard = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {.mclk = NW_PIN_I2S_MCLK, .bclk = NW_PIN_I2S_BCLK, .ws = NW_PIN_I2S_WS, .dout = NW_PIN_I2S_DOUT, .din = I2S_GPIO_UNUSED},
  };
  error = i2s_channel_init_std_mode(s_tx, &standard);
  if (error == ESP_OK) error = i2s_channel_enable(s_tx);
  if (error != ESP_OK) return error;

  const audio_codec_i2s_cfg_t data = {.port = I2S_NUM_0, .rx_handle = NULL, .tx_handle = s_tx};
  const audio_codec_i2c_cfg_t control = {.port = I2C_NUM_0, .addr = ES8311_CODEC_DEFAULT_ADDR, .bus_handle = board_i2c_bus()};
  s_data = audio_codec_new_i2s_data(&data);
  s_ctrl = audio_codec_new_i2c_ctrl(&control);
  s_gpio = audio_codec_new_gpio();
  if (s_data == NULL || s_ctrl == NULL || s_gpio == NULL) return ESP_FAIL;
  es8311_codec_cfg_t codec = {
      .ctrl_if = s_ctrl,
      .gpio_if = s_gpio,
      .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
      .pa_pin = NW_PIN_SPEAKER_AMP,
      .use_mclk = true,
      .hw_gain = {.pa_voltage = 5.0, .codec_dac_voltage = 3.3},
  };
  s_codec = es8311_codec_new(&codec);
  if (s_codec == NULL) return ESP_FAIL;
  esp_codec_dev_cfg_t device = {.dev_type = ESP_CODEC_DEV_TYPE_OUT, .codec_if = s_codec, .data_if = s_data};
  s_device = esp_codec_dev_new(&device);
  if (s_device == NULL) return ESP_FAIL;
  esp_codec_dev_sample_info_t samples = {.bits_per_sample = 16, .channel = (uint8_t)channels, .sample_rate = (uint32_t)rate};
  return esp_codec_dev_open(s_device, &samples) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}

esp_err_t speaker_start(int rate, int channels, int volume) {
  if (s_device != NULL && rate == s_rate && channels == s_channels) return ESP_OK;
  speaker_stop();
  if (board_i2c_bus() == NULL) return ESP_ERR_INVALID_STATE;
  const esp_err_t error = start_parts(rate, channels);
  if (error != ESP_OK) {
    ESP_LOGW(TAG, "the speaker did not start (%s)", esp_err_to_name(error));
    speaker_stop();
    return error;
  }
  s_rate = rate;
  s_channels = channels;
  speaker_volume(volume);
  return ESP_OK;
}

void speaker_volume(int volume) {
  if (s_device != NULL) esp_codec_dev_set_out_vol(s_device, volume);
}

esp_err_t speaker_write(const uint8_t* samples, size_t bytes) {
  if (s_device == NULL) return ESP_ERR_INVALID_STATE;
  return esp_codec_dev_write(s_device, (void*)samples, (int)bytes) == ESP_CODEC_DEV_OK ? ESP_OK : ESP_FAIL;
}
