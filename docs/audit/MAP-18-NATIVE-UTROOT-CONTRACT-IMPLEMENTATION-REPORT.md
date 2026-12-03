# MAP-18 — Native UTROOT Contract Implementation & Source Alignment (NO HALIUM)

**MAP-18, bukan MAP-19.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia. **Source/config/doc alignment; not runtime; not mount.**

## 1. Executive summary
Canonical contract disetujui & diterapkan konsisten: **`ext4` + `LABEL=UTROOT` + native UT rootfs + MAP-16 discovery + `switch_root→/sbin/init`.** **`pmOS_root` kontrak lama digantikan `UTROOT`.** `scripts/build-rootfs.sh`,`scripts/initramfs/init`,`configs/boot/cmdline.txt`,`scripts/verify-artifacts.sh`,`scripts/build-initramfs.sh`,`scripts/make-esp.sh`,`scripts/ut-mainline.sh`,active docs `docs/04-BUILD-CI.md`,`docs/05-RENCANA-LANJUT.md`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`,`README.md`,`redmi.md`,`docs/initramfs`,**`native/utroot-discovery`** aligned. **No mount; no `switch_root`; no mkfs/mke2fs/e2label/tune2fs/resize2fs/fsck; no rootfs/image; no block; no DM; no kernel/pin change; no Halium; no `ubuntu.img`/microSD/loop/`userdata`-root/fallback mmcblk0p1/KUNKUN.** **Static contract test `PASS`; shell syntax `PASS`; regression retained; `git diff --check` PASS.** Not runtime.

## 2. Repository baseline
`main`; HEAD `ae144ba…`+prior native; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; **no user work overwritten;** MAP-16/17 read + verify `pmOS_root`/`UTROOT`/`LABEL_WANTED`/`FSTYPE_WANTED`/`ROOTFS_LABEL`/`root=LABEL=`. **kernel v7.2 + pin checksum recorded** `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`; `configs/pins.env` unchanged.

## 3. Canonical contract decision
**`ext4`,`UTROOT`,native UT,`native/utroot-discovery`,`switch_root→/sbin/init`.** no silently back to `pmOS_root`. **MAP-16 `UTD_LABEL=UTROOT`,`UTD_FSTYPE=ext4`.** `docs/boot` `UTROOT`. no standalone-architecture merge.

## 4. Files changed
**source/config:** `scripts/build-rootfs.sh`,`scripts/initramfs/init`,`configs/boot/cmdline.txt`,`scripts/verify-artifacts.sh`,`scripts/build-initramfs.sh`,`scripts/make-esp.sh`,`scripts/ut-mainline.sh`. **docs:** `docs/04-BUILD-CI.md`,`docs/05-RENCANA-LANJUT.md`,`README.md`,`redmi.md`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`(conflict resolved; already `UTROOT`). **new test** `scripts/test-utroot-contract.sh`. **No kernel/MAP-08..16/native-* change; no `native/utroot-discovery` interface change; no `STANDALONE_LINUX_ARCHITECTURE`/excluded standalone change; no `docs/audit*` historical rewrite; no `docs/audits` pmOS-source rewrite.**

## 5. Rootfs builder alignment
`mke2fs -q -F -t ext4 -b 4096 -L UTROOT -d` (was `-L pmOS_root`); `ext4` kept; not run; no image. verify `blkid`/`debugfs` label `UTROOT`.

## 6. Initramfs alignment
`LABEL_WANTED=UTROOT` (was `pmOS_root`); `FSTYPE_WANTED=ext4` kept; comment; `list_label_devices` `LABEL=UTROOT`; **discovery/mount/error/`switch_root` not altered except label;** no Halium; no `ubuntu.img`. `native/utroot-discovery` `UTROOT`. no change init flow.

## 7. Boot cmdline alignment
`root=LABEL=UTROOT rootfstype=ext4 rootwait`; `root=LABEL=UTROOT`; `rootfstype=ext4`,`rootwait`,rest kept. systemd-boot ESP `options root=LABEL=UTROOT...` + verify `grep root=LABEL=UTROOT`. not run.

