#!/usr/bin/env python3
"""Prepare the exact runtime asset paths consumed by FilamentGameView."""
from __future__ import annotations
import argparse, hashlib, shutil
from pathlib import Path

MODEL_PACK = {
 "stone.glb":"stone.glb", "iron_ore_free.glb":"iron_ore_free.glb",
 "coal_burlap.glb":"coal_burlap.glb", "wooden_box.glb":"wooden_box.glb",
 "wooden_box存储.glb":"wooden_storage_box.glb",
 "fiexed_-_stone_axe_free.glb":"stone_axe.glb",
 "pickaxe_-_stone_ageprimal.glb":"stone_pickaxe.glb",
 "ak-47.glb":"ak47.glb", "lowpoly_bonfire.glb":"lowpoly_bonfire.glb",
 "cliff_shrub_for_terrain.glb":"cliff_shrub_for_terrain.glb", "dry_grass.glb":"dry_grass.glb"
}
EXTRA = {
 "assets/model-candidates/box.glb":"box.glb",
 "assets/model-candidates/batch-2/bazooka_rocket_launcher_low_poly.glb":"bazooka_rocket_launcher_low_poly.glb",
 "assets/model-candidates/batch-2/cc0_free_low_poly_military_crate.glb":"cc0_free_low_poly_military_crate.glb",
 "assets/model-candidates/batch-2/openable_crate__loot_box___chest.glb":"openable_crate__loot_box___chest.glb"
}
REQUIRED = [
 "models/barrel.glb","models/ammo_box.glb","models/treasure_chest.glb","models/stone.glb",
 "models/iron_ore_free.glb","models/coal_burlap.glb","models/wooden_box.glb","models/wooden_storage_box.glb",
 "models/lowpoly_bonfire.glb","models/cliff_shrub_for_terrain.glb","models/dry_grass.glb",
 "models/sakura_tree_01_-_low_poly_model.glb","models/box.glb","models/bazooka_rocket_launcher_low_poly.glb",
 "models/cc0_free_low_poly_military_crate.glb","models/openable_crate__loot_box___chest.glb",
 "models/vegetation/quiver_tree/quiver_tree_02_1k.gltf","models/vegetation/quiver_tree/quiver_tree_02.bin",
 "models/vegetation/quiver_tree/quiver_tree_02_arm_1k.jpg","models/vegetation/quiver_tree/quiver_tree_02_diff_1k.jpg",
 "models/vegetation/quiver_tree/quiver_tree_02_nor_gl_1k.jpg","models/vegetation/coconut_palm/coconut_palm.glb",
 "models/chicken.glb","models/pigeon.glb","models/coyote.glb","models/polarbear.glb","models/apple.glb",
 "environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png",
 "environment/terrain/rocky_terrain_02/rocky_terrain_02_nor_gl_2k.png",
 "environment/terrain/rocky_terrain_02/rocky_terrain_02_arm_2k.png"
]
def digest(path:Path)->str:
 h=hashlib.sha256()
 with path.open("rb") as stream:
  for block in iter(lambda:stream.read(1024*1024),b""): h.update(block)
 return h.hexdigest()

def copy_one(src:Path,dst:Path,apply:bool):
 if not src.is_file(): raise FileNotFoundError(f"Required source file missing: {src}")
 if dst.exists():
  if not dst.is_file(): raise RuntimeError(f"Destination is not a regular file: {dst}")
  if digest(src)==digest(dst):
   print(f"UNCHANGED {dst}")
   return
  raise RuntimeError(f"CONFLICT (different SHA-256; not overwritten): {dst}")
 print(f"COPY {src} -> {dst}")
 if apply:
  dst.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(src,dst)
def main():
 p=argparse.ArgumentParser()
 p.add_argument("--repo",type=Path,default=Path(__file__).resolve().parents[1])
 p.add_argument("--destination",type=Path,default=Path.home()/"ReactorNativeFPS-Assets")\n p.add_argument("--apply",action="store_true",help="write files; without this flag only print the plan")
 a=p.parse_args(); repo=a.repo.resolve(); dest=a.destination.expanduser().resolve()
 assets=repo/"app/src/main/assets"
 if not assets.is_dir(): raise FileNotFoundError(f"APK assets directory missing: {assets}")
 # Build a non-destructive plan. Existing user files are never overwritten.
 plan=[]
 for source in sorted(assets.rglob("*")):
  if source.is_file() and source.name!="manifest.json":
   plan.append((source,dest/source.relative_to(assets)))
 for src,dst in MODEL_PACK.items(): plan.append((repo/"assets/model-pack"/src,dest/"models"/dst))
 for src,dst in EXTRA.items(): plan.append((repo/src,dest/"models"/dst))
 for source,target in plan: copy_one(source,target,a.apply)
 missing=[x for x in REQUIRED if not (dest/x).is_file() and not any(target==dest/x and source.is_file() for source,target in plan)]
 if missing:
  print("Missing required runtime assets:")
  for x in missing: print(" - "+x)
  return 2
 total=0
 for name in REQUIRED:
  target=dest/name
  if target.is_file(): total+=target.stat().st_size
  else:
   planned=next((source for source,destination in plan if destination==target),None)
   if planned is not None: total+=planned.stat().st_size
 print(f"Planned {len(plan)} file operations; required set is {len(REQUIRED)} files ({total:,} bytes).")
 if not a.apply:
  print("DRY RUN ONLY: no files were written. Re-run with --apply to copy; conflicts stop without overwriting.")
 else:
  print(f"Resources copied to {dest}; existing files were preserved.")
 print("The server generates manifest.json dynamically.")
 return 0
if __name__=="__main__": raise SystemExit(main())
