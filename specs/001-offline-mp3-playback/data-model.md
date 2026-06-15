# Data Model: Offline MP3 Playback

## PG Input Selection

**Purpose**: Represents the debounced product input state used to choose an audio file.

**Fields**:
- `id`: `PG0`, `PG1`, `PG2` or `PG3`
- `gpio`: GPIO16, GPIO17, GPIO18 or GPIO19
- `active_level`: low
- `inactive_level`: high by pull-up
- `stable_state`: active or inactive after 50 ms debounce
- `mapped_asset`: `audio0.mp3`, `audio1.mp3`, `audio2.mp3` or `audio3.mp3`

**Validation rules**:
- Exactly one active PG selection is valid for playback.
- Zero active selections means silence.
- Two or more active selections means ambiguous input and must not select audio.
- Bounces shorter than 50 ms must not change product state.

## Audio Asset

**Purpose**: Represents one required local MP3 file in the flash audio partition.

**Fields**:
- `asset_id`: `AUDIO0`..`AUDIO3`
- `filename`: exact file name `audio0.mp3`..`audio3.mp3`
- `partition_label`: `audio`
- `mount_path`: `/audio`
- `format`: MP3
- `channels`: mono
- `sample_rate_hz`: 44100
- `combined_budget`: all four packaged files <= 1 MiB
- `status`: present, missing, corrupt, unsupported or unavailable

**Validation rules**:
- File names are case-sensitive product contracts.
- Missing or wrong names fail as missing assets.
- Non-MP3, non-mono or non-44.1 kHz assets fail as unsupported assets.
- Combined packaged size above 1 MiB blocks planning/packaging acceptance.

## Playback State

**Purpose**: Captures user-visible audio behavior and drives safe transitions.

**States**:
- `BOOT_SAFE`: amplifier disabled/muted, LED off, PG inputs safe, no audible output.
- `IDLE`: system ready, no valid active selection.
- `STARTING`: valid selection accepted, asset/path validation in progress, output muted.
- `FADING_IN`: output path valid, volume ramping to maximum over 200 ms.
- `PLAYING`: selected asset audible at maximum configured volume.
- `FADING_OUT`: volume ramping to silence over 200 ms.
- `AMBIGUOUS`: multiple PG inputs active; no selected playback.
- `FAULTED`: recoverable fault recorded; output safe until next valid selection.

**Transitions**:
- `BOOT_SAFE -> IDLE` after GPIO, flash asset lookup, codec/I2S and playback state initialize.
- `IDLE -> STARTING` when exactly one PG input is active for 50 ms.
- `STARTING -> FADING_IN -> PLAYING` after asset and decoder music info match the contract.
- `PLAYING -> FADING_OUT -> IDLE` when active input is released for 50 ms.
- `PLAYING -> FADING_OUT -> AMBIGUOUS` when multiple inputs are active for 50 ms.
- `PLAYING -> STARTING` after natural end only if the same input remains active.
- Any active state -> `FAULTED` on missing/corrupt/unsupported asset, decoder, codec, I2S, amplifier or no-memory failure.
- `FAULTED -> STARTING` on a later valid single selection when prerequisites are available.

## Local Diagnostic Record

**Purpose**: Provides serial/local observability without network or persistent storage.

**Fields**:
- `code`: stable diagnostic code
- `subsystem`: boot, input, storage, audio, codec, i2s, amplifier or memory
- `severity`: info, warning or error
- `selection`: optional PG id
- `asset`: optional file name
- `state`: current playback state
- `esp_error`: optional raw `esp_err_t`
- `technical_detail`: short non-sensitive diagnostic text

**Required codes**:
- `DP_DIAG_BOOT_SAFE`
- `DP_DIAG_INPUT_SELECTED`
- `DP_DIAG_INPUT_AMBIGUOUS`
- `DP_DIAG_ASSET_MISSING`
- `DP_DIAG_ASSET_UNSUPPORTED`
- `DP_DIAG_ASSET_CORRUPT`
- `DP_DIAG_DECODER_FAILED`
- `DP_DIAG_CODEC_FAILED`
- `DP_DIAG_I2S_FAILED`
- `DP_DIAG_AMP_FAILED`
- `DP_DIAG_NO_MEMORY`
- `DP_DIAG_PLAYBACK_STARTED`
- `DP_DIAG_PLAYBACK_STOPPED`
- `DP_DIAG_STREAM_FINISHED`

## Board Audio Contract

**Purpose**: Captures immutable hardware settings consumed by platform/audio code.

**Fields**:
- `codec`: ES8311
- `amplifier`: TPA3118D2DAP
- `i2c_scl`: GPIO27
- `i2c_sda`: GPIO14
- `i2s_mclk`: GPIO0 through R7 0R
- `i2s_bclk`: GPIO26
- `i2s_ws`: GPIO33
- `i2s_din`: GPIO25
- `i2s_dout`: GPIO32
- `audio_enable`: GPIO23
- `led_enable`: GPIO22
- `sample_rate_hz`: 44100
- `bits_per_sample`: 16
- `channels`: mono

**Validation rules**:
- Board contract values must not change without owner-approved Spec Kit updates.
- AUDIO.EN must remain disabled or muted until the selected asset is validated and fade-in begins.
