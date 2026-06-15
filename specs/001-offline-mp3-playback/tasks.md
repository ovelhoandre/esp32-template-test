# Tasks: Offline MP3 Playback

**Input**: Design documents from `specs/001-offline-mp3-playback/`

**Prerequisites**: `plan.md`, `spec.md`, `research.md`, `data-model.md`, `contracts/`, `quickstart.md`

**Tests**: Required by Spec 001. Unit tests cover host-testable input mapping, debounce, state transitions, diagnostics and asset policy. Firmware gates require `idf.py build` and `idf.py size`. Real-board checks are required for boot silence, PG electrical behavior, audio playback, faults and repeated cycles.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested as an independent increment after shared setup and foundational contracts.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish project configuration, partitioning, asset packaging and validation scaffolding shared by all stories.

- [X] T001 Update ESP32 4 MB flash and custom partition defaults in `sdkconfig.defaults`
- [X] T002 Create the custom flash layout with `nvs`, `phy_init`, `factory` and `audio` FAT entries in `partitions.csv`
- [X] T003 Add FAT image packaging for partition label `audio` from the project `audio/` directory in `CMakeLists.txt`
- [X] T004 Create the audio asset directory instructions and required file contract in `audio/README.md`
- [X] T005 Create the unit-test harness entry point for domain and policy tests in `tests/unit/CMakeLists.txt` and `tests/unit/README.md`
- [X] T006 Update main component dependencies so `main/app_main.c` bootstraps through the app component in `main/CMakeLists.txt`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Define shared component boundaries, stable contracts and public APIs that every user story depends on.

**Critical**: No user story work should begin until this phase is complete.

- [X] T007 Create diagnostic code and log mapping component in `components/diagnostics/CMakeLists.txt`, `components/diagnostics/include/diagnostics/diag.h` and `components/diagnostics/diag.c`
- [X] T008 [P] Create approved board constants for GPIO, I2C, I2S, codec and amplifier contracts in `components/platform/CMakeLists.txt`, `components/platform/include/platform/board_config.h` and `components/platform/board_config.c`
- [X] T009 [P] Create PG input IDs, active-low mapping and asset mapping types in `components/domain/CMakeLists.txt`, `components/domain/include/domain/pg_selection.h` and `components/domain/pg_selection.c`
- [X] T010 [P] Create playback states, events and command types in `components/domain/include/domain/playback_state.h` and `components/domain/playback_state.c`
- [X] T011 [P] Create GPIO driver API for PG sampling, LED.EN and AUDIO.EN control in `components/drivers/CMakeLists.txt`, `components/drivers/include/drivers/board_io.h` and `components/drivers/board_io.c`
- [X] T012 [P] Create audio asset storage API for read-only FAT mount and lookup in `components/storage/CMakeLists.txt`, `components/storage/include/storage/audio_assets.h` and `components/storage/audio_assets.c`
- [X] T013 [P] Create ESP-ADF audio player facade API for pipeline lifecycle, fade and events in `components/audio/CMakeLists.txt`, `components/audio/include/audio/audio_player.h` and `components/audio/audio_player.c`
- [X] T014 [P] Create app controller API and lifecycle contract in `components/app/CMakeLists.txt`, `components/app/include/app/app_controller.h` and `components/app/app_controller.c`
- [X] T015 Wire component include paths and dependencies for app, domain, diagnostics, drivers, storage, audio and platform in `components/app/CMakeLists.txt`

**Checkpoint**: Foundation ready. User stories can now be implemented in priority order or by separate owners.

---

## Phase 3: User Story 1 - Play Selected Audio While Input Is Active (Priority: P1) - MVP

**Goal**: Activating exactly one debounced active-low PG input plays only its mapped local MP3 while the input remains active, with fade-in, fade-out and restart on natural end.

**Independent Test**: Boot with valid assets, activate PG0..PG3 one at a time, confirm each mapped file plays only while its input is active, release causes fade-out, and natural end restarts the same file while the input remains active.

### Tests for User Story 1

