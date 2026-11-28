#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

[ -d "$KERNEL_DIR/.git" ] || { echo "Jalankan fetch-kernel.sh dulu" >&2; exit 1; }

CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}"
JOBS="${JOBS:-$(nproc)}"
cd "$KERNEL_DIR"

make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" "$KERNEL_DEFCONFIG"
scripts/kconfig/merge_config.sh -m .config "$ROOT_DIR/configs/kernel/sm7150-ut.fragment"
make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" olddefconfig
make ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" -j"$JOBS" Image.gz dtbs modules

mkdir -p "$ARTIFACT_DIR/dtbs/qcom"
cp arch/arm64/boot/Image.gz "$ARTIFACT_DIR/Image.gz"
cp "arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb" "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb"

# Modul dipasang ke staging rootfs oleh build-rootfs.sh, bukan ke partisi mana pun.
printf 'kernel build selesai: %s\n' "$ARTIFACT_DIR/Image.gz"
