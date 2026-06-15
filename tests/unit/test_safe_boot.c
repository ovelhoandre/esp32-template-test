#include <assert.h>

#include "domain/playback_state.h"

void test_safe_boot(void)
{
    dp_playback_state_ctx_t ctx;
    dp_playback_state_init(&ctx);
    assert(ctx.state == DP_PLAYBACK_STATE_BOOT_SAFE);
    assert(ctx.current_selection == DP_PG_ID_NONE);
    assert(ctx.requested_selection == DP_PG_ID_NONE);
    assert(ctx.faulted_selection == DP_PG_ID_NONE);
    assert(!ctx.safe_startup_complete);

    dp_pg_selection_t selection = {
        .kind = DP_PG_SELECTION_SINGLE,
        .id = DP_PG_ID_0,
        .active_mask = 0x01,
    };
    dp_playback_command_t cmd = dp_playback_handle_selection(&ctx, selection);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(cmd.diag_code == DP_DIAG_BOOT_SAFE);

    dp_playback_mark_ready(&ctx);
    assert(ctx.safe_startup_complete);
    assert(ctx.state == DP_PLAYBACK_STATE_IDLE);
}