- [X] T016 [P] [US1] Add unit tests for PG0..PG3 active-low mapping and 50 ms debounce behavior in `tests/unit/test_pg_selection.c`
- [X] T017 [P] [US1] Add unit tests for single-selection playback, release stop and natural-end restart state transitions in `tests/unit/test_playback_state.c`
- [X] T018 [P] [US1] Add unit tests for valid asset filename mapping and combined-size policy in `tests/unit/test_audio_asset_policy.c`

### Implementation for User Story 1

- [X] T019 [P] [US1] Implement active-low PG bitmap mapping and 50 ms debounce logic in `components/domain/pg_selection.c`
- [X] T020 [P] [US1] Implement single-selection playback commands, release fade-out command and natural-end restart decision in `components/domain/playback_state.c`
- [X] T021 [US1] Implement required file lookup, selected asset path resolution and combined-size check in `components/storage/audio_assets.c`
- [X] T022 [US1] Implement PG sampling, LED.EN control and AUDIO.EN set-safe/set-enabled helpers in `components/drivers/board_io.c`
- [X] T023 [US1] Implement ES8311 I2C and I2S configuration using approved board constants in `components/platform/board_config.c`
- [X] T024 [US1] Implement ESP-ADF pipeline creation, start, stop, natural-end event translation and 200 ms fade-in/fade-out in `components/audio/audio_player.c`
- [X] T025 [US1] Implement 10 ms app controller polling and execution of start, stop and restart commands in `components/app/app_controller.c`
- [X] T026 [US1] Replace the deferred entry point with app controller bootstrap and checked return handling in `main/app_main.c`
- [X] T027 [US1] Emit selection, playback started, playback stopped and stream finished diagnostics through `components/diagnostics/diag.c`

**Checkpoint**: User Story 1 is playable and testable with valid mono 44.1 kHz MP3 assets.

---

## Phase 4: User Story 2 - Boot Into A Safe Silent State (Priority: P1)

**Goal**: Startup never produces unintended audio; amplifier and LED are safe before GPIO, storage, codec, I2S and playback state are ready.

**Independent Test**: Power-cycle the board with no PG active and with one PG already held low, confirm no audible output before readiness and confirm playback starts only after safe startup and debounce.

### Tests for User Story 2

- [X] T028 [P] [US2] Add unit tests for safe boot state, initialization ordering and fatal-startup silence in `tests/unit/test_safe_boot.c`
- [X] T029 [P] [US2] Add unit tests for power-up with a PG already active and delayed playback until ready in `tests/unit/test_app_controller_boot.c`

### Implementation for User Story 2

- [X] T030 [US2] Configure AUDIO.EN disabled, LED.EN off and PG inputs with pull-ups before audio initialization in `components/drivers/board_io.c`
- [X] T031 [US2] Implement app controller startup order for drivers, storage, platform, audio and domain state in `components/app/app_controller.c`
- [X] T032 [US2] Ensure codec/I2S initialization starts muted and cannot enable amplifier before asset and pipeline readiness in `components/audio/audio_player.c`
- [X] T033 [US2] Keep `main/app_main.c` small by reporting fatal app init failures without direct GPIO, storage or ADF logic in `main/app_main.c`
- [X] T034 [US2] Emit boot-safe, startup-ready and startup-failed diagnostics in `components/diagnostics/diag.c`

**Checkpoint**: User Story 2 is safe to validate on hardware once flashing is explicitly authorized.

---

## Phase 5: User Story 3 - Reject Ambiguous Input Selection (Priority: P2)

**Goal**: Two or more debounced active PG inputs never select or continue the wrong audio; playback fades out and local diagnostics identify the ambiguity.

**Independent Test**: Hold two or more PG inputs active from idle and during playback, confirm no wrong file starts or continues, then settle to one active PG and confirm normal selection can resume.

### Tests for User Story 3

- [X] T035 [P] [US3] Add unit tests for ambiguous debounced PG bitmaps from idle in `tests/unit/test_pg_selection.c`
- [X] T036 [P] [US3] Add unit tests for playing-to-ambiguous fade-out transition and recovery to a single selection in `tests/unit/test_playback_state.c`

### Implementation for User Story 3

