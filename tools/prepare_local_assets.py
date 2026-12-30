#!/usr/bin/env python3
"""Prepare only GLB models and image textures for the Termux loopback server.

Default mode is read-only. --apply copies files without deleting or overwriting
user data. Non-GLB/non-texture runtime resources belong in the APK.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from pathlib import Path
from urllib.parse import unquote, urlsplit

IMAGE_SUFFIXES = (".png", ".jpg", ".jpeg", ".webp", ".tif", ".tiff")
MODEL_SUFFIXES = IMAGE_SUFFIXES + (".glb", ".gltf", ".bin")

# Explicit runtime allowlist. These are the only selected model-pack and
# candidate assets that the current FilamentGameView runtime references.
# Do not sweep the whole candidate directory: it also contains unused models.
DOWNLOAD_PATHS: dict[str, str] = {}
ALIASES: dict[str, tuple[str, ...]] = {
    "models/ak47.glb": ("ak-47.glb",),
    "models/stone_axe.glb": ("fiexed_-_stone_axe_free.glb",),
    "models/stone_pickaxe.glb": ("pickaxe_-_stone_ageprimal.glb",),
    "models/wooden_storage_box.glb": ("wooden_box存储.glb",),
}
MODEL_PACK: dict[str, str] = {
    "stone.glb": "stone.glb",
    "iron_ore_free.glb": "iron_ore_free.glb",
    "coal_burlap.glb": "coal_burlap.glb",
    "wooden_box.glb": "wooden_box.glb",
    "wooden_box存储.glb": "wooden_storage_box.glb",
    "fiexed_-_stone_axe_free.glb": "stone_axe.glb",
    "pickaxe_-_stone_ageprimal.glb": "stone_pickaxe.glb",
    "lowpoly_bonfire.glb": "lowpoly_bonfire.glb",
    "cliff_shrub_for_terrain.glb": "cliff_shrub_for_terrain.glb",
    "dry_grass.glb": "dry_grass.glb",
    "ak-47.glb": "ak47.glb",
}
EXTRA: dict[str, str] = {
    "assets/model-candidates/box.glb": "box.glb",
    "assets/model-candidates/batch-2/bazooka_rocket_launcher_low_poly.glb":
        "bazooka_rocket_launcher_low_poly.glb",
    "assets/model-candidates/batch-2/cc0_free_low_poly_military_crate.glb":
        "cc0_free_low_poly_military_crate.glb",
    "assets/model-candidates/batch-2/openable_crate__loot_box___chest.glb":
        "openable_crate__loot_box___chest.glb",
}
PINNED_DOWNLOAD: dict[str, tuple[int, str]] = {}
REQUIRED = (
    "models/ak47.glb", "models/stone_axe.glb", "models/stone_pickaxe.glb",
    "models/m1911.glb", "models/barrel.glb",
    "models/vegetation/coconut_palm/coconut_palm.glb",
    "models/sakura_tree_01_-_low_poly_model.glb",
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

def is_external_asset_path(path: str) -> bool:
    suffix = Path(path).suffix.lower()
    if path.startswith("models/"):
        return suffix in MODEL_SUFFIXES
    return path.startswith(("environment/", "textures/")) and suffix in IMAGE_SUFFIXES

def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()

def inside(path: Path, root: Path) -> bool:
    try:
        path.resolve(strict=True).relative_to(root.resolve(strict=True))
        return path.is_file()
    except (OSError, ValueError):
        return False

def index_download(download: Path) -> dict[str, list[Path]]:
    result: dict[str, list[Path]] = {}
    if not download.is_dir():
        return result
    for path in download.rglob("*"):
        if path.is_file() and not path.is_symlink():
            result.setdefault(path.name, []).append(path)
    return result

def choose_download(target: str, download: Path, index: dict[str, list[Path]]) -> Path | None:
    explicit = DOWNLOAD_PATHS.get(target)
    if explicit:
        candidate = download / explicit
        if inside(candidate, download):
            return candidate
        return None
    names = (Path(target).name,) + ALIASES.get(target, ())
    matches: list[Path] = []
    for name in names:
        matches.extend(index.get(name, []))
    unique = sorted(set(matches))
    if len(unique) > 1:
        raise RuntimeError(
            f"Ambiguous Download source for {target}: " +
            ", ".join(str(p.relative_to(download)) for p in unique)
        )
    return unique[0] if unique else None

def resolve_uri(source_gltf: Path, uri: str, roots: tuple[Path, ...], indexes: dict[Path, dict[str, list[Path]]]) -> Path:
    parsed = urlsplit(uri)
    decoded = unquote(parsed.path)
    if parsed.scheme or parsed.netloc or not decoded or decoded.startswith("/") or "\\" in decoded:
        raise RuntimeError(f"Unsafe external glTF URI {uri!r} in {source_gltf}")
    source_root = next((root for root in roots if source_gltf.is_relative_to(root)), None)
    if source_root is None:
        raise RuntimeError(f"glTF source is outside approved roots: {source_gltf}")
    candidate = (source_gltf.parent / decoded).resolve()
    if inside(candidate, source_root):
        return candidate
    basename = Path(decoded).name
    matches = indexes.get(source_root, {}).get(basename, [])
    unique = sorted(set(p for p in matches if inside(p, source_root)))
    if len(unique) != 1:
        raise RuntimeError(
            f"Cannot resolve glTF dependency {uri!r} within source root {source_root}; matches={unique}"
        )
    return unique[0]

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--destination", type=Path, default=Path.home() / "ReactorNativeFPS-Assets")
    parser.add_argument("--download", type=Path, default=None,
                        help="Download source directory; defaults to DESTINATION/Download")
    parser.add_argument("--apply", action="store_true", help="copy files; otherwise dry-run only")
    args = parser.parse_args()

    repo = args.repo.expanduser().resolve()
    destination = args.destination.expanduser().resolve()
    download = (args.download or destination / "Download").expanduser().resolve()
    assets = repo / "app" / "src" / "main" / "assets"
    if not assets.is_dir():
        raise FileNotFoundError(f"Repository asset source missing: {assets}")

    download_index = index_download(download)
    roots = (download, assets, repo / "assets" / "model-pack", repo / "assets" / "model-candidates")
    indexes = {root: index_download(root) for root in roots if root.is_dir()}
    plan: dict[Path, Path] = {}

    # Only GLB models and image textures are copied to the loopback server.
    # Audio, VFX, Filament binaries/IBL, HDR sources and other runtime files
    # remain packaged inside the APK. Download originals stay untouched.
    targets: dict[str, Path] = {}
    for source in sorted(assets.rglob("*")):
        if source.is_file() and source.name != "manifest.json":
            relative = source.relative_to(assets).as_posix()
            if is_external_asset_path(relative):
                targets[relative] = source
    for source_name, target_name in MODEL_PACK.items():
        targets[f"models/{target_name}"] = repo / "assets" / "model-pack" / source_name
    for source_name, target_name in EXTRA.items():
        targets[f"models/{target_name}"] = repo / source_name

    for relative, fallback in targets.items():
        source = choose_download(relative, download, download_index)
        if source is not None and relative in PINNED_DOWNLOAD:
            expected_size, expected_hash = PINNED_DOWNLOAD[relative]
            actual_size = source.stat().st_size
            actual_hash = sha256(source)
            if actual_size != expected_size or actual_hash != expected_hash:
                raise RuntimeError(
                    f"Verified Download asset mismatch for {relative}: "
                    f"size={actual_size}, sha256={actual_hash}"
                )
            print(f"PINNED DOWNLOAD VERIFIED {relative} ({actual_size} bytes)")
        if source is None:
            source = fallback
        if not source.is_file():
            print(f"MISSING SOURCE {relative} (repo fallback: {fallback})")
            continue
        plan[destination / relative] = source

    # Close every JSON glTF dependency graph. URI targets retain the exact
    # relative path expected by the glTF document.
    queue = [(target, source) for target, source in plan.items() if source.suffix.lower() == ".gltf"]
    seen: set[Path] = set()
    while queue:
        target_gltf, source_gltf = queue.pop()
        if source_gltf in seen:
            continue
        seen.add(source_gltf)
        document = json.loads(source_gltf.read_text(encoding="utf-8"))
        for section in ("buffers", "images"):
            for entry in document.get(section, []):
                uri = entry.get("uri") if isinstance(entry, dict) else None
                if not uri or uri.startswith("data:"):
                    continue
                dependency = resolve_uri(source_gltf, uri, roots, indexes)
                parsed = urlsplit(uri)
                target_dependency = (target_gltf.parent / unquote(parsed.path)).resolve()
                try:
                    target_dependency.relative_to(destination)
                except ValueError as exc:
                    raise RuntimeError(f"glTF dependency escapes destination: {uri}") from exc
                if target_dependency in plan and sha256(plan[target_dependency]) != sha256(dependency):
                    raise RuntimeError(f"Dependency collision at {target_dependency}")
                plan[target_dependency] = dependency
                if dependency.suffix.lower() == ".gltf":
                    queue.append((target_dependency, dependency))

    missing_required = [name for name in REQUIRED
                        if destination / name not in plan
                        and not (destination / name).is_file()]
    conflicts: list[Path] = []
    copied = unchanged = 0
    for target, source in sorted(plan.items(), key=lambda item: str(item[0])):
        if not inside(source, next(root for root in roots if source.is_relative_to(root))):
            raise RuntimeError(f"Source escaped allowed roots: {source}")
        if target.exists():
            if not target.is_file():
                raise RuntimeError(f"Destination is not a regular file: {target}")
            if sha256(target) != sha256(source):
                conflicts.append(target)
                print(f"CONFLICT (not overwritten) {target}")
            else:
                unchanged += 1
                print(f"UNCHANGED {target}")
        else:
            copied += 1
            print(f"COPY {source} -> {target}")
            if args.apply:
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(source, target)

    for name in missing_required:
        print(f"MISSING REQUIRED {name}")
    if conflicts:
        print(f"STOP: {len(conflicts)} destination conflict(s); no conflicting file was overwritten.")
        return 3
    if missing_required:
        print(f"STOP: {len(missing_required)} required runtime asset(s) are not mapped.")
        return 2
    print(f"{'APPLIED' if args.apply else 'DRY RUN'}: {copied} copy, {unchanged} unchanged, {len(plan)} planned files.")
    print(f"Download source: {download} ({sum(len(v) for v in download_index.values())} files indexed)")
    print("No Download source file is deleted or modified. Server manifest is generated dynamically.")
    print("Only GLB models and image textures are external; all other runtime resources stay in the APK.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
