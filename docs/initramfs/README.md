# Native Ubuntu Touch Initramfs (no Halium)

**Native sweet initramfs source** `scripts/initramfs/init` (PID1 BusyBox sh; `PATH`;`LABEL_WANTED=UTROOT`,`FSTYPE_WANTED=ext4`,`MAX_RETRY=30`,`NEWROOT=/newroot`; mount `/proc`,`/sys`,`/dev`,devtmpfs,devpts,tmpfs; `blkid`,`stat -L`,mountinfo,`ROOT`,`ROOTDELAY`,`ROOTFSTYPE`; **no ubuntu.img,no loop,no exFAT,no fsck**; `LABEL=UTROOT`,`TYPE=ext4`; `mount ro→remount,rw`; `/newroot/sbin/init`; `exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`; `mount --move`,`chroot`,`/dev/console`; fail-closed panic; `docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`,`scripts/build-initramfs.sh`,`scripts/build-rootfs.sh`).
**not changed by MAP-10.** `scripts/build-initramfs.sh` busybox-static + applets + `blkid`+libs → `initramfs.cpio.gz` (not built here).

## Order (planned; not runtime PASS)
kernel→`/init`;pseudo-fs;**block-device discovery (separate;not implemented)**;`super`;**LP parser (`native/lp-parser`;not DM-coupled)**;validate;**spec**;render;**Device Mapper executor (separate;NOT implemented)**;**`UTROOT` separate (not created)**;`blkid`,ext4,`/sbin/init`,`mount ro→rw`,`switch_root`.

## Status
- native UT source **PARTIAL**; no built native UT initramfs; `ci-rd.cpio`=**Halium reference only, NOT final, NOT adopted**; **no Halium**; no Android container; `UTROOT` **not stock/not created**; no runtime `switch_root`.
- **MAP-03 `PARTIALLY READY`**; **MAP-04 `ARCHITECTURE PARTIALLY READY`**; **MAP-10 `PARTIALLY INTEGRATED`.**
- DM executor not implemented; block-discovery not implemented; no production ARM64 binary; `boot-current` AVB BLOCKED; no runtime. `LABEL=UTROOT`+`TYPE=ext4`.
