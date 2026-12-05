#!/usr/bin/env bash
# Build systemd-boot ARM64 (PE/COFF EFI application) from PINNED systemd source.
# Tidak membuat binary palsu. Stop jika upstream/build/PE-COFF tidak terbukti.
set -euo pipefail
source "$(dirname "$0")/env.sh"
# shellcheck disable=SC1091
source "$ROOT_DIR/scripts/efi-verify.sh"

SRC="$WORK_DIR/systemd-boot"
REPO="${SYSTEMD_BOOT_REPO:-https://github.com/systemd/systemd.git}"
REF="${SYSTEMD_BOOT_REF:-v255}"
COMMIT="${SYSTEMD_BOOT_COMMIT:-db11bab38ccf1ed257f310d29070843d4c58ea01}"
OUT="$ARTIFACT_DIR/systemd-bootaa64.efi"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"
command -v meson >/dev/null || { echo "STOP: meson tidak ada" >&2; exit 1; }
command -v ninja >/dev/null || { echo "STOP: ninja tidak ada" >&2; exit 1; }
command -v objdump >/dev/null || { echo "STOP: objdump tidak ada" >&2; exit 1; }

if [ ! -d "$SRC/.git" ]; then
    git clone --quiet --branch "$REF" "$REPO" "$SRC"
fi
git -C "$SRC" checkout --quiet --detach "$COMMIT"
actual=$(git -C "$SRC" rev-parse HEAD)
[ "$actual" = "$COMMIT" ] || { echo "FATAL: systemd checkout $actual != $COMMIT" >&2; exit 1; }
[ -f "$SRC/tools/elf2efi.py" ] || { echo "STOP: tools/elf2efi.py tidak ada upstream" >&2; exit 1; }

# Cross-compiler aarch64 untuk EFI (GH Ubuntu x86_64 butuh gcc-aarch64-linux-gnu; runner Termux aarch64 bisa native).
if command -v aarch64-linux-gnu-gcc >/dev/null; then CC_BIN=aarch64-linux-gnu-gcc; else CC_BIN=clang; fi

BUILD="$SRC/build-efi"
rm -rf "$BUILD"
# v255 has no gnu-efi option; built-in EFI support only. Can't claim full build here.
CROSS_FILE="$WORK_DIR/aarch64-linux-gnu.cross"
cat > "$CROSS_FILE" <<'CROSS'
[binaries]
c = 'aarch64-linux-gnu-gcc'
ar = 'aarch64-linux-gnu-ar'
strip = 'aarch64-linux-gnu-strip'
objcopy = 'aarch64-linux-gnu-objcopy'
objdump = 'aarch64-linux-gnu-objdump'
nm = 'aarch64-linux-gnu-nm'
readelf = 'aarch64-linux-gnu-readelf'
ld = 'aarch64-linux-gnu-ld'
pkg-config = 'pkg-config'

[properties]
needs_exe_wrapper = true

[host_machine]
system = 'linux'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'

[build_machine]
system = 'linux'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
CROSS

if ! meson setup "$BUILD" "$SRC" --cross-file="$CROSS_FILE" -Defi=true -Dbootloader=enabled -Dman=disabled -Dhtml=disabled -Dtests=false -Dinstall-tests=false -Dsbat-distro=; then
    cat "$BUILD/meson-logs/meson-log.txt" 2>/dev/null || true
    exit 1
fi
CC="$CC_BIN" ninja -C "$BUILD" src/boot/efi/systemd-bootaa64.efi

# Locate produced exe; do NOT fabricate.
produced=$(find "$BUILD" -name 'systemd-bootaa64.efi' -type f | head -1)
[ -n "$produced" ] && [ -f "$produced" ] || { echo "STOP: systemd-bootaa64.efi tidak dihasilkan" >&2; exit 1; }
cp "$produced" "$OUT"
verify_pe_coff_arm64 "$OUT" || { echo "STOP: systemd-bootaa64.efi bukan PE/COFF ARM64" >&2; exit 1; }
echo "systemd-bootaa64.efi -> $OUT (PE/COFF ARM64 verified)"
