#!/usr/bin/env python3
"""Prepare the exact runtime asset paths consumed by FilamentGameView."""
from __future__ import annotations
import argparse, shutil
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
def copy_one(src:Path,dst:Path):
 if not src.is_file(): raise FileNotFoundError(f"Required source file missing: {src}")
 dst.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(src,dst)
def main():
 p=argparse.ArgumentParser()
 p.add_argument("--repo",type=Path,default=Path(__file__).resolve().parents[1])
 p.add_argument("--destination",type=Path,default=Path.home()/"ReactorNativeFPS-Assets")
 a=p.parse_args(); repo=a.repo.resolve(); dest=a.destination.expanduser().resolve(); dest.mkdir(parents=True,exist_ok=True)
 assets=repo/"app/src/main/assets"
 if not assets.is_dir(): raise FileNotFoundError(f"APK assets directory missing: {assets}")
 # Overlay only; preserve user-created files such as test.txt.
 shutil.copytree(assets,dest,dirs_exist_ok=True)
 for src,dst in MODEL_PACK.items(): copy_one(repo/"assets/model-pack"/src,dest/"models"/dst)
 for src,dst in EXTRA.items(): copy_one(repo/src,dest/"models"/dst)
 missing=[x for x in REQUIRED if not (dest/x).is_file()]
 if missing:
  print("Missing required runtime assets:")
  for x in missing: print(" - "+x)
  return 2
 total=sum((dest/x).stat().st_size for x in REQUIRED)
 print(f"Prepared {len(REQUIRED)} required resources ({total:,} bytes) at {dest}")
 print("The server generates manifest.json dynamically.")
 return 0
if __name__=="__main__": raise SystemExit(main())
