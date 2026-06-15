#include <assert.h>

#include "domain/pg_selection.h"
#include "domain/playback_state.h"

void test_app_controller_boot(void)
{
    dp_pg_debounce_t debounce;
    dp_playback_state_ctx_t playback;

    dp_pg_debounce_init(&debounce);
    dp_playback_state_init(&playback);
    dp_playback_mark_ready(&playback);

    dp_pg_selection_t selection = dp_pg_debounce_update(&debounce, 0x0E, 10);
    dp_playback_command_t cmd = dp_playback_handle_selection(&playback, selection);
    assert(selection.kind == DP_PG_SELECTION_NONE);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(playback.state == DP_PLAYBACK_STATE_IDLE);

    selection = dp_pg_debounce_update(&debounce, 0x0E, 30);
    cmd = dp_playback_handle_selection(&playback, selection);
    assert(selection.kind == DP_PG_SELECTION_NONE);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(playback.state == DP_PLAYBACK_STATE_IDLE);

    selection = dp_pg_debounce_update(&debounce, 0x0E, 9);
    cmd = dp_playback_handle_selection(&playback, selection);
    assert(selection.kind == DP_PG_SELECTION_NONE);
    assert(cmd.type == DP_PLAYBACK_COMMAND_NONE);
    assert(playback.state == DP_PLAYBACK_STATE_IDLE);

    selection = dp_pg_debounce_update(&debounce, 0x0E, 1);
    cmd = dp_playback_handle_selection(&playback, selection);
    assert(selection.kind == DP_PG_SELECTION_SINGLE);
    assert(selection.id == DP_PG_ID_0);
    assert(cmd.type == DP_PLAYBACK_COMMAND_START);
    assert(cmd.selection == DP_PG_ID_0);
}
