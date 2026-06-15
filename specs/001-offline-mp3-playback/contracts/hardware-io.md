# Contract: Hardware IO

## PG Inputs

| Signal | GPIO | Active Level | Inactive State | Asset |
|--------|------|--------------|----------------|-------|
| PG0 | GPIO16 | Low | High by pull-up | `audio0.mp3` |
| PG1 | GPIO17 | Low | High by pull-up | `audio1.mp3` |
| PG2 | GPIO18 | Low | High by pull-up | `audio2.mp3` |
| PG3 | GPIO19 | Low | High by pull-up | `audio3.mp3` |

Rules:
- A selection is valid only when exactly one PG signal is active for at least 50 ms.
- Two or more active PG signals are ambiguous and must command safe silence.
- Input sampling and debounce must be testable without hardware.

## Audio And Control Pins

| Signal | GPIO | Contract |
|--------|------|----------|
| I2C.SCL | GPIO27 | ES8311 control bus |
| I2C.SDA | GPIO14 | ES8311 control bus |
| I2S.MCLK | GPIO0 | MCLK through R7 0R |
| I2S.BCLK | GPIO26 | I2S bit clock |
| I2S.WS | GPIO33 | I2S word select |
| I2S.DIN | GPIO25 | I2S data from ESP32 to codec |
| I2S.DOUT | GPIO32 | I2S data from codec to ESP32, reserved by board contract |
| AUDIO.EN | GPIO23 | TPA3118D2DAP enable/mute control |
| LED.EN | GPIO22 | Feedback LED control |

Safe-state rules:
- On boot, AUDIO.EN is disabled or muted before any audio subsystem starts.
- LED.EN is off during safe boot.
- Any codec/I2S/decoder/storage fault returns audible output to a safe state.
- GPIO/I2C/I2S pin contracts may not be changed by implementation tasks without updating Spec Kit artifacts first.
