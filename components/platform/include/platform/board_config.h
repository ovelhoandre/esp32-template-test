#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DP_AUDIO_SAMPLE_RATE_HZ 44100
#define DP_AUDIO_BITS_PER_SAMPLE 16
#define DP_AUDIO_CHANNELS 1
#define DP_AUDIO_FADE_MS 200
#define DP_PG_DEBOUNCE_MS 50
#define DP_PG_SAMPLE_PERIOD_MS 10
#define DP_AUDIO_ASSET_BUDGET_BYTES (1024U * 1024U)

typedef struct {
    gpio_num_t i2c_scl;
    gpio_num_t i2c_sda;
    gpio_num_t i2s_mclk;
    gpio_num_t i2s_bclk;
    gpio_num_t i2s_ws;
    gpio_num_t i2s_din;
    gpio_num_t i2s_dout;
    gpio_num_t audio_en;
    gpio_num_t led_en;
    gpio_num_t pg[4];
} dp_board_pins_t;

const dp_board_pins_t *dp_board_pins(void);

esp_err_t dp_board_codec_i2c_init(void);
esp_err_t dp_board_codec_init_muted(void);
esp_err_t dp_board_codec_set_volume(int volume);
esp_err_t dp_board_codec_set_mute(bool mute);
esp_err_t dp_board_codec_deinit(void);

#ifdef __cplusplus
}
#endif