- [X] T037 [US3] Implement ambiguous selection results for two or more active debounced PG inputs in `components/domain/pg_selection.c`
- [X] T038 [US3] Implement playback fade-out and stop command on ambiguous input while playing in `components/domain/playback_state.c`
- [X] T039 [US3] Execute ambiguous-input stop behavior and prevent new playback until a single stable input returns in `components/app/app_controller.c`
- [X] T040 [US3] Emit `DP_DIAG_INPUT_AMBIGUOUS` with active PG bitmap context in `components/diagnostics/diag.c`

**Checkpoint**: User Story 3 prevents wrong-message playback under simultaneous inputs.

---

## Phase 6: User Story 4 - Fail Safely On Audio Asset Or Playback Faults (Priority: P2)

**Goal**: Missing, corrupt or unsupported assets and decoder, codec, I2S or amplifier faults result in safe silence, distinct diagnostics and recovery on the next valid selection where possible.

**Independent Test**: Use missing/corrupt/unsupported files and injected decoder/codec/I2S failures, confirm no unsafe audio, distinct diagnostics and successful retry after a later valid selection.

### Tests for User Story 4

- [X] T041 [P] [US4] Add unit tests for missing, corrupt and unsupported asset diagnostic mapping in `tests/unit/test_audio_asset_policy.c`
- [X] T042 [P] [US4] Add unit tests for decoder, codec, I2S, amplifier and no-memory diagnostic mapping in `tests/unit/test_diagnostics.c`
- [X] T043 [P] [US4] Add unit tests for faulted-to-retry playback state recovery in `tests/unit/test_playback_state.c`

### Implementation for User Story 4

- [X] T044 [US4] Implement read-only FAT mount failure handling and no-format behavior for the `audio` partition in `components/storage/audio_assets.c`
- [X] T045 [US4] Implement asset status classification for missing names, oversized payloads and unsupported profile evidence in `components/storage/audio_assets.c`
- [X] T046 [US4] Validate MP3 decoder music info for mono 44.1 kHz before audible output and map unsupported profile or corrupt stream events in `components/audio/audio_player.c`
- [X] T047 [US4] Distinguish decoder, codec, I2S, amplifier and no-memory failures in audio-player event handling and init paths in `components/audio/audio_player.c`
- [X] T048 [US4] Stop, terminate, unregister and deinit ESP-ADF pipeline elements on every stop or fault path in `components/audio/audio_player.c`
- [X] T049 [US4] Implement recoverable fault handling so the next valid single PG selection can retry playback in `components/app/app_controller.c`
- [X] T050 [US4] Add local diagnostic detail fields for selected PG, asset, playback state and raw `esp_err_t` in `components/diagnostics/diag.c`

**Checkpoint**: User Story 4 fails safely and remains diagnosable without network or persistent state.

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Validate the complete feature, tighten documentation and record hardware-facing evidence.

