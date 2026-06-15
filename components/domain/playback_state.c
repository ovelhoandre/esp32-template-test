#include "domain/playback_state.h"

#include <stddef.h>

static dp_playback_command_t command(dp_playback_command_type_t type, dp_pg_id_t selection, dp_diag_code_t diag_code)
{
    return (dp_playback_command_t) {
        .type = type,
        .selection = selection,
        .diag_code = diag_code,
    };
}

void dp_playback_state_init(dp_playback_state_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }
    ctx->state = DP_PLAYBACK_STATE_BOOT_SAFE;
    ctx->current_selection = DP_PG_ID_NONE;
    ctx->requested_selection = DP_PG_ID_NONE;
    ctx->faulted_selection = DP_PG_ID_NONE;
    ctx->safe_startup_complete = false;
}

void dp_playback_mark_ready(dp_playback_state_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }
    ctx->safe_startup_complete = true;
    if (ctx->state == DP_PLAYBACK_STATE_BOOT_SAFE) {
        ctx->state = DP_PLAYBACK_STATE_IDLE;
    }
}

dp_playback_command_t dp_playback_handle_selection(dp_playback_state_ctx_t *ctx, dp_pg_selection_t selection)
{
    if (ctx == NULL || !ctx->safe_startup_complete) {
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_BOOT_SAFE);
    }

    if (selection.kind == DP_PG_SELECTION_AMBIGUOUS) {
        ctx->requested_selection = DP_PG_ID_NONE;
        ctx->faulted_selection = DP_PG_ID_NONE;
        if (ctx->state == DP_PLAYBACK_STATE_PLAYING || ctx->state == DP_PLAYBACK_STATE_FADING_IN ||
            ctx->state == DP_PLAYBACK_STATE_STARTING) {
            ctx->state = DP_PLAYBACK_STATE_FADING_OUT;
            return command(DP_PLAYBACK_COMMAND_STOP_FADE, ctx->current_selection, DP_DIAG_INPUT_AMBIGUOUS);
        }
        ctx->state = DP_PLAYBACK_STATE_AMBIGUOUS;
        ctx->current_selection = DP_PG_ID_NONE;
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_INPUT_AMBIGUOUS);
    }

    if (selection.kind == DP_PG_SELECTION_NONE) {
        ctx->requested_selection = DP_PG_ID_NONE;
        ctx->faulted_selection = DP_PG_ID_NONE;
        if (ctx->state == DP_PLAYBACK_STATE_PLAYING || ctx->state == DP_PLAYBACK_STATE_FADING_IN ||
            ctx->state == DP_PLAYBACK_STATE_STARTING) {
            ctx->state = DP_PLAYBACK_STATE_FADING_OUT;
            return command(DP_PLAYBACK_COMMAND_STOP_FADE, ctx->current_selection, DP_DIAG_PLAYBACK_STOPPED);
        }
        ctx->state = DP_PLAYBACK_STATE_IDLE;
        ctx->current_selection = DP_PG_ID_NONE;
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_PLAYBACK_STOPPED);
    }

    ctx->requested_selection = selection.id;
    if (ctx->state == DP_PLAYBACK_STATE_FAULTED && ctx->faulted_selection == selection.id) {
        return command(DP_PLAYBACK_COMMAND_NONE, selection.id, DP_DIAG_PLAYBACK_STOPPED);
    }
    if (ctx->state == DP_PLAYBACK_STATE_PLAYING || ctx->state == DP_PLAYBACK_STATE_FADING_IN ||
        ctx->state == DP_PLAYBACK_STATE_STARTING) {
        if (ctx->current_selection == selection.id) {
            return command(DP_PLAYBACK_COMMAND_NONE, selection.id, DP_DIAG_INPUT_SELECTED);
        }
        ctx->state = DP_PLAYBACK_STATE_FADING_OUT;
        return command(DP_PLAYBACK_COMMAND_STOP_FADE, ctx->current_selection, DP_DIAG_PLAYBACK_STOPPED);
    }

    ctx->current_selection = selection.id;
    ctx->faulted_selection = DP_PG_ID_NONE;
    ctx->state = DP_PLAYBACK_STATE_STARTING;
    return command(DP_PLAYBACK_COMMAND_START, selection.id, DP_DIAG_INPUT_SELECTED);
}

