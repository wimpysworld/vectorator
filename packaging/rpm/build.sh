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

dnf install -y \
    rpm-build \
    redhat-rpm-config \
    meson \
    ninja-build \
    gcc-c++ \
    pkgconf-pkg-config \
    gettext \
    wayfire-devel \
    cairo-devel \
    librsvg2-devel \
    glm-devel \
    libdrm-devel \
    mesa-libGL-devel \
    libxkbcommon-devel \
    tar \
    gzip

RPMBUILD_DIR="${HOME}/rpmbuild"
rm -rf "${RPMBUILD_DIR}"
mkdir -p "${RPMBUILD_DIR}"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}

tar -C /src \
    --exclude='./.git' \
    --exclude='./build' \
    --exclude='./build-*' \
    --exclude='./staged' \
    --exclude='./result' \
    --exclude='./.direnv' \
    --exclude='./.cache' \
    --transform="flags=r;s|^\.|vectorator-${VERSION}|" \
    -czf "${RPMBUILD_DIR}/SOURCES/vectorator-${VERSION}.tar.gz" .

cp /src/packaging/rpm/vectorator.spec "${RPMBUILD_DIR}/SPECS/vectorator.spec"

rpmbuild -bb \
    --define "pkg_version ${VERSION}" \
    "${RPMBUILD_DIR}/SPECS/vectorator.spec"

RPM_ARCH="$(rpm --eval '%{_arch}')"
BUILT_RPM="${RPMBUILD_DIR}/RPMS/${RPM_ARCH}/vectorator-${VERSION}-1.${RPM_ARCH}.rpm"

if [[ ! -f "${BUILT_RPM}" ]]; then
    echo "ERROR: expected binary RPM not found at ${BUILT_RPM}" >&2
    exit 1
fi

EXTRA_RPMS="$(find "${RPMBUILD_DIR}/RPMS" -type f -name '*.rpm' ! -path "${BUILT_RPM}")"
if [[ -n "${EXTRA_RPMS}" ]]; then
    echo "ERROR: unexpected extra RPMs produced:" >&2
    printf '%s\n' "${EXTRA_RPMS}" >&2
    exit 1
fi

mkdir -p /out
RPM_OUT="/out/$(basename "${BUILT_RPM}")"
cp "${BUILT_RPM}" "${RPM_OUT}"

echo "=== Package info ==="
rpm -qp --info "${RPM_OUT}"

echo "=== Package requires ==="
REQUIRES="$(rpm -qp --requires "${RPM_OUT}")"
printf '%s\n' "${REQUIRES}"

echo "=== Package contents ==="
CONTENTS="$(rpm -qpl "${RPM_OUT}")"
printf '%s\n' "${CONTENTS}"

if ! printf '%s\n' "${REQUIRES}" | grep -q '^wayfire >= 0\.10\.0$'; then
    echo "ERROR: wayfire >= 0.10.0 requirement missing from ${RPM_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${REQUIRES}" | grep -q '^wayfire < 0\.11\.0$'; then
    echo "ERROR: wayfire < 0.11.0 requirement missing from ${RPM_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -qE '^/usr/lib(64)?/wayfire/libvectorator\.so$'; then
    echo "ERROR: libvectorator.so missing from ${RPM_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -q '^/usr/share/wayfire/metadata/vectorator\.xml$'; then
    echo "ERROR: vectorator.xml missing from ${RPM_OUT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -q '^/usr/share/wcm/icons/plugin-vectorator\.svg$'; then
    echo "ERROR: plugin-vectorator.svg missing from ${RPM_OUT}" >&2
    exit 1
fi

BUTTON_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '^/usr/share/vectorator/buttons/[^/]+\.svg$' || true)"
if [[ "${BUTTON_COUNT}" -ne 24 ]]; then
    echo "ERROR: expected 24 button SVGs in ${RPM_OUT}, found ${BUTTON_COUNT}" >&2
    exit 1
fi

MO_COUNT="$(printf '%s\n' "${CONTENTS}" | grep -cE '^/usr/share/locale/[^/]+/LC_MESSAGES/wf-plugin-vectorator\.mo$' || true)"
if [[ "${MO_COUNT}" -ne 3 ]]; then
    echo "ERROR: expected 3 translation catalogues in ${RPM_OUT}, found ${MO_COUNT}" >&2
    exit 1
fi

if ! printf '%s\n' "${CONTENTS}" | grep -q '^/usr/share/licenses/vectorator/LICENSE$'; then
    echo "ERROR: LICENSE missing from ${RPM_OUT}" >&2
    exit 1
fi

echo "Built and verified ${RPM_OUT}"
