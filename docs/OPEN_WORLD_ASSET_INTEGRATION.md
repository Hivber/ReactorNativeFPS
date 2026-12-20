# Open-world model integration audit

This inventory covers every GLB currently present in the repository at the time of this audit (33 files). "Runtime" means the model is loaded by the active Filament game scene, not merely copied into the APK.

## Runtime scene and starting tools

| Asset | Repository location | Active role |
|---|---|---|
| barrel.glb | app/src/main/assets/models | Industrial salvage prop |
| ammo_box.glb | app/src/main/assets/models | Ammunition supply container |
| treasure_chest.glb | app/src/main/assets/models | Rare loot container |
| stone.glb | assets/model-pack | Harvestable stone node |
| iron_ore_free.glb | assets/model-pack | Harvestable iron node |
| coal_burlap.glb | assets/model-pack | Harvestable coal node |
| wooden_box.glb | assets/model-pack | Storage prop |
| wooden_box存储.glb | assets/model-pack | Storage prop |
| lowpoly_bonfire.glb | assets/model-pack | Campfire |
| cliff_shrub_for_terrain.glb | assets/model-pack | Natural vegetation |
| dry_grass.glb | assets/model-pack | Ground vegetation |
| leaf_tree_-_ps1_low_poly.glb | assets/model-candidates | Harvestable tree |
| pine_tree_-_ps1_low_poly.glb | assets/model-candidates | Harvestable tree |
| sakura_tree_01_-_low_poly_model.glb | assets/model-candidates | Harvestable tree |
| low__house__building__apocalypse__dirty.glb | assets/model-candidates | World building |
| box.glb | assets/model-candidates | Generic world prop |
| bazooka_rocket_launcher_low_poly.glb | assets/model-candidates/batch-2 | World weapon-display prop |
| cc0_free_low_poly_military_crate.glb | assets/model-candidates/batch-2 | Supply crate |
| openable_crate__loot_box___chest.glb | assets/model-candidates/batch-2 | Loot container |
| pickaxe_-_stone_ageprimal.glb | assets/model-pack | Starting stone pickaxe view model |
| fiexed_-_stone_axe_free.glb | assets/model-pack | Starting stone axe view model |

The active world currently has 19 placed prop types plus the two starting first-person tools. Stone/ore/coal nodes and all three tree variants use the harvesting interaction path. The player starts with the stone pickaxe selected; the stone axe is available through the tool switch control.

## Collected models not yet active in the game

| Asset | Repository location | Intended future role / current reason for deferral |
|---|---|---|
| m1911.glb | app/src/main/assets/models | Firearm loot/equipment; not part of the starting loadout |
| ak-47.glb | assets/model-pack | Firearm loot/equipment; weapon pickup/equipment system not yet implemented |
| ak-47_red_graffiti_skull.glb | assets/model-pack | Alternate firearm loot/equipment; same dependency |
| c4_explosive.glb | assets/model-pack | Explosive loot/equipment; item behavior not implemented |
| dzj-08_rocket_launcher.glb | assets/model-pack | Heavy weapon loot/equipment; pickup/equipment not implemented |
| sci-fi_rocket.glb | assets/model-pack | Ammunition/loot; item behavior not implemented |
| spiked_iron-shod_club_3d_model_free.glb | assets/model-pack | Melee weapon loot; melee equipment not implemented |
| twisted_kanabo.glb | assets/model-pack | Melee weapon loot; melee equipment not implemented |
| survivor_arms.glb | assets/model-candidates/first-person-arms | First-person arms candidate; pose/rig compatibility must be verified before use |
| 5.56_cartridge__game_asset.glb | assets/model-candidates/batch-2 | Source, author, and license still unverified |
| revolver.glb | assets/model-candidates/batch-2 | Exact source page, author, and license still unverified |
| stylized_furnace.glb | assets/model-candidates/batch-2 | Held for visual-similarity review; do not place until cleared |

## Integration rules

- Models are assigned to a gameplay role; they are not indiscriminately scattered as scenery.
- Resource nodes must use their matching harvesting tool and must remove their render entities and Jolt collision when depleted.
- Firearms, explosives, ammunition, and melee weapons belong in loot/equipment systems, not the initial player loadout.
- The held furnace candidate remains excluded pending similarity review. The cartridge and revolver remain excluded pending source/license verification.
- A model being present in the repository or packaged in an APK does not mean its pickup, equipment, animation, or physics behavior is implemented.
- No new procedural scene-object geometry is introduced by this inventory.
