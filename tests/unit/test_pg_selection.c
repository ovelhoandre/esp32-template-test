#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "domain/pg_selection.h"

static void assert_single(dp_pg_selection_t selection, dp_pg_id_t id, uint8_t mask)
{
    assert(selection.kind == DP_PG_SELECTION_SINGLE);
    assert(selection.id == id);
    assert(selection.active_mask == mask);
}

void test_pg_selection(void)
{
    assert(dp_pg_levels_to_active_mask(0x0F) == 0x00);
    assert(dp_pg_levels_to_active_mask(0x0E) == 0x01);
    assert(dp_pg_levels_to_active_mask(0x0D) == 0x02);
    assert(dp_pg_levels_to_active_mask(0x0B) == 0x04);
    assert(dp_pg_levels_to_active_mask(0x07) == 0x08);

    assert_single(dp_pg_selection_from_active_mask(0x01), DP_PG_ID_0, 0x01);
    assert_single(dp_pg_selection_from_active_mask(0x02), DP_PG_ID_1, 0x02);
    assert_single(dp_pg_selection_from_active_mask(0x04), DP_PG_ID_2, 0x04);
    assert_single(dp_pg_selection_from_active_mask(0x08), DP_PG_ID_3, 0x08);
    assert(dp_pg_selection_from_active_mask(0x00).kind == DP_PG_SELECTION_NONE);
    assert(dp_pg_selection_from_active_mask(0x03).kind == DP_PG_SELECTION_AMBIGUOUS);

    assert(strcmp(dp_pg_id_to_asset(DP_PG_ID_0), "audio0.mp3") == 0);
    assert(strcmp(dp_pg_id_to_asset(DP_PG_ID_1), "audio1.mp3") == 0);
    assert(strcmp(dp_pg_id_to_asset(DP_PG_ID_2), "audio2.mp3") == 0);
    assert(strcmp(dp_pg_id_to_asset(DP_PG_ID_3), "audio3.mp3") == 0);
    assert(dp_pg_id_to_asset(DP_PG_ID_NONE) == 0);

    dp_pg_debounce_t debounce;
    dp_pg_debounce_init(&debounce);
    assert(dp_pg_debounce_update(&debounce, 0x0E, 10).kind == DP_PG_SELECTION_NONE);
    assert(dp_pg_debounce_update(&debounce, 0x0E, 20).kind == DP_PG_SELECTION_NONE);
    assert_single(dp_pg_debounce_update(&debounce, 0x0E, 20), DP_PG_ID_0, 0x01);

    assert(dp_pg_debounce_update(&debounce, 0x0C, 10).kind == DP_PG_SELECTION_SINGLE);
    dp_pg_selection_t ambiguous = dp_pg_debounce_update(&debounce, 0x0C, 40);
    assert(ambiguous.kind == DP_PG_SELECTION_AMBIGUOUS);
    assert(ambiguous.active_mask == 0x03);
}
