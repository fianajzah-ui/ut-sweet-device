#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
# shellcheck disable=SC1091
source "$ROOT_DIR/scripts/efi-verify.sh" 2>/dev/null || source "$(dirname "$0")/efi-verify.sh"

ARTIFACT_DIR="${ARTIFACT_DIR:-$OUT_DIR}"
cd "$ARTIFACT_DIR"

echo "=== Verifikasi Artifact New-Generation ==="

required=(
    u-boot.bin
    Image.gz
    initramfs.cpio.gz
    dtbs/qcom/sm7150-xiaomi-sweet.dtb
    rootfs-xiaomi-sweet.img
    manifest.json
    SHA256SUMS
    vmlinuz.efi
    systemd-bootaa64.efi
    esp.img
)

missing=0
for f in "${required[@]}"; do
    if [ ! -f "$f" ]; then
        echo "artifact hilang: $f" >&2
        missing=1
    fi
done

if [ "$missing" -eq 1 ]; then
    echo "BENARANYa: beberapa artifact wajib tidak ada" >&2
    exit 1
fi

# Verify SHA256 hash kesesuaian
echo "--- Memverifikasi SHA256SUMS ---"
if sha256sum --check SHA256SUMS; then
    echo "SHA256SUMS: OK"
else
    echo "SHA256SUMS: GAGAL" >&2
    exit 1
fi

# Validasi rootfs image: cek label ext4 dan ada /sbin/init
echo "--- Memvalidasi rootfs-image ---"
ROOTFS_IMG="$ARTIFACT_DIR/rootfs-xiaomi-sweet.img"
size=$(stat -c %s "$ROOTFS_IMG")
echo "rootfs-xiaomi-sweet.img size: $size bytes"

label=""
if command -v blkid >/dev/null 2>&1; then
    label=$(blkid -s LABEL -o value "$ROOTFS_IMG" 2>/dev/null || true)
fi
if [ -z "$label" ]; then
    label=$(debugfs -R "stats" "$ROOTFS_IMG" 2>/dev/null | awk -F': *' '/Filesystem volume name/ {print $2}' || true)
fi
if [ "$label" != "pmOS_root" ]; then
    echo "Rootfs label SALAH/tidak terverifikasi: '${label:-<kosong>}' (harus pmOS_root)" >&2
    exit 1
fi
echo "Rootfs label pmOS_root: VALID"

if debugfs -R "stat /sbin/init" "$ROOTFS_IMG" >/dev/null 2>&1; then
    echo "rootfs /sbin/init: VALID"
else
    echo "rootfs /sbin/init: TIDAK DITEMUKAN" >&2
    exit 1
fi

if [ "$size" -gt 1048576 ]; then
    echo "rootfs image size: VALID ( > 1MB)"
else
    echo "rootfs image size: PERINGATAN ( <= 1MB, kemungkinan kurang)" >&2
fi

# Validasi u-boot.bin: binary payload U-Boot mentah dari build upstream (tidak image
# dengan magic legacy; syarat validitas = ada + ukuran > 0 + berasal dari build pinned).
echo "--- Memvalidasi u-boot.bin ---"
UBOOT_IMG="$ARTIFACT_DIR/u-boot.bin"
uboot_size=$(stat -c %s "$UBOOT_IMG")
if [ "$uboot_size" -le 0 ]; then
    echo "u-boot.bin kosong" >&2
    exit 1
fi
echo "u-boot.bin: ada, ukuran ${uboot_size} bytes (raw U-Boot payload; magic legacy tidak berlaku untuk raw binary)"

# Validasi vmlinuz.efi: harus berupa EFI executable untuk ARM64
echo "--- Memvalidasi vmlinuz.efi ---"
VMLINUZ_EFI="$ARTIFACT_DIR/vmlinuz.efi"
vmlinuz_size=$(stat -c %s "$VMLINUZ_EFI")
vmlinuz_info=$(file "$VMLINUZ_EFI")
echo "vmlinuz.efi size: $vmlinuz_size bytes"
echo "vmlinuz.efi type: $vmlinuz_info"
if ! echo "$vmlinuz_info" | grep -qi 'EFI'; then
    echo "vmlinuz.efi bukan file EFI executable" >&2
    exit 1
fi
if ! echo "$vmlinuz_info" | grep -qi 'aarch64'; then
    echo "vmlinuz.efi bukan EFI executable ARM64" >&2
    exit 1
fi
verify_pe_coff_arm64 "$VMLINUZ_EFI" || { echo "vmlinuz.efi bukan PE32+ coff-arm64/aarch64" >&2; exit 1; }

