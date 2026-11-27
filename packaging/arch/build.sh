#!/usr/bin/env bash
set -euo pipefail

if [[ -z "${VERSION:-}" ]]; then
    echo "ERROR: VERSION must be set (bare x.y.z, without a leading v)" >&2
    exit 1
fi

if [[ ! "${VERSION}" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "ERROR: VERSION='${VERSION}' must be a bare x.y.z version without a leading v" >&2
    exit 1
fi

if [[ ! -d /src ]]; then
    echo "ERROR: /src source directory is not mounted" >&2
    exit 1
fi

pacman -Syu --noconfirm --needed \
    meson \
    ninja \
    cmake \
    pkgconf \
    gettext \
    wayfire \
    cairo \
    librsvg \
    glm \
    libdrm \
    libglvnd \
    libxkbcommon

if ! id -u builder >/dev/null 2>&1; then
    useradd -m -s /bin/bash builder
fi

BUILD_DIR="/tmp/archbuild"
rm -rf "${BUILD_DIR}"
mkdir -p "${BUILD_DIR}/src-tree"

tar -C /src \
    --exclude='./.git' \
    --exclude='./build' \
    --exclude='./build-*' \
    --exclude='./staged' \
    --exclude='./result' \
    --exclude='./.direnv' \
    --exclude='./.cache' \
    -cf - . | tar -C "${BUILD_DIR}/src-tree" -xf -

cp /src/packaging/arch/PKGBUILD "${BUILD_DIR}/PKGBUILD"
sed -i "s/^pkgver=.*/pkgver=${VERSION}/" "${BUILD_DIR}/PKGBUILD"

chown -R builder:builder "${BUILD_DIR}"

su -s /bin/bash builder -c "cd '${BUILD_DIR}' && PKGEXT='.pkg.tar.zst' makepkg --noconfirm --nodeps"

BUILT_PKG="${BUILD_DIR}/vectorator-${VERSION}-1-x86_64.pkg.tar.zst"
if [[ ! -f "${BUILT_PKG}" ]]; then
    echo "ERROR: expected package not found at ${BUILT_PKG}" >&2
    exit 1
fi

EXTRA_PKGS="$(find "${BUILD_DIR}" -maxdepth 1 -type f -name '*.pkg.tar.*' ! -path "${BUILT_PKG}")"
if [[ -n "${EXTRA_PKGS}" ]]; then
    echo "ERROR: unexpected extra Arch packages produced:" >&2
    printf '%s\n' "${EXTRA_PKGS}" >&2
    exit 1
fi

mkdir -p /out
PKG_OUT="/out/$(basename "${BUILT_PKG}")"
cp "${BUILT_PKG}" "${PKG_OUT}"

echo "=== Package info ==="
pacman -Qip "${PKG_OUT}"

echo "=== Package contents ==="
CONTENTS="$(pacman -Qlp "${PKG_OUT}")"
printf '%s\n' "${CONTENTS}"

if ! printf '%s\n' "${CONTENTS}" | grep -qE '^vectorator /?usr/lib/wayfire/libvectorator\.so$'; then
    echo "ERROR: libvectorator.so missing from ${PKG_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '^vectorator /?usr/share/wayfire/metadata/vectorator\.xml$'; then
    echo "ERROR: vectorator.xml missing from ${PKG_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '^vectorator /?usr/share/wayfire/icons/plugin-vectorator\.svg$'; then
    echo "ERROR: plugin-vectorator.svg missing from ${PKG_OUT}" >&2
    exit 1
fi

BUTTON_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '^vectorator /?usr/share/vectorator/buttons/[^/]+\.svg$' || true)"
if [[ "${BUTTON_COUNT}" -ne 24 ]]; then
    echo "ERROR: expected 24 button SVGs in ${PKG_OUT}, found ${BUTTON_COUNT}" >&2
    exit 1
fi

MO_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '^vectorator /?usr/share/locale/[^/]+/LC_MESSAGES/wf-plugin-vectorator\.mo$' || true)"
if [[ "${MO_COUNT}" -ne 3 ]]; then
    echo "ERROR: expected 3 translation catalogues in ${PKG_OUT}, found ${MO_COUNT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '^vectorator /?usr/share/licenses/vectorator/LICENSE$'; then
    echo "ERROR: LICENSE missing from ${PKG_OUT}" >&2
    exit 1
fi

echo "Built and verified ${PKG_OUT}"
