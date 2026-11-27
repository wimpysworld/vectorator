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

export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends \
    meson \
    ninja-build \
    pkg-config \
    g++ \
    gettext \
    dpkg-dev \
    fakeroot \
    wayfire-dev \
    libcairo2-dev \
    librsvg2-dev \
    libdrm-dev \
    libgl-dev \
    libxkbcommon-dev

rm -rf /tmp/build /tmp/pkg /tmp/shlibs-work
meson setup /tmp/build /src --prefix=/usr --buildtype=release
ninja -C /tmp/build
DESTDIR=/tmp/pkg ninja -C /tmp/build install

install -Dm644 /src/LICENSE /tmp/pkg/usr/share/doc/vectorator/copyright

PLUGIN_SO="$(find /tmp/pkg -type f -name 'libvectorator.so' | head -n 1)"
if [[ -z "${PLUGIN_SO}" ]]; then
    echo "ERROR: libvectorator.so not found in /tmp/pkg" >&2
    exit 1
fi

mkdir -p /tmp/shlibs-work/debian
cat > /tmp/shlibs-work/debian/control <<'EOF'
Source: vectorator
Section: x11
Priority: optional
Maintainer: Martin Wimpress <code@wimpy.world>

Package: vectorator
Architecture: any
Description: Configurable vector window decorator plugin for Wayfire
EOF

SHLIBS_RAW="$(cd /tmp/shlibs-work && dpkg-shlibdeps --ignore-missing-info -O "${PLUGIN_SO}")"
SHLIBS_DEPENDS="$(printf '%s\n' "${SHLIBS_RAW}" | sed -n 's/^shlibs:Depends=//p' | head -n 1)"

DEPENDS="wayfire (>= 0.10.0), wayfire (<< 0.11.0)"
if [[ -n "${SHLIBS_DEPENDS}" ]]; then
    DEPENDS="${DEPENDS}, ${SHLIBS_DEPENDS}"
fi

DEB_ARCH="$(dpkg --print-architecture)"
INSTALLED_SIZE="$(du -sk /tmp/pkg/usr | awk '{print $1}')"

install -d -m 0755 /tmp/pkg/DEBIAN
cat > /tmp/pkg/DEBIAN/control <<EOF
Package: vectorator
Version: ${VERSION}
Section: x11
Priority: optional
Architecture: ${DEB_ARCH}
Installed-Size: ${INSTALLED_SIZE}
Maintainer: Martin Wimpress <code@wimpy.world>
Homepage: https://vectorator.wimpys.world
Depends: ${DEPENDS}
Description: Configurable vector window decorator plugin for Wayfire
 Vectorator is a configurable vector window decoration plugin for the
 Wayfire Wayland compositor. It renders crisp SVG titlebar buttons,
 configurable borders, shadows, and titlebar layouts.
EOF
chmod 0644 /tmp/pkg/DEBIAN/control

mkdir -p /out
DEB_OUT="/out/vectorator_${VERSION}_${DEB_ARCH}.deb"
dpkg-deb --root-owner-group --build /tmp/pkg "${DEB_OUT}"

echo "=== Package metadata ==="
dpkg-deb -I "${DEB_OUT}"

echo "=== Package contents ==="
CONTENTS="$(dpkg-deb -c "${DEB_OUT}")"
printf '%s\n' "${CONTENTS}"

if ! printf '%s\n' "${CONTENTS}" | grep -qE '[[:space:]]\./usr/lib(/[^/]+)?/wayfire/libvectorator\.so$'; then
    echo "ERROR: libvectorator.so missing from ${DEB_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '[[:space:]]\./usr/share/wayfire/metadata/vectorator\.xml$'; then
    echo "ERROR: vectorator.xml missing from ${DEB_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '[[:space:]]\./usr/share/(wcm|wayfire)/icons/plugin-vectorator\.svg$'; then
    echo "ERROR: plugin-vectorator.svg missing from ${DEB_OUT}" >&2
    exit 1
fi

BUTTON_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '[[:space:]]\./usr/share/vectorator/buttons/[^/]+\.svg$' || true)"
if [[ "${BUTTON_COUNT}" -ne 24 ]]; then
    echo "ERROR: expected 24 button SVGs in ${DEB_OUT}, found ${BUTTON_COUNT}" >&2
    exit 1
fi

MO_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '[[:space:]]\./usr/share/locale/[^/]+/LC_MESSAGES/wf-plugin-vectorator\.mo$' || true)"
if [[ "${MO_COUNT}" -ne 3 ]]; then
    echo "ERROR: expected 3 translation catalogues in ${DEB_OUT}, found ${MO_COUNT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '[[:space:]]\./usr/share/doc/vectorator/copyright$'; then
    echo "ERROR: copyright file missing from ${DEB_OUT}" >&2
    exit 1
fi

echo "Built and verified ${DEB_OUT}"
