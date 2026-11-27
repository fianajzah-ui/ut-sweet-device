#!/data/data/com.termux/files/usr/bin/bash
# Flash image UT ke sweet dari Termux (butuh root KernelSU, SUDAH ADA di HP ini).
# Hanya menimpa partisi boot + membuat /data/ubuntu.img.
# Partisi system/vendor/product Android sengaja TIDAK disentuh.
set -euo pipefail

IMGDIR="${1:-$HOME/ut-sweet-build/images}"
BOOT="/dev/block/bootdevice/by-name/boot"
UBUNTU_IMG="/data/ubuntu.img"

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

su -c "dd if='$IMGDIR/rootfs.img' of='$UBUNTU_IMG' bs=4M status=progress"
su -c "dd if='$IMGDIR/boot.img' of='$BOOT' bs=4M status=progress"
su -c "sync"
echo "Selesai. Ketik: su -c 'reboot'  (atau reboot dari menu power)"
