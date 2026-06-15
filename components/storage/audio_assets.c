#include "storage/audio_assets.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "esp_check.h"
#include "esp_vfs_fat.h"
#include "platform/board_config.h"

static const char *TAG = "audio_assets";
static bool s_mounted;

static esp_err_t stat_asset(const char *path, size_t *out_size)
{
    struct stat st = {0};
    if (stat(path, &st) != 0) {
        return ESP_ERR_NOT_FOUND;
    }
    if (out_size != NULL) {
        *out_size = (size_t)st.st_size;
    }
    return ESP_OK;
}

dp_diag_code_t dp_audio_asset_status_to_diag(dp_audio_asset_status_t status)
{
    switch (status) {
    case DP_AUDIO_ASSET_PRESENT:
        return DP_DIAG_INPUT_SELECTED;
    case DP_AUDIO_ASSET_MISSING:
        return DP_DIAG_ASSET_MISSING;
    case DP_AUDIO_ASSET_CORRUPT:
        return DP_DIAG_ASSET_CORRUPT;
    case DP_AUDIO_ASSET_UNSUPPORTED:
        return DP_DIAG_ASSET_UNSUPPORTED;
    case DP_AUDIO_ASSET_OVERSIZE:
        return DP_DIAG_ASSET_OVERSIZE;
    case DP_AUDIO_ASSET_UNAVAILABLE:
    default:
        return DP_DIAG_FLASH_PARTITION_FAILED;
    }
}

bool dp_audio_assets_combined_size_is_allowed(size_t combined_size)
{
    return combined_size <= DP_AUDIO_ASSET_BUDGET_BYTES;
}

esp_err_t dp_audio_assets_mount(void)
{
    if (s_mounted) {
        return ESP_OK;
    }

    const esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 4,
        .allocation_unit_size = 4096,
    };
    esp_err_t err = esp_vfs_fat_spiflash_mount_ro(DP_AUDIO_MOUNT_PATH, DP_AUDIO_PARTITION_LABEL, &mount_config);
    if (err != ESP_OK) {
        dp_diag_emit(&(dp_diag_record_t) {
            .code = DP_DIAG_FLASH_PARTITION_FAILED,
            .severity = DP_DIAG_SEVERITY_ERROR,
            .subsystem = "storage",
            .esp_error = err,
            .technical_detail = "read-only FAT mount failed",
        });
        return err;
    }
    s_mounted = true;
    return ESP_OK;
}

esp_err_t dp_audio_assets_unmount(void)
{
    if (!s_mounted) {
        return ESP_OK;
    }
    esp_err_t err = esp_vfs_fat_spiflash_unmount_ro(DP_AUDIO_MOUNT_PATH, DP_AUDIO_PARTITION_LABEL);
    if (err == ESP_OK) {
        s_mounted = false;
    }
    return err;
}

esp_err_t dp_audio_assets_get(dp_pg_id_t selection, dp_audio_asset_t *out_asset)
{
    ESP_RETURN_ON_FALSE(out_asset != NULL, ESP_ERR_INVALID_ARG, TAG, "out_asset is null");
    const char *filename = dp_pg_id_to_asset(selection);
    ESP_RETURN_ON_FALSE(filename != NULL, ESP_ERR_INVALID_ARG, TAG, "invalid PG selection");

    memset(out_asset, 0, sizeof(*out_asset));
    out_asset->selection = selection;
    out_asset->filename = filename;
    int written = snprintf(out_asset->path, sizeof(out_asset->path), "%s/%s", DP_AUDIO_MOUNT_PATH, filename);
    ESP_RETURN_ON_FALSE(written > 0 && written < (int)sizeof(out_asset->path), ESP_ERR_INVALID_SIZE, TAG, "asset path overflow");

    if (!s_mounted) {
        out_asset->status = DP_AUDIO_ASSET_UNAVAILABLE;
        out_asset->diag_code = dp_audio_asset_status_to_diag(out_asset->status);
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = stat_asset(out_asset->path, &out_asset->size_bytes);
    if (err != ESP_OK) {
        out_asset->status = DP_AUDIO_ASSET_MISSING;
        out_asset->diag_code = DP_DIAG_ASSET_MISSING;
        return err;
    }
    out_asset->status = DP_AUDIO_ASSET_PRESENT;
    out_asset->diag_code = DP_DIAG_INPUT_SELECTED;
    return ESP_OK;
}

esp_err_t dp_audio_assets_validate_required(size_t *out_combined_size, dp_diag_code_t *out_diag)
{
    size_t total = 0;
    for (int i = 0; i < DP_PG_COUNT; ++i) {
        dp_audio_asset_t asset = {0};
        esp_err_t err = dp_audio_assets_get((dp_pg_id_t)i, &asset);
        if (err != ESP_OK) {
            if (out_combined_size != NULL) {
                *out_combined_size = total;
            }
            if (out_diag != NULL) {
                *out_diag = asset.diag_code;
            }
            return err;
        }
        total += asset.size_bytes;
    }

    if (!dp_audio_assets_combined_size_is_allowed(total)) {
        if (out_combined_size != NULL) {
            *out_combined_size = total;
        }
        if (out_diag != NULL) {
            *out_diag = DP_DIAG_ASSET_OVERSIZE;
        }
        return ESP_ERR_INVALID_SIZE;
    }

    if (out_combined_size != NULL) {
        *out_combined_size = total;
    }
    if (out_diag != NULL) {
        *out_diag = DP_DIAG_INPUT_SELECTED;
    }
    return ESP_OK;
}
