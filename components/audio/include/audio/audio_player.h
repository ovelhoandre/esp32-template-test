#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "diagnostics/diag.h"
#include "domain/pg_selection.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dp_audio_player_t *dp_audio_player_handle_t;

typedef enum {
    DP_AUDIO_PLAYER_EVENT_NONE = 0,
    DP_AUDIO_PLAYER_EVENT_STARTED,
    DP_AUDIO_PLAYER_EVENT_FINISHED,
    DP_AUDIO_PLAYER_EVENT_FAULT,
} dp_audio_player_event_t;

typedef struct {
    dp_audio_player_event_t type;
    dp_diag_code_t diag_code;
    dp_pg_id_t selection;
} dp_audio_player_status_t;

esp_err_t dp_audio_player_create(dp_audio_player_handle_t *out_handle);
esp_err_t dp_audio_player_prepare(dp_audio_player_handle_t handle);
esp_err_t dp_audio_player_play(dp_audio_player_handle_t handle, dp_pg_id_t selection, const char *path);
esp_err_t dp_audio_player_stop(dp_audio_player_handle_t handle, bool fade);
esp_err_t dp_audio_player_poll(dp_audio_player_handle_t handle, uint32_t timeout_ms, dp_audio_player_status_t *out_status);
esp_err_t dp_audio_player_destroy(dp_audio_player_handle_t handle);

#ifdef __cplusplus
}
#endif
