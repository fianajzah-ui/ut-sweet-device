#!/data/data/com.termux/files/usr/bin/bash
# Flash image UT ke sweet dari Termux (butuh root KernelSU, SUDAH ADA di HP ini).
# Hanya menimpa partisi boot + membuat /data/ubuntu.img.
# Partisi system/vendor/product Android sengaja TIDAK disentuh.
set -euo pipefail

BOOT="/dev/block/bootdevice/by-name/boot"
UBUNTU_IMG="/data/ubuntu.img"

# Terima argumen folder, kalau tidak ada cari otomatis (termasuk struktur artifact
# dari `gh run download`, yang menyimpan file di artifacts/images/).
IMGDIR="${1:-}"
if [ -z "$IMGDIR" ]; then
    for cand in \
        "$HOME/ut-sweet-build/images" \
        "$HOME/ut-sweet-build/artifacts/images" \
        "$HOME/ut-sweet-build/artifacts"; do
        if [ -s "$cand/boot.img" ] && [ -s "$cand/rootfs.img" ]; then
            IMGDIR="$cand"
            break
        fi
    done
fi
IMGDIR="${IMGDIR:-$HOME/ut-sweet-build/images}"
echo "Folder image: $IMGDIR"

for f in boot.img rootfs.img; do
    [ -s "$IMGDIR/$f" ] || { echo "ERROR: $IMGDIR/$f tidak ada"; exit 1; }
done

echo "============================================================"
echo "AKAN MENIMPA: $BOOT"
echo "AKAN MENULIS : $UBUNTU_IMG"
echo "Partisi system/vendor/product TIDAK diubah."
echo "Pastikan sudah backup dan firmware ID tersimpan."
echo "============================================================"
read -r -p "Ketik YA (huruf besar) untuk lanjut: " jawab
[ "$jawab" = "YA" ] || { echo "Dibatalkan."; exit 1; }

# toybox dd (Termux) tidak punya `status=progress`, jadi pakai dd polos.
su -c "dd if='$IMGDIR/rootfs.img' of='$UBUNTU_IMG' bs=4M"
su -c "dd if='$IMGDIR/boot.img' of='$BOOT' bs=4M"
su -c "sync"
echo "Selesai. Ketik: su -c 'reboot'  (atau reboot dari menu power)"
