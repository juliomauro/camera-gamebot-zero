#!/usr/bin/env bash
#
# provision-libcamera-0.8.sh
#
# The CardputerZero device runs libcamera 0.8 (Raspberry Pi, 0.8.0+rpt20261104)
# with a matching 0.8 IPA, but the BSP sysroot (sdk_bsp.tar.gz v0.0.4) ships an
# OLDER libcamera. Linking GameBot Camera against the older ABI makes the app
# fail to start ("libcamera.so.0.7: cannot open") or the camera fail to
# initialise ("Failed to load a suitable IPA" / "no camera found"), because the
# IPA is version-locked to the libcamera library version.
#
# This script swaps the libcamera in the BSP sysroot for the exact 0.8 the
# device uses, so the cross build links libcamera.so.0.8 and the on-device IPA
# loads. Run it BEFORE `cmake --workflow --preset cp0-cross-package` so the
# toolchain sees the 0.8 sysroot at configure time (the build detects
# FrameMetadata::FrameStartup from the 0.8 headers).
#
# It is idempotent: if the sysroot already carries libcamera 0.8 it exits early.
#
# Usage: scripts/provision-libcamera-0.8.sh [SYSROOT_DIR]
#   SYSROOT_DIR defaults to <repo>/.cache/sdk_bsp-src (the toolchain default).
#   The BSP archive is downloaded if the sysroot is missing.

set -euo pipefail

# --- pinned sources (keep in sync with the device) --------------------------
LIBCAMERA_VERSION="0.8.0"
RPI_LIBCAMERA_TAG="v0.8.0+rpt20261104"
RPI_LIBCAMERA_REPO="https://github.com/raspberrypi/libcamera.git"
LIBCAMERA08_DEB_URL="https://therezor.github.io/CardPuterZeroOS/apt/pool/main/libc/libcamera0.8/libcamera0.8_0.8.0+rpt20261104-1_arm64.deb"
BSP_VERSION="v0.0.4"
BSP_URL="https://github.com/CardputerZero/M5CardputerZero-UserDemo/releases/download/${BSP_VERSION}/sdk_bsp.tar.gz"
MULTIARCH="aarch64-linux-gnu"

# --- paths ------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
CACHE_DIR="${REPO_ROOT}/.cache"
SYSROOT="${1:-${CACHE_DIR}/sdk_bsp-src}"

log() { printf '>>> %s\n' "$*"; }

# --- 1. make sure the BSP sysroot is present --------------------------------
ensure_bsp() {
    if [ -d "${SYSROOT}/usr/include" ] && [ -d "${SYSROOT}/usr/lib" ]; then
        return
    fi
    log "BSP sysroot missing, downloading ${BSP_URL}"
    mkdir -p "${SYSROOT}"
    local archive="${CACHE_DIR}/sdk_bsp.tar.gz"
    mkdir -p "${CACHE_DIR}"
    curl -fsSL --retry 3 "${BSP_URL}" -o "${archive}"
    tar -xzf "${archive}" -C "${SYSROOT}"
    # Mirror the toolchain's "extracted into a subdir" fallback.
    if [ ! -d "${SYSROOT}/usr/include" ] || [ ! -d "${SYSROOT}/usr/lib" ]; then
        local sub
        sub="$(find "${SYSROOT}" -maxdepth 2 -type d -name usr -print -quit)"
        if [ -n "${sub}" ]; then
            SYSROOT="$(dirname "${sub}")"
        fi
    fi
    if [ ! -d "${SYSROOT}/usr/include" ] || [ ! -d "${SYSROOT}/usr/lib" ]; then
        echo "ERROR: BSP sysroot incomplete after extraction: ${SYSROOT}" >&2
        exit 1
    fi
}

ensure_bsp

LIBDIR="${SYSROOT}/usr/lib/${MULTIARCH}"
INCDIR="${SYSROOT}/usr/include/libcamera/libcamera"
PCDIR="${LIBDIR}/pkgconfig"

# --- 2. idempotency ---------------------------------------------------------
if [ -f "${LIBDIR}/libcamera.so.0.8.0" ] && [ -f "${INCDIR}/version.h" ] \
   && grep -q "LIBCAMERA_VERSION_MINOR[[:space:]]*8" "${INCDIR}/version.h" 2>/dev/null; then
    log "sysroot already carries libcamera ${LIBCAMERA_VERSION} (${SYSROOT}); nothing to do"
    exit 0
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

# --- 3. python deps for libcamera's own code generators ---------------------
log "setting up python codegen deps (pyyaml, jinja2)"
python3 -m venv "${WORK}/venv"
"${WORK}/venv/bin/pip" install --quiet --disable-pip-version-check pyyaml jinja2
PY="${WORK}/venv/bin/python"

# --- 4. libcamera source at the exact device tag ----------------------------
log "cloning libcamera ${RPI_LIBCAMERA_TAG}"
git clone --depth 1 --branch "${RPI_LIBCAMERA_TAG}" "${RPI_LIBCAMERA_REPO}" "${WORK}/src" >/dev/null 2>&1
SRC="${WORK}/src"
G="${SRC}/utils/codegen"

