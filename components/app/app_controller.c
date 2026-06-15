#include "app/app_controller.h"

#include <stdlib.h>

#include "audio/audio_player.h"
#include "diagnostics/diag.h"
#include "domain/playback_state.h"
#include "drivers/board_io.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "platform/board_config.h"
#include "storage/audio_assets.h"

static const char *TAG = "app_controller";

#define APP_CONTROLLER_STACK_SIZE 4096
#define APP_CONTROLLER_PRIORITY 5

struct dp_app_controller_t {
    TaskHandle_t task;
    dp_audio_player_handle_t player;
    dp_pg_debounce_t debounce;
    dp_playback_state_ctx_t playback;
    volatile bool running;
};

static esp_err_t execute_command(dp_app_controller_handle_t handle, dp_playback_command_t command)
{
    if (command.type == DP_PLAYBACK_COMMAND_NONE) {
        return ESP_OK;
    }

    if (command.type == DP_PLAYBACK_COMMAND_STOP_FADE) {
        esp_err_t err = dp_audio_player_stop(handle->player, true);
        dp_playback_handle_audio_event(&handle->playback, DP_AUDIO_EVENT_FADE_OUT_DONE, DP_DIAG_PLAYBACK_STOPPED);
        return err;
    }

    if (command.type == DP_PLAYBACK_COMMAND_START || command.type == DP_PLAYBACK_COMMAND_RESTART) {
        dp_audio_asset_t asset = {0};
        esp_err_t err = dp_audio_assets_get(command.selection, &asset);
        if (err != ESP_OK) {
            dp_diag_emit(&(dp_diag_record_t) {
                .code = asset.diag_code,
                .severity = DP_DIAG_SEVERITY_ERROR,
                .subsystem = "storage",
                .selection = dp_pg_id_to_name(command.selection),
                .asset = asset.filename,
                .state = dp_playback_state_to_string(handle->playback.state),
                .esp_error = err,
                .technical_detail = "selected asset unavailable",
            });
            dp_playback_handle_audio_event(&handle->playback, DP_AUDIO_EVENT_FAULT, asset.diag_code);
            return err;
        }

        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_INPUT_SELECTED,
            .severity = DP_DIAG_SEVERITY_INFO,
            .subsystem = "input",
            .selection = dp_pg_id_to_name(command.selection),
            .asset = asset.filename,
            .state = dp_playback_state_to_string(handle->playback.state),
            .technical_detail = "starting selected asset",
        });
        err = dp_audio_player_play(handle->player, command.selection, asset.path);
        if (err != ESP_OK) {
            dp_diag_code_t code = (err == ESP_ERR_NO_MEM) ? DP_DIAG_NO_MEMORY : DP_DIAG_DECODER_FAILED;
            dp_diag_emit(&(dp_diag_record_t) {
                .code = code,
                .severity = DP_DIAG_SEVERITY_ERROR,
                .subsystem = "audio",
                .selection = dp_pg_id_to_name(command.selection),
                .asset = asset.filename,
                .state = dp_playback_state_to_string(handle->playback.state),
                .esp_error = err,
                .technical_detail = "audio player start failed",
            });
            dp_playback_handle_audio_event(&handle->playback, DP_AUDIO_EVENT_FAULT, code);
            return err;
        }
        dp_playback_handle_audio_event(&handle->playback, DP_AUDIO_EVENT_STARTED, DP_DIAG_PLAYBACK_STARTED);
        return ESP_OK;
    }

    return ESP_OK;
}

