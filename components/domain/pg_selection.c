#include "domain/pg_selection.h"

#include <stddef.h>

void dp_pg_debounce_init(dp_pg_debounce_t *ctx)
{
    if (ctx == NULL) {
        return;
    }
    ctx->stable_active_mask = 0;
    ctx->candidate_active_mask = 0;
    ctx->stable_elapsed_ms = 0;
    ctx->initialized = true;
}

uint8_t dp_pg_levels_to_active_mask(uint8_t high_level_mask)
{
    return (uint8_t)((~high_level_mask) & DP_PG_ALL_MASK);
}

dp_pg_selection_t dp_pg_selection_from_active_mask(uint8_t active_mask)
{
    active_mask &= DP_PG_ALL_MASK;
    if (active_mask == 0) {
        return (dp_pg_selection_t) {
            .kind = DP_PG_SELECTION_NONE,
            .id = DP_PG_ID_NONE,
            .active_mask = 0,
        };
    }
    if ((active_mask & (uint8_t)(active_mask - 1U)) != 0) {
        return (dp_pg_selection_t) {
            .kind = DP_PG_SELECTION_AMBIGUOUS,
            .id = DP_PG_ID_NONE,
            .active_mask = active_mask,
        };
    }
    for (int i = 0; i < DP_PG_COUNT; ++i) {
        if ((active_mask & (uint8_t)(1U << i)) != 0) {
            return (dp_pg_selection_t) {
                .kind = DP_PG_SELECTION_SINGLE,
                .id = (dp_pg_id_t)i,
                .active_mask = active_mask,
            };
        }
    }
    return (dp_pg_selection_t) {
        .kind = DP_PG_SELECTION_NONE,
        .id = DP_PG_ID_NONE,
        .active_mask = 0,
    };
}

dp_pg_selection_t dp_pg_debounce_update(dp_pg_debounce_t *ctx, uint8_t high_level_mask, uint32_t elapsed_ms)
{
    if (ctx == NULL) {
        return dp_pg_selection_from_active_mask(0);
    }

    uint8_t active_mask = dp_pg_levels_to_active_mask(high_level_mask);
    if (!ctx->initialized) {
        ctx->stable_active_mask = active_mask;
        ctx->candidate_active_mask = active_mask;
        ctx->stable_elapsed_ms = 0;
        ctx->initialized = true;
        return dp_pg_selection_from_active_mask(ctx->stable_active_mask);
    }

    if (active_mask == ctx->stable_active_mask) {
        ctx->candidate_active_mask = active_mask;
        ctx->stable_elapsed_ms = 0;
        return dp_pg_selection_from_active_mask(ctx->stable_active_mask);
    }

    if (active_mask != ctx->candidate_active_mask) {
        ctx->candidate_active_mask = active_mask;
        ctx->stable_elapsed_ms = elapsed_ms;
        if (ctx->stable_elapsed_ms >= 50U) {
            ctx->stable_active_mask = ctx->candidate_active_mask;
            ctx->stable_elapsed_ms = 0;
        }
        return dp_pg_selection_from_active_mask(ctx->stable_active_mask);
    }

    ctx->stable_elapsed_ms += elapsed_ms;
    if (ctx->stable_elapsed_ms >= 50U) {
        ctx->stable_active_mask = ctx->candidate_active_mask;
        ctx->stable_elapsed_ms = 0;
    }

    return dp_pg_selection_from_active_mask(ctx->stable_active_mask);
}

const char *dp_pg_id_to_name(dp_pg_id_t id)
{
    switch (id) {
    case DP_PG_ID_0:
        return "PG0";
    case DP_PG_ID_1:
        return "PG1";
    case DP_PG_ID_2:
        return "PG2";
    case DP_PG_ID_3:
        return "PG3";
    default:
        return "NONE";
    }
}

const char *dp_pg_id_to_asset(dp_pg_id_t id)
{
    switch (id) {
    case DP_PG_ID_0:
        return "audio0.mp3";
    case DP_PG_ID_1:
        return "audio1.mp3";
    case DP_PG_ID_2:
        return "audio2.mp3";
    case DP_PG_ID_3:
        return "audio3.mp3";
    default:
        return NULL;
    }
}
