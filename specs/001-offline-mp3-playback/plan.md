# Implementation Plan: Offline MP3 Playback

**Branch**: `main` | **Date**: 2026-06-14 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/001-offline-mp3-playback/spec.md`

## Summary

Implement an offline ESP32 audio player that maps four active-low PG inputs to four local mono 44.1 kHz MP3 files stored in a flash FAT partition. The implementation will keep product behavior in testable domain/app code, isolate board GPIO/I2C/I2S/codec/amplifier details in platform/drivers/audio boundaries, and use an ESP-ADF pipeline `fatfs_stream -> mp3_decoder -> i2s_stream -> ES8311/TPA3118D2DAP` with safe boot, fade-in/fade-out, local diagnostics, and no connectivity or persistent product state.

## Technical Context

**Language/Version**: C for firmware components using ESP-IDF 5.3.2 (`dependencies.lock`, local IDF `v5.3.2-dirty`); ESP-ADF local tree `v2.7-dirty`

**Primary Dependencies**: ESP-IDF `esp_driver_gpio`, `esp_driver_i2c`, `esp_driver_i2s`, `esp_partition`, `fatfs`, `vfs`, `esp_timer`, `freertos`, `log`, `unity`; ESP-ADF `audio_pipeline`, `audio_stream` (`fatfs_stream`, `i2s_stream`), `esp-adf-libs` (`mp3_decoder`), `audio_hal` ES8311 support

**Storage/Data**: ESP32 4 MB flash configuration with custom `partitions.csv`; read-only FAT data partition named `audio` containing exact files `audio0.mp3`..`audio3.mp3`; combined packaged asset size <= 1 MiB; no product NVS persistence

**Testing**: `idf.py build`, `idf.py size`, unit tests for input mapping/debounce/state/diagnostic mapping/asset policy, and manual real-board audio checks

**Target Platform**: ESP-IDF target `esp32`, ESP32-WROOM-32E-N4, ES8311 codec, TPA3118D2DAP mono amplifier, approved board pins from constitution

**Project Type**: Offline ESP32 audio firmware using ESP-IDF plus ESP-ADF

**Performance Goals**: Debounce threshold 50 ms; playback starts within 500 ms after one valid input is stable and audio path is ready; fade-in and fade-out target 200 ms; repeated play/stop cycles do not leak pipeline resources

**Constraints**: No Wi-Fi, BLE, MQTT, HTTP, OTA or persistent product NVS; PG inputs active-low/inactive-high by pull-up; only mono 44.1 kHz MP3 assets are valid; maximum configured volume after fade-in; no audible output before safe boot completes; no `idf.py flash` or destructive device operation unless explicitly requested

**Scale/Scope**: Four PG inputs, four MP3 files, one selected playback at a time, one local board, serial/local diagnostics only

## Constitution Check

*GATE: Passed before Phase 0 research. Re-check after Phase 1 design.*

- Product scope remains an offline four-input flash-audio player.
- ESP-IDF target remains `esp32`; plan explicitly corrects current generated `sdkconfig` flash-size drift from 2 MB to the approved 4 MB module capacity.
- Approved GPIO/I2C/I2S/audio contracts remain unchanged; planned board support uses project-local code rather than editing ESP-ADF.
- PG mapping remains `PG0 -> audio0.mp3`, `PG1 -> audio1.mp3`, `PG2 -> audio2.mp3`, `PG3 -> audio3.mp3`.
- Flash audio partition impact is documented: custom FAT partition named `audio`, 0x140000 bytes, packaged assets <= 1 MiB.
- No Wi-Fi, BLE, MQTT, HTTP, product NVS persistence or OTA is introduced.
- Architecture separates input selection, flash asset lookup, GPIO/amplifier, board/codec/I2S, audio pipeline and app controller behavior.
- Validation plan includes `idf.py build`, `idf.py size`, unit tests and real-board audio checks.

## Project Structure

### Documentation (this feature)

```text
specs/001-offline-mp3-playback/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── audio-assets.md
│   ├── component-interfaces.md
│   └── hardware-io.md
└── tasks.md              # Created by /speckit-tasks, not this command
```

### Source Code (repository root)

```text
partitions.csv            # Custom 4 MB flash layout with audio FAT partition
audio/
├── audio0.mp3
├── audio1.mp3
├── audio2.mp3
└── audio3.mp3

