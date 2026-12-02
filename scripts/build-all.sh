#!/usr/bin/env bash
# Orkestrasi build penuh. Output hanya di work/ dan out/; tidak ada flash.
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR" "$ARTIFACT_DIR"

FETCH_KERNEL="${FETCH_KERNEL:-1}"

# FETCH_KERNEL=0: pakai kernel v7.2 pinned yang sudah ada; jangan git fetch.
if [ "$FETCH_KERNEL" = 1 ]; then
    "$ROOT_DIR/scripts/fetch-kernel.sh"
else
    git -C "$KERNEL_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1 || { echo "KERNEL_DIR bukan source kernel v7.2: $KERNEL_DIR" >&2; exit 1; }
fi
"$ROOT_DIR/scripts/build-kernel.sh"

# Bangun rootfs UT ke work/out
if [ "$(id -u)" -eq 0 ]; then
    "$ROOT_DIR/scripts/build-rootfs.sh"
else
    sudo -E "$ROOT_DIR/scripts/build-rootfs.sh"
fi

# Bangun initramfs
"$ROOT_DIR/scripts/build-initramfs.sh"

# === Build U-Boot Tauchgang untuk ABL ===
# Source: https://github.com/sm7150-mainline/u-boot (branch tauchgang)
# Pin: f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd
U_BOOT_SRC="$WORK_DIR/u-boot-tauchgang"
U_BOOT_PIN="f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd"
U_BOOT_REPO="https://github.com/sm7150-mainline/u-boot.git"

if [ ! -d "$U_BOOT_SRC" ]; then
    git clone "$U_BOOT_REPO" "$U_BOOT_SRC"
fi
git -C "$U_BOOT_SRC" checkout --detach "$U_BOOT_PIN"

# Cek checkout commit yang tepat
ACTUAL_COMMIT=$(git -C "$U_BOOT_SRC" rev-parse HEAD)
if [ "$ACTUAL_COMMIT" != "$U_BOOT_PIN" ]; then
    echo "FATAL: U-Boot source checkout $ACTUAL_COMMIT != $U_BOOT_PIN" >&2
    exit 1
fi

# Build U-Boot dengan konfigurasi upstream untuk Qualcomm Snapdragon 8 (SM7150 sweet family).
make -C "$U_BOOT_SRC" qcom_defconfig || { echo "FATAL: make qcom_defconfig gagal" >&2; exit 1; }
# Layer upstream supplemental config for the tauchgang branch and phone board settings.
cat "$U_BOOT_SRC/configs/tauchgang.config" >> "$U_BOOT_SRC/.config"
cat "$U_BOOT_SRC/board/qualcomm/qcom-phone.config" >> "$U_BOOT_SRC/.config"
make -C "$U_BOOT_SRC" olddefconfig || { echo "FATAL: make olddefconfig gagal" >&2; exit 1; }
# Verifikasi hasil konfigurasi sebelum build.
grep -q '^CONFIG_ARCH_SNAPDRAGON=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_UFS=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_QCOM_UFS=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_FIT=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_BOOTSTD_FULL=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_BLKMAP=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_CMD_BLKMAP=y' "$U_BOOT_SRC/.config"
grep -q '^CONFIG_ENV_DEFAULT_ENV_TEXT_FILE="board/qualcomm/qcom-phone.env"' "$U_BOOT_SRC/.config"
make -C "$U_BOOT_SRC" -j$(nproc) 2>&1 | tail -10

# Verifikasi u-boot binary ada
if [ ! -f "$U_BOOT_SRC/u-boot.bin" ]; then
    echo "FATAL: u-boot.bin tidak ditemukan setelah build" >&2
    exit 1
fi

cp "$U_BOOT_SRC/u-boot.bin" "$ARTIFACT_DIR/u-boot.bin"

echo "U-Boot Tauchgang build valid: $ACTUAL_COMMIT"
cd "$ROOT_DIR"

# === Generate EFI System Partition with systemd-boot ===
# Buat staging directory untuk ESP
ESP_STAGE="$WORK_DIR/esp-stage"
rm -rf "$ESP_STAGE"
mkdir -p "$ESP_STAGE/EFI/systemd/loader/entries" "$ESP_STAGE/EFI/boot" "$ESP_STAGE/dtbs/qcom"

# Tulis loader.conf
echo "default ubuntu" > "$ESP_STAGE/EFI/systemd/loader/loader.conf"
echo "timeout 3" >> "$ESP_STAGE/EFI/systemd/loader/loader.conf"

# Tulis loader entry untuk Ubuntu Touch
cat > "$ESP_STAGE/EFI/systemd/loader/entries/ubuntu.conf" << 'EOF'
title Ubuntu Touch
linux /vmlinuz.efi
initrd /initramfs.cpio.gz
devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb
options root=LABEL=pmOS_root rootfstype=ext4 rootwait
EOF

# Copy file-file yang dibangun kernel dan rootfs ke staging ESP
cp "$ARTIFACT_DIR/vmlinuz.efi" "$ESP_STAGE/vmlinuz.efi"
cp "$ARTIFACT_DIR/initramfs.cpio.gz" "$ESP_STAGE/initramfs.cpio.gz"
cp "$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb" "$ESP_STAGE/dtbs/qcom/sm7150-xiaomi-sweet.dtb"

# Buat ESP image FAT32
dd if=/dev/zero of="$ARTIFACT_DIR/esp.img" bs=1M count=64
mkfs.vfat -n "ESP" "$ARTIFACT_DIR/esp.img"

echo "ESP stage prepared at $ESP_STAGE"
echo "build selesai. TIDAK ada partisi yang ditulis."
