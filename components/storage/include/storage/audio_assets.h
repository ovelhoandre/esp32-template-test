#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "diagnostics/diag.h"
#include "domain/pg_selection.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DP_AUDIO_PARTITION_LABEL "audio"
#define DP_AUDIO_MOUNT_PATH "/audio"
#define DP_AUDIO_ASSET_PATH_MAX 64

typedef enum {
    DP_AUDIO_ASSET_PRESENT = 0,
    DP_AUDIO_ASSET_MISSING,
    DP_AUDIO_ASSET_CORRUPT,
    DP_AUDIO_ASSET_UNSUPPORTED,
    DP_AUDIO_ASSET_OVERSIZE,
    DP_AUDIO_ASSET_UNAVAILABLE,
} dp_audio_asset_status_t;

typedef struct {
    dp_pg_id_t selection;
    const char *filename;
    char path[DP_AUDIO_ASSET_PATH_MAX];
    size_t size_bytes;
    dp_audio_asset_status_t status;
    dp_diag_code_t diag_code;
} dp_audio_asset_t;

esp_err_t dp_audio_assets_mount(void);
esp_err_t dp_audio_assets_unmount(void);
esp_err_t dp_audio_assets_get(dp_pg_id_t selection, dp_audio_asset_t *out_asset);
esp_err_t dp_audio_assets_validate_required(size_t *out_combined_size, dp_diag_code_t *out_diag);
bool dp_audio_assets_combined_size_is_allowed(size_t combined_size);
dp_diag_code_t dp_audio_asset_status_to_diag(dp_audio_asset_status_t status);

#ifdef __cplusplus
}
#endif
