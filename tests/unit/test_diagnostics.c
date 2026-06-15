#include <assert.h>
#include <string.h>

#include "diagnostics/diag.h"

void test_diagnostics(void)
{
    assert(strcmp(dp_diag_code_to_string(DP_DIAG_DECODER_FAILED), "DP_DIAG_DECODER_FAILED") == 0);
    assert(strcmp(dp_diag_code_to_string(DP_DIAG_CODEC_FAILED), "DP_DIAG_CODEC_FAILED") == 0);
    assert(strcmp(dp_diag_code_to_string(DP_DIAG_I2S_FAILED), "DP_DIAG_I2S_FAILED") == 0);
    assert(strcmp(dp_diag_code_to_string(DP_DIAG_AMP_FAILED), "DP_DIAG_AMP_FAILED") == 0);
    assert(strcmp(dp_diag_code_to_string(DP_DIAG_NO_MEMORY), "DP_DIAG_NO_MEMORY") == 0);
    assert(strcmp(dp_diag_code_to_string((dp_diag_code_t)999), "DP_DIAG_UNKNOWN") == 0);

    dp_diag_emit(&(dp_diag_record_t) {
        .code = DP_DIAG_INPUT_AMBIGUOUS,
        .severity = DP_DIAG_SEVERITY_WARNING,
        .subsystem = "test",
        .active_mask = 0x03,
        .technical_detail = "unit test",
    });
}
