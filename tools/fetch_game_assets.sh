#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/app/src/main/assets/models"
mkdir -p "$OUT"
# CC0 1.0 Universal models from immutable 3DAssets.dev CDN versions.
curl --fail --location --retry 3 --connect-timeout 20 "https://cdn.3dassets.dev/assets/19436/v1/model.glb" --output "$OUT/tactical_rifle.glb"
curl --fail --location --retry 3 --connect-timeout 20 "https://cdn.3dassets.dev/assets/19434/v1/model.glb" --output "$OUT/service_pistol.glb"
python3 - "$OUT" <<'PY'
import pathlib, struct, sys
root = pathlib.Path(sys.argv[1])
expected = {"tactical_rifle.glb": 550288, "service_pistol.glb": 487132}
for name, size in expected.items():
    path = root / name
    data = path.read_bytes()
    if len(data) != size or data[:4] != b"glTF":
        raise SystemExit(f"{name}: invalid download ({len(data)} bytes)")
    version, declared = struct.unpack_from("<II", data, 4)
    if version != 2 or declared != len(data):
        raise SystemExit(f"{name}: invalid GLB v{version}, declared={declared}")
    print(f"Verified {name}: {len(data)} bytes, GLB v{version}")
PY
