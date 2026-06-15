# Feature Specification: Offline MP3 Playback

**Feature Branch**: `main`

**Created**: 2026-06-14

**Status**: Draft

**Input**: User description: "Create Spec 001 for esp32-dp-indedu: play one of four MP3 files stored in an ESP32 flash partition, selected by PG0..PG3. PG0 plays audio0.mp3, PG1 plays audio1.mp3, PG2 plays audio2.mp3, PG3 plays audio3.mp3. Product is offline, with no Wi-Fi, BLE, MQTT, HTTP, persistent NVS or OTA. Use approved ESP32 target, ESP-ADF audio stack, ES8311 codec, TPA3118D2DAP amplifier, mono output, maximum volume, fade-in and fade-out. Define safe boot, missing/corrupt file behavior, simultaneous input behavior, debounce, codec/I2S/decoder failure behavior, build and size validation, unit tests and board tests."

## Clarifications

### Session 2026-06-14

- Q: What electrical level means PG0..PG3 are active? → A: PG inputs are active-low; inactive state is high by pull-up.
- Q: What MP3 asset profile is valid for Spec 001? → A: Only mono 44.1 kHz MP3 files are valid.
- Q: What combined packaged size limit applies to audio0.mp3..audio3.mp3? → A: The four files combined must not exceed 1 MiB.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Play Selected Audio While Input Is Active (Priority: P1)

As a device operator, I want activating exactly one PG input to play its assigned local MP3 file so that the product produces the intended offline audio without any network, app or backend dependency.

**Why this priority**: This is the primary product behavior and the smallest useful slice of the feature.

**Independent Test**: Fully testable by booting the device, activating one debounced PG input at a time, and confirming the expected audio file is heard only while that input remains active.

**Acceptance Scenarios**:

1. **Given** the device has completed safe startup and no PG input is active, **When** PG0 is the only input active for at least 50 ms, **Then** the device plays `audio0.mp3` in mono at maximum configured volume with fade-in.
2. **Given** the device has completed safe startup and no PG input is active, **When** PG1, PG2 or PG3 is the only input active for at least 50 ms, **Then** the device plays `audio1.mp3`, `audio2.mp3` or `audio3.mp3` respectively with the same playback behavior.
3. **Given** one mapped audio file is playing because its PG input is active, **When** that input is no longer active for at least 50 ms, **Then** playback applies fade-out and stops.
4. **Given** a mapped audio file reaches its natural end while its PG input remains active, **When** the end is detected, **Then** the same file restarts from the beginning after preserving the normal fade behavior so audio remains active while the input remains active.

---

### User Story 2 - Boot Into A Safe Silent State (Priority: P1)

As an installer or operator, I want the device to stay silent during startup until it is ready, so that power-up never produces unintended noise or amplifier output.

**Why this priority**: Unsafe startup can produce audible artifacts and can stress downstream audio hardware.

**Independent Test**: Fully testable by powering the board repeatedly with no inputs and with one PG input already active, then confirming there is no audible output before the device is ready.

**Acceptance Scenarios**:

1. **Given** the device is powered from an off state, **When** startup begins, **Then** the amplifier is disabled or muted, the feedback LED is off, PG inputs are placed in a safe state, and no audible output is produced.
2. **Given** exactly one PG input is physically active during power-up, **When** startup completes, **Then** playback begins only after safe startup and debounce rules pass.
3. **Given** startup cannot validate the audio source or audio output path, **When** startup finishes with that failure, **Then** the device remains silent and emits a local diagnostic record.

---

### User Story 3 - Reject Ambiguous Input Selection (Priority: P2)

As an installer or operator, I want simultaneous PG inputs to be treated as ambiguous so that the device never plays the wrong message.

**Why this priority**: Playing the wrong file is more harmful than playing nothing when wiring or input timing is ambiguous.

**Independent Test**: Fully testable by holding two or more PG inputs active together and confirming no selected audio continues or starts.

**Acceptance Scenarios**:

1. **Given** no audio is playing, **When** two or more PG inputs are active for at least 50 ms, **Then** no audio starts and the device records an ambiguous-input diagnostic.
2. **Given** an audio file is playing, **When** another PG input also becomes active for at least 50 ms, **Then** playback fades out, stops, and the device records an ambiguous-input diagnostic.
3. **Given** multiple PG inputs were active, **When** the inputs settle to exactly one active PG input for at least 50 ms, **Then** the device may play the file mapped to that remaining input.

---

### User Story 4 - Fail Safely On Audio Asset Or Playback Faults (Priority: P2)

As a maintainer, I want missing, corrupt and unsupported audio assets or playback hardware faults to fail silently with useful local diagnostics so that the board is safe and diagnosable in the field.

**Why this priority**: The product has no remote diagnostics, so local fault behavior must be predictable and testable.

**Independent Test**: Fully testable by preparing flash audio assets or fault-injection cases that remove or corrupt files and by simulating playback, decoder or output-path failures.

**Acceptance Scenarios**:

