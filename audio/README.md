# Audio Assets

Place the four product MP3 assets in this directory before building a release image:

- `audio0.mp3`
- `audio1.mp3`
- `audio2.mp3`
- `audio3.mp3`

Each file must be mono MP3 at 44.1 kHz. The combined packaged size of the four MP3 files must not exceed 1 MiB.

Before hardware validation, run:

```bash
python3 tools/validate_audio_assets.py --audio-dir audio
```
