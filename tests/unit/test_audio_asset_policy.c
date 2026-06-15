#include <assert.h>

#include "platform/board_config.h"
#include "storage/audio_assets.h"

void test_audio_asset_policy(void)
{
    assert(DP_AUDIO_ASSET_BUDGET_BYTES == 1024U * 1024U);
    assert(dp_audio_assets_combined_size_is_allowed(DP_AUDIO_ASSET_BUDGET_BYTES));
    assert(!dp_audio_assets_combined_size_is_allowed(DP_AUDIO_ASSET_BUDGET_BYTES + 1U));

    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_PRESENT) == DP_DIAG_INPUT_SELECTED);
    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_MISSING) == DP_DIAG_ASSET_MISSING);
    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_CORRUPT) == DP_DIAG_ASSET_CORRUPT);
    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_UNSUPPORTED) == DP_DIAG_ASSET_UNSUPPORTED);
    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_OVERSIZE) == DP_DIAG_ASSET_OVERSIZE);
    assert(dp_audio_asset_status_to_diag(DP_AUDIO_ASSET_UNAVAILABLE) == DP_DIAG_FLASH_PARTITION_FAILED);

    dp_audio_asset_t asset = {0};
    assert(dp_audio_assets_get(DP_PG_ID_NONE, &asset) == ESP_ERR_INVALID_ARG);
    assert(dp_audio_assets_get(DP_PG_ID_0, 0) == ESP_ERR_INVALID_ARG);
    assert(dp_audio_assets_mount() == ESP_OK);
    assert(dp_audio_assets_get(DP_PG_ID_0, &asset) == ESP_ERR_NOT_FOUND);
    assert(asset.status == DP_AUDIO_ASSET_MISSING);
    assert(asset.diag_code == DP_DIAG_ASSET_MISSING);
    assert(dp_audio_assets_unmount() == ESP_OK);
}
