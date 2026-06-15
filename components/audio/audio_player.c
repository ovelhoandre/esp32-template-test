#include "audio/audio_player.h"

#include <stdlib.h>

#include "audio_element.h"
#include "audio_event_iface.h"
#include "audio_pipeline.h"
#include "drivers/board_io.h"
#include "esp_check.h"
#include "esp_log.h"
#include "fatfs_stream.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2s_stream.h"
#include "mp3_decoder.h"
#include "platform/board_config.h"

static const char *TAG = "audio_player";

struct dp_audio_player_t {
    audio_pipeline_handle_t pipeline;
    audio_element_handle_t fatfs;
    audio_element_handle_t decoder;
    audio_element_handle_t i2s;
    audio_event_iface_handle_t event_iface;
    dp_pg_id_t selection;
    bool running;
};

static void reset_pipeline_handles(dp_audio_player_handle_t handle)
{
    handle->pipeline = NULL;
    handle->fatfs = NULL;
    handle->decoder = NULL;
    handle->i2s = NULL;
    handle->event_iface = NULL;
    handle->running = false;
}

static esp_err_t cleanup_pipeline(dp_audio_player_handle_t handle)
{
    if (handle == NULL || handle->pipeline == NULL) {
        return ESP_OK;
    }

    audio_pipeline_stop(handle->pipeline);
    audio_pipeline_wait_for_stop(handle->pipeline);
    audio_pipeline_terminate(handle->pipeline);

    if (handle->event_iface != NULL) {
        audio_pipeline_remove_listener(handle->pipeline);
        audio_event_iface_destroy(handle->event_iface);
    }
    if (handle->fatfs != NULL) {
        audio_pipeline_unregister(handle->pipeline, handle->fatfs);
        audio_element_deinit(handle->fatfs);
    }
    if (handle->decoder != NULL) {
        audio_pipeline_unregister(handle->pipeline, handle->decoder);
        audio_element_deinit(handle->decoder);
    }
    if (handle->i2s != NULL) {
        audio_pipeline_unregister(handle->pipeline, handle->i2s);
        audio_element_deinit(handle->i2s);
    }
    audio_pipeline_deinit(handle->pipeline);
    reset_pipeline_handles(handle);
    return ESP_OK;
}

esp_err_t dp_audio_player_create(dp_audio_player_handle_t *out_handle)
{
    ESP_RETURN_ON_FALSE(out_handle != NULL, ESP_ERR_INVALID_ARG, TAG, "out_handle is null");
    dp_audio_player_handle_t handle = calloc(1, sizeof(*handle));
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_NO_MEM, TAG, "audio player alloc failed");
    handle->selection = DP_PG_ID_NONE;
    *out_handle = handle;
    return ESP_OK;
}

esp_err_t dp_audio_player_prepare(dp_audio_player_handle_t handle)
{
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_INVALID_ARG, TAG, "handle is null");
    ESP_RETURN_ON_ERROR(dp_board_codec_init_muted(), TAG, "codec init failed");
    ESP_RETURN_ON_ERROR(dp_board_io_set_amp(false), TAG, "amp safe failed");
    return ESP_OK;
}

