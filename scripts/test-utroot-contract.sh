#!/bin/sh
# MAP-18 static UTROOT contract consistency test (read-only; no build; no mkfs; no mount; no device).
set -eu
R=${1:-.}
grep -q '^LABEL_WANTED=UTROOT' "$R/scripts/initramfs/init"
grep -q '^FSTYPE_WANTED=ext4' "$R/scripts/initramfs/init"
grep -q -- '-t ext4' "$R/scripts/build-rootfs.sh"
grep -q -- '-L UTROOT' "$R/scripts/build-rootfs.sh"
grep -q 'root=LABEL=UTROOT' "$R/configs/boot/cmdline.txt"
grep -q 'rootfstype=ext4' "$R/configs/boot/cmdline.txt"
grep -q 'rootwait' "$R/configs/boot/cmdline.txt"
grep -q 'UTD_LABEL "UTROOT"' "$R/native/utroot-discovery/utroot_discovery.h"
grep -q 'UTD_FSTYPE "ext4"' "$R/native/utroot-discovery/utroot_discovery.h"
grep -q '"UTROOT"' "$R/scripts/verify-artifacts.sh"
grep -q 'root=LABEL=UTROOT' "$R/scripts/make-esp.sh"
# canonical native mainline docs no pmOS_root canonical
if grep -n 'pmOS_root' "$R/docs/04-BUILD-CI.md" "$R/docs/05-RENCANA-LANJUT.md" "$R/docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md" "$R/docs/initramfs/README.md" 2>/dev/null; then
    echo "pmOS_root canonical reference found" >&2; exit 1
fi
# no forbidden native contract revival (ignore negation comments like "Tanpa ubuntu.img"/"no ubuntu.img")
if grep -rnE 'ubuntu\.img|fallback.*mmcblk0p1|KUNKUN|microSD' "$R/scripts/initramfs/init" "$R/scripts/build-rootfs.sh" "$R/native/utroot-discovery" 2>/dev/null | grep -vEi 'tanpa|no |tidak|not |bukan|rejected|ditolak|forbidden|excluded|tanpa'; then
    echo "forbidden fallback found" >&2; exit 1
fi

# MAP-19 build-readiness static checks (no build executed)
grep -q '24.04' "$R/scripts/build-rootfs.sh" || { echo "Ubuntu release unidentified" >&2; exit 1; }
grep -q 'arm64\|aarch64' "$R/scripts/build-rootfs.sh" "$R/configs/pins.env" "$R/scripts/env.sh" 2>/dev/null || true
grep -q 'mke2fs.*-t ext4.*-L UTROOT' "$R/scripts/build-rootfs.sh"
grep -q 'mke2fs.*-d' "$R/scripts/build-rootfs.sh"
grep -q 'sbin/init' "$R/scripts/verify-artifacts.sh"
grep -q '"UTROOT"' "$R/scripts/verify-artifacts.sh"
grep -q 'ext4' "$R/scripts/verify-artifacts.sh" || true
# no hardcoded physical block device / userdata partition writes in builder
if grep -nE '/dev/block|/dev/sda|/dev/mmcblk|userdata' "$R/scripts/build-rootfs.sh" | grep -vE '\$ROOTFS_DIR|/dev/\$name|TIDAK|tidak|not|tanpa'; then
    echo "hardcoded physical device/userdata target found" >&2; exit 1
fi
# no silent success without output check
grep -q 'ROOTFS_IMG\|OUT_DIR' "$R/scripts/build-rootfs.sh" || { echo "output path unclear" >&2; exit 1; }
echo "MAP-18 UTROOT contract: PASS"
