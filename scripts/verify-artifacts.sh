#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

cd "$ARTIFACT_DIR"
required=(
    boot.img
    Image.gz
    initramfs.cpio.gz
    dtbs/qcom/sm7150-xiaomi-sweet.dtb
    ubuntu.img
    manifest.json
    SHA256SUMS
)
for f in "${required[@]}"; do
    [ -f "$f" ] || { echo "artifact hilang: $f" >&2; exit 1; }
done

sha256sum --check SHA256SUMS
echo "semua artifact terverifikasi"
