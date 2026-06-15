#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DP_DIAG_BOOT_SAFE = 0,
    DP_DIAG_STARTUP_READY,
    DP_DIAG_STARTUP_FAILED,
    DP_DIAG_INPUT_SELECTED,
    DP_DIAG_INPUT_AMBIGUOUS,
    DP_DIAG_ASSET_MISSING,
    DP_DIAG_ASSET_UNSUPPORTED,
    DP_DIAG_ASSET_CORRUPT,
    DP_DIAG_ASSET_OVERSIZE,
    DP_DIAG_FLASH_PARTITION_FAILED,
    DP_DIAG_DECODER_FAILED,
    DP_DIAG_CODEC_FAILED,
    DP_DIAG_I2S_FAILED,
    DP_DIAG_AMP_FAILED,
    DP_DIAG_NO_MEMORY,
    DP_DIAG_PLAYBACK_STARTED,
    DP_DIAG_PLAYBACK_STOPPED,
    DP_DIAG_STREAM_FINISHED,
    DP_DIAG_INTERNAL_ERROR,
} dp_diag_code_t;

typedef enum {
    DP_DIAG_SEVERITY_INFO = 0,
    DP_DIAG_SEVERITY_WARNING,
    DP_DIAG_SEVERITY_ERROR,
} dp_diag_severity_t;

typedef struct {
    dp_diag_code_t code;
    dp_diag_severity_t severity;
    const char *subsystem;
    const char *selection;
    const char *asset;
    const char *state;
    int esp_error;
    uint32_t active_mask;
    const char *technical_detail;
} dp_diag_record_t;

const char *dp_diag_code_to_string(dp_diag_code_t code);
void dp_diag_emit(const dp_diag_record_t *record);

#ifdef __cplusplus
}
#endif