# Validasi dtb: cek eksistensi dan ukuran
echo "--- Memvalidasi DTB ---"
DTB="$ARTIFACT_DIR/dtbs/qcom/sm7150-xiaomi-sweet.dtb"
dtb_size=$(stat -c %s "$DTB")
dtb_info=$(file "$DTB")
echo "DTB size: $dtb_size bytes"
echo "DTB type: $dtb_info"
if ! echo "$dtb_info" | grep -qi 'Device Tree Blob'; then
    echo "DTB bukan device tree blob" >&2
    exit 1
fi

# Validasi initramfs.cpio.gz: cek integritas gzip dan ukuran
echo "--- Memvalidasi initramfs.cpio.gz ---"
gzip -t "$ARTIFACT_DIR/initramfs.cpio.gz"
cpio_size=$(stat -c %s "$ARTIFACT_DIR/initramfs.cpio.gz")
echo "initramfs.cpio.gz size: $cpio_size bytes (VALID)"

# Validasi ESP image: baca balik isi FAT32 + verifikasi semua file + systemd-boot PE/COFF ARM64 (bukan hanya ukuran)
echo "--- Memvalidasi ESP image (isi, bukan hanya ukuran) ---"
ESP_IMG="$ARTIFACT_DIR/esp.img"
esp_size=$(stat -c %s "$ESP_IMG")
echo "esp.img size: $esp_size bytes"
[ "$esp_size" -gt 1048576 ] || { echo "esp.img terlalu kecil" >&2; exit 1; }
command -v mdir >/dev/null || { echo "STOP: mdir tidak ada (butuh mtools)" >&2; exit 1; }
command -v mcopy >/dev/null || { echo "STOP: mcopy tidak ada (butuh mtools)" >&2; exit 1; }
echo "=== mdir ESP ==="; mdir -i "$ESP_IMG" ::
ESP_TMP="$ARTIFACT_DIR/.esp-verify"; rm -rf "$ESP_TMP"; mkdir -p "$ESP_TMP"
ESP_FILES=(
  EFI/systemd/systemd-bootaa64.efi
  EFI/boot/BOOTAA64.EFI
  EFI/systemd/loader/loader.conf
  EFI/systemd/loader/entries/ubuntu.conf
  vmlinuz.efi
  initramfs.cpio.gz
  dtbs/qcom/sm7150-xiaomi-sweet.dtb
)
for f in "${ESP_FILES[@]}"; do
    mcopy -i "$ESP_IMG" "::/$f" "$ESP_TMP/$(echo "$f" | tr / _)" || { echo "ESP hilang di image: /$f" >&2; exit 1; }
    echo "ESP berisi: /$f"
done
verify_pe_coff_arm64 "$ESP_TMP/EFI_systemd_systemd-bootaa64.efi" || { echo "systemd-boot di ESP bukan PE/COFF ARM64" >&2; exit 1; }
verify_pe_coff_arm64 "$ESP_TMP/EFI_boot_BOOTAA64.EFI" || { echo "BOOTAA64 di ESP bukan PE/COFF ARM64" >&2; exit 1; }
verify_pe_coff_arm64 "$ESP_TMP/vmlinuz.efi" || { echo "vmlinuz.efi di ESP bukan PE/COFF ARM64" >&2; exit 1; }
gzip -t "$ESP_TMP/initramfs.cpio.gz" || { echo "initramfs di ESP korup" >&2; exit 1; }
file "$ESP_TMP/dtbs_qcom_sm7150-xiaomi-sweet.dtb" | grep -qi 'Device Tree Blob' || { echo "DTB di ESP bukan DTB" >&2; exit 1; }
grep -q 'root=LABEL=pmOS_root' "$ESP_TMP/EFI_systemd_loader_entries_ubuntu.conf" || { echo "ubuntu.conf options salah" >&2; exit 1; }
grep -q '^linux /vmlinuz.efi' "$ESP_TMP/EFI_systemd_loader_entries_ubuntu.conf" || { echo "ubuntu.conf linux salah" >&2; exit 1; }
# separate artifact systemd-boot
verify_pe_coff_arm64 "$ARTIFACT_DIR/systemd-bootaa64.efi" || { echo "artifact systemd-bootaa64.efi bukan PE/COFF ARM64" >&2; exit 1; }
# NOTE: loader dir for systemd-boot is EFI/systemd/loader (konfirmasi upstream systemd v255).
rm -rf "$ESP_TMP"
echo "ESP image: VALID (FAT32, semua file masuk, readback, PE/COFF ARM64, loader+entry, DTB, initramfs)"

echo ""
echo "=== SEMUA VALIDASI ARTIFACT TELAH SELESAI ==="
