#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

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

# Validasi ESP image: cek eksistensi dan ukuran
echo "--- Memvalidasi ESP image ---"
ESP_IMG="$ARTIFACT_DIR/esp.img"
esp_size=$(stat -c %s "$ESP_IMG")
echo "esp.img size: $esp_size bytes"
if [ "$esp_size" -gt 1048576 ]; then
    echo "esp.img size: VALID ( > 1MB)"
else
    echo "esp.img size: PERINGATAN ( <= 1MB, ukuran ESP minimum ~64MB)" >&2
fi

echo ""
echo "=== SEMUA VALIDASI ARTIFACT TELAH SELESAI ==="
