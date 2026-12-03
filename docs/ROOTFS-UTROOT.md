# ROOTFS-UTROOT

Canonical: **native Ubuntu Touch ARM64 `ext4` + `LABEL=UTROOT`.** `pmOS_root` legacy. `root=LABEL=UTROOT rootfstype=ext4 rootwait`,`init=/sbin/init`,`switch_root→/sbin/init`.

## Builder
`scripts/build-rootfs.sh` `mke2fs -q -F -t ext4 -b 4096 -L UTROOT -d`,`IMAGE_SIZE_MB=6144`,Ubuntu Touch 24.04.5 + Ubuntu Base 24.04.3 + `ubuntu-touch-mainline`/`ubuntu-touch-core-mainline`/`ubuntu-minimal`+Lomiri etc. `scripts/verify-artifacts.sh` `UTROOT`,`ext4`,`/sbin/init`,`sha256`. `scripts/build-initramfs.sh`. **not run kita.**

## Status
**MAP-18 `PARTIALLY READY` source alignment; MAP-19 `PARTIALLY READY` build-readiness.** canonical applied. **Actual `UTROOT` rootfs NOT FOUND / not built kita; `mke2fs` not run; label not read back; `/sbin/init` actual not inspected; runtime `blkid`; no mount; no `switch_root`.** not `VERIFIED`.

## Safety
No `mkfs`,no `mke2fs`-on-device,no `tune2fs`/`e2label`,no `userdata`,no `microSD`,no `ubuntu.img`/loop,no fallback,no `pmOS_root`,no `STANDALONE` standalone merge. `rootfs` separate physical/logical target; **no safe location kita.**
