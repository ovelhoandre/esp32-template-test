# Quickstart: Offline MP3 Playback Validation

## Prerequisites

- Load ESP-IDF and ESP-ADF environment before build validation:

```bash
export IDF_PATH=/Users/lopes/Workspace/Frameworks/Espressif/esp-idf
export ADF_PATH=/Users/lopes/Workspace/Frameworks/Espressif/esp-adf
. "$IDF_PATH/export.sh"
. "$ADF_PATH/export.sh"
```

- Do not run `idf.py flash`, `idf.py erase_flash` or other destructive device commands unless explicitly requested.
- Provide four validation assets under project `audio/`:

```text
audio/audio0.mp3
audio/audio1.mp3
audio/audio2.mp3
audio/audio3.mp3
```

Each asset must be MP3, mono, 44.1 kHz, and the combined packaged size must be <= 1 MiB.

Validate the exact file set, MP3 profile and combined size before flashing:

```bash
python3 tools/validate_audio_assets.py --audio-dir audio
```

## Static Checks

1. Confirm the active feature points to this directory:

```bash
.specify/scripts/bash/check-prerequisites.sh --json --paths-only
```

Expected: `FEATURE_SPEC` resolves to `specs/001-offline-mp3-playback/spec.md`.

2. Confirm the implementation plan has no unresolved clarifications:

```bash
rg "\\[(NEEDS[[:space:]]CLARIFICATION)\\]|T(ODO|BD)" specs/001-offline-mp3-playback --glob '!**/checklists/**'
```

Expected: no matches.

3. Confirm current generated config drift is corrected during implementation tasks:

```bash
rg "CONFIG_ESPTOOLPY_FLASHSIZE|CONFIG_PARTITION_TABLE" sdkconfig sdkconfig.defaults
```

Expected after implementation: 4 MB flash and custom `partitions.csv` are configured.

## Build And Size Validation

After `/speckit-implement` creates code and assets:

```bash
idf.py set-target esp32
idf.py build
idf.py size
```

Expected:
- Build completes without errors.
- Size output fits the planned factory app partition.
- Generated flash arguments report 4 MB flash.
- Generated partition table contains `audio,data,fat,0x250000,0x140000`.

## Unit Test Validation

Run the unit-test target created by implementation tasks.

```bash
export IDF_PATH=/Users/lopes/Workspace/Frameworks/Espressif/esp-idf
. "$IDF_PATH/export.sh"
cmake -S tests/unit -B tests/unit/build
cmake --build tests/unit/build
./tests/unit/build/dp_unit_tests
```

Expected unit coverage:
- PG0..PG3 map to `audio0.mp3`..`audio3.mp3`.
- Active-low sampling and inactive-high behavior.
- 50 ms debounce for activation and release.
- No active input -> stop/silence.
- Multiple active inputs -> ambiguous/silence.
- Natural end while active -> restart same asset.
- Missing/corrupt/unsupported assets map to distinct diagnostics.
- Playback state transitions and diagnostic mapping.

Observed on 2026-06-14:
- `cmake -S tests/unit -B tests/unit/build`: pass after loading ESP-IDF export for bundled CMake.
- `cmake --build tests/unit/build`: pass.
- `./tests/unit/build/dp_unit_tests`: `dp_unit_tests: PASS`.
- `idf.py set-target esp32 && idf.py build`: pass; app binary `0x5b4f0` after clean target setup.
- Final incremental `idf.py build`: pass; app binary `0x5b470`, factory partition `0x240000`, `0x1e4b90` free.
- `idf.py size`: pass; total image size `373768` bytes.
- `python3 tools/validate_audio_assets.py --audio-dir audio`: fails as expected until the four real MP3 assets are supplied; current failure is missing `audio/audio0.mp3`.
- `gen_esp32part.py build/partition_table/partition-table.bin`: confirms `audio,data,fat,0x250000,1280K`.
- `build/flash_args`: confirms `--flash_size 4MB` and `0x250000 audio.bin`.
- Source search across `main/` and project `components/` found no product use of forbidden connectivity, persistent NVS or OTA APIs:

```bash
rg -n "esp_wifi|esp_ble|esp_bt|esp_http|esp_https|esp_mqtt|mqtt_client|nvs_|esp_ota|http_stream|tcp_client_stream|wifi_service|bluetooth_service|ota_service|CONFIG_BT|CONFIG_WIFI" main components
```

Implementation notes:
- Real MP3 assets are not committed in this repository. With the current placeholder-only `audio/` directory, firmware builds and packages `audio.bin`, and runtime selection will fail safely with missing-asset diagnostics until `audio0.mp3`..`audio3.mp3` are supplied.
- The current host has `afconvert`/`say` but no `ffmpeg` or `lame`; local attempts to generate pure MP3 validation files with `afconvert` failed, so validation MP3 assets still need to be supplied externally.
- A non-destructive serial-device check found no obvious ESP32 USB serial port, only Bluetooth/debug-console devices.
- Real-board validation and flashing were not executed because destructive board operations require explicit authorization.

## Real-Board Validation

Use hardware only after explicit authorization to flash.

Expected scenarios:
- Across at least 20 power cycles, no audible output before safe startup completes.
- PG0, PG1, PG2 and PG3 each play only their mapped MP3 in 100% of tested attempts.
- Each PG input activates only when driven low and remains inactive when high.
- Releasing the active PG input fades out and reaches silence within 500 ms after debounce.
- Holding two or more PG inputs active produces no wrong audio and records ambiguous-input diagnostics.
- Missing, corrupt and unsupported assets each fail safely with distinct diagnostics.
- Decoder, codec and I2S fault injection each produces safe silence or controlled stop.
- Repeated play/stop cycles do not show heap/resource degradation in logs.
