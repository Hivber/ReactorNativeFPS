#!/data/data/com.termux/files/usr/bin/bash
set -euo pipefail

REPO="${HOME}/ReactorNativeFPS"
ASSET_ROOT="${HOME}/ReactorNativeFPS-Assets"

if ! command -v python >/dev/null 2>&1; then
  echo "Python is missing. Install it in Termux with: pkg install python"
  exit 1
fi
if [[ ! -f "${REPO}/tools/prepare_local_assets.py" || ! -f "${REPO}/tools/local_asset_server.py" ]]; then
  echo "Repository scripts not found at ${REPO}. Run: git clone/pull Hivber/ReactorNativeFPS first."
  exit 1
fi

echo "[1/2] Preparing and verifying external models/textures..."
python "${REPO}/tools/prepare_local_assets.py" \
  --repo "${REPO}" \
  --destination "${ASSET_ROOT}" \
  --apply

echo "[2/2] Starting loopback resource server..."
echo "Keep this Termux session running while playing."
exec python "${REPO}/tools/local_asset_server.py" \
  --root "${ASSET_ROOT}" \
  --port 8080
