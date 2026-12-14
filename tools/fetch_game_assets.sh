#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/app/src/main/assets/models"
mkdir -p "$OUT"
# CC0 weapon models from fixed 3DAssets.dev CDN versions.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://cdn.3dassets.dev/assets/19436/v1/model.glb" --output "$OUT/tactical_rifle.glb"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://cdn.3dassets.dev/assets/19434/v1/model.glb" --output "$OUT/service_pistol.glb"
# CC0 1.0 rigged operator with Idle/Walk/Run/Death/Hit/Attack/Special clips.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://gobkit.com/freebies/human022/BlackOpsOperator.glb" --output "$OUT/black_ops_operator.glb"
# CC0 industrial pipe kit props with embedded 2K PBR maps.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://grab3d.com/dl/pipe-segment/pipe-segment.glb" --output "$OUT/industrial_pipe_segment.glb"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://grab3d.com/dl/pipe-valve/pipe-valve.glb" --output "$OUT/industrial_pipe_valve.glb"
# CC0 PWR primary-loop cutaway assembly: reactor vessel, steam generators, pumps and coolant loops.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://www.innerscene.com/api/library/pwr-primary-loop-inside-a-containment-building-cutaway-39f1c0da/download" --output "$OUT/reactor_primary_loop.glb"
# CC0 cutaway steam generator / pressuriser and populated control cabinet.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://www.innerscene.com/api/library/steam-generator-u-tube-and-pressuriser-cutaways-dcac9379/download" --output "$OUT/steam_pressuriser_cutaway.glb"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://www.innerscene.com/api/library/control-cabinet-800-x-1000-x-300-populated-door-open-7ecc0a35/download" --output "$OUT/control_cabinet_open.glb"
# Full-scale nuclear power station campus (CC0).
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 300 "https://www.innerscene.com/api/library/nuclear-power-plant-site-with-two-cooling-towers-a866e863/download" --output "$OUT/nuclear_power_plant_site.glb"
# Realistic CC0 pine tree model with embedded PBR textures (Mint).
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 60 --max-time 240 "https://cdn.mint.gg/owned-artifacts/5f06200f17281ac0475fd60fbad5f6baab6b8351a1c314726103f5cf27a1a034" --output "$OUT/pine_tree.glb"


