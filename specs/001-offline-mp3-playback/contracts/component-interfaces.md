# Contract: Component Interfaces

This contract describes public component boundaries to guide `/speckit-tasks`.
Names are intended API names; final headers must preserve the behavior and
dependency direction even if exact C typedef names are adjusted during tasks.

## Domain

Owns pure rules for debounce, input selection and playback decisions.

Inputs:
- Raw PG bitmap sampled every 10 ms.
- Current playback state.
- Playback/audio events.

Outputs:
- Debounced selection: none, exactly one PG id, or ambiguous.
- Playback command: start selected asset, stop with fade-out, restart same asset, hold state or fault.
- Diagnostic code to emit when the decision requires one.

Constraints:
- No ESP-IDF, ESP-ADF, GPIO, I2S, codec, partition or filesystem headers.
- Unit tests must cover all input mappings, debounce edges and state transitions.

## Storage

Owns FAT partition mount and asset lookup.

Responsibilities:
- Mount partition `audio` at `/audio` read-only.
- Verify required exact file names exist.
- Compute combined packaged file size.
- Provide file paths for selected assets.
- Return storage/asset diagnostic codes without deciding product playback policy.

Constraints:
- No PG input or audio pipeline decisions.
- No formatting on mount failure.

## Drivers

Own PG input sampling, LED.EN and AUDIO.EN control.

Responsibilities:
- Configure PG0..PG3 as active-low inputs with inactive high by pull-up.
- Expose raw PG bitmap sampling.
- Set LED and amplifier output safe states.
- Report GPIO/amplifier control failures.

Constraints:
- No MP3 asset lookup.
- No ESP-ADF pipeline control.

## Platform

Owns DPSound IndEdu board constants and ES8311/I2C/I2S setup values.

Responsibilities:
- Provide the approved pin map to audio and driver components.
- Configure I2C on GPIO27/GPIO14.
- Configure I2S for 44.1 kHz, 16-bit, mono playback with MCLK on GPIO0.
- Keep board support inside the repository.

Constraints:
- Do not modify ESP-ADF framework tree files.

## Audio

Owns ESP-ADF pipeline lifecycle.

Responsibilities:
- Create, start, stop, terminate and deinit the playback pipeline.
- Pipeline order: `fatfs_stream -> mp3_decoder -> i2s_stream`.
- Validate decoder music info before enabling audible output.
- Apply 200 ms fade-in/fade-out around playback.
- Convert ADF events and low-level failures into stable app/domain events.
- Ensure cleanup on every error path.

Constraints:
- No PG debounce logic.
- No product decision logic inside ADF callbacks.

## App Controller

Owns runtime orchestration.

Responsibilities:
- Enter safe boot state first.
- Initialize drivers, storage, platform/audio and diagnostics in safe order.
- Poll PG inputs every 10 ms and pass samples to domain logic.
- Execute domain commands through storage/audio/drivers.
- Keep the product offline and avoid persistent product state.

Constraints:
- Must remain small enough that `app_main.c` is only bootstrap code.
