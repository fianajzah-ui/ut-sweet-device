#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

[ -d "$KERNEL_DIR/.git" ] || { echo "Jalankan fetch-kernel.sh dulu" >&2; exit 1; }

export ARCH=arm64
CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}"
export CROSS_COMPILE
JOBS="${JOBS:-$(nproc)}"
BASE_CONFIG="$ROOT_DIR/$KERNEL_BASE_CONFIG"

[ -f "$BASE_CONFIG" ] || { echo "base kernel config hilang: $BASE_CONFIG" >&2; exit 1; }
echo "$KERNEL_BASE_CONFIG_SHA256  $BASE_CONFIG" | sha256sum --check -

cd "$KERNEL_DIR"

# Base config = konfigurasi lengkap kernel referensi sweet dari postmarketOS
# (versi kernel yang sama persis). Ini memastikan driver hardware tidak hilang.
cp "$BASE_CONFIG" .config
make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" olddefconfig

# UT fragment menimpa beberapa opsi agar rootfs image dan initramfs minimal
# bisa dipakai tanpa modul pada jalur boot awal.
ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" \
    scripts/kconfig/merge_config.sh .config "$ROOT_DIR/configs/kernel/sm7150-ut.fragment"
make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" olddefconfig

# Guard: merge_config tanpa ARCH=arm64 akan memakai arsitektur host dan
# menggugurkan CONFIG_ARCH_QCOM, sehingga DTB sweet tidak pernah dibangun.
grep -q '^CONFIG_ARCH_QCOM=y$' .config || {
    echo "CONFIG_ARCH_QCOM hilang dari .config final" >&2
    exit 1
}
grep -q 'sm7150-xiaomi-sweet.dtb' arch/arm64/boot/dts/qcom/Makefile || {
    echo "DTB sweet tidak ada di Makefile kernel" >&2
    exit 1
}

make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" -j"$JOBS" Image.gz dtbs modules

mkdir -p "$ARTIFACT_DIR/dtbs/qcom"
cp arch/arm64/boot/Image.gz "$ARTIFACT_DIR/Image.gz"
cp "arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb" "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb"

# Modul dipasang ke staging rootfs oleh build-rootfs.sh, bukan ke partisi mana pun.
printf 'kernel build selesai: %s\n' "$ARTIFACT_DIR/Image.gz"
