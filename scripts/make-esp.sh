#!/usr/bin/env bash
# Buat esp.img FAT32 dari staging, masukkan SEMUA file, baca balik & verifikasi.
# TIDAK membuat ESP final sebelum systemd-bootaa64.efi (PE/COFF ARM64) tersedia + lolos.
# Tidak flash / tidak tulis partisi. Butuh mtools + dosfstools.
set -euo pipefail
source "$(dirname "$0")/env.sh"
# shellcheck disable=SC1091
source "$ROOT_DIR/scripts/efi-verify.sh"

SBOOT="$ARTIFACT_DIR/systemd-bootaa64.efi"
VMLINUZ="$ARTIFACT_DIR/vmlinuz.efi"
INITRD="$ARTIFACT_DIR/initramfs.cpio.gz"
DTB="$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
ESP_IMG="$ARTIFACT_DIR/esp.img"
STAGE="$WORK_DIR/esp-stage"

for tool in mformat mmd mcopy mdir dd; do command -v "$tool" >/dev/null || { echo "STOP: $tool tidak ada (butuh mtools+dosfstools)" >&2; exit 1; }; done

# --- STOP sebelum ESP final jika systemd-boot ARM64 tidak tersedia + tidak lolos ---
[ -f "$SBOOT" ] || { echo "STOP: $SBOOT belum ada; tidak membuat ESP final" >&2; exit 1; }
verify_pe_coff_arm64 "$SBOOT" || { echo "STOP: systemd-boot bukan PE/COFF ARM64; tidak membuat ESP final" >&2; exit 1; }
[ -f "$VMLINUZ" ] && verify_pe_coff_arm64 "$VMLINUZ" || { echo "STOP: vmlinuz.efi bukan PE/COFF ARM64" >&2; exit 1; }
[ -f "$INITRD" ] || { echo "STOP: $INITRD hilang" >&2; exit 1; }
[ -f "$DTB" ] || { echo "STOP: $DTB hilang" >&2; exit 1; }

# --- staging konsisten ---
rm -rf "$STAGE"
mkdir -p "$STAGE/EFI/systemd/loader/entries" "$STAGE/EFI/boot" "$STAGE/dtbs/qcom"
cp "$SBOOT" "$STAGE/EFI/systemd/systemd-bootaa64.efi"
cp "$SBOOT" "$STAGE/EFI/boot/BOOTAA64.EFI"
printf 'default ubuntu\ntimeout 3\n' > "$STAGE/EFI/systemd/loader/loader.conf"
cat > "$STAGE/EFI/systemd/loader/entries/ubuntu.conf" <<CONF
title Ubuntu Touch
linux /vmlinuz.efi
initrd /initramfs.cpio.gz
devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb
options root=LABEL=pmOS_root rootfstype=ext4 rootwait
CONF
cp "$VMLINUZ" "$STAGE/vmlinuz.efi"
cp "$INITRD" "$STAGE/initramfs.cpio.gz"
cp "$DTB" "$STAGE/dtbs/qcom/sm7150-xiaomi-sweet.dtb"

# --- FAT32 image dari staging dengan mtools (bukan hanya dd+mkfs kosong) ---
rm -f "$ESP_IMG"
dd if=/dev/zero of="$ESP_IMG" bs=1M count=64
mformat -i "$ESP_IMG" -F -v ESP ::
mmd -i "$ESP_IMG" ::/EFI ::/EFI/systemd ::/EFI/systemd/loader ::/EFI/systemd/loader/entries ::/EFI/boot ::/dtbs ::/dtbs/qcom
mcopy -i "$ESP_IMG" "$STAGE/EFI/systemd/systemd-bootaa64.efi" ::/EFI/systemd/systemd-bootaa64.efi
mcopy -i "$ESP_IMG" "$STAGE/EFI/boot/BOOTAA64.EFI" ::/EFI/boot/BOOTAA64.EFI
mcopy -i "$ESP_IMG" "$STAGE/EFI/systemd/loader/loader.conf" ::/EFI/systemd/loader/loader.conf
mcopy -i "$ESP_IMG" "$STAGE/EFI/systemd/loader/entries/ubuntu.conf" ::/EFI/systemd/loader/entries/ubuntu.conf
mcopy -i "$ESP_IMG" "$STAGE/vmlinuz.efi" ::/vmlinuz.efi
mcopy -i "$ESP_IMG" "$STAGE/initramfs.cpio.gz" ::/initramfs.cpio.gz
mcopy -i "$ESP_IMG" "$STAGE/dtbs/qcom/sm7150-xiaomi-sweet.dtb" ::/dtbs/qcom/sm7150-xiaomi-sweet.dtb

# --- read back image & verify EVERY file really inside (not just size) ---
echo "=== mdir readback ==="; mdir -i "$ESP_IMG" ::
READBACK="$WORK_DIR/esp-readback"; rm -rf "$READBACK"; mkdir -p "$READBACK"
PAIRS=(
  "EFI/systemd/systemd-bootaa64.efi:$STAGE/EFI/systemd/systemd-bootaa64.efi"
  "EFI/boot/BOOTAA64.EFI:$STAGE/EFI/boot/BOOTAA64.EFI"
  "EFI/systemd/loader/loader.conf:$STAGE/EFI/systemd/loader/loader.conf"
  "EFI/systemd/loader/entries/ubuntu.conf:$STAGE/EFI/systemd/loader/entries/ubuntu.conf"
  "vmlinuz.efi:$STAGE/vmlinuz.efi"
  "initramfs.cpio.gz:$STAGE/initramfs.cpio.gz"
  "dtbs/qcom/sm7150-xiaomi-sweet.dtb:$STAGE/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
)
for pair in "${PAIRS[@]}"; do
    img="${pair%%:*}"; src="${pair#*:}"; out="$READBACK/$(echo "$img" | tr / _)"
    mcopy -i "$ESP_IMG" "::/$img" "$out"
    cmp "$src" "$out" || { echo "READBACK MISMATCH: $img" >&2; exit 1; }
    echo "OK readback+cmp: /$img"
done
mcopy -i "$ESP_IMG" ::/EFI/systemd/systemd-bootaa64.efi "$READBACK/systemd-bootaa64.efi"
verify_pe_coff_arm64 "$READBACK/systemd-bootaa64.efi" || { echo "STOP: systemd-boot di ESP bukan PE/COFF ARM64" >&2; exit 1; }
echo "esp.img -> $ESP_IMG (FAT32, semua file masuk + readback verified)"