main/
├── CMakeLists.txt
└── app_main.c            # Bootstraps platform, storage, audio and app controller

components/
├── app/                  # app_controller task, event routing and lifecycle
├── domain/               # pure input selection, debounce and playback state rules
├── diagnostics/          # stable local diagnostic codes and log mapping
├── drivers/              # PG inputs, LED.EN and AUDIO.EN control
├── storage/              # FAT audio partition mount and asset lookup/validation
├── audio/                # ESP-ADF player facade and pipeline lifecycle
└── platform/             # DPSound IndEdu board constants, ES8311/I2S/I2C setup

tests/
└── unit/                 # Host/Unity tests for pure rules and validation policy
```

**Structure Decision**: Use project-local components for board support and product behavior. Keep `app_main.c` small; it initializes safe platform state, constructs components, starts `app_controller`, and reports fatal init diagnostics. Do not modify ESP-IDF or ESP-ADF framework trees.

## Design Decisions

- **Flash/partitioning**: Switch to ESP32 4 MB flash and custom partition table:
  - `nvs,data,nvs,0x9000,0x6000` retained only as system-reserved space, not product persistence.
  - `phy_init,data,phy,0xf000,0x1000` retained for ESP-IDF compatibility.
  - `factory,app,factory,0x10000,0x240000` for firmware.
  - `audio,data,fat,0x250000,0x140000` for read-only audio assets.
  - Remaining flash after `0x390000` stays reserved for future growth.
- **Audio asset packaging**: Store files under project `audio/` and generate a FAT image with `fatfs_create_spiflash_image(audio audio FLASH_IN_PROJECT)`. Runtime mounts the partition read-only at `/audio` and never formats it on failure.
- **Input model**: Poll PG0..PG3 every 10 ms in the app controller loop, run a pure 50 ms debounce/state decision function, and avoid GPIO ISRs for this v1.
- **Playback model**: Exactly one stable active-low PG selection commands playback; no input or ambiguous input commands fade-out/stop; natural end restarts the same file while the input remains active.
- **Audio path**: Build one owned player facade over ESP-ADF. Pipeline order is `fatfs_stream -> mp3_decoder -> i2s_stream`; decoder music info must report 44.1 kHz mono before enabling audible output. No resampler is planned for v1.
- **Board/audio safety**: Configure GPIOs first with `AUDIO.EN` disabled and LED off. Initialize ES8311/I2S muted, start volume at 0, fade codec volume to maximum over 200 ms, and disable/mute amplifier after fade-out or on faults.
- **Diagnostics**: Define stable local diagnostic codes for boot, input, asset, decoder, codec, I2S, amplifier and memory/lifecycle faults. Logs include subsystem, code, file/input when safe, raw `esp_err_t` when available, and heap/stack context for audio failures.
- **Tasks model**: One app controller task owns product state and input sampling. ESP-ADF owns its pipeline element tasks. Audio events are translated to app/domain events; ADF callbacks never decide product behavior.

## Phase 0: Research Summary

See [research.md](research.md). All planning unknowns are resolved; no unresolved clarification markers remain.

## Phase 1: Design Artifacts

- Data model: [data-model.md](data-model.md)
- Hardware IO contract: [contracts/hardware-io.md](contracts/hardware-io.md)
- Audio asset contract: [contracts/audio-assets.md](contracts/audio-assets.md)
- Component interface contract: [contracts/component-interfaces.md](contracts/component-interfaces.md)
- Validation guide: [quickstart.md](quickstart.md)

## Post-Design Constitution Check

*GATE: Passed after Phase 1 design.*

- No constitutional contract is weakened.
- The only planned critical contract change is the partition/flash-size correction needed by the approved module and Spec 001; it is documented here and must be implemented through tasks generated from this plan.
- Connectivity, OTA and persistent product storage remain out of scope.
- Component boundaries preserve clean architecture and keep hardware/framework details outside domain logic.
- Validation covers build, size, unit tests and real-board audio behavior.

## Complexity Tracking

No constitution violations require justification.
