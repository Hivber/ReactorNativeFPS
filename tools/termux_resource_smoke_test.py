#!/usr/bin/env python3
"""Smoke-test direct GLB/glTF/buffer/texture downloads from the Termux loopback server."""
from __future__ import annotations

import argparse
import hashlib
import sys
import urllib.error
import urllib.parse
import urllib.request

REQUIRED = (
    "models/ak47.glb",
    "models/stone_axe.glb",
    "models/stone_pickaxe.glb",
    "models/m1911.glb",
    "models/barrel.glb",
    "models/vegetation/coconut_palm/coconut_palm.glb",
    "models/sakura_tree_01_-_low_poly_model.glb",
    "models/vegetation/quiver_tree/quiver_tree_02.bin",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_nor_gl_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_arm_2k.png",
    "textures/building/stone/stone_basecolor.png",
    "textures/building/stone/stone_normal_gl.png",
    "textures/building/stone/stone_roughness.png",
    "textures/building/stone/stone_arm.png",
    "textures/building/stone/stone_ao.png",
    "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg",
)


def fetch(base: str, path: str) -> tuple[bytes, int]:
    url = base.rstrip("/") + "/" + urllib.parse.quote(path, safe="/")
    request = urllib.request.Request(url, headers={"Accept-Encoding": "identity"})
    with urllib.request.urlopen(request, timeout=60) as response:
        data = response.read()
        declared = response.headers.get("Content-Length")
        if declared is not None and int(declared) != len(data):
            raise RuntimeError(f"Content-Length mismatch for {path}: {declared} != {len(data)}")
    if not data:
        raise RuntimeError(f"Empty runtime asset: {path}")
    return data, len(data)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", default="http://127.0.0.1:8080")
    parser.add_argument("--path", action="append", default=[],
                        help="Additional canonical runtime path to request")
    args = parser.parse_args()
    base = args.base.rstrip("/")
    if not base.startswith("http://127.0.0.1:"):
        raise SystemExit("Only the same-device 127.0.0.1 resource server is permitted.")

    try:
        request = urllib.request.Request(base + "/", method="HEAD")
        with urllib.request.urlopen(request, timeout=10) as response:
            if response.status != 200:
                raise RuntimeError(f"Server root returned HTTP {response.status}")

        # A manifest is intentionally not part of the direct-download protocol.
        try:
            urllib.request.urlopen(base + "/manifest.json", timeout=10)
        except urllib.error.HTTPError as error:
            if error.code != 404:
                raise RuntimeError(f"manifest.json should be absent (expected 404, got {error.code})")
        else:
            raise RuntimeError("Unexpected manifest endpoint: direct downloads must not depend on it")

        paths = list(dict.fromkeys(REQUIRED + tuple(args.path)))
        for index, path in enumerate(paths, 1):
            data, size = fetch(base, path)
            digest = hashlib.sha256(data).hexdigest()
            print(f"OK {index}/{len(paths)} {path} ({size} bytes, sha256={digest})")
        print(f"PASS: {len(paths)} direct asset requests succeeded; no manifest required.")
        return 0
    except (OSError, urllib.error.URLError, ValueError, RuntimeError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
