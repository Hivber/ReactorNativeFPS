#!/usr/bin/env bash
set -euo pipefail

VERSION="4.4.2"
ARCHIVE="KTX-Software-${VERSION}-Linux-x86_64.tar.bz2"
URL="https://github.com/KhronosGroup/KTX-Software/releases/download/v${VERSION}/${ARCHIVE}"
SHA256="a8781bad05f9624edbf910b7f258cd0a4ba7d3e63b49ecc0a0ab440bf6a0a245"
WORK_DIR="${RUNNER_TEMP:-/tmp}/reactor-ktx-${VERSION}"
SOURCE_TEXTURE="app/src/main/assets/environment/terrain/rocky_terrain_02/rocky_terrain_02_diff_2k.png"
OUTPUT_TEXTURE="${WORK_DIR}/rocky_terrain_02_diff_2k.ktx2"

command -v curl >/dev/null
command -v sha256sum >/dev/null
command -v tar >/dev/null
test -s "${SOURCE_TEXTURE}"

mkdir -p "${WORK_DIR}/package"
curl --fail --location --retry 3 --retry-all-errors --silent --show-error "${URL}" \
  --output "${WORK_DIR}/${ARCHIVE}"
echo "${SHA256}  ${WORK_DIR}/${ARCHIVE}" | sha256sum --check --status

tar -xjf "${WORK_DIR}/${ARCHIVE}" -C "${WORK_DIR}/package"
TOKTX="$(find "${WORK_DIR}/package" -type f -name toktx -print -quit)"
KTX="$(find "${WORK_DIR}/package" -type f -name ktx -print -quit)"
test -n "${TOKTX}" && test -x "${TOKTX}"
test -n "${KTX}" && test -x "${KTX}"

"${TOKTX}" --version
"${KTX}" --version

# Base-color input is explicitly tagged sRGB. UASTC is chosen for quality;
# mipmaps are generated offline. The generated test file is not packaged.
"${TOKTX}" --t2 --encode uastc --uastc_quality 3 --threads 1 \
  --zcmp 18 --genmipmap --assign_oetf srgb \
  "${OUTPUT_TEXTURE}" "${SOURCE_TEXTURE}"

test -s "${OUTPUT_TEXTURE}"
"${KTX}" validate --gltf-basisu "${OUTPUT_TEXTURE}"
"${KTX}" info "${OUTPUT_TEXTURE}"

echo "KTX-Software ${VERSION}: KTX2 UASTC encode and glTF BasisU validation passed."
echo "Source PNG: ${SOURCE_TEXTURE}"
echo "Generated test KTX2 bytes: $(wc -c < "${OUTPUT_TEXTURE}")"
echo "Generated KTX2 remains in CI temporary storage and is not included in the APK."
