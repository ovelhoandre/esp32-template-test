#include "platform/board_config.h"

#include "diagnostics/diag.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "board_config";

#define ES8311_I2C_ADDR_7BIT 0x19
#define ES8311_RESET_REG00 0x00
#define ES8311_CLK_MANAGER_REG01 0x01
#define ES8311_DAC_REG31 0x31
#define ES8311_DAC_REG32 0x32
#define ES8311_CHD1_REGFD 0xFD
#define ES8311_CHD2_REGFE 0xFE

static const dp_board_pins_t s_pins = {
    .i2c_scl = GPIO_NUM_27,
    .i2c_sda = GPIO_NUM_14,
    .i2s_mclk = GPIO_NUM_0,
    .i2s_bclk = GPIO_NUM_26,
    .i2s_ws = GPIO_NUM_33,
    .i2s_din = GPIO_NUM_25,
    .i2s_dout = GPIO_NUM_32,
    .audio_en = GPIO_NUM_23,
    .led_en = GPIO_NUM_22,
    .pg = {GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18, GPIO_NUM_19},
};

static i2c_master_bus_handle_t s_i2c_bus;
static i2c_master_dev_handle_t s_codec_dev;

const dp_board_pins_t *dp_board_pins(void)
{
    return &s_pins;
}

static esp_err_t codec_write(uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return i2c_master_transmit(s_codec_dev, data, sizeof(data), 100);
}

static esp_err_t codec_read(uint8_t reg, uint8_t *value)
{
    return i2c_master_transmit_receive(s_codec_dev, &reg, 1, value, 1, 100);
}

esp_err_t dp_board_codec_i2c_init(void)
{
    if (s_i2c_bus != NULL && s_codec_dev != NULL) {
        return ESP_OK;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = s_pins.i2c_sda,
        .scl_io_num = s_pins.i2c_scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &s_i2c_bus), TAG, "i2c bus init failed");

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ES8311_I2C_ADDR_7BIT,
        .scl_speed_hz = 100000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(s_i2c_bus, &dev_config, &s_codec_dev), TAG, "codec i2c add failed");
    return ESP_OK;
}

esp_err_t dp_board_codec_init_muted(void)
{
    ESP_RETURN_ON_ERROR(dp_board_codec_i2c_init(), TAG, "codec i2c not ready");

    uint8_t id1 = 0;
    uint8_t id2 = 0;
    esp_err_t err = codec_read(ES8311_CHD1_REGFD, &id1);
    err |= codec_read(ES8311_CHD2_REGFE, &id2);
    if (err != ESP_OK) {
        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_CODEC_FAILED,
            .severity = DP_DIAG_SEVERITY_ERROR,
            .subsystem = "codec",
            .esp_error = err,
            .technical_detail = "ES8311 id read failed",
        });
        return err;
    }
    ESP_LOGI(TAG, "ES8311 id: 0x%02x 0x%02x", id1, id2);

    ESP_RETURN_ON_ERROR(codec_write(ES8311_RESET_REG00, 0x80), TAG, "codec reset failed");
    ESP_RETURN_ON_ERROR(codec_write(ES8311_CLK_MANAGER_REG01, 0x3F), TAG, "codec clock setup failed");
    ESP_RETURN_ON_ERROR(dp_board_codec_set_volume(0), TAG, "codec volume setup failed");
    ESP_RETURN_ON_ERROR(dp_board_codec_set_mute(true), TAG, "codec mute setup failed");
    return ESP_OK;
}

esp_err_t dp_board_codec_set_volume(int volume)
{
    if (s_codec_dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (volume < 0) {
        volume = 0;
    } else if (volume > 100) {
        volume = 100;
    }

    uint8_t reg_value = (uint8_t)((volume * 0xBF) / 100);
    return codec_write(ES8311_DAC_REG32, reg_value);
}

esp_err_t dp_board_codec_set_mute(bool mute)
{
    if (s_codec_dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    return codec_write(ES8311_DAC_REG31, mute ? 0x60 : 0x00);
}

esp_err_t dp_board_codec_deinit(void)
{
    esp_err_t err = ESP_OK;
    if (s_codec_dev != NULL) {
        err = i2c_master_bus_rm_device(s_codec_dev);
        s_codec_dev = NULL;
    }
    if (s_i2c_bus != NULL) {
        esp_err_t bus_err = i2c_del_master_bus(s_i2c_bus);
        if (err == ESP_OK) {
            err = bus_err;
        }
        s_i2c_bus = NULL;
    }
    return err;
}
