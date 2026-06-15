#include "diagnostics/diag.h"

#include <inttypes.h>
#include <stddef.h>

#include "esp_err.h"
#include "esp_log.h"

static const char *TAG = "diag";

const char *dp_diag_code_to_string(dp_diag_code_t code)
{
    switch (code) {
    case DP_DIAG_BOOT_SAFE:
        return "DP_DIAG_BOOT_SAFE";
    case DP_DIAG_STARTUP_READY:
        return "DP_DIAG_STARTUP_READY";
    case DP_DIAG_STARTUP_FAILED:
        return "DP_DIAG_STARTUP_FAILED";
    case DP_DIAG_INPUT_SELECTED:
        return "DP_DIAG_INPUT_SELECTED";
    case DP_DIAG_INPUT_AMBIGUOUS:
        return "DP_DIAG_INPUT_AMBIGUOUS";
    case DP_DIAG_ASSET_MISSING:
        return "DP_DIAG_ASSET_MISSING";
    case DP_DIAG_ASSET_UNSUPPORTED:
        return "DP_DIAG_ASSET_UNSUPPORTED";
    case DP_DIAG_ASSET_CORRUPT:
        return "DP_DIAG_ASSET_CORRUPT";
    case DP_DIAG_ASSET_OVERSIZE:
        return "DP_DIAG_ASSET_OVERSIZE";
    case DP_DIAG_FLASH_PARTITION_FAILED:
        return "DP_DIAG_FLASH_PARTITION_FAILED";
    case DP_DIAG_DECODER_FAILED:
        return "DP_DIAG_DECODER_FAILED";
    case DP_DIAG_CODEC_FAILED:
        return "DP_DIAG_CODEC_FAILED";
    case DP_DIAG_I2S_FAILED:
        return "DP_DIAG_I2S_FAILED";
    case DP_DIAG_AMP_FAILED:
        return "DP_DIAG_AMP_FAILED";
    case DP_DIAG_NO_MEMORY:
        return "DP_DIAG_NO_MEMORY";
    case DP_DIAG_PLAYBACK_STARTED:
        return "DP_DIAG_PLAYBACK_STARTED";
    case DP_DIAG_PLAYBACK_STOPPED:
        return "DP_DIAG_PLAYBACK_STOPPED";
    case DP_DIAG_STREAM_FINISHED:
        return "DP_DIAG_STREAM_FINISHED";
    case DP_DIAG_INTERNAL_ERROR:
        return "DP_DIAG_INTERNAL_ERROR";
    default:
        return "DP_DIAG_UNKNOWN";
    }
}

void dp_diag_emit(const dp_diag_record_t *record)
{
    if (record == NULL) {
        return;
    }

    const char *code = dp_diag_code_to_string(record->code);
    const char *subsystem = record->subsystem ? record->subsystem : "-";
    const char *selection = record->selection ? record->selection : "-";
    const char *asset = record->asset ? record->asset : "-";
    const char *state = record->state ? record->state : "-";
    const char *detail = record->technical_detail ? record->technical_detail : "-";
    const char *err_name = record->esp_error ? esp_err_to_name(record->esp_error) : "ESP_OK";

    switch (record->severity) {
    case DP_DIAG_SEVERITY_ERROR:
        ESP_LOGE(TAG, "%s subsystem=%s selection=%s asset=%s state=%s active=0x%02" PRIx32 " err=%s detail=%s",
                 code, subsystem, selection, asset, state, record->active_mask, err_name, detail);
        break;
    case DP_DIAG_SEVERITY_WARNING:
        ESP_LOGW(TAG, "%s subsystem=%s selection=%s asset=%s state=%s active=0x%02" PRIx32 " err=%s detail=%s",
                 code, subsystem, selection, asset, state, record->active_mask, err_name, detail);
        break;
    default:
        ESP_LOGI(TAG, "%s subsystem=%s selection=%s asset=%s state=%s active=0x%02" PRIx32 " err=%s detail=%s",
                 code, subsystem, selection, asset, state, record->active_mask, err_name, detail);
        break;
    }
}
