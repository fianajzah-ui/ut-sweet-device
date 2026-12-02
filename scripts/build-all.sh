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

# U-Boot Tauchgang untuk Qualcomm sweet (Snapdragon 732G / SM7150-AC).
# Kconfig order (upstream mekanisme): base defconfig -> layer supplemental -> olddefconfig.
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
# Batasan: qcom_defconfig + SM7150 + UFS + EFI + BLKMAP + qcom-phone TIDAK membuktikan
# sweet hardware (UFS/PHY/PMIC/board), tidak ada sweet_defconfig, dan packaging ABL sweet belum dibuktikan.
make -C "$U_BOOT_SRC" qcom_defconfig || { echo "FATAL: make qcom_defconfig gagal" >&2; exit 1; }
# Layer upstream supplemental config for the tauchgang branch and phone board settings.
cat "$U_BOOT_SRC/configs/tauchgang.config" >> "$U_BOOT_SRC/.config"
cat "$U_BOOT_SRC/board/qualcomm/qcom-phone.config" >> "$U_BOOT_SRC/.config"
# Arahkan DTB U-Boot sendiri ke DTS sweet upstream (evidence: dts/upstream/.../sm7150-xiaomi-sweet.dts);
# TIDAK mengklaim U-Boot sudah terbukti menginit hardware sweet.
"$U_BOOT_SRC/scripts/config" --file "$U_BOOT_SRC/.config" --set-str CONFIG_DEFAULT_DEVICE_TREE qcom/sm7150-xiaomi-sweet
make -C "$U_BOOT_SRC" olddefconfig || { echo "FATAL: make olddefconfig gagal" >&2; exit 1; }
# Verifikasi hasil konfigurasi .config sebelum build (bukan hanya make berhasil).
for sym in \
    CONFIG_ARCH_SNAPDRAGON \
    CONFIG_CLK_QCOM_SM7150 \
    CONFIG_PINCTRL_QCOM_SM7150 \
    CONFIG_UFS \
    CONFIG_QCOM_UFS \
    CONFIG_PHY_QCOM_QMP_UFS \
    CONFIG_MMC_SDHCI_MSM \
    CONFIG_FIT \
    CONFIG_BOOTSTD_FULL \
    CONFIG_BLKMAP \
    CONFIG_CMD_BLKMAP \
    CONFIG_EFI_LOADER \
    CONFIG_CMD_BOOTMENU; do
    grep -q "^${sym}=y" "$U_BOOT_SRC/.config" || { echo "FATAL: $sym bukan y di .config" >&2; exit 1; }
done
grep -q '^CONFIG_ENV_DEFAULT_ENV_TEXT_FILE="board/qualcomm/qcom-phone.env"' "$U_BOOT_SRC/.config" || { echo "FATAL: ENV_DEFAULT_ENV_TEXT_FILE bukan qcom-phone.env" >&2; exit 1; }
grep -q '^CONFIG_DEFAULT_DEVICE_TREE="qcom/sm7150-xiaomi-sweet"' "$U_BOOT_SRC/.config" || { echo "FATAL: DEFAULT_DEVICE_TREE bukan qcom/sm7150-xiaomi-sweet" >&2; exit 1; }
make -C "$U_BOOT_SRC" -j$(nproc) 2>&1 | tail -10

# Verifikasi u-boot binary ada
if [ ! -f "$U_BOOT_SRC/u-boot.bin" ]; then
    echo "FATAL: u-boot.bin tidak ditemukan setelah build" >&2
    exit 1
fi

cp "$U_BOOT_SRC/u-boot.bin" "$ARTIFACT_DIR/u-boot.bin"

echo "U-Boot Tauchgang build valid: $ACTUAL_COMMIT"
cd "$ROOT_DIR"

# === systemd-boot ARM64 (PE/COFF) harus ada + lolos SEBELUM ESP final dibuat ===
"$ROOT_DIR/scripts/build-systemd-boot.sh"

# === Generate EFI System Partition with systemd-boot (FAT32 + mtools + readback) ===
"$ROOT_DIR/scripts/make-esp.sh"

echo "build selesai. TIDAK ada partisi yang ditulis."

# === SHA256SUMS di regenerasi SETELAH semua artifact (u-boot, systemd-boot, esp, kernel, rootfs) ===
(cd "$ARTIFACT_DIR" && find . -type f -not -name SHA256SUMS -not -name 'sha256sums-verify.log' -print0 | sort -z | xargs -0 sha256sum) > "$ARTIFACT_DIR/SHA256SUMS"
echo "SHA256SUMS regenerated for all artifacts in $ARTIFACT_DIR"
