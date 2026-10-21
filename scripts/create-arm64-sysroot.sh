#!/usr/bin/env bash
# Creates an Ubuntu 24.04 (noble) arm64 sysroot for cross-compiling TOPST
# Imager on an x86_64 Debian/Ubuntu host.
#
# Usage: scripts/create-arm64-sysroot.sh [SYSROOT_DIR]
#        (default: /opt/sysroot-arm64; needs root for the default location)
#
# Only the first debootstrap stage runs, so no arm64 emulation is needed. The
# downloaded packages are unpacked directly into the sysroot, which is all
# that headers and link-time libraries require.
#
# Host requirements: debootstrap, dpkg-deb, and network access to
# ports.ubuntu.com.
set -euo pipefail

SYSROOT="${1:-/opt/sysroot-arm64}"
SUITE="${TOPST_SYSROOT_SUITE:-noble}"
MIRROR="${TOPST_SYSROOT_MIRROR:-https://ports.ubuntu.com/ubuntu-ports}"

SYSROOT="$(readlink -m -- "$SYSROOT")"
if [[ -z "$SYSROOT" || "$SYSROOT" == "/" ]]; then
    echo "error: refusing to replace unsafe sysroot path '$SYSROOT'" >&2
    exit 1
fi

# Development packages for everything Qt Core/Gui/Network/Qml/Quick link to.
PACKAGES=(
    libc6-dev libstdc++-13-dev libgcc-13-dev
    libgl-dev libegl-dev libopengl-dev libx11-dev
    libxkbcommon-dev libfontconfig-dev libfreetype-dev
    libdbus-1-dev libglib2.0-dev
    zlib1g-dev libzstd-dev libbrotli-dev
)

for tool in debootstrap dpkg-deb; do
    command -v "$tool" >/dev/null || {
        echo "error: '$tool' is required (apt-get install debootstrap)" >&2
        exit 1
    }
done

INCLUDE="$(IFS=,; echo "${PACKAGES[*]}")"
echo "Creating $SUITE arm64 sysroot in $SYSROOT ..."
rm -rf -- "$SYSROOT"
debootstrap --arch=arm64 --foreign --variant=minbase \
    --include="$INCLUDE" "$SUITE" "$SYSROOT" "$MIRROR"

# --foreign downloads the --include packages but does not unpack them.
for deb in "$SYSROOT"/var/cache/apt/archives/*.deb; do
    dpkg-deb -x "$deb" "$SYSROOT"
done

echo "Sysroot ready: $SYSROOT"
echo "Use it with: -DTOPST_AARCH64_SYSROOT=$SYSROOT"