AUDIO="$ROOT/app/src/main/assets/audio"
mkdir -p "$AUDIO"
# SFXMint FPS Shooter set: CC0-1.0 individual MP3 files.
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 45 --max-time 180 "https://sfxmint.com/dl/impact-gunshot-08.mp3" --output "$AUDIO/gunshot.mp3"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 45 --max-time 180 "https://sfxmint.com/dl/mechanical-reload-08.mp3" --output "$AUDIO/reload.mp3"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 45 --max-time 180 "https://sfxmint.com/dl/gun-dry-fire-01.mp3" --output "$AUDIO/dry_fire.mp3"
curl --fail --location --retry 5 --retry-all-errors --connect-timeout 45 --max-time 180 "https://sfxmint.com/dl/footsteps-concrete-20.mp3" --output "$AUDIO/footsteps.mp3"
for f in "$AUDIO"/*.mp3; do test "$(wc -c < "$f")" -gt 1024 || { echo "Invalid audio asset: $f"; exit 1; }; done

python3 - "$OUT" <<'PY'
import pathlib, struct, sys
root = pathlib.Path(sys.argv[1])
expected = {"tactical_rifle.glb": 550288, "service_pistol.glb": 487132}
for name, size in expected.items():
    data = (root / name).read_bytes()
    if len(data) != size or data[:4] != b"glTF":
        raise SystemExit(f"{name}: invalid download ({len(data)} bytes)")
site = (root / "nuclear_power_plant_site.glb").read_bytes()
pine = (root / "pine_tree.glb").read_bytes()
if len(pine) < 100_000 or pine[:4] != b"glTF":
    raise SystemExit("pine_tree.glb: invalid download")
if len(site) < 100_000 or site[:4] != b"glTF":
    raise SystemExit("nuclear_power_plant_site.glb: invalid download")
operator = (root / "black_ops_operator.glb").read_bytes()
if len(operator) < 100_000 or len(operator) > 20_000_000 or operator[:4] != b"glTF":
    raise SystemExit(f"black_ops_operator.glb: invalid download ({len(operator)} bytes)")
for name in (*expected, "black_ops_operator.glb", "industrial_pipe_segment.glb", "industrial_pipe_valve.glb", "reactor_primary_loop.glb", "steam_pressuriser_cutaway.glb", "control_cabinet_open.glb", "nuclear_power_plant_site.glb", "pine_tree.glb"):
    data = (root / name).read_bytes()
    version, declared = struct.unpack_from("<II", data, 4)
    if version != 2 or declared != len(data):
        raise SystemExit(f"{name}: invalid GLB v{version}, declared={declared}")
    print(f"Verified {name}: {len(data)} bytes, GLB v{version}")
# The PWR cutaway must contain valid GLB material definitions.
reactor_data = (root / "reactor_primary_loop.glb").read_bytes()
reactor_json_len, reactor_json_type = struct.unpack_from("<II", reactor_data, 12)
if reactor_json_type != 0x4E4F534A:
    raise SystemExit("reactor_primary_loop.glb: missing GLB JSON chunk")
import json
reactor_doc = json.loads(reactor_data[20:20 + reactor_json_len].decode("utf-8").rstrip())
if not reactor_doc.get("materials"):
    raise SystemExit("reactor_primary_loop.glb: missing material definitions")
print("Verified PWR reactor assembly materials:", len(reactor_doc["materials"]))
# Validate the additional Innerscene industrial GLBs before they enter the APK.
for name in ("steam_pressuriser_cutaway.glb", "control_cabinet_open.glb"):
    data = (root / name).read_bytes()
    json_len, json_type = struct.unpack_from("<II", data, 12)
    if json_type != 0x4E4F534A:
        raise SystemExit(f"{name}: missing GLB JSON chunk")
    doc = json.loads(data[20:20 + json_len].decode("utf-8").rstrip())
    if not doc.get("materials") or not doc.get("meshes"):
        raise SystemExit(f"{name}: missing mesh or material data")
    print("Verified industrial assembly:", name, len(doc["meshes"]), "meshes")


# Industrial kit models must carry embedded images and PBR texture references.
for name in ("industrial_pipe_segment.glb", "industrial_pipe_valve.glb"):
    data = (root / name).read_bytes()
    json_len, json_type = struct.unpack_from("<II", data, 12)
    if json_type != 0x4E4F534A:
        raise SystemExit(f"{name}: missing GLB JSON chunk")
    import json
    doc = json.loads(data[20:20 + json_len].decode("utf-8").rstrip())
    if not doc.get("images") or not doc.get("materials"):
        raise SystemExit(f"{name}: missing embedded image or PBR material")
    if not any(m.get("normalTexture") and m.get("pbrMetallicRoughness", {}).get("baseColorTexture") for m in doc["materials"]):
        raise SystemExit(f"{name}: missing base-color / normal PBR maps")
    print(f"Verified embedded PBR maps in {name}")

PY


# Poly Haven CC0 environment textures. Resolve download URLs from the official
# API so asset file names / CDN paths are not hard-coded.
ENV="$ROOT/app/src/main/assets/environment/polyhaven"
mkdir -p "$ENV"
python3 - "$ENV" <<'PY'
import io, json, pathlib, sys, urllib.request
from PIL import Image

out = pathlib.Path(sys.argv[1])
headers = {"User-Agent": "ReactorNativeFPS/1.0 (Poly Haven CC0 asset integration)"}

def get_json(url):
    req = urllib.request.Request(url, headers=headers)
    with urllib.request.urlopen(req, timeout=45) as r:
        return json.loads(r.read().decode("utf-8"))

def walk(node, path=()):
    if isinstance(node, dict):
        if isinstance(node.get("url"), str):
            yield path, node
        for k, v in node.items():
            yield from walk(v, path + (str(k).lower(),))
    elif isinstance(node, list):
        for i, v in enumerate(node):
            yield from walk(v, path + (str(i),))

def choose_file(tree, aliases, preferred=("2k", "1k", "4k")):
    matches = [(p, f) for p, f in walk(tree)
               if any(a in "/".join(p) for a in aliases)]
    if not matches:
        raise RuntimeError("No API file found for map aliases: " + repr(aliases))
    def rank(item):
        p, f = item
        path = "/".join(p)
        resolution = next((i for i, r in enumerate(preferred) if r in path), 99)
        fmt = 0 if any(x in path for x in (".png", "png", ".jpg", "jpeg")) else 2
        return (resolution, fmt, int(f.get("size", 0)))
    matches.sort(key=rank)
    return matches[0][1]

def download(url, path):
    req = urllib.request.Request(url, headers=headers)
    with urllib.request.urlopen(req, timeout=120) as r:
        data = r.read()
    if len(data) < 128:
        raise RuntimeError(f"download too small: {path}")
    path.write_bytes(data)
    return len(data)

def texture(asset, aliases, filename):
    tree = get_json("https://api.polyhaven.com/files/" + asset)
    f = choose_file(tree, aliases)
    raw = out / (filename + ".source")
    size = download(f["url"], raw)
    with Image.open(raw) as im:
        im.load()
        im = im.convert("RGB")
        im.thumbnail((2048, 2048), Image.Resampling.LANCZOS)
        target = out / (filename + ".jpg")
        im.save(target, "JPEG", quality=92, optimize=True)
    raw.unlink()
    print(f"Poly Haven {asset} {filename}: {size} bytes source -> {target.stat().st_size} bytes, {im.width}x{im.height}")

# Ground material uses real albedo, tangent-space normal, roughness and AO.
texture("forrest_ground_01", ("diffuse", "albedo", "basecolor", "base_color"), "forest_ground_basecolor")
texture("forrest_ground_01", ("nor_gl", "normal"), "forest_ground_normal")
texture("forrest_ground_01", ("rough", "roughness"), "forest_ground_roughness")
texture("forrest_ground_01", ("ao", "ambient_occlusion"), "forest_ground_ao")
# Forest Ground 01 is the selected terrain material for the playable map.
PY

# Cloud Layers HDRI, converted to a mobile-friendly 2K equirectangular JPEG.
python3 - "$ENV" <<'PY'
import io, json, pathlib, sys, urllib.request
from PIL import Image
out=pathlib.Path(sys.argv[1])
req=urllib.request.Request("https://api.polyhaven.com/files/cloud_layers",headers={"User-Agent":"ReactorNativeFPS/1.0"})
with urllib.request.urlopen(req,timeout=45) as r: tree=json.loads(r.read().decode())
def walk(node,path=()):
    if isinstance(node,dict):
        if isinstance(node.get("url"),str): yield path,node
        for k,v in node.items(): yield from walk(v,path+(str(k).lower(),))
    elif isinstance(node,list):
        for i,v in enumerate(node): yield from walk(v,path+(str(i),))
matches=[(p,f) for p,f in walk(tree) if "tonemapped" in "/".join(p)]
if not matches: raise SystemExit("Poly Haven cloud_layers: tonemapped image not found")
matches.sort(key=lambda x: (0 if "2k" in "/".join(x[0]) else 1, int(x[1].get("size",0))))
f=matches[0][1]
req=urllib.request.Request(f["url"],headers={"User-Agent":"ReactorNativeFPS/1.0"})
with urllib.request.urlopen(req,timeout=120) as r: raw=r.read()
if len(raw)<1024: raise SystemExit("Poly Haven cloud_layers HDRI download too small")
with Image.open(io.BytesIO(raw)) as im:
    im.load(); im=im.convert("RGB")
    im.thumbnail((2048,1024),Image.Resampling.LANCZOS)
    target=out/"cloud_layers_hdri.jpg"
    im.save(target,"JPEG",quality=94,optimize=True)
print("Poly Haven cloud_layers HDRI:",len(raw),"bytes ->",target.stat().st_size,"bytes",im.size)
PY
