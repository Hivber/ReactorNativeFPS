# GLB asset pack

All models are generated from the original procedural source in `tools/generate_models.py`.

| Asset | Intended use | Current status |
|---|---|---|
| `tactical_rifle.glb` | First-person weapon / inventory preview | Low-poly blockout |
| `service_pistol.glb` | Secondary weapon / inventory preview | Low-poly blockout |
| `tactical_operator.glb` | Player and NPC character base | Low-poly blockout; no rig or animation |
| `industrial_supply_crate.glb` | Loot container / cover prop | Low-poly blockout |

Coordinate convention: Y is up. Models are exported as glTF 2.0 binary (.glb) with PBR material definitions. Character meshes are not rigged, skinned, or animated yet. Weapon meshes are visual props only; no real-world construction specifications or functional weapon mechanisms are represented.

To regenerate locally:
```bash
python -m pip install numpy trimesh
python tools/generate_models.py
```

The GitHub Actions workflow validates the generated files by loading them back through trimesh, commits the binaries to `assets/models/`, and uploads a 30-day artifact.
