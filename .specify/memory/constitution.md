<!--
Sync Impact Report
Version change: 1.0.0 -> 1.1.0
Modified principles:
- Hardware Contracts Are Stable -> Hardware And Audio Contracts Are Stable
- Spec First, Code Second -> Spec First For Firmware Contracts
- Field Diagnosability Is Required -> Local Observability Is Required
- Embedded Clean Architecture, Pragmatically Applied -> Embedded Clean Architecture, Pragmatically Applied
- Validation Before Done -> Build, Size And Unit Tests Before Done
Added sections:
- Product Scope
- Approved Hardware Contracts
- Audio And Flash Data Contracts
Removed sections:
- Cross-Platform Development as a standalone constitutional section; retained through templates and AGENTS.md.
Templates requiring updates:
- .specify/templates/plan-template.md: updated
- .specify/templates/spec-template.md: updated
- .specify/templates/tasks-template.md: updated
Runtime guidance requiring updates:
- AGENTS.md: updated
- README.md: updated
Follow-up TODOs:
- None
-->

# esp32-dp-indedu Constitution

## Core Principles

### I. Hardware And Audio Contracts Are Stable

GPIO pinout, electrical function, bootstrapping constraints, codec selection, I2S
pinout, amplifier control, flash partition layout and audio-file naming are project
contracts. They MUST NOT change without explicit owner approval, documented
rationale, impact analysis and validation plan in Spec Kit artifacts.

### II. Spec First For Firmware Contracts

Any change to playback behavior, GPIO usage, audio assets, flash partitions,
codec/I2S setup, amplifier enable/mute behavior or validation policy MUST go
through the Spec Kit flow before implementation. Documentation-only edits and
non-behavioral formatting MAY be done directly, but firmware behavior changes
MUST be specified, planned and broken into tasks before code is changed.

### III. Local Observability Is Required

This product has no network, backend or remote diagnostics in the current scope.
Firmware MUST still provide useful local serial logs and unit-testable states for
boot, input selection, flash-file lookup, decoder/playback lifecycle, fade-in,
fade-out, codec/I2S initialization and amplifier enable/disable failures.

### IV. Embedded Clean Architecture, Pragmatically Applied

Application/domain logic MUST remain separated from ESP-IDF/ESP-ADF
infrastructure details where practical. Input-to-audio selection rules belong in
application/domain code; flash asset lookup belongs in a storage/data boundary;
GPIO, I2C, I2S, codec and amplifier details belong in drivers/audio/platform
boundaries. Abstractions MUST reduce real coupling, improve tests or clarify
lifecycle.

### V. Build, Size And Unit Tests Before Done

Firmware changes are not done until `idf.py build`, `idf.py size` and applicable
unit tests pass, or the reason they could not run is explicitly reported.
Hardware-facing changes MUST also define real-board validation steps, even when
those steps remain pending.

## Product Scope

- Project name: `esp32-dp-indedu`
- Source template: `https://github.com/diponto/esp32-template.git`
- Main remote: `https://github.com/ovelhoandre/esp32-template-test.git`
- Firmware status: not implemented yet; `main/app_main.c` is only an empty ESP-IDF entry point.
- Target: ESP-IDF `esp32` for `ESP32-WROOM-32E-N4`.
- Purpose: play one of four MP3 files stored in ESP flash, selected by one of four external input pins.
- Connectivity: no Wi-Fi, BLE, MQTT, HTTP, backend or remote app contract in current scope.
- Persistence: no NVS state is required in current scope.
- OTA: not required in current scope.
- Security/TLS/credentials: not applicable in current scope; secrets still MUST NOT be committed.
- Local host environment uses `IDF_PATH=/Users/lopes/Workspace/Frameworks/Espressif/esp-idf` and `ADF_PATH=/Users/lopes/Workspace/Frameworks/Espressif/esp-adf`.

## Approved Hardware Contracts

The `DPSound IndEdu` rev `v1.1.0` schematic is reference evidence, but not by
itself the immutable board-revision contract. The approved contracts below are
normative for firmware until amended:

- MCU module: `ESP32-WROOM-32E-N4`.
- Audio codec: `ES8311`, I2C address annotated as `0x32`, `CE = 1`.
- Amplifier: `TPA3118D2DAP`, mono output, controlled by `AUDIO.EN`.
- I2C: `I2C.SCL` on GPIO27, `I2C.SDA` on GPIO14.
- I2S: `I2S.MCLK` on GPIO0 through `R7 0R`, `I2S.BCLK` on GPIO26,
  `I2S.WS` on GPIO33, `I2S.DIN` on GPIO25 and `I2S.DOUT` on GPIO32.
- Controls: `AUDIO.EN` on GPIO23, `LED.EN` on GPIO22.
- Inputs: `PG0` on GPIO16, `PG1` on GPIO17, `PG2` on GPIO18 and `PG3` on GPIO19.
- Programming UART: GPIO1/GPIO3 plus `ESP.EN` and `ESP.GPIO0`.
- Safe boot state: amplifier disabled or muted, feedback LED off, PG inputs
  configured safely, and no audible output until GPIO, codec, I2S, flash asset
  lookup and playback state are initialized.

## Audio And Flash Data Contracts

- Audio source: ESP flash partition containing the product audio files.
- Required asset names: `audio0.mp3`, `audio1.mp3`, `audio2.mp3`, `audio3.mp3`.
- Input mapping: `PG0 -> audio0.mp3`, `PG1 -> audio1.mp3`, `PG2 -> audio2.mp3`,
  `PG3 -> audio3.mp3`.
- Playback is mono.
- Playback uses maximum configured volume unless a future specification amends
  this contract.
- Playback MUST apply fade-in and fade-out.
- Audio file names, partition layout, fallback behavior for missing/corrupt MP3
  files and simultaneous-input behavior MUST be specified before implementation.

## Governance

This constitution supersedes informal project habits. `AGENTS.md` may add
operational guidance, but it MUST NOT weaken these principles.

The project owner or explicitly delegated maintainer MUST approve changes to
GPIO pinout, electrical function, target, codec, I2S pins, amplifier control,
flash partition layout, audio asset naming, playback behavior, validation gates,
connectivity scope, persistence scope or OTA scope. Approval MUST be recorded in
the active Spec Kit artifacts before implementation.

Versioning follows semantic versioning:

- MAJOR: removal or redefinition of a core principle, or a scope change that
  makes this no longer an offline four-input flash-audio product.
- MINOR: new principle, approved hardware/audio contract, validation gate or
  materially expanded governance.
- PATCH: wording, clarification or typo fixes that do not change obligations.

**Version**: 1.1.0 | **Ratified**: 2026-06-14 | **Last Amended**: 2026-06-14
