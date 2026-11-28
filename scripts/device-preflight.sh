#!/usr/bin/env bash
# Preflight READ-ONLY di perangkat. Tidak menulis partisi boot/system/vendor.
set -uo pipefail
source "$(dirname "$0")/env.sh"

BACKUP="/storage/emulated/0/Download/boot_sweet.img"
EXPECTED_MD5="dbfee80cbd3cb1edb060c21020482262"

echo "=== sweet UT mainline preflight (read-only) ==="
echo "device      : $(getprop ro.product.device 2>/dev/null || echo '?')"
echo "model       : $(getprop ro.product.model 2>/dev/null || echo '?')"
echo "android     : $(getprop ro.build.version.release 2>/dev/null || echo '?')"
echo "arch        : $(uname -m)"

if [ -f "$BACKUP" ]; then
    echo -n "backup boot : "
    md5sum "$BACKUP"
    echo "expected md5: $EXPECTED_MD5"
else
    echo "PERINGATAN: backup boot tidak ditemukan: $BACKUP"
fi

echo "partisi boot saat ini (hanya dibaca):"
if command -v su >/dev/null 2>&1; then
    su -c 'dd if=/dev/block/bootdevice/by-name/boot bs=4096 status=none 2>/dev/null | md5sum' \
        || echo "tidak bisa membaca boot (izin root ditolak)"
else
    echo "su tidak tersedia; lewatkan"
fi

echo "ruang bebas:"
df -h /data /storage/emulated/0/Download 2>/dev/null || true

echo "artifact lokal:"
find "$ARTIFACT_DIR" -maxdepth 2 -type f -printf '%P %s byte\n' 2>/dev/null | sort || true

echo "=== tidak ada perintah flash yang dijalankan ==="