# --- 5. generate the 0.8 public headers -------------------------------------
OUT="${WORK}/out/libcamera"
mkdir -p "${OUT}"
cp "${SRC}"/include/libcamera/*.h "${OUT}/" 2>/dev/null || true
cp -r "${SRC}"/include/libcamera/base "${OUT}/" 2>/dev/null || true
cp -r "${SRC}"/include/libcamera/ipa "${OUT}/" 2>/dev/null || true

log "generating control_ids.h / property_ids.h / formats.h / version.h"
"${PY}" "${G}/gen-controls.py" -o "${OUT}/control_ids.h" --mode controls \
    -t "${SRC}/include/libcamera/control_ids.h.in" -r "${SRC}/src/libcamera/control_ranges.yaml" \
    "${SRC}/src/libcamera/control_ids_core.yaml" "${SRC}/src/libcamera/control_ids_debug.yaml" \
    "${SRC}/src/libcamera/control_ids_draft.yaml" "${SRC}/src/libcamera/control_ids_rpi.yaml"
"${PY}" "${G}/gen-controls.py" -o "${OUT}/property_ids.h" --mode properties \
    -t "${SRC}/include/libcamera/control_ids.h.in" -r "${SRC}/src/libcamera/control_ranges.yaml" \
    "${SRC}/src/libcamera/property_ids_draft.yaml" "${SRC}/src/libcamera/property_ids_core.yaml"
"${PY}" "${G}/gen-formats.py" -o "${OUT}/formats.h" \
    "${SRC}/src/libcamera/formats.yaml" "${SRC}/include/libcamera/formats.h.in" \
    "${SRC}/include/linux/drm_fourcc.h"
sed -e "s/@LIBCAMERA_VERSION_MAJOR@/0/" \
    -e "s/@LIBCAMERA_VERSION_MINOR@/8/" \
    -e "s/@LIBCAMERA_VERSION_PATCH@/0/" \
    "${SRC}/include/libcamera/version.h.in" > "${OUT}/version.h"
sh "${G}/gen-header.sh" "${OUT}/libcamera.h" $(ls "${OUT}"/*.h | grep -v "/libcamera.h$")

# --- 6. the 0.8 shared libraries (exact build the device runs) --------------
log "fetching libcamera 0.8 shared libraries from the CardPuterZeroOS repo"
curl -fsSL --retry 3 "${LIBCAMERA08_DEB_URL}" -o "${WORK}/libcamera0.8.deb"
mkdir -p "${WORK}/deb"
( cd "${WORK}/deb" && ar x "${WORK}/libcamera0.8.deb" && tar xf data.tar.* )
DEB_LIB="${WORK}/deb/usr/lib/${MULTIARCH}"

# --- 7. swap it into the sysroot --------------------------------------------
log "installing libcamera ${LIBCAMERA_VERSION} into ${SYSROOT}"
mkdir -p "${LIBDIR}" "${PCDIR}"
# drop any older libcamera libs + dev symlinks
rm -f "${LIBDIR}"/libcamera.so "${LIBDIR}"/libcamera.so.0.* \
      "${LIBDIR}"/libcamera-base.so "${LIBDIR}"/libcamera-base.so.0.*
# install the 0.8 real objects
cp "${DEB_LIB}/libcamera.so.0.8.0" "${LIBDIR}/"
cp "${DEB_LIB}/libcamera-base.so.0.8.0" "${LIBDIR}/"
# recreate the soname + dev symlinks the linker needs (-lcamera / -lcamera-base)
ln -sf libcamera.so.0.8.0 "${LIBDIR}/libcamera.so.0.8"
ln -sf libcamera.so.0.8   "${LIBDIR}/libcamera.so"
ln -sf libcamera-base.so.0.8.0 "${LIBDIR}/libcamera-base.so.0.8"
ln -sf libcamera-base.so.0.8   "${LIBDIR}/libcamera-base.so"
# install the 0.8 headers
rm -rf "${INCDIR}"
mkdir -p "${INCDIR}"
cp -r "${OUT}"/* "${INCDIR}/"
# pkg-config metadata reporting 0.8
cat > "${PCDIR}/libcamera-base.pc" <<EOF
prefix=/usr
includedir=\${prefix}/include
libdir=\${prefix}/lib/${MULTIARCH}

Name: libcamera-base
Description: Camera support base utility library
Version: ${LIBCAMERA_VERSION}
Libs: -L\${libdir} -lcamera-base
Cflags: -I\${includedir}/libcamera
EOF
cat > "${PCDIR}/libcamera.pc" <<EOF
prefix=/usr
includedir=\${prefix}/include
libdir=\${prefix}/lib/${MULTIARCH}

Name: libcamera
Description: Complex Camera Support Library
Version: ${LIBCAMERA_VERSION}
Requires: libcamera-base
Libs: -L\${libdir} -lcamera
Cflags: -I\${includedir}/libcamera
EOF

log "done: libcamera ${LIBCAMERA_VERSION} is in ${SYSROOT}"
ls -l "${LIBDIR}"/libcamera.so* "${LIBDIR}"/libcamera-base.so*
