#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

[ -x "$ROOTFS_DIR/bin/busybox" ] || {
    echo "busybox-static belum ada di rootfs; jalankan build-rootfs.sh dulu" >&2
    exit 1
}

# build-initramfs tidak memerlukan root; seluruh output ada di work/.
rm -rf "$INITRAMFS_DIR"
mkdir -p "$INITRAMFS_DIR"/{bin,sbin,etc,dev,proc,sys,newroot,run/utroot}

cp "$ROOTFS_DIR/bin/busybox" "$INITRAMFS_DIR/bin/busybox"
chmod 0755 "$INITRAMFS_DIR/bin/busybox"
for applet in sh blkid losetup mount umount switch_root echo cat mkdir sleep; do
    ln -sf busybox "$INITRAMFS_DIR/bin/$applet"
done

cp "$ROOT_DIR/scripts/initramfs/init" "$INITRAMFS_DIR/init"
chmod 0755 "$INITRAMFS_DIR/init"

OUT="$ARTIFACT_DIR/initramfs.cpio.gz"
(cd "$INITRAMFS_DIR" && find . -print0 | sort -z | cpio --null -o --format=newc | gzip -9 > "$OUT")
printf 'initramfs: %s\n' "$OUT"
