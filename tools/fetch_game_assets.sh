#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/app/src/main/assets/models"
mkdir -p "$OUT"
# CC0 weapon models from fixed 3DAssets.dev CDN versions.
curl --fail --location --retry 3 --connect-timeout 20 "https://cdn.3dassets.dev/assets/19436/v1/model.glb" --output "$OUT/tactical_rifle.glb"
curl --fail --location --retry 3 --connect-timeout 20 "https://cdn.3dassets.dev/assets/19434/v1/model.glb" --output "$OUT/service_pistol.glb"
# CC0 1.0 rigged operator with Idle/Walk/Run/Death/Hit/Attack/Special clips.
curl --fail --location --retry 3 --connect-timeout 20 "https://gobkit.com/freebies/human022/BlackOpsOperator.glb" --output "$OUT/black_ops_operator.glb"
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
for name in (*expected, "black_ops_operator.glb"):
    data = (root / name).read_bytes()
    version, declared = struct.unpack_from("<II", data, 4)
    if version != 2 or declared != len(data):
        raise SystemExit(f"{name}: invalid GLB v{version}, declared={declared}")
    print(f"Verified {name}: {len(data)} bytes, GLB v{version}")
PY
