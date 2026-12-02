#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

[ -x "$ROOTFS_DIR/bin/busybox" ] || {
    echo "busybox-static belum ada di rootfs; jalankan build-rootfs.sh dulu" >&2
    exit 1
}

# build-initramfs tidak memerlukan root; seluruh output ada di work/.
rm -rf "$INITRAMFS_DIR"
mkdir -p "$INITRAMFS_DIR"/{bin,sbin,etc,dev,proc,sys,newroot,run/utroot} \
         "$INITRAMFS_DIR/lib/aarch64-linux-gnu"

cp "$ROOTFS_DIR/bin/busybox" "$INITRAMFS_DIR/bin/busybox"
chmod 0755 "$INITRAMFS_DIR/bin/busybox"
for applet in sh losetup mount umount switch_root echo cat mkdir sleep stat ls tr; do
    ln -sf busybox "$INITRAMFS_DIR/bin/$applet"
done

# Ubuntu busybox-static tidak menyertakan applet blkid. init memakai blkid
# untuk LABEL=pmOS_root, jadi sertakan blkid util-linux beserta loader/libc-nya.
cp -a "$ROOTFS_DIR/sbin/blkid" "$INITRAMFS_DIR/sbin/blkid"
cp -a "$ROOTFS_DIR/usr/lib/aarch64-linux-gnu/ld-linux-aarch64.so.1" \
    "$INITRAMFS_DIR/lib/ld-linux-aarch64.so.1"
cp -a "$ROOTFS_DIR/usr/lib/aarch64-linux-gnu/libc.so.6" \
    "$ROOTFS_DIR/usr/lib/aarch64-linux-gnu/libblkid.so.1.1.0" \
    "$ROOTFS_DIR/usr/lib/aarch64-linux-gnu/libblkid.so.1" \
    "$INITRAMFS_DIR/lib/aarch64-linux-gnu/"

cp "$ROOT_DIR/scripts/initramfs/init" "$INITRAMFS_DIR/init"
chmod 0755 "$INITRAMFS_DIR/init"

OUT="$ARTIFACT_DIR/initramfs.cpio.gz"
(cd "$INITRAMFS_DIR" && find . -print0 | sort -z | cpio --null -o --format=newc | gzip -9 > "$OUT")
printf 'initramfs: %s\n' "$OUT"
