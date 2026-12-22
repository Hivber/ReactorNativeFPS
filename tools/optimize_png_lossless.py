#!/usr/bin/env python3
"""Pixel-exact PNG recompression for Android packaged assets.

Only replaces a PNG when the newly encoded file is smaller and its decoded
pixel bytes, dimensions, and mode are identical to the source.
"""
from __future__ import annotations

import argparse
import io
import os
import struct
import tempfile
from pathlib import Path

from PIL import Image, PngImagePlugin


def pnginfo_for(image: Image.Image) -> tuple[dict, PngImagePlugin.PngInfo | None]:
    info = image.info
    kwargs: dict = {}
    for key in ("icc_profile", "exif", "dpi", "transparency"):
        if key in info:
            kwargs[key] = info[key]

    chunks = PngImagePlugin.PngInfo()
    has_chunks = False
    if "gamma" in info:
        chunks.add(b"gAMA", struct.pack(">I", round(float(info["gamma"]) * 100000)))
        has_chunks = True
    if "srgb" in info:
        chunks.add(b"sRGB", bytes((int(info["srgb"]),)))
        has_chunks = True
    if "chromaticity" in info:
        chunks.add(b"cHRM", struct.pack(">8I", *(round(float(v) * 100000) for v in info["chromaticity"])))
        has_chunks = True
    for key, value in info.items():
        if isinstance(value, str) and key not in ("gamma", "srgb", "chromaticity"):
            chunks.add_text(key, value)
            has_chunks = True
    if has_chunks:
        kwargs["pnginfo"] = chunks
    return kwargs, chunks if has_chunks else None


def optimize(path: Path) -> tuple[int, int, bool]:
    original_size = path.stat().st_size
    with Image.open(path) as source:
        source.load()
        original_mode = source.mode
        original_size_px = source.size
        original_pixels = source.tobytes()
        save_kwargs, _ = pnginfo_for(source)
        output = io.BytesIO()
        source.save(output, format="PNG", optimize=True, compress_level=9, **save_kwargs)

    encoded = output.getvalue()
    if len(encoded) >= original_size:
        return original_size, original_size, False

    with Image.open(io.BytesIO(encoded)) as check:
        check.load()
        if check.mode != original_mode or check.size != original_size_px or check.tobytes() != original_pixels:
            raise RuntimeError(f"Pixel-exact verification failed: {path}")

    fd, temporary_name = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as target:
            target.write(encoded)
            target.flush()
            os.fsync(target.fileno())
        os.replace(temporary_name, path)
    finally:
        if os.path.exists(temporary_name):
            os.unlink(temporary_name)
    return original_size, len(encoded), True


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    files = sorted(p for p in args.root.rglob("*.png") if p.is_file())
    total_before = total_after = changed = 0
    for path in files:
        before, after, did_change = optimize(path)
        total_before += before
        total_after += after
        changed += int(did_change)
        if did_change:
            print(f"LOSSLESS {path}: {before:,} -> {after:,} bytes ({100 * (before-after) / before:.1f}% smaller)")
    saved = total_before - total_after
    percent = 100 * saved / total_before if total_before else 0.0
    print(f"PNG lossless optimization: {len(files)} files, {changed} rewritten, {total_before:,} -> {total_after:,} bytes, saved {saved:,} bytes ({percent:.1f}%).")
    print("Every rewritten PNG passed exact decoded-pixel verification.")


if __name__ == "__main__":
    main()
