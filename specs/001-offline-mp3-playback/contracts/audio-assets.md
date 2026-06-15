# Contract: Audio Assets

## Partition

- Label: `audio`
- Type/Subtype: `data,fat`
- Planned offset: `0x250000`
- Planned size: `0x140000`
- Runtime mount path: `/audio`
- Runtime access: read-only
- Packaging: generated from project `audio/` directory with `fatfs_create_spiflash_image(audio audio FLASH_IN_PROJECT)`

## Required Files

| File | Selected By | Required Profile |
|------|-------------|------------------|
| `audio0.mp3` | PG0 | MP3, mono, 44.1 kHz |
| `audio1.mp3` | PG1 | MP3, mono, 44.1 kHz |
| `audio2.mp3` | PG2 | MP3, mono, 44.1 kHz |
| `audio3.mp3` | PG3 | MP3, mono, 44.1 kHz |

Rules:
- File names are exact and case-sensitive.
- The four packaged files combined must not exceed 1 MiB.
- A missing file fails as `DP_DIAG_ASSET_MISSING`.
- A corrupt MP3 fails as `DP_DIAG_ASSET_CORRUPT`.
- A file outside the required MP3 profile fails as `DP_DIAG_ASSET_UNSUPPORTED`.
- Assets are never downloaded, rewritten or persisted by product firmware.
