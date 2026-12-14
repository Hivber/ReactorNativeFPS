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
python3 - "$OUT" <<'PY'
import pathlib, struct, sys
root = pathlib.Path(sys.argv[1])
expected = {"tactical_rifle.glb": 550288, "service_pistol.glb": 487132}
for name, size in expected.items():
    data = (root / name).read_bytes()
    if len(data) != size or data[:4] != b"glTF":
        raise SystemExit(f"{name}: invalid download ({len(data)} bytes)")
operator = (root / "black_ops_operator.glb").read_bytes()
if len(operator) < 100_000 or len(operator) > 20_000_000 or operator[:4] != b"glTF":
    raise SystemExit(f"black_ops_operator.glb: invalid download ({len(operator)} bytes)")
for name in (*expected, "black_ops_operator.glb", "industrial_pipe_segment.glb", "industrial_pipe_valve.glb", "reactor_primary_loop.glb", "steam_pressuriser_cutaway.glb", "control_cabinet_open.glb"):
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