static esp_err_t create_pipeline(dp_audio_player_handle_t handle, const char *path)
{
    audio_pipeline_cfg_t pipeline_cfg = DEFAULT_AUDIO_PIPELINE_CONFIG();
    handle->pipeline = audio_pipeline_init(&pipeline_cfg);
    ESP_RETURN_ON_FALSE(handle->pipeline != NULL, ESP_ERR_NO_MEM, TAG, "pipeline init failed");

    fatfs_stream_cfg_t fatfs_cfg = FATFS_STREAM_CFG_DEFAULT();
    fatfs_cfg.type = AUDIO_STREAM_READER;
    handle->fatfs = fatfs_stream_init(&fatfs_cfg);
    ESP_RETURN_ON_FALSE(handle->fatfs != NULL, ESP_ERR_NO_MEM, TAG, "fatfs stream init failed");

    mp3_decoder_cfg_t mp3_cfg = DEFAULT_MP3_DECODER_CONFIG();
    handle->decoder = mp3_decoder_init(&mp3_cfg);
    ESP_RETURN_ON_FALSE(handle->decoder != NULL, ESP_ERR_NO_MEM, TAG, "mp3 decoder init failed");

    i2s_stream_cfg_t i2s_cfg = I2S_STREAM_CFG_DEFAULT_WITH_TYLE_AND_CH(I2S_NUM_0, DP_AUDIO_SAMPLE_RATE_HZ,
                                                                       I2S_DATA_BIT_WIDTH_16BIT, AUDIO_STREAM_WRITER,
                                                                       I2S_SLOT_MODE_MONO);
    const dp_board_pins_t *pins = dp_board_pins();
    i2s_cfg.std_cfg.gpio_cfg.mclk = pins->i2s_mclk;
    i2s_cfg.std_cfg.gpio_cfg.bclk = pins->i2s_bclk;
    i2s_cfg.std_cfg.gpio_cfg.ws = pins->i2s_ws;
    i2s_cfg.std_cfg.gpio_cfg.dout = pins->i2s_din;
    i2s_cfg.std_cfg.gpio_cfg.din = pins->i2s_dout;
    i2s_cfg.use_alc = true;
    i2s_cfg.volume = -64;
    handle->i2s = i2s_stream_init(&i2s_cfg);
    ESP_RETURN_ON_FALSE(handle->i2s != NULL, ESP_ERR_NO_MEM, TAG, "i2s stream init failed");

    ESP_RETURN_ON_ERROR(audio_pipeline_register(handle->pipeline, handle->fatfs, "file"), TAG, "register file failed");
    ESP_RETURN_ON_ERROR(audio_pipeline_register(handle->pipeline, handle->decoder, "mp3"), TAG, "register mp3 failed");
    ESP_RETURN_ON_ERROR(audio_pipeline_register(handle->pipeline, handle->i2s, "i2s"), TAG, "register i2s failed");
    const char *tags[] = {"file", "mp3", "i2s"};
    ESP_RETURN_ON_ERROR(audio_pipeline_link(handle->pipeline, tags, 3), TAG, "pipeline link failed");
    ESP_RETURN_ON_ERROR(audio_element_set_uri(handle->fatfs, path), TAG, "set uri failed");

    audio_event_iface_cfg_t evt_cfg = AUDIO_EVENT_IFACE_DEFAULT_CFG();
    handle->event_iface = audio_event_iface_init(&evt_cfg);
    ESP_RETURN_ON_FALSE(handle->event_iface != NULL, ESP_ERR_NO_MEM, TAG, "event iface init failed");
    ESP_RETURN_ON_ERROR(audio_pipeline_set_listener(handle->pipeline, handle->event_iface), TAG, "set listener failed");
    return ESP_OK;
}

static esp_err_t fade_volume(dp_audio_player_handle_t handle, int start, int end)
{
    if (handle == NULL || handle->i2s == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    const int steps = 10;
    for (int i = 0; i <= steps; ++i) {
        int volume = start + ((end - start) * i) / steps;
        ESP_RETURN_ON_ERROR(i2s_alc_volume_set(handle->i2s, volume), TAG, "i2s fade step failed");
        ESP_RETURN_ON_ERROR(dp_board_codec_set_volume((volume + 64) * 100 / 64), TAG, "codec volume step failed");
        vTaskDelay(pdMS_TO_TICKS(DP_AUDIO_FADE_MS / steps));
    }
    return ESP_OK;
}

static dp_diag_code_t diag_for_element_error(dp_audio_player_handle_t handle, audio_event_iface_msg_t *msg)
{
    int status = (int)msg->data;
    if (msg->source == (void *)handle->fatfs) {
        return (status == AEL_STATUS_ERROR_OPEN) ? DP_DIAG_ASSET_MISSING : DP_DIAG_FLASH_PARTITION_FAILED;
    }
    if (msg->source == (void *)handle->decoder) {
        return (status == AEL_STATUS_ERROR_INPUT || status == AEL_STATUS_ERROR_PROCESS) ?
               DP_DIAG_ASSET_CORRUPT : DP_DIAG_DECODER_FAILED;
    }
    if (msg->source == (void *)handle->i2s) {
        return DP_DIAG_I2S_FAILED;
    }
    return DP_DIAG_DECODER_FAILED;
}

static bool is_element_error_status(int status)
{
    return status >= AEL_STATUS_ERROR_OPEN && status <= AEL_STATUS_ERROR_UNKNOWN;
}

static esp_err_t set_fault_status(dp_audio_player_handle_t handle, dp_audio_player_status_t *out_status,
                                  dp_diag_code_t diag_code)
{
    out_status->type = DP_AUDIO_PLAYER_EVENT_FAULT;
    out_status->diag_code = diag_code;
    (void)dp_audio_player_stop(handle, false);
    return ESP_OK;
}

esp_err_t dp_audio_player_play(dp_audio_player_handle_t handle, dp_pg_id_t selection, const char *path)
{
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_INVALID_ARG, TAG, "handle is null");
    ESP_RETURN_ON_FALSE(path != NULL, ESP_ERR_INVALID_ARG, TAG, "path is null");

    ESP_RETURN_ON_ERROR(cleanup_pipeline(handle), TAG, "cleanup before play failed");
    esp_err_t err = create_pipeline(handle, path);
    if (err != ESP_OK) {
        cleanup_pipeline(handle);
        return err;
    }

    handle->selection = selection;
    ESP_RETURN_ON_ERROR(dp_board_codec_set_mute(true), TAG, "codec mute failed");
    ESP_RETURN_ON_ERROR(dp_board_io_set_amp(false), TAG, "amp pre-play safe failed");
    ESP_RETURN_ON_ERROR(audio_pipeline_run(handle->pipeline), TAG, "pipeline run failed");
    handle->running = true;
    return ESP_OK;
}

