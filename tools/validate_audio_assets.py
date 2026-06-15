#!/usr/bin/env python3
"""Validate Spec 001 flash audio assets before hardware validation."""

from __future__ import annotations

import argparse
from pathlib import Path
from typing import Iterable


EXPECTED_FILES = ("audio0.mp3", "audio1.mp3", "audio2.mp3", "audio3.mp3")
MAX_COMBINED_BYTES = 1024 * 1024
MP3_FRAME_HEADER_SIZE = 4


class AssetError(Exception):
    """Validation failure with a user-facing message."""


def _syncsafe_to_int(raw: bytes) -> int:
    value = 0
    for byte in raw:
        value = (value << 7) | (byte & 0x7F)
    return value


def _skip_id3v2(data: bytes) -> int:
    if len(data) >= 10 and data[:3] == b"ID3":
        return 10 + _syncsafe_to_int(data[6:10])
    return 0


def _iter_frame_offsets(data: bytes, start: int) -> Iterable[int]:
    limit = len(data) - MP3_FRAME_HEADER_SIZE
    for offset in range(start, max(start, limit + 1)):
        if data[offset] == 0xFF and (data[offset + 1] & 0xE0) == 0xE0:
            yield offset


def _validate_mp3_profile(path: Path) -> None:
    data = path.read_bytes()
    start = _skip_id3v2(data)

    for offset in _iter_frame_offsets(data, start):
        header = int.from_bytes(data[offset : offset + MP3_FRAME_HEADER_SIZE], "big")
        version_id = (header >> 19) & 0x03
        layer = (header >> 17) & 0x03
        bitrate_index = (header >> 12) & 0x0F
        sample_rate_index = (header >> 10) & 0x03
        channel_mode = (header >> 6) & 0x03

        if version_id == 0x01 or layer == 0x00 or bitrate_index in (0x00, 0x0F) or sample_rate_index == 0x03:
            continue

        if version_id != 0x03 or layer != 0x01:
            raise AssetError(f"{path.name}: unsupported MPEG audio profile; expected MPEG-1 Layer III")
        if sample_rate_index != 0x00:
            raise AssetError(f"{path.name}: unsupported sample rate; expected 44.1 kHz")
        if channel_mode != 0x03:
            raise AssetError(f"{path.name}: unsupported channel mode; expected mono")
        return

    raise AssetError(f"{path.name}: no valid MP3 frame header found")


def validate_assets(audio_dir: Path) -> list[str]:
    messages: list[str] = []
    total = 0

    for filename in EXPECTED_FILES:
        path = audio_dir / filename
        if not path.is_file():
            raise AssetError(f"missing required asset: {path}")
        size = path.stat().st_size
        total += size
        _validate_mp3_profile(path)
        messages.append(f"{filename}: ok ({size} bytes)")

    if total > MAX_COMBINED_BYTES:
        raise AssetError(f"combined asset size {total} exceeds {MAX_COMBINED_BYTES} bytes")

    messages.append(f"combined_size: ok ({total}/{MAX_COMBINED_BYTES} bytes)")
    return messages


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate Spec 001 MP3 assets")
    parser.add_argument("--audio-dir", default="audio", type=Path, help="directory containing audio0.mp3..audio3.mp3")
    args = parser.parse_args()

    try:
        for message in validate_assets(args.audio_dir):
            print(message)
    except AssetError as exc:
        print(f"audio asset validation failed: {exc}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
