#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dp_app_controller_t *dp_app_controller_handle_t;

esp_err_t dp_app_controller_create(dp_app_controller_handle_t *out_handle);
esp_err_t dp_app_controller_start(dp_app_controller_handle_t handle);
esp_err_t dp_app_controller_destroy(dp_app_controller_handle_t handle);

#ifdef __cplusplus
}
#endif
