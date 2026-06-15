#include "drivers/board_io.h"

#include "diagnostics/diag.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "platform/board_config.h"

static const char *TAG = "board_io";

esp_err_t dp_board_io_set_led(bool enabled)
{
    return gpio_set_level(dp_board_pins()->led_en, enabled ? 1 : 0);
}

esp_err_t dp_board_io_set_amp(bool enabled)
{
    esp_err_t err = gpio_set_level(dp_board_pins()->audio_en, enabled ? 1 : 0);
    if (err != ESP_OK) {
        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_AMP_FAILED,
            .severity = DP_DIAG_SEVERITY_ERROR,
            .subsystem = "amplifier",
            .esp_error = err,
            .technical_detail = "AUDIO.EN set_level failed",
        });
    }
    return err;
}

esp_err_t dp_board_io_set_outputs_safe(void)
{
    esp_err_t err = dp_board_io_set_amp(false);
    err |= dp_board_io_set_led(false);
    return err;
}

esp_err_t dp_board_io_configure_safe(void)
{
    const dp_board_pins_t *pins = dp_board_pins();

    gpio_config_t output_conf = {
        .pin_bit_mask = BIT64(pins->audio_en) | BIT64(pins->led_en),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&output_conf), TAG, "control gpio config failed");
    ESP_RETURN_ON_ERROR(dp_board_io_set_outputs_safe(), TAG, "safe outputs failed");

    gpio_config_t input_conf = {
        .pin_bit_mask = BIT64(pins->pg[0]) | BIT64(pins->pg[1]) | BIT64(pins->pg[2]) | BIT64(pins->pg[3]),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&input_conf), TAG, "PG gpio config failed");

    dp_diag_emit(&(dp_diag_record_t) {
        .code = DP_DIAG_BOOT_SAFE,
        .severity = DP_DIAG_SEVERITY_INFO,
        .subsystem = "boot",
        .technical_detail = "GPIO safe state configured",
    });
    return ESP_OK;
}

esp_err_t dp_board_io_read_pg_levels(uint8_t *out_high_level_mask)
{
    ESP_RETURN_ON_FALSE(out_high_level_mask != NULL, ESP_ERR_INVALID_ARG, TAG, "out_high_level_mask is null");
    const dp_board_pins_t *pins = dp_board_pins();
    uint8_t mask = 0;
    for (int i = 0; i < 4; ++i) {
        if (gpio_get_level(pins->pg[i]) != 0) {
            mask |= (uint8_t)(1U << i);
        }
    }
    *out_high_level_mask = mask;
    return ESP_OK;
}
