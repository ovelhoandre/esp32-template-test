# Research: Offline MP3 Playback

## Decision: Use 4 MB flash with a custom audio FAT partition

**Rationale**: The approved module is ESP32-WROOM-32E-N4, while the current generated `sdkconfig` and build metadata still report 2 MB flash and a default 1 MB factory app partition. Spec 001 needs a flash audio partition for four MP3 assets. A 4 MB custom table with a 0x240000 factory app partition and a 0x140000 `audio` FAT partition gives room for ESP-ADF firmware growth, a 1 MiB asset budget plus FAT overhead, and future reserved space.

**Alternatives considered**:
- Keep 2 MB flash: rejected because it conflicts with the approved N4 module and leaves little/no safe room for firmware plus audio assets.
- OTA partition layout: rejected because OTA is explicitly out of scope.
- Remove all non-app partitions: rejected because retaining small system `nvs`/`phy_init` partitions is safer with ESP-IDF defaults, while product code will not use persistent NVS.

## Decision: Store audio assets in a read-only FAT partition

**Rationale**: The feature requires named files, missing-file behavior, size validation and simple factory packaging. ESP-IDF provides FAT image generation through `fatfs_create_spiflash_image`, and runtime can mount read-only with `esp_vfs_fat_spiflash_mount_ro`. This avoids formatting on device and supports ADF `fatfs_stream`.

**Alternatives considered**:
- SPIFFS: workable, but FAT has direct IDF support for read-only raw flash mounting and straightforward factory image semantics.
- ADF tone/embed flash stream: good for compiled-in tones, but less aligned with an explicit flash file partition and exact MP3 file names.
- Raw partition offsets: rejected because file lookup, missing-file diagnostics and factory asset replacement would be less maintainable.

## Decision: Use project-local custom board support for ES8311/I2S/amplifier

**Rationale**: The approved DPSound IndEdu pinout differs from ESP-ADF example boards. Board support must live in this repository so the firmware does not depend on local edits inside the ESP-ADF checkout. The platform/audio components will provide the board constants and initialization sequence for ES8311, I2C, I2S and AUDIO.EN.

**Alternatives considered**:
- Modify ESP-ADF `audio_board` examples: rejected by project policy.
- Reuse LyraT/LyraT Mini board config: rejected because pins and amplifier control do not match.
- Bypass ADF codec abstractions entirely: deferred unless ES8311 HAL integration proves insufficient during implementation.

## Decision: Poll PG inputs and debounce in pure domain logic

**Rationale**: Four 50 ms active-low inputs do not require ISR complexity. A 10 ms sampling cadence in the app controller is simple, testable and avoids doing product decisions in GPIO callbacks. The domain module can be unit-tested with input bitmaps and timestamps.

**Alternatives considered**:
- GPIO interrupt plus timer debounce: more responsive but unnecessary for a 50 ms debounce target and adds ISR constraints.
- ADF input key service: rejected because these are product PG inputs, not UI buttons, and direct domain ownership is clearer.

## Decision: Pipeline `fatfs_stream -> mp3_decoder -> i2s_stream`

**Rationale**: The asset contract is mono 44.1 kHz MP3, so no resampler is needed in v1. The decoder reports music info; playback should enable audible output only after the reported profile matches the contract. Pipeline ownership stays inside one audio component with explicit cleanup on every stop/fault path.

**Alternatives considered**:
- Add resampler/filter: rejected for v1 because unsupported profiles should fail safely rather than adapt.
- Recreate pipeline for every PG event without ownership rules: rejected because repeated play/stop cycles must not leak resources.
- Keep pipeline always running silently: deferred because it increases lifecycle complexity before hardware validation.

## Decision: Implement fade through codec volume plus amplifier gating

**Rationale**: The product needs maximum configured volume while still avoiding pops and unsafe boot audio. Starting muted, enabling the output path only after validation, ramping codec volume over 200 ms, then disabling/muting amplifier after fade-out matches the spec and keeps the amplifier safe on faults.

**Alternatives considered**:
- Digital PCM fade element: may be useful later, but codec-volume fade is simpler and sufficient for mono prompt playback.
- Hard amplifier enable/disable with no ramp: rejected because it risks audible artifacts.

## Decision: Use stable local diagnostics, not remote or persistent reporting

**Rationale**: The product is offline. Serial logs and unit-testable diagnostic codes are the field-observable contract. Diagnostics must distinguish missing file, unsupported asset, decoder failure, codec failure, I2S failure, ambiguous input, amplifier failure and memory/lifecycle failures.

**Alternatives considered**:
- Persist diagnostics to NVS: rejected because persistent NVS is out of scope.
- Add MQTT/app reporting: rejected because all connectivity is out of scope.
