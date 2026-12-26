#!/usr/bin/env python3
"""Prepare external runtime assets, preferring the user's Termux Download folder.

Default mode is read-only. --apply copies files without deleting or overwriting
user data. JSON glTF buffer/image dependencies are copied as a closed set.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from pathlib import Path
from urllib.parse import unquote, urlsplit

MODEL_PACK = {
    "stone.glb": "stone.glb",
    "iron_ore_free.glb": "iron_ore_free.glb",
    "coal_burlap.glb": "coal_burlap.glb",
    "wooden_box.glb": "wooden_box.glb",
    "wooden_box存储.glb": "wooden_storage_box.glb",
    "fiexed_-_stone_axe_free.glb": "stone_axe.glb",
    "pickaxe_-_stone_ageprimal.glb": "stone_pickaxe.glb",
    "ak-47.glb": "ak47.glb",
    "lowpoly_bonfire.glb": "lowpoly_bonfire.glb",
    "cliff_shrub_for_terrain.glb": "cliff_shrub_for_terrain.glb",
    "dry_grass.glb": "dry_grass.glb",
}
EXTRA = {
    "assets/model-candidates/box.glb": "box.glb",
    "assets/model-candidates/batch-2/bazooka_rocket_launcher_low_poly.glb": "bazooka_rocket_launcher_low_poly.glb",
    "assets/model-candidates/batch-2/cc0_free_low_poly_military_crate.glb": "cc0_free_low_poly_military_crate.glb",
    "assets/model-candidates/batch-2/openable_crate__loot_box___chest.glb": "openable_crate__loot_box___chest.glb",
}
# Explicit paths resolve known duplicate-name cases without guessing.
DOWNLOAD_PATHS = {
    "models/sakura_tree_01_-_low_poly_model.glb": "1/sakura_tree_01_-_low_poly_model.glb",
    "models/vegetation/coconut_palm/coconut_palm.glb": "models/vegetation/coconut_palm/coconut_palm.glb",
    "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf": "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf",
    "models/vegetation/quiver_tree/quiver_tree_02.bin": "models/vegetation/quiver_tree/quiver_tree_02.bin",
    "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg": "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg": "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg": "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg",
}
PINNED_DOWNLOAD = {
    "models/sakura_tree_01_-_low_poly_model.glb": (2291004, "89695328ecb03ebe2e69d5deb731d2e0220f13272ac55a77c0bad5c4e3fa5dbb"),
    "models/vegetation/coconut_palm/coconut_palm.glb": (11839872, "bf2efce12b8fb96e50aac9637e927aca2da21fccdacfb888449771a750470e8c"),
    "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf": (2782, "0fce38561eb4fd0cafa57aa537052cf98c0adf7e7dd53be8ebc9a96b0878d16d"),
    "models/vegetation/quiver_tree/quiver_tree_02.bin": (2060604, "fd3598b4aea34bc6864452d2dbb37a04e4bfa7ad1ab6062a3b97c485fae258f3"),
    "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg": (759729, "5d12b154c534503b68766dca96f6486fa0faeb22734b300c58ede695deb2915e"),
    "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg": (736321, "546a745ad765529d3c310178321e145909f4817b06679788ad24d29ec7eae7b7"),
    "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg": (988408, "5073a1d9563331d8a7bc57a36cae9f1d1d69470395be0c460a12c57026b5f1f0"),
}
ALIASES = {
    "models/ak47.glb": ("ak-47.glb",),
    "models/stone_axe.glb": ("fiexed_-_stone_axe_free.glb",),
    "models/stone_pickaxe.glb": ("pickaxe_-_stone_ageprimal.glb",),
    "textures/building/stone/stone_basecolor.png": ("rock_tile_floor_diff_1k.png",),
    "textures/building/stone/stone_normal_gl.png": ("rock_tile_floor_nor_gl_1k.png",),
    "textures/building/stone/stone_roughness.png": ("rock_tile_floor_rough_1k.png",),
    "textures/building/stone/stone_arm.png": ("rock_tile_floor_arm_1k.png",),
    "textures/building/stone/stone_ao.png": ("rock_tile_floor_ao_1k.png",),
}
REQUIRED = (
    "models/barrel.glb", "models/ammo_box.glb", "models/treasure_chest.glb",
    "models/stone.glb", "models/iron_ore_free.glb", "models/coal_burlap.glb",
    "models/wooden_box.glb", "models/wooden_storage_box.glb",
    "models/lowpoly_bonfire.glb", "models/cliff_shrub_for_terrain.glb",
    "models/dry_grass.glb", "models/sakura_tree_01_-_low_poly_model.glb",
    "models/box.glb", "models/bazooka_rocket_launcher_low_poly.glb",
    "models/cc0_free_low_poly_military_crate.glb",
    "models/openable_crate__loot_box___chest.glb",
    "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf",
    "models/vegetation/coconut_palm/coconut_palm.glb",
    "models/chicken.glb", "models/pigeon.glb", "models/coyote.glb",
    "models/polarbear.glb", "models/apple.glb", "models/ak47.glb", "models/m1911.glb",
    "models/stone_axe.glb", "models/stone_pickaxe.glb",
    "models/vegetation/quiver_tree/quiver_tree_02.bin",
    "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg",
    "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_nor_gl_2k.png",
    "environment/terrain/rocky_terrain_02/rocky_terrain_02_arm_2k.png",
    "textures/building/stone/stone_basecolor.png",
    "textures/building/stone/stone_normal_gl.png",
    "textures/building/stone/stone_roughness.png",
    "textures/building/stone/stone_arm.png",
    "textures/building/stone/stone_ao.png",
    "filament/materials/bullet_hole.filamat",
    "filament/materials/stone_building.filamat",
    "filament/materials/building_preview.filamat",
    "filament/ibl/ibl_ibl.ktx", "filament/ibl/ibl_skybox.ktx",
    "vfx/bullet_hole.png", "vfx/kenney/muzzle_01.png",
    "vfx/kenney/spark_04.png", "vfx/kenney/smoke_05.png",
    "audio/gunshot.wav",
)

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
        raise FileNotFoundError(f"Explicit Download mapping missing: {explicit} -> {target}")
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
    parser.add_argument("--require-generated", action="store_true",
                        help="fail unless all Filament materials and IBL outputs have been generated")
    parser.add_argument("--generated-filament-dir", type=Path, default=None,
                        help="use a prebuilt materials/ and ibl/ directory, e.g. DESTINATION/filament")
    args = parser.parse_args()

    repo = args.repo.expanduser().resolve()
    destination = args.destination.expanduser().resolve()
    download = (args.download or destination / "Download").expanduser().resolve()
    assets = repo / "app" / "src" / "main" / "assets"
    if not assets.is_dir():
        raise FileNotFoundError(f"Repository asset source missing: {assets}")

    download_index = index_download(download)
    generated = (args.generated_filament_dir.expanduser().resolve() if args.generated_filament_dir
                 else repo / "app" / "build" / "generated" / "externalRuntimeAssets" / "filament")
    roots = (download, assets, repo / "assets" / "model-pack", repo / "assets" / "model-candidates", generated)
    indexes = {root: index_download(root) for root in roots if root.is_dir()}
    plan: dict[Path, Path] = {}

    # Every repository runtime asset is staged externally, but a matching
    # user-downloaded file wins. No files from Download are ever modified.
    targets: dict[str, Path] = {}
    for source in sorted(assets.rglob("*")):
        if source.is_file() and source.name != "manifest.json":
            targets[source.relative_to(assets).as_posix()] = source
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

    # Generated Filament materials and IBL are build outputs, never APK assets.
    generated_required = ("materials/bullet_hole.filamat", "materials/stone_building.filamat",
                          "materials/building_preview.filamat", "ibl/ibl_ibl.ktx", "ibl/ibl_skybox.ktx")
    generated_missing = [name for name in generated_required if not (generated / name).is_file()]
    if generated.is_dir():
        for source in sorted(generated.rglob("*")):
            if source.is_file():
                plan[destination / "filament" / source.relative_to(generated)] = source
    else:
        print(f"NOT GENERATED: {generated} (run the Filament material/IBL Gradle tasks first)")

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

    generated_targets = {f"filament/{name}" for name in generated_required}
    missing_required = [name for name in REQUIRED
                        if name not in generated_targets
                        and destination / name not in plan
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
    if args.require_generated and generated_missing:
        for name in generated_missing:
            print(f"MISSING GENERATED FILAMENT ASSET {name}")
        return 4
    if missing_required:
        print(f"STOP: {len(missing_required)} required runtime asset(s) are not mapped.")
        return 2
    print(f"{'APPLIED' if args.apply else 'DRY RUN'}: {copied} copy, {unchanged} unchanged, {len(plan)} planned files.")
    print(f"Download source: {download} ({sum(len(v) for v in download_index.values())} files indexed)")
    print("No Download source file is deleted or modified. Server manifest is generated dynamically.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