1. **Given** a PG input selects a missing, corrupt or unsupported MP3 file, **When** playback is requested, **Then** the device does not emit unsafe audio, keeps or returns the amplifier to a safe state, and records a diagnostic identifying the selected file and failure class.
2. **Given** decoding fails during playback, **When** the failure is detected, **Then** playback stops safely, fade-out is attempted when possible, and a decoder-failure diagnostic is recorded.
3. **Given** codec or I2S output initialization or runtime playback fails, **When** the failure is detected, **Then** audible output is prevented or stopped and a local diagnostic distinguishes codec failure from I2S failure.
4. **Given** a prior failure occurred, **When** a later valid single PG selection is made and the audio path is available, **Then** the device retries normal playback without requiring network access or persistent configuration.

### Edge Cases

- PG input bounce or noise shorter than 50 ms MUST NOT start, stop or switch playback.
- If one valid PG input changes directly to another, playback MUST stop the old selection with fade-out before starting the new selection after debounce.
- If all PG inputs become inactive, playback MUST fade out and stop.
- If the flash audio partition cannot be found, mounted or read, the device MUST remain silent and report a local storage/audio-asset diagnostic.
- If any required file name differs from `audio0.mp3`, `audio1.mp3`, `audio2.mp3` or `audio3.mp3`, that file MUST be treated as missing for product behavior.
- If any required file is not a mono 44.1 kHz MP3 file, that file MUST be treated as an unsupported audio asset and fail safely.
- If the combined packaged size of `audio0.mp3`, `audio1.mp3`, `audio2.mp3` and `audio3.mp3` exceeds 1 MiB, planning or packaging acceptance MUST fail before firmware implementation is considered ready.
- Fade-in and fade-out SHOULD each target 200 ms unless a later specification changes the user-facing audio envelope.
- The current `sdkconfig` reports 2 MB flash while the approved module is `ESP32-WROOM-32E-N4`; `/speckit-plan` MUST resolve flash size and partition capacity before implementation.

## Firmware & Hardware Context *(mandatory for esp32-dp-indedu)*

**Target/MCU**: ESP-IDF `esp32`, ESP32-WROOM-32E-N4

**Hardware Contracts Affected**: Uses the approved GPIO, I2C, I2S, codec, amplifier and flash-audio contracts. No pinout, electrical function, codec, amplifier or I2S pin change is approved by this specification. The audio flash partition must be defined during planning without weakening approved boot safety or audio-file naming contracts.

**Input Mapping Impact**: Defines and preserves `PG0 -> audio0.mp3`, `PG1 -> audio1.mp3`, `PG2 -> audio2.mp3`, `PG3 -> audio3.mp3`.

**Audio Asset Impact**: Requires four mono 44.1 kHz MP3 files in a flash audio partition with exact names `audio0.mp3`, `audio1.mp3`, `audio2.mp3`, `audio3.mp3`; their combined packaged size must not exceed 1 MiB; defines missing, corrupt and unsupported asset behavior as safe silence with local diagnostics.

**Connectivity/Persistence/OTA**: Must remain offline with no Wi-Fi, BLE, MQTT, HTTP, persistent NVS or OTA behavior.

**Safe Boot Impact**: Requires amplifier disabled or muted, LED off, PG inputs safe, and no audible output until GPIO, flash asset lookup, codec, I2S and playback state are initialized.

**Validation Required**: `idf.py build`, `idf.py size`, unit tests for mapping/debounce/playback-state/diagnostic behavior, and real-board audio checks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The device MUST support exactly four product input selections: PG0, PG1, PG2 and PG3.
- **FR-002**: The device MUST map PG0 to `audio0.mp3`, PG1 to `audio1.mp3`, PG2 to `audio2.mp3` and PG3 to `audio3.mp3`.
- **FR-003**: The device MUST start playback only when exactly one PG input remains active for at least 50 ms.
- **FR-004**: The device MUST ignore input changes that do not remain stable for at least 50 ms.
- **FR-005**: The device MUST play the mapped MP3 while exactly one debounced PG input remains active.
- **FR-006**: The device MUST apply fade-in when playback starts, targeting 200 ms unless later amended.
- **FR-007**: The device MUST apply fade-out when playback stops, targeting 200 ms unless later amended.
- **FR-008**: The device MUST use mono playback at maximum configured volume.
- **FR-009**: The device MUST restart the same mapped file when it reaches natural end while its PG input remains active.
- **FR-010**: The device MUST stop playback when no PG input remains active after debounce.
- **FR-011**: The device MUST treat two or more simultaneously active debounced PG inputs as ambiguous and MUST NOT start a selected file in that state.
- **FR-012**: If ambiguous input occurs during playback, the device MUST fade out, stop playback and record a local diagnostic.
- **FR-013**: The device MUST remain silent during boot until safe startup and audio readiness conditions pass.
- **FR-014**: The device MUST fail safely for missing, corrupt or unsupported MP3 assets by preventing unsafe audio, preserving a safe amplifier state and recording a local diagnostic.
- **FR-015**: The device MUST fail safely for decoder, codec and I2S failures by stopping or preventing audio and recording diagnostics that distinguish the failure class.
- **FR-016**: The device MUST allow normal playback attempts after a recoverable failure when a later valid single PG selection is made.
- **FR-017**: The device MUST provide local diagnostic records for boot state, input selection, ambiguous input, flash asset lookup, playback lifecycle, fade-in, fade-out, decoder failure, codec failure, I2S failure and amplifier enable/disable failure.
- **FR-018**: The feature MUST be validated with build, size, unit-test and real-board checks before firmware implementation is considered complete.
- **FR-019**: PG0, PG1, PG2 and PG3 MUST be treated as active-low inputs, with inactive state high by pull-up.
- **FR-020**: The only valid audio asset profile for this feature MUST be mono 44.1 kHz MP3.
- **FR-021**: The combined packaged size of `audio0.mp3`, `audio1.mp3`, `audio2.mp3` and `audio3.mp3` MUST NOT exceed 1 MiB.