- [X] T051 [P] Run the unit-test suite for `tests/unit/` and record command/results in `specs/001-offline-mp3-playback/quickstart.md`
- [X] T052 [P] Verify no Wi-Fi, BLE, MQTT, HTTP, persistent product NVS or OTA behavior was introduced using source search across `main/` and `components/`
- [X] T053 Run `idf.py set-target esp32` and `idf.py build` from the repository root and verify generated outputs under `build/`
- [X] T054 Run `idf.py size` from the repository root and verify the firmware fits the `factory` partition defined in `partitions.csv`
- [X] T055 Verify generated flash metadata reports 4 MB flash and `audio,data,fat,0x250000,0x140000` by inspecting `build/partition_table/partition-table.bin`
- [X] T056 Create a hardware validation evidence template for power cycles, PG mappings, fade-out, ambiguity, faults and repeated cycles in `specs/001-offline-mp3-playback/hardware-validation.md`
- [ ] T057 Execute authorized real-board validation scenarios and record results in `specs/001-offline-mp3-playback/hardware-validation.md`
- [X] T058 Run static Spec Kit marker checks and update any implementation notes in `specs/001-offline-mp3-playback/quickstart.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 Setup**: No dependencies.
- **Phase 2 Foundational**: Depends on Phase 1 and blocks all user stories.
- **Phase 3 US1**: Depends on Phase 2 and is the MVP behavior.
- **Phase 4 US2**: Depends on Phase 2 and should be validated before enabling real audio hardware in board tests.
- **Phase 5 US3**: Depends on Phase 2; can be implemented after or in parallel with US1/US2 if file ownership is coordinated.
- **Phase 6 US4**: Depends on Phase 2; benefits from US1 audio/storage integration but remains independently testable through fault injection and policy tests.
- **Phase 7 Polish**: Depends on all selected user stories.

### User Story Dependencies

- **US1 (P1)**: Core playback slice after foundation; no dependency on US3 or US4.
- **US2 (P1)**: Safe startup slice after foundation; no dependency on US3 or US4, but production hardware validation should include it with US1.
- **US3 (P2)**: Ambiguity behavior after foundation; integrates with US1 playback when available.
- **US4 (P2)**: Fault behavior after foundation; integrates with US1 storage/audio paths when available.

### Within Each User Story

- Write story tests first and confirm they fail before implementation.
- Implement pure domain and policy logic before hardware or ESP-ADF integration.
- Implement storage, drivers, platform and audio adapters before app controller orchestration.
- Emit diagnostics as part of each story, not as an afterthought.
- Validate each story independently before moving to the next priority.

---

## Parallel Opportunities

- T008, T009, T010, T011, T012, T013 and T014 can run in parallel after T007 if their public dependencies stay within the contracts.
- US1 tests T016, T017 and T018 can run in parallel.
- US2 tests T028 and T029 can run in parallel.
- US3 tests T035 and T036 can run in parallel.
- US4 tests T041, T042 and T043 can run in parallel.
- T051 and T052 can run in parallel after the selected implementation stories are complete.

## Parallel Example: User Story 1

```text
Task: T016 Add unit tests for PG0..PG3 active-low mapping and 50 ms debounce behavior in tests/unit/test_pg_selection.c
Task: T017 Add unit tests for single-selection playback, release stop and natural-end restart state transitions in tests/unit/test_playback_state.c
Task: T018 Add unit tests for valid asset filename mapping and combined-size policy in tests/unit/test_audio_asset_policy.c
```

## Parallel Example: User Story 2

```text
Task: T028 Add unit tests for safe boot state, initialization ordering and fatal-startup silence in tests/unit/test_safe_boot.c
Task: T029 Add unit tests for power-up with a PG already active and delayed playback until ready in tests/unit/test_app_controller_boot.c
```

## Parallel Example: User Story 3

```text
Task: T035 Add unit tests for ambiguous debounced PG bitmaps from idle in tests/unit/test_pg_selection.c
Task: T036 Add unit tests for playing-to-ambiguous fade-out transition and recovery to a single selection in tests/unit/test_playback_state.c
```

## Parallel Example: User Story 4

```text
Task: T041 Add unit tests for missing, corrupt and unsupported asset diagnostic mapping in tests/unit/test_audio_asset_policy.c
Task: T042 Add unit tests for decoder, codec, I2S, amplifier and no-memory diagnostic mapping in tests/unit/test_diagnostics.c
Task: T043 Add unit tests for faulted-to-retry playback state recovery in tests/unit/test_playback_state.c
```

---

## Implementation Strategy

### MVP First

1. Complete Phase 1 Setup.
2. Complete Phase 2 Foundational.
3. Complete Phase 3 US1.
4. Validate US1 with unit tests and a non-destructive build.
5. Treat US2 as required before any hardware demo that enables the amplifier.

### Production-Ready Increment

1. Add Phase 4 US2 before real-board audio validation.
2. Add Phase 5 US3 to prevent wrong-message playback under ambiguous inputs.
3. Add Phase 6 US4 to complete field-safe failure behavior.
4. Complete Phase 7 build, size and hardware evidence gates.

### Notes

- Do not change GPIO pinout, electrical levels, codec, I2S pins, amplifier control, partition layout or audio file names outside the active Spec Kit artifacts.
- Do not add Wi-Fi, BLE, MQTT, HTTP, persistent product NVS or OTA behavior.
- Do not run `idf.py flash`, `idf.py erase_flash` or destructive board operations unless explicitly authorized.
- Keep `app_main.c` as bootstrap only; product behavior belongs in `components/app`, `components/domain`, `components/storage`, `components/drivers`, `components/audio`, `components/platform` and `components/diagnostics`.