## 8. Documentation alignment
active docs canonical `UTROOT`,`pmOS_root`→legacy replaced; `ROOTFS_LABEL=UTROOT`,`mke2fs -L UTROOT`,`LABEL_WANTED=UTROOT`,`root=LABEL=UTROOT`,artifact `rootfs...ext4 UTROOT`,`verify-artifacts`; no `pmOS_root` canonical; **standalone-excluded `STANDALONE_LINUX_ARCHITECTURE` NOT re-enable `ubuntu.img`/microSD/loop/fallback; `pmOS_root` pmOS references in `docs/audits/MAP-07` pmOS source + `docs/audit*` history not rewritten.** no `UTROOT` artifact claimed.

## 9. MAP-16 compatibility
`native/utroot-discovery` `UTD_LABEL=UTROOT`,`UTD_FSTYPE=ext4`,interface unchanged; no `pmOS_root`.

## 10. Static consistency tests (`scripts/test-utroot-contract.sh`, read-only)
`PASS`. checks `LABEL_WANTED=UTROOT`,`FSTYPE=ext4`,`mke2fs -t ext4`,`-L UTROOT`,`root=LABEL=UTROOT`,`rootfstype=ext4`,`rootwait`,`UTD_*`,`verify-artifacts UTROOT`,`make-esp`,no `pmOS_root` canonical,no `ubuntu.img`/`fallback mmcblk0p1`/`KUNKUN`/`microSD`,no Halium. (context not blind replace; comments legacy/negation handled.) no build.

## 11. Shell syntax
`sh -n scripts/initramfs/init`; `bash -n scripts/build-rootfs.sh scripts/build-initramfs.sh scripts/verify-artifacts.sh scripts/make-esp.sh scripts/ut-mainline.sh scripts/test-utroot-contract.sh`. **PASS.** no run build.

## 12. Regression actual (not targets)
**MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58; MAP-15 36/36; MAP-16 29/29.** no changes. MAP-08/10 not changed. `git diff --check` PASS.

## 13. Kernel & pin integrity
before/after `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,all `BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`CONFIG_BLK_DEV_DM*`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no change; no kernel source/artifact/.config; no toolchain. no `pmOS_root` pin.

## 14. Safety audit
no mkfs/mke2fs-on-device/e2label/tune2fs/resize2fs/fsck/fs-write; no `mke2fs` run; no `tune2fs`; no `e2label`; **no mount; no `switch_root`; no block; no raw `super`; no DM ioctl; no partition; no `userdata`; no microSD; no loop; no `ubuntu.img`; no `KUNKUN`; no `fallback mmcblk0p1`; no Halium; no build; no flash/reboot; no runtime; no download; no `mke2fs` actual;** `docs/standalone` not adopted. `mke2fs -L UTROOT` in source only (not run).

## 15. Remaining blockers
canonical applied source but **no actual `UTROOT` rootfs/image; generated label not read back kita; no runtime `blkid`; no `/sbin/init` actual; no mount; `switch_root`; `boot-current` AVB BLOCKED; no production initramfs; no runtime boot.** `ro→rw` source not re-proven; `/sbin/init` check source; no `pmOS_root` artifact handling kita.

## 16. Items not proven
actual `UTROOT`; `ext4` label generated; `root=` runtime; `/sbin/init`; mount; runtime `switch_root`; no `VERIFIED` runtime. `PARTIALLY READY`. source-consistent static.

## 17. Keputusan MAP-18
**`PARTIALLY READY`.** canonical `UTROOT` applied source/docs + `native/utroot-discovery` + static test + syntax + regression + no safety/pin changes; **not runtime; no mount; no actual `UTROOT`; no `mke2fs`; no commit/push.**

**Distinctions:** source consistency ✓; actual rootfs generation not; runtime boot not; no runtime PASS.

## 18. Git penutupan
`git diff --check` PASS; changed files listed; `native/*` uncommitted; only relevant source/config/docs + `scripts/test-utroot-contract.sh`; **MAP-08→16 not broken; kernel v7.2+pins identical; no block; no mount/fs-write; no ioctl; no commit/push; no MAP-19.** STOP.
