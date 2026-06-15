#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DP_PG_COUNT 4
#define DP_PG_ALL_MASK 0x0F

typedef enum {
    DP_PG_ID_0 = 0,
    DP_PG_ID_1,
    DP_PG_ID_2,
    DP_PG_ID_3,
    DP_PG_ID_NONE = -1,
} dp_pg_id_t;

typedef enum {
    DP_PG_SELECTION_NONE = 0,
    DP_PG_SELECTION_SINGLE,
    DP_PG_SELECTION_AMBIGUOUS,
} dp_pg_selection_kind_t;

typedef struct {
    dp_pg_selection_kind_t kind;
    dp_pg_id_t id;
    uint8_t active_mask;
} dp_pg_selection_t;

typedef struct {
    uint8_t stable_active_mask;
    uint8_t candidate_active_mask;
    uint32_t stable_elapsed_ms;
    bool initialized;
} dp_pg_debounce_t;

void dp_pg_debounce_init(dp_pg_debounce_t *ctx);
uint8_t dp_pg_levels_to_active_mask(uint8_t high_level_mask);
dp_pg_selection_t dp_pg_selection_from_active_mask(uint8_t active_mask);
dp_pg_selection_t dp_pg_debounce_update(dp_pg_debounce_t *ctx, uint8_t high_level_mask, uint32_t elapsed_ms);
const char *dp_pg_id_to_name(dp_pg_id_t id);
const char *dp_pg_id_to_asset(dp_pg_id_t id);

#ifdef __cplusplus
}
#endif
