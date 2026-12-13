#!/usr/bin/env python3
"""Generate original, game-ready GLB blockout assets for ReactorNativeFPS.

These are original procedural meshes, not ripped or traced assets from PUBG,
Arena Breakout, or any other commercial game. Requires: pip install trimesh numpy
"""
from pathlib import Path
import numpy as np
import trimesh

OUT = Path("assets/models")
OUT.mkdir(parents=True, exist_ok=True)
MATERIALS = {
    "dark": ([.16,.19,.20,1], .55, .55), "black": ([.07,.09,.10,1], .25, .70),
    "steel": ([.41,.47,.48,1], .80, .30), "olive": ([.27,.32,.24,1], .10, .90),
    "tan": ([.41,.36,.25,1], .05, .90), "fabric": ([.33,.37,.29,1], 0, .95),
    "skin": ([.59,.44,.33,1], 0, .90), "visor": ([.11,.21,.22,1], .65, .18),
    "orange": ([.80,.46,.14,1], .25, .55), "rubber": ([.10,.11,.11,1], 0, 1),
}
def box(c, e):
    m = trimesh.creation.box(extents=e); m.apply_translation(c); return m
def cyl(c, r, h, axis=(0,0,1)):
    m = trimesh.creation.cylinder(radius=r, height=h, sections=12)
    v = np.array(axis, float); v /= np.linalg.norm(v)
    m.apply_transform(trimesh.geometry.align_vectors([0,0,1], v)); m.apply_translation(c)
    return m
def export(name, parts):
    keys = list(dict.fromkeys(k for _,k in parts)); scene = trimesh.Scene()
    for key in keys:
        geoms = [mesh for mesh, material in parts if material == key]
        merged = trimesh.util.concatenate(geoms)
        color, metallic, roughness = MATERIALS[key]
        merged.visual = trimesh.visual.TextureVisuals(material=trimesh.visual.material.PBRMaterial(
            baseColorFactor=color, metallicFactor=metallic, roughnessFactor=roughness))
        scene.add_geometry(merged, geom_name=key, node_name=key)
    path = OUT / name
    scene.export(path)
    check = trimesh.load(path, force="scene")
    if not check.geometry:
        raise RuntimeError(f"GLB validation failed: {path}")
    print(f"{path}: {path.stat().st_size} bytes, {len(check.geometry)} mesh groups")

# Original generic assault-rifle silhouette, with separate receiver, barrel,
# handguard, stock, magazine, grip, rails and optic components.
rifle = [
 (box((0,0,0),(.16,.19,.72)),"dark"), (box((0,.105,-.02),(.14,.07,.62)),"steel"),
 (cyl((0,.02,-.63),.035,.62),"steel"), (cyl((0,.02,-.96),.055,.12),"black"),
 (box((0,.02,-.48),(.22,.18,.42)),"black"), (box((0,.02,.53),(.14,.16,.48)),"olive"),
 (box((0,.02,.79),(.16,.19,.08)),"rubber"), (box((0,-.16,.18),(.13,.25,.18)),"black"),
 (box((0,-.16,-.13),(.12,.31,.19)),"dark"), (box((0,.18,-.04),(.10,.08,.18)),"black"),
 (box((0,.26,-.04),(.13,.12,.18)),"dark"), (cyl((0,.26,-.135),.047,.012),"visor"),
 (box((0,.14,-.48),(.09,.035,.50)),"steel"),
 (box((-.12,.02,-.48),(.035,.06,.38)),"steel"), (box((.12,.02,-.48),(.035,.06,.38)),"steel")]
export("tactical_rifle.glb", rifle)

# Full-body neutral tactical operator blockout with helmet, plate carrier,
# backpack, gloves, knee pads, boots and modular pouches.
operator = []
for c,e,k in [
 ((0,1.02,0),(.48,.34,.28),"olive"), ((0,1.55,0),(.62,.78,.34),"fabric"),
 ((0,1.56,-.19),(.55,.62,.12),"olive"), ((0,1.58,-.265),(.34,.38,.035),"dark"),
 ((-.39,1.82,0),(.22,.25,.27),"fabric"), ((.39,1.82,0),(.22,.25,.27),"fabric"),
 ((-.49,1.52,0),(.19,.55,.2),"fabric"), ((.49,1.52,0),(.19,.55,.2),"fabric"),
 ((-.51,1.18,-.01),(.17,.42,.18),"olive"), ((.51,1.18,-.01),(.17,.42,.18),"olive"),
 ((-.51,.94,-.02),(.18,.16,.19),"black"), ((.51,.94,-.02),(.18,.16,.19),"black"),
 ((-.16,.66,0),(.22,.58,.25),"fabric"), ((.16,.66,0),(.22,.58,.25),"fabric"),
 ((-.16,.39,-.03),(.24,.20,.28),"olive"), ((.16,.39,-.03),(.24,.20,.28),"olive"),
 ((-.16,.12,-.08),(.25,.22,.42),"rubber"), ((.16,.12,-.08),(.25,.22,.42),"rubber"),
 ((0,2.38,0),(.42,.22,.42),"olive"), ((0,2.39,-.22),(.12,.09,.06),"dark"),
 ((0,1.55,.25),(.42,.55,.24),"tan"), ((.24,1.62,-.13),(.13,.22,.13),"dark")]:
    operator.append((box(c,e),k))
operator.append((cyl((0,2.0,0),.12,.16,axis=(0,1,0)),"skin"))
head=trimesh.creation.icosphere(subdivisions=1,radius=.22); head.apply_translation((0,2.22,0))
operator.append((head,"skin"))
for x in [-.2,0,.2]: operator.append((box((x,1.43,-.29),(.12,.18,.08)),"dark"))
export("tactical_operator.glb", operator)

pistol = [
 (box((0,0,0),(.13,.13,.42)),"steel"), (box((0,-.06,.02),(.14,.09,.40)),"dark"),
 (box((0,-.17,.16),(.12,.26,.16)),"black"), (cyl((0,.01,-.23),.025,.12),"black"),
 (box((0,.10,-.16),(.04,.04,.04)),"black"), (box((0,.10,.14),(.08,.04,.04)),"black"),
 (box((0,-.2,.19),(.13,.035,.12)),"steel")]
export("service_pistol.glb", pistol)

crate = [(box((0,0,0),(1,.75,.72)),"dark"), (box((0,.4,0),(1.04,.08,.76)),"steel"),
 (box((0,.02,-.37),(.55,.32,.025)),"orange"), (box((.38,.03,-.40),(.10,.14,.05)),"black")]
for x in [-.42,.42]: crate.append((box((x,0,-.38),(.08,.70,.05)),"steel"))
export("industrial_supply_crate.glb", crate)
