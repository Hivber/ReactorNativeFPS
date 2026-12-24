#!/usr/bin/env python3
"""Validate external resources referenced by JSON glTF assets.

This is a dependency-free packaging check: every external buffer/image URI must
resolve to a regular file inside the selected asset root. Embedded data URIs and
bufferView-backed images are valid and need no filesystem lookup.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from urllib.parse import unquote, urlsplit


def validate_asset_root(asset_root: Path) -> int:
    root = asset_root.resolve()
    if not root.is_dir():
        print(f"ERROR: asset root is not a directory: {asset_root}")
        return 1

    gltf_files = sorted(
        path for path in root.rglob("*")
        if path.is_file() and path.suffix.lower() == ".gltf"
    )
    errors: list[str] = []
    checked_uris = 0

    for gltf_path in gltf_files:
        try:
            document = json.loads(gltf_path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as exc:
            errors.append(f"{gltf_path.relative_to(root)}: cannot parse JSON: {exc}")
            continue

        if not isinstance(document, dict):
            errors.append(f"{gltf_path.relative_to(root)}: glTF root must be a JSON object")
            continue

        asset = document.get("asset")
        version = asset.get("version") if isinstance(asset, dict) else None
        if version != "2.0":
            errors.append(
                f"{gltf_path.relative_to(root)}: expected glTF 2.0, got {version!r}"
            )

        for section in ("buffers", "images"):
            entries = document.get(section, [])
            if not isinstance(entries, list):
                errors.append(
                    f"{gltf_path.relative_to(root)}: '{section}' must be an array"
                )
                continue

            for index, entry in enumerate(entries):
                if not isinstance(entry, dict):
                    errors.append(
                        f"{gltf_path.relative_to(root)}: {section}[{index}] is not an object"
                    )
                    continue

                uri = entry.get("uri")
                if uri is None:
                    if section == "images" and "bufferView" in entry:
                        continue
                    if section == "buffers":
                        errors.append(
                            f"{gltf_path.relative_to(root)}: buffers[{index}] has no URI"
                        )
                    continue

                if not isinstance(uri, str) or not uri:
                    errors.append(
                        f"{gltf_path.relative_to(root)}: {section}[{index}] has an invalid URI"
                    )
                    continue

                if uri.startswith("data:"):
                    continue

                parsed = urlsplit(uri)
                decoded_path = unquote(parsed.path)
                if parsed.scheme or parsed.netloc or decoded_path.startswith("/"):
                    errors.append(
                        f"{gltf_path.relative_to(root)}: external URI must be relative: {uri!r}"
                    )
                    continue
                if chr(92) in decoded_path:
                    errors.append(
                        f"{gltf_path.relative_to(root)}: URI contains a backslash: {uri!r}"
                    )
                    continue

                target = (gltf_path.parent / decoded_path).resolve()
                try:
                    target.relative_to(root)
                except ValueError:
                    errors.append(
                        f"{gltf_path.relative_to(root)}: URI escapes asset root: {uri!r}"
                    )
                    continue

                checked_uris += 1
                if not target.is_file():
                    errors.append(
                        f"{gltf_path.relative_to(root)}: missing {section}[{index}] resource "
                        f"{uri!r} (resolved to {target.relative_to(root)})"
                    )
                    continue

                if section == "buffers":
                    declared_size = entry.get("byteLength")
                    if isinstance(declared_size, int) and declared_size < 0:
                        errors.append(
                            f"{gltf_path.relative_to(root)}: buffers[{index}] has negative byteLength"
                        )
                    elif isinstance(declared_size, int) and target.stat().st_size < declared_size:
                        errors.append(
                            f"{gltf_path.relative_to(root)}: buffer {uri!r} is "
                            f"{target.stat().st_size} bytes, but glTF declares {declared_size}"
                        )

    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        print(
            f"glTF asset validation failed: {len(errors)} error(s), "
            f"{len(gltf_files)} file(s), {checked_uris} external URI(s) checked."
        )
        return 1

    print(
        f"glTF asset validation passed: {len(gltf_files)} file(s), "
        f"{checked_uris} external URI(s) resolved."
    )
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "asset_root",
        nargs="?",
        type=Path,
        default=Path("app/src/main/assets"),
        help="root directory containing packaged glTF assets",
    )
    args = parser.parse_args()
    return validate_asset_root(args.asset_root)


if __name__ == "__main__":
    raise SystemExit(main())