static void app_controller_task(void *arg)
{
    dp_app_controller_handle_t handle = (dp_app_controller_handle_t)arg;
    uint8_t levels = DP_PG_ALL_MASK;

    while (handle->running) {
        if (dp_board_io_read_pg_levels(&levels) == ESP_OK) {
            dp_pg_selection_t selection = dp_pg_debounce_update(&handle->debounce, levels, DP_PG_SAMPLE_PERIOD_MS);
            dp_playback_command_t command = dp_playback_handle_selection(&handle->playback, selection);
            if (command.diag_code == DP_DIAG_INPUT_AMBIGUOUS) {
                dp_diag_emit(&(dp_diag_record_t) {
                    .code = DP_DIAG_INPUT_AMBIGUOUS,
                    .severity = DP_DIAG_SEVERITY_WARNING,
                    .subsystem = "input",
                    .state = dp_playback_state_to_string(handle->playback.state),
                    .active_mask = selection.active_mask,
                    .technical_detail = "multiple PG inputs active",
                });
            }
            (void)execute_command(handle, command);
        }

        dp_audio_player_status_t audio_status = {0};
        if (dp_audio_player_poll(handle->player, 0, &audio_status) == ESP_OK && audio_status.type != DP_AUDIO_PLAYER_EVENT_NONE) {
            dp_audio_event_t event = DP_AUDIO_EVENT_FAULT;
            if (audio_status.type == DP_AUDIO_PLAYER_EVENT_STARTED) {
                event = DP_AUDIO_EVENT_FADE_IN_DONE;
            } else if (audio_status.type == DP_AUDIO_PLAYER_EVENT_FINISHED) {
                event = DP_AUDIO_EVENT_STREAM_FINISHED;
            }
            dp_playback_command_t command = dp_playback_handle_audio_event(&handle->playback, event, audio_status.diag_code);
            dp_diag_emit(&(dp_diag_record_t) {
                .code = audio_status.diag_code,
                .severity = audio_status.type == DP_AUDIO_PLAYER_EVENT_FAULT ? DP_DIAG_SEVERITY_ERROR : DP_DIAG_SEVERITY_INFO,
                .subsystem = "audio",
                .selection = dp_pg_id_to_name(audio_status.selection),
                .state = dp_playback_state_to_string(handle->playback.state),
                .technical_detail = "audio event",
            });
            (void)execute_command(handle, command);
        }

        vTaskDelay(pdMS_TO_TICKS(DP_PG_SAMPLE_PERIOD_MS));
    }
    vTaskDelete(NULL);
}

esp_err_t dp_app_controller_create(dp_app_controller_handle_t *out_handle)
{
    ESP_RETURN_ON_FALSE(out_handle != NULL, ESP_ERR_INVALID_ARG, TAG, "out_handle is null");
    dp_app_controller_handle_t handle = calloc(1, sizeof(*handle));
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_NO_MEM, TAG, "app controller alloc failed");

    dp_pg_debounce_init(&handle->debounce);
    dp_playback_state_init(&handle->playback);

    esp_err_t err = dp_audio_player_create(&handle->player);
    if (err != ESP_OK) {
        free(handle);
        return err;
    }

    *out_handle = handle;
    return ESP_OK;
}

esp_err_t dp_app_controller_start(dp_app_controller_handle_t handle)
{
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_INVALID_ARG, TAG, "handle is null");
    ESP_RETURN_ON_ERROR(dp_board_io_configure_safe(), TAG, "safe gpio init failed");
    ESP_RETURN_ON_ERROR(dp_audio_assets_mount(), TAG, "audio assets mount failed");
    ESP_RETURN_ON_ERROR(dp_audio_player_prepare(handle->player), TAG, "audio prepare failed");

    dp_playback_mark_ready(&handle->playback);
    dp_diag_emit(&(dp_diag_record_t) {
        .code = DP_DIAG_STARTUP_READY,
        .severity = DP_DIAG_SEVERITY_INFO,
        .subsystem = "boot",
        .state = dp_playback_state_to_string(handle->playback.state),
        .technical_detail = "startup ready",
    });

    handle->running = true;
    BaseType_t task_ok = xTaskCreate(app_controller_task, "dp_app", APP_CONTROLLER_STACK_SIZE, handle,
                                     APP_CONTROLLER_PRIORITY, &handle->task);
    ESP_RETURN_ON_FALSE(task_ok == pdPASS, ESP_ERR_NO_MEM, TAG, "app task create failed");
    return ESP_OK;
}

esp_err_t dp_app_controller_destroy(dp_app_controller_handle_t handle)
{
    if (handle == NULL) {
        return ESP_OK;
    }
    handle->running = false;
    if (handle->task != NULL) {
        vTaskDelay(pdMS_TO_TICKS(DP_PG_SAMPLE_PERIOD_MS * 2));
    }
    dp_audio_player_destroy(handle->player);
    dp_audio_assets_unmount();
    dp_board_io_set_outputs_safe();
    free(handle);
    return ESP_OK;
}
