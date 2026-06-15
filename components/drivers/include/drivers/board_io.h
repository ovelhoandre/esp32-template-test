#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t dp_board_io_configure_safe(void);
esp_err_t dp_board_io_read_pg_levels(uint8_t *out_high_level_mask);
esp_err_t dp_board_io_set_led(bool enabled);
esp_err_t dp_board_io_set_amp(bool enabled);
esp_err_t dp_board_io_set_outputs_safe(void);

#ifdef __cplusplus
}
#endif
