# Hardware Validation: Offline MP3 Playback

Date: pending
Board: ESP32-WROOM-32E-N4 with ES8311 and TPA3118D2DAP
Firmware build: pending authorized flash
Assets: pending `audio0.mp3`..`audio3.mp3`, mono 44.1 kHz MP3, combined <= 1 MiB

Host pre-check on 2026-06-14:
- `idf.py build` and `idf.py size` pass without flashing.
- `python3 tools/validate_audio_assets.py --audio-dir audio` is available for the exact asset/profile/size gate and currently fails because the MP3 assets are absent.
- No `audio/audio0.mp3`..`audio/audio3.mp3` files are currently present.
- No obvious ESP32 USB serial port was visible under `/dev/cu.*` or `/dev/tty.*`.
- No device flashing or monitor session was attempted.

## Authorization

- [ ] Human maintainer explicitly authorized `idf.py flash` or equivalent write.
- [ ] No `idf.py erase_flash` or destructive NVS/device operation requested.
- [ ] Four production validation MP3 files are present in `audio/`.

## Boot Safety

| Scenario | Expected | Result | Notes |
|----------|----------|--------|-------|
| 20 power cycles, no PG active | No audible output before startup ready; AUDIO.EN disabled/muted; LED off during safe boot | Pending | |
| Power-up with PG0 held low | No audio before startup ready and debounce completes | Pending | |
| Power-up with PG1 held low | No audio before startup ready and debounce completes | Pending | |
| Power-up with PG2 held low | No audio before startup ready and debounce completes | Pending | |
| Power-up with PG3 held low | No audio before startup ready and debounce completes | Pending | |

## PG Mapping And Playback

| Input | Expected Asset | Active Level | Result | Notes |
|-------|----------------|--------------|--------|-------|
| PG0 | `audio0.mp3` | Low | Pending | |
| PG1 | `audio1.mp3` | Low | Pending | |
| PG2 | `audio2.mp3` | Low | Pending | |
| PG3 | `audio3.mp3` | Low | Pending | |

## Stop And Ambiguity

| Scenario | Expected | Result | Notes |
|----------|----------|--------|-------|
| Release active PG | Fade-out and silence within 500 ms after debounce | Pending | |
| Two PGs active from idle | No playback, `DP_DIAG_INPUT_AMBIGUOUS` log | Pending | |
| Two PGs active during playback | Fade-out/stop, no wrong file continues | Pending | |
| Ambiguous settles to one PG | Normal playback resumes after debounce | Pending | |

## Fault Handling

| Fault | Expected | Result | Notes |
|-------|----------|--------|-------|
| Missing selected MP3 | Safe silence, `DP_DIAG_ASSET_MISSING`, later valid selection can retry | Pending | |
| Corrupt MP3 | Safe silence, corrupt/decoder diagnostic, later valid selection can retry | Pending | |
| Unsupported MP3 profile | Safe silence, `DP_DIAG_ASSET_UNSUPPORTED`, later valid selection can retry | Pending | |
| Codec/I2C failure injection | Safe silence, `DP_DIAG_CODEC_FAILED` | Pending | |
| I2S failure injection | Safe silence, `DP_DIAG_I2S_FAILED` | Pending | |
| Amplifier control failure injection | Safe silence or controlled stop, `DP_DIAG_AMP_FAILED` | Pending | |

## Endurance

| Scenario | Expected | Result | Notes |
|----------|----------|--------|-------|
| 100 PG0 play/stop cycles | No heap/resource degradation in logs | Pending | |
| 25 cycles per PG input | Correct file each time, fade-out each release | Pending | |