### Firmware Contract Requirements

- **FCR-001**: Feature MUST preserve approved pinout and electrical functions, or document owner-approved changes.
- **FCR-002**: Feature MUST preserve offline operation with no Wi-Fi, BLE, MQTT, HTTP, NVS persistence or OTA unless the constitution is amended.
- **FCR-003**: Feature MUST preserve `PG0 -> audio0.mp3`, `PG1 -> audio1.mp3`, `PG2 -> audio2.mp3`, `PG3 -> audio3.mp3` unless explicitly amended.
- **FCR-004**: Feature MUST define behavior for missing, corrupt or unsupported MP3 assets when audio playback is affected.
- **FCR-005**: Feature MUST preserve safe boot: no audible output until GPIO, flash asset lookup, codec, I2S and amplifier state are initialized.
- **FCR-006**: Feature MUST preserve the approved ES8311 codec and TPA3118D2DAP mono amplifier contract.
- **FCR-007**: Feature MUST require `/speckit-plan` to resolve flash partition sizing and audio asset packaging before implementation.

### Key Entities *(include if feature involves data)*

- **PG Input Selection**: One of PG0, PG1, PG2 or PG3 after debounce; active means the GPIO is low, inactive means high by pull-up, and each selection maps to exactly one audio asset.
- **Audio Asset**: A required local mono 44.1 kHz MP3 file stored in the flash audio partition; identified by exact file name, selected only through its mapped PG input, and part of the 1 MiB combined packaged size budget.
- **Playback State**: The user-visible audio state: silent, starting with fade-in, playing, stopping with fade-out, stopped after release, ambiguous input, or faulted.
- **Local Diagnostic Record**: A local observability event that identifies product state or failure class without requiring network access or persistent user configuration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In real-board validation, each of the four PG inputs plays only its mapped audio file in 100% of tested single-input attempts.
- **SC-002**: Playback starts within 500 ms after a single PG input remains active and ready for 50 ms, excluding the intended fade-in envelope.
- **SC-003**: Playback fades out and reaches silence within 500 ms after the active PG input is released and remains inactive for 50 ms.
- **SC-004**: Across at least 20 power cycles, the device produces no audible output before safe startup completes.
- **SC-005**: Across at least 20 ambiguous-input trials, no wrong mapped audio file starts or continues after ambiguity is accepted by debounce.
- **SC-006**: Missing, corrupt and unsupported audio assets each produce safe silence and a distinct local diagnostic in 100% of validation cases.
- **SC-007**: Decoder, codec and I2S fault validation each produce safe silence or controlled stop and a distinguishable local diagnostic.
- **SC-008**: Repeated play/stop cycles for each PG input complete without requiring network access, app interaction, persistent user configuration or power cycling.
- **SC-009**: Real-board validation verifies all four PG inputs activate playback only on low level and remain inactive on high level in 100% of tested attempts.
- **SC-010**: Asset validation accepts mono 44.1 kHz MP3 files within the 1 MiB combined budget and rejects non-matching profiles as unsupported in 100% of validation cases.

## Assumptions

- Product operation is local and offline; no user interaction beyond external PG inputs is required.
- The default debounce threshold is 50 ms for both activation and release.
- PG inputs are active-low and inactive-high by pull-up.
- Fade-in and fade-out target 200 ms unless later amended by an approved specification.
- Maximum configured volume is the intended product volume for this feature.
- Audio assets are mono 44.1 kHz MP3 files with a maximum combined packaged size of 1 MiB.
- If a selected file naturally ends while its input remains active, replaying the same file best matches the "while active" playback model.
- The active shell for later validation must export the documented `IDF_PATH` and `ADF_PATH` before running build and size commands.
- The current branch remains `main`; this specification directory is the active feature identifier for downstream Spec Kit commands.
- `/speckit-plan` must resolve the observed 2 MB flash setting against the approved ESP32-WROOM-32E-N4 module and the audio partition capacity needed for four MP3 assets.
