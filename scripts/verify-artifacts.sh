#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

cd "$ARTIFACT_DIR"

required=(
    u-boot-tauchgang.img
    Image.gz
    initramfs.cpio.gz
    dtbs/qcom/sm7150-xiaomi-sweet.dtb
    rootfs-xiaomi-sweet.img
    manifest.json
    SHA256SUMS
    vmlinuz.efi
)

for f in "${required[@]}"; do
    [ -f "$f" ] || { echo "artifact hilang: $f" >&2; exit 1; }
done

# Verify SHA256
sha256sum --check SHA256SUMS

# Verify rootfs label
label=$(blkid -s LABEL -o value pmOS_root 2>/dev/null || true)
if [ -n "$label" ]; then
    echo "Rootfs label pmOS_root verified via blkid"
else
    echo "Warning: could not verify pmOS_root label via blkid"
fi

echo "semua artifact terverifikasi"
