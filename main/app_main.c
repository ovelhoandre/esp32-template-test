#include "app/app_controller.h"
#include "diagnostics/diag.h"
#include "esp_log.h"

static const char *TAG = "app_main";

void app_main(void)
{
    dp_app_controller_handle_t app = NULL;
    esp_err_t err = dp_app_controller_create(&app);
    if (err != ESP_OK) {
        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_STARTUP_FAILED,
            .severity = DP_DIAG_SEVERITY_ERROR,
            .subsystem = "boot",
            .esp_error = err,
            .technical_detail = "app controller create failed",
        });
        ESP_LOGE(TAG, "app controller create failed: %s", esp_err_to_name(err));
        return;
    }

    err = dp_app_controller_start(app);
    if (err != ESP_OK) {
        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_STARTUP_FAILED,
            .severity = DP_DIAG_SEVERITY_ERROR,
            .subsystem = "boot",
            .esp_error = err,
            .technical_detail = "app controller start failed",
        });
        ESP_LOGE(TAG, "app controller start failed: %s", esp_err_to_name(err));
        dp_app_controller_destroy(app);
    }
}