dp_playback_command_t dp_playback_handle_audio_event(dp_playback_state_ctx_t *ctx, dp_audio_event_t event, dp_diag_code_t fault_code)
{
    if (ctx == NULL) {
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_INTERNAL_ERROR);
    }

    switch (event) {
    case DP_AUDIO_EVENT_STARTED:
        ctx->state = DP_PLAYBACK_STATE_FADING_IN;
        return command(DP_PLAYBACK_COMMAND_NONE, ctx->current_selection, DP_DIAG_PLAYBACK_STARTED);
    case DP_AUDIO_EVENT_FADE_IN_DONE:
        ctx->state = DP_PLAYBACK_STATE_PLAYING;
        return command(DP_PLAYBACK_COMMAND_NONE, ctx->current_selection, DP_DIAG_PLAYBACK_STARTED);
    case DP_AUDIO_EVENT_FADE_OUT_DONE:
        if (ctx->requested_selection >= DP_PG_ID_0 && ctx->requested_selection <= DP_PG_ID_3 &&
            ctx->requested_selection != ctx->current_selection) {
            ctx->current_selection = ctx->requested_selection;
            ctx->state = DP_PLAYBACK_STATE_STARTING;
            return command(DP_PLAYBACK_COMMAND_START, ctx->current_selection, DP_DIAG_INPUT_SELECTED);
        }
        ctx->current_selection = DP_PG_ID_NONE;
        ctx->state = DP_PLAYBACK_STATE_IDLE;
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_PLAYBACK_STOPPED);
    case DP_AUDIO_EVENT_STREAM_FINISHED:
        if (ctx->requested_selection == ctx->current_selection &&
            ctx->current_selection >= DP_PG_ID_0 && ctx->current_selection <= DP_PG_ID_3) {
            ctx->state = DP_PLAYBACK_STATE_STARTING;
            return command(DP_PLAYBACK_COMMAND_RESTART, ctx->current_selection, DP_DIAG_STREAM_FINISHED);
        }
        ctx->state = DP_PLAYBACK_STATE_IDLE;
        ctx->current_selection = DP_PG_ID_NONE;
        return command(DP_PLAYBACK_COMMAND_NONE, DP_PG_ID_NONE, DP_DIAG_STREAM_FINISHED);
    case DP_AUDIO_EVENT_FAULT:
        ctx->faulted_selection = ctx->requested_selection;
        ctx->state = DP_PLAYBACK_STATE_FAULTED;
        ctx->current_selection = DP_PG_ID_NONE;
        return command(DP_PLAYBACK_COMMAND_FAULT, DP_PG_ID_NONE, fault_code);
    default:
        return command(DP_PLAYBACK_COMMAND_NONE, ctx->current_selection, DP_DIAG_INTERNAL_ERROR);
    }
}

const char *dp_playback_state_to_string(dp_playback_state_t state)
{
    switch (state) {
    case DP_PLAYBACK_STATE_BOOT_SAFE:
        return "BOOT_SAFE";
    case DP_PLAYBACK_STATE_IDLE:
        return "IDLE";
    case DP_PLAYBACK_STATE_STARTING:
        return "STARTING";
    case DP_PLAYBACK_STATE_FADING_IN:
        return "FADING_IN";
    case DP_PLAYBACK_STATE_PLAYING:
        return "PLAYING";
    case DP_PLAYBACK_STATE_FADING_OUT:
        return "FADING_OUT";
    case DP_PLAYBACK_STATE_AMBIGUOUS:
        return "AMBIGUOUS";
    case DP_PLAYBACK_STATE_FAULTED:
        return "FAULTED";
    default:
        return "UNKNOWN";
    }
}
