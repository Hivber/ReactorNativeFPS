#!/usr/bin/env python3
"""Verify the Termux loopback asset server, manifest, glTF closure and SHA-256."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import PurePosixPath

PREFIXES = ("models/", "environment/", "filament/", "hdri/", "textures/", "audio/", "vfx/")
REQUIRED = (
    "models/m1911.glb", "models/ak47.glb", "models/barrel.glb",
    "models/stone_axe.glb", "models/stone_pickaxe.glb",
    "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf",
    "models/vegetation/quiver_tree/quiver_tree_02.bin",
    "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg",
    "models/vegetation/coconut_palm/coconut_palm.glb",
    "models/sakura_tree_01_-_low_poly_model.glb",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_nor_gl_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_arm_2k.png",
    "filament/materials/bullet_hole.filamat",
    "filament/materials/stone_building.filamat",
    "filament/materials/building_preview.filamat",
    "filament/ibl/ibl_ibl.ktx", "filament/ibl/ibl_skybox.ktx",
    "textures/building/stone/stone_basecolor.png",
    "textures/building/stone/stone_normal_gl.png",
    "textures/building/stone/stone_roughness.png",
    "textures/building/stone/stone_arm.png",
    "textures/building/stone/stone_ao.png",
    "vfx/bullet_hole.png", "vfx/kenney/muzzle_01.png",
    "vfx/kenney/spark_04.png", "vfx/kenney/smoke_05.png",
    "audio/gunshot.wav", "audio/reload.mp3", "audio/dry_fire.mp3",
    "audio/footsteps.mp3", "audio/mining.mp3", "audio/chopping.mp3",
    "audio/building_hit.mp3",
)

def get_bytes(url: str, limit: int | None = None) -> bytes:
    request = urllib.request.Request(url, headers={"Accept-Encoding": "identity"})
    with urllib.request.urlopen(request, timeout=30) as response:
        data = response.read() if limit is None else response.read(limit + 1)
    if limit is not None and len(data) > limit:
        raise RuntimeError(f"Response exceeds {limit} bytes: {url}")
    return data

def safe_path(path: str) -> bool:
    p = PurePosixPath(path)
    return (bool(path) and not path.startswith("/") and "\\" not in path
            and all(part not in ("", ".", "..") for part in path.split("/"))
            and any(path.startswith(prefix) for prefix in PREFIXES))

def verify_file(base: str, path: str, entry: dict) -> None:
    url = base.rstrip("/") + "/" + urllib.parse.quote(path, safe="/")
    digest = hashlib.sha256()
    total = 0
    request = urllib.request.Request(url, headers={"Accept-Encoding": "identity"})
    with urllib.request.urlopen(request, timeout=60) as response:
        while True:
            block = response.read(1024 * 1024)
            if not block:
                break
            total += len(block)
            digest.update(block)
    if total != int(entry["size"]) or digest.hexdigest() != entry["sha256"]:
        raise RuntimeError(
            f"SIZE/SHA-256 mismatch: {path} bytes={total} sha256={digest.hexdigest()}"
        )

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", default="http://127.0.0.1:8080")
    parser.add_argument("--all", action="store_true",
                        help="download and SHA-256 verify every manifest entry")
    args = parser.parse_args()
    base = args.base.rstrip("/")
    if not base.startswith("http://127.0.0.1:"):
        raise SystemExit("Only the same-device 127.0.0.1 resource server is permitted.")
    try:
        raw = get_bytes(base + "/manifest.json", 8 * 1024 * 1024)
        manifest = json.loads(raw)
        if manifest.get("version") != 1 or not isinstance(manifest.get("files"), dict):
            raise RuntimeError("Invalid resource manifest version/shape")
        files = manifest["files"]
        for path, entry in files.items():
            if not safe_path(path):
                raise RuntimeError(f"Unsafe or unsupported manifest path: {path}")
            if not isinstance(entry, dict) or int(entry.get("size", 0)) <= 0:
                raise RuntimeError(f"Invalid manifest metadata: {path}")
            if not re.fullmatch(r"[0-9a-f]{64}", str(entry.get("sha256", ""))):
                raise RuntimeError(f"Invalid SHA-256 in manifest: {path}")
        missing = [path for path in REQUIRED if path not in files]
        if missing:
            raise RuntimeError("Required runtime resources missing:\n  " + "\n  ".join(missing))

        gltf_checked = 0
        for path in sorted(p for p in files if p.lower().endswith(".gltf")):
            document = json.loads(get_bytes(
                base + "/" + urllib.parse.quote(path, safe="/"), 16 * 1024 * 1024
            ))
            parent = str(PurePosixPath(path).parent)
            for section in ("buffers", "images"):
                for item in document.get(section, []):
                    uri = item.get("uri") if isinstance(item, dict) else None
                    if not uri or uri.startswith("data:"):
                        continue
                    parsed = urllib.parse.urlsplit(uri)
                    if parsed.scheme or parsed.netloc or "\\" in parsed.path:
                        raise RuntimeError(f"Unsafe glTF URI {uri!r} in {path}")
                    joined = PurePosixPath(parent, urllib.parse.unquote(parsed.path))
                    normalized = []
                    for part in joined.parts:
                        if part == "..":
                            if not normalized:
                                raise RuntimeError(f"glTF URI escapes resource root: {uri!r}")
                            normalized.pop()
                        elif part not in ("", "."):
                            normalized.append(part)
                    dependency = "/".join(normalized)
                    if dependency not in files:
                        raise RuntimeError(f"Missing glTF dependency {dependency!r} referenced by {path}")
                    gltf_checked += 1

        verify_paths = sorted(files) if args.all else list(REQUIRED)
        for index, path in enumerate(verify_paths, 1):
            verify_file(base, path, files[path])
            print(f"OK {index}/{len(verify_paths)} {path}")
        print(f"PASS: {len(files)} manifest entries, {gltf_checked} glTF dependencies, "
              f"{len(verify_paths)} SHA-256 downloads verified.")
        return 0
    except (OSError, urllib.error.URLError, json.JSONDecodeError, KeyError,
            TypeError, ValueError, RuntimeError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
