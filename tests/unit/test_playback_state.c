#include <assert.h>

#include "domain/playback_state.h"

static dp_pg_selection_t single(dp_pg_id_t id)
{
    return (dp_pg_selection_t) {
        .kind = DP_PG_SELECTION_SINGLE,
        .id = id,
        .active_mask = (uint8_t)(1U << id),
    };
}

static dp_pg_selection_t none(void)
{
    return (dp_pg_selection_t) {
        .kind = DP_PG_SELECTION_NONE,
        .id = DP_PG_ID_NONE,
        .active_mask = 0,
    };
}

static dp_pg_selection_t ambiguous(void)
{
    return (dp_pg_selection_t) {
        .kind = DP_PG_SELECTION_AMBIGUOUS,
        .id = DP_PG_ID_NONE,
        .active_mask = 0x03,
    };
}

void test_playback_state(void)
{
    dp_playback_state_ctx_t ctx;
    dp_playback_state_init(&ctx);

    dp_playback_command_t cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_0));
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_BOOT_SAFE);

    dp_playback_mark_ready(&ctx);
    cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_1));
    assert(cmd.type == DP_PLAYBACK_COMMAND_START);
    assert(cmd.selection == DP_PG_ID_1);
    assert(ctx.state == DP_PLAYBACK_STATE_STARTING);

    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_STARTED, DP_DIAG_PLAYBACK_STARTED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_FADING_IN);
    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_FADE_IN_DONE, DP_DIAG_PLAYBACK_STARTED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_PLAYING);

    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_STREAM_FINISHED, DP_DIAG_STREAM_FINISHED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_RESTART);
    assert(cmd.selection == DP_PG_ID_1);
    assert(ctx.state == DP_PLAYBACK_STATE_STARTING);

    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_STARTED, DP_DIAG_PLAYBACK_STARTED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    cmd = dp_playback_handle_selection(&ctx, none());
    assert(cmd.type == DP_PLAYBACK_COMMAND_STOP_FADE);
    assert(cmd.selection == DP_PG_ID_1);
    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_FADE_OUT_DONE, DP_DIAG_PLAYBACK_STOPPED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_IDLE);

    cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_2));
    assert(cmd.type == DP_PLAYBACK_COMMAND_START);
    (void)dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_STARTED, DP_DIAG_PLAYBACK_STARTED);
    cmd = dp_playback_handle_selection(&ctx, ambiguous());
    assert(cmd.type == DP_PLAYBACK_COMMAND_STOP_FADE);
    assert(cmd.diag_code == DP_DIAG_INPUT_AMBIGUOUS);
    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_FADE_OUT_DONE, DP_DIAG_PLAYBACK_STOPPED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_IDLE);

    cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_2));
    assert(cmd.type == DP_PLAYBACK_COMMAND_START);
    cmd = dp_playback_handle_audio_event(&ctx, DP_AUDIO_EVENT_FAULT, DP_DIAG_DECODER_FAILED);
    assert(cmd.type == DP_PLAYBACK_COMMAND_FAULT);
    assert(ctx.state == DP_PLAYBACK_STATE_FAULTED);
    cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_2));
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_FAULTED);
    cmd = dp_playback_handle_selection(&ctx, none());
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(ctx.state == DP_PLAYBACK_STATE_IDLE);
    cmd = dp_playback_handle_selection(&ctx, single(DP_PG_ID_3));
    assert(cmd.type == DP_PLAYBACK_COMMAND_START);
    assert(cmd.selection == DP_PG_ID_3);
    assert(ctx.state == DP_PLAYBACK_STATE_STARTING);
}