esp_err_t dp_audio_player_stop(dp_audio_player_handle_t handle, bool fade)
{
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_INVALID_ARG, TAG, "handle is null");
    if (handle->pipeline == NULL) {
        ESP_RETURN_ON_ERROR(dp_board_io_set_amp(false), TAG, "amp off failed");
        return ESP_OK;
    }
    if (fade && handle->i2s != NULL) {
        esp_err_t fade_err = fade_volume(handle, 0, -64);
        if (fade_err != ESP_OK) {
            dp_diag_emit(&(dp_diag_record_t) {
                .code = DP_DIAG_CODEC_FAILED,
                .severity = DP_DIAG_SEVERITY_WARNING,
                .subsystem = "audio",
                .esp_error = fade_err,
                .technical_detail = "fade-out failed",
            });
        }
    }
    ESP_RETURN_ON_ERROR(dp_board_codec_set_mute(true), TAG, "codec mute failed");
    ESP_RETURN_ON_ERROR(dp_board_io_set_amp(false), TAG, "amp off failed");
    return cleanup_pipeline(handle);
}

esp_err_t dp_audio_player_poll(dp_audio_player_handle_t handle, uint32_t timeout_ms, dp_audio_player_status_t *out_status)
{
    ESP_RETURN_ON_FALSE(handle != NULL, ESP_ERR_INVALID_ARG, TAG, "handle is null");
    ESP_RETURN_ON_FALSE(out_status != NULL, ESP_ERR_INVALID_ARG, TAG, "out_status is null");
    *out_status = (dp_audio_player_status_t) {
        .type = DP_AUDIO_PLAYER_EVENT_NONE,
        .diag_code = DP_DIAG_INTERNAL_ERROR,
        .selection = handle->selection,
    };
    if (handle->event_iface == NULL) {
        return ESP_OK;
    }

    audio_event_iface_msg_t msg = {0};
    esp_err_t err = audio_event_iface_listen(handle->event_iface, &msg, pdMS_TO_TICKS(timeout_ms));
    if (err == ESP_ERR_TIMEOUT) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(err, TAG, "audio event listen failed");

    if (msg.source_type == AUDIO_ELEMENT_TYPE_ELEMENT && msg.source == (void *)handle->decoder &&
        msg.cmd == AEL_MSG_CMD_REPORT_MUSIC_INFO) {
        audio_element_info_t music_info = {0};
        audio_element_getinfo(handle->decoder, &music_info);
        ESP_LOGI(TAG, "music info: rate=%d bits=%d ch=%d", music_info.sample_rates, music_info.bits, music_info.channels);
        if (music_info.sample_rates != DP_AUDIO_SAMPLE_RATE_HZ || music_info.channels != DP_AUDIO_CHANNELS) {
            return set_fault_status(handle, out_status, DP_DIAG_ASSET_UNSUPPORTED);
        }
        audio_element_setinfo(handle->i2s, &music_info);
        if (i2s_stream_set_clk(handle->i2s, music_info.sample_rates, music_info.bits, music_info.channels) != ESP_OK) {
            return set_fault_status(handle, out_status, DP_DIAG_I2S_FAILED);
        }
        if (dp_board_codec_set_mute(false) != ESP_OK) {
            return set_fault_status(handle, out_status, DP_DIAG_CODEC_FAILED);
        }
        if (dp_board_io_set_amp(true) != ESP_OK) {
            return set_fault_status(handle, out_status, DP_DIAG_AMP_FAILED);
        }
        if (fade_volume(handle, -64, 0) != ESP_OK) {
            return set_fault_status(handle, out_status, DP_DIAG_CODEC_FAILED);
        }
        out_status->type = DP_AUDIO_PLAYER_EVENT_STARTED;
        out_status->diag_code = DP_DIAG_PLAYBACK_STARTED;
        return ESP_OK;
    }

    if (msg.source_type == AUDIO_ELEMENT_TYPE_ELEMENT && msg.cmd == AEL_MSG_CMD_REPORT_STATUS) {
        int status = (int)msg.data;
        if (is_element_error_status(status)) {
            return set_fault_status(handle, out_status, diag_for_element_error(handle, &msg));
        }
        if (msg.source == (void *)handle->i2s &&
            (status == AEL_STATUS_STATE_STOPPED || status == AEL_STATUS_STATE_FINISHED)) {
            out_status->type = DP_AUDIO_PLAYER_EVENT_FINISHED;
            out_status->diag_code = DP_DIAG_STREAM_FINISHED;
            cleanup_pipeline(handle);
            return ESP_OK;
        }
    }

    return ESP_OK;
}

esp_err_t dp_audio_player_destroy(dp_audio_player_handle_t handle)
{
    if (handle == NULL) {
        return ESP_OK;
    }
    dp_audio_player_stop(handle, false);
    dp_board_codec_deinit();
    free(handle);
    return ESP_OK;
}
