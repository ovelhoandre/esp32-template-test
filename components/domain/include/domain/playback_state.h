#pragma once

#include <stdbool.h>

#include "diagnostics/diag.h"
#include "domain/pg_selection.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DP_PLAYBACK_STATE_BOOT_SAFE = 0,
    DP_PLAYBACK_STATE_IDLE,
    DP_PLAYBACK_STATE_STARTING,
    DP_PLAYBACK_STATE_FADING_IN,
    DP_PLAYBACK_STATE_PLAYING,
    DP_PLAYBACK_STATE_FADING_OUT,
    DP_PLAYBACK_STATE_AMBIGUOUS,
    DP_PLAYBACK_STATE_FAULTED,
} dp_playback_state_t;

typedef enum {
    DP_PLAYBACK_COMMAND_NONE = 0,
    DP_PLAYBACK_COMMAND_START,
    DP_PLAYBACK_COMMAND_STOP_FADE,
    DP_PLAYBACK_COMMAND_RESTART,
    DP_PLAYBACK_COMMAND_FAULT,
} dp_playback_command_type_t;

typedef enum {
    DP_AUDIO_EVENT_STARTED = 0,
    DP_AUDIO_EVENT_FADE_IN_DONE,
    DP_AUDIO_EVENT_FADE_OUT_DONE,
    DP_AUDIO_EVENT_STREAM_FINISHED,
    DP_AUDIO_EVENT_FAULT,
} dp_audio_event_t;

typedef struct {
    dp_playback_command_type_t type;
    dp_pg_id_t selection;
    dp_diag_code_t diag_code;
} dp_playback_command_t;

typedef struct {
    dp_playback_state_t state;
    dp_pg_id_t current_selection;
    dp_pg_id_t requested_selection;
    dp_pg_id_t faulted_selection;
    bool safe_startup_complete;
} dp_playback_state_ctx_t;

void dp_playback_state_init(dp_playback_state_ctx_t *ctx);
void dp_playback_mark_ready(dp_playback_state_ctx_t *ctx);
dp_playback_command_t dp_playback_handle_selection(dp_playback_state_ctx_t *ctx, dp_pg_selection_t selection);
dp_playback_command_t dp_playback_handle_audio_event(dp_playback_state_ctx_t *ctx, dp_audio_event_t event, dp_diag_code_t fault_code);
const char *dp_playback_state_to_string(dp_playback_state_t state);

#ifdef __cplusplus
}
#endif
