# MAP-UBOOT-06 — FIRST BOOT TEST PREPARATION (sweet / Ubuntu Touch Native Mainline)

Read-only **plan**. No device write, no `fastboot flash`, no `dd`/`mkfs`/`mke2fs`/`lpd`, no partition/format, no reboot, no OrangeFox execution, no U-Boot/ESP/kernel/initramfs/UTROOT change, no rebuild, no commit/push. **Nothing here is executed; this is preparation.** Any device-side verification is listed as a *to-do read-only check* for the user; actual on-device results = **UNPROVEN**. No partition name/offset guessed; only evidence-backed names cited as "expected, verify on device". (Continues MAP-UBOOT-04/05, MAP-ESP-*, MAP-19B/20/22/26/29/30, `docs/00-KEBIJAKAN-TIDAK-FLASH.md`.)

## Target
- Device **sweet**, Xiaomi Redmi Note 10 Pro (`M2101K6G` per MAP-30), Snapdragon 732G / SM7150-AC; ARM64; proprietary Xiaomi ABL; `xiaomi,sweet`+`qcom,sm7150`. U-Boot **sm7150-mainline/u-boot@f8c04469…@tauchgang**. Chain target: **ABL→U-Boot→ESP(systemd-boot v255)→kernel v7.2 EFI→native initramfs→UTROOT→systemd**. SYSTEMD runtime **UNPROVEN**.
- Artifacts (verified static, hashes MAP-UBOOT-04/05; no rebuild): **U1** `u-boot-sm7150-xiaomi-sweet.img` (Android v0,626688,`e6c05bbd…`,pin); **ESP** `esp.img` (FAT32 ESP 64MiB,`a73d023d…`,systemd-boot255,`BOOTAA64.EFI`+`systemd-bootaa64.efi`,`ubuntu.conf`,`vmlinuz.efi`,`initramfs.cpio.gz`,kernel-DTB); **kernel** `vmlinuz.efi`(`1fe3d262…`,KVER7.1.0-sm7150+); **initramfs**(`82f8ed7f…`); **kernel sweet DTB**(`6f7a67ec…`,qcom,sm7150-xiaomi-sweet); **root=LABEL=UTROOT rootfstype=ext4 rootwait**; `console=null`. **U-Boot appended DTB≠kernel ESP DTB**; **ESP `esp.img` has no GPT inside** (FAT32 FS image).

## 1. Actual partition map + targets (UNPROVEN on device; do not guess)

**Cannot be proven read-only here; no device access; no partition name/offset invented.** Evidence-backed *expected* names to verify live read-only (`fastboot getvar`,`lsblk`,`cat /proc/partitions`, OrangeFox `parted print`/`ls`, `blkid`, NOT writing): sweet Qualcomm layout; `docs/00` protected list `boot`,`init_boot`,`vendor_boot`,`dtbo`,`vbmeta`,`super`,`system`,`vendor`,`product`,`odm`,`system_ext`,`metadata`,`userdata`.
- **U-Boot target partition**: which `boot`/`init_boot` sweet ABL loads U1 from = **UNPROVEN**; pmOS reference `boot`+U-Boot-as-kernel (`STAGE-B1`,MAP-UBOOT-02/03); not assume; not flash.
- **ESP target**: where `esp.img` content should live (existing ESP partition e.g. pmOS `cache`, separate ESP, or ESP-on-userdata) = **UNPROVEN**; `esp.img` itself no GPT; ESP must be a FAT32 ESP partition with `EFI_PARTITION`; not pick name; not flash.
- **UTROOT**: `root=LABEL=UTROOT`, initramfs finds `LABEL=UTROOT`+ext4 on a physical block device, not hardcoded path; partition name/offset **UNPROVEN**.
- **`super`/Native LP not touched**; **`userdata` content not touched**; no `microSD`. (`native` `PARTNAME=super`/`userdata` rejected for UTROOT; `qcom-phone.env` `scsi 0 userdata`/`blkmap` reference only; `preboot` after U-Boot; UTROOT is `LABEL=UTROOT`, not `PARTNAME`.)
- **AVB/vbmeta/dm-verity**, `boot` vs `init_boot`/`vendor_boot`,`dtbo`,`metadata`,`cache`, recovery partition = **UNPROVEN**.

## 2. Artifact format vs target partition

- U1 Android v0 `ANDROID!` + page4096 + kernel_offset0x8000 + page-padded626688 + `mkbootimg` osm0sis; target=U-Boot partition **UNPROVEN**; `ANDROID_BOOT_IMAGE=y`=reading; **ABL AVB UNPROVEN**.
- `esp.img` FAT32-64MiB no-GPT→must target a **FAT32 ESP partition**; `BOOTAA64.EFI` path `EFI/boot/BOOTAA64.EFI`,`EFI/systemd/...`,`loader/`,`options`. `root=LABEL=UTROOT`.
- kernel `vmlinuz.efi`,`initramfs.cpio.gz`,`dtbs/qcom/sm7150-xiaomi-sweet.dtb` inside ESP at `/`,`/dtbs/qcom/`; not Android `init_boot`.
- No format mismatch static (MAP-UBOOT-05); **not `mkfs`/`mknod`.**

## 3. UTROOT + `LABEL=UTROOT` verification (read-only plan; not executed)

- Expect a **physical** ext4 filesystem with **`LABEL=UTROOT`**, unique on **one** device (initramfs `unique_label_device` dedup major:minor, fail rc2 duplicate; `LABEL_WANTED=UTROOT`; `TYPE=ext4`; `rootfstype=ext4`); `root=LABEL=UTROOT`; `MAX_RETRY=30`+`sleep1`; `rootwait`. NOT hardcoded `/dev/sdX`; not `PARTNAME=super`; not `Native LP`; not `ubuntu.img`; not microSD.
- Checks (read-only, run later by user on device/recovery; **not run here**): `blkid -c /dev/null` → exactly one `LABEL="UTROOT"` `TYPE="ext4"`; `lsblk`; `cat /proc/partitions`; `findmnt`; `e2fsck -n`/`dumpe2fs -h` read-only; `/sbin/init`→`../lib/systemd/systemd` executable; `/lib/firmware/qcom/sm7150/sweet`,`a615_zap.mbn`,`adsp`,`cdsp`,`modem`,`ipa`,`venus`,`wlanmdsp`,`/lib/firmware/qcom/a615_zap.mbn`; kernel cmdline `root=LABEL=UTROOT rootfstype=ext4 rootwait`; `/proc/mounts` `/newroot`→`/` ext4; `root=LABEL=UTROOT` preserved.
- `mount -o ro` then `remount,rw`; `/sbin/init` check; `switch_root`; `console=null`≠root loss; **label uniqueness + ext4 + `/sbin/init` runtime UNPROVEN; UTROOT not modified.**
- `UTROOT` position runtime UNPROVEN; not asserting `userdata`.

## 4. Recovery: OrangeFox / fastboot (read-only; not executed)

`docs/00-KEBIJAKAN-TIDAK-FLASH.md` + `MAP-30`:
- **Have recovery ready BEFORE any test.** OrangeFox recovery on sweet; `~/recovery_out` **unpacked OFOX `kernel`/`ramdisk`/`recovery_dtbo`, NOT installer ZIP**; no `META-INF/com/google/android`,`update-binary`,`updater-script`, no installed OFOX binary; **no local `fastboot flash` recovery image executed**; OFOX runtime UNPROVEN.
- **fastboot** (user-installed; not run here) recovery mode; read-only `fastboot devices`,`fastboot getvar`,`fastboot getvar unlocked`,`fastboot getvar current-slot`,`fastboot getvar partition-type:...`,`fastboot getvar partition-size:...`; **no `fastboot flash` in this stage**; recovery restore = user-managed later with explicit permission.
- `docs/00` no-flash stage: **forbid** `fastboot flash`,`edl`,`dd of=/dev/block/...`,`mke2fs/mkfs.f2fs /dev/block/...`,`lpd load`, old `ut-sweet-build`, Halium remount. `docs/MAP-19B`,`STAGE-B1`,`STAGE-B2`.
- **Recovery path plan (user decision later, NOT now)**: boot OrangeFox (not run); verify `sweet`/`M2101K6G`,storage,recovery,AVB,unlocked; backup; restore stock `boot`/`vendor_boot`/`dtbo`/`vbmeta` snapshots user saved; fastboot recover; no automated repair; no Native LP; **do not invent offsets/names.** OrangeFox UTROOT discovery `LABEL=UTROOT`+`/sbin/init`+checksum (MAP-30) read-only verify; `mke2fs` in OFOX only on user-approved UTROOT later, not this task.

## 5. Boot order + failure log collection

Order: poweroff→recovery readiness→backup→(user-approved later flashing, NOT this task)→cold boot→Xiaomi ABL→**U1**→U-Boot (`preboot scsi scan`,`bootefi bootmgr`)→**ESP FAT32**→`BOOTAA64.EFI`→systemd-boot255→`ubuntu.conf`→`vmlinuz.efi`+`initramfs.cpio.gz`+kernel-DTB→`console=null`+`root=LABEL=UTROOT...`→native initramfs→`LABEL=UTROOT` ext4→`switch_root /sbin/init`→systemd.
Failure phases & logs (UNPROVEN; `console=null` no serial; `/dev/console` still needed):
- **no output / console**: `console=null`,`serial@a88000 disabled`,no `console=tty*`,`serial@88c000` BT; `/dev/console`+`switch_root -c /dev/console` still required; use OrangeFox dmesg/log or add `console=...` later (not now); `fail`→recovery shell.
- **ABL→U-Boot**: no boot; `fastboot` recovery; check U1/v0/AVB/partition (UNPROVEN).
- **U-Boot**: `PANIC_HANG`,`CMD_PAUSE`,`BOOT_RETRY`,`bootmenu`,`bootefi bootmgr`,`scsi scan`,`fdt`,`fw`,UFS/PHY/PMIC/clock probe; U-Boot logs.
- **ESP**: no `BOOTAA64.EFI`,FAT32,`loader.conf`,`ubuntu.conf`,path `linux/initrd/devicetree`.
- **kernel**: EFI stub,DTB,`console=null`,KVER,`root=`,initrd.
- **initramfs `fail`** → diagnostics `cmdline`,`blkid`,`/proc/partitions`,recovery shell; `show_diagnostics`; `probe_blkid`,`mountinfo`,`console`. Collect `/dev/console`,dmesg,OrangeFox `dmesg`+`logcat`,`/proc/cmdline`,`/proc/partitions`,`blkid`,`lsblk`,`findmnt`,`mountinfo`,initramfs `UT-INITRAMFS` logs; `uboot-build.log`,`SHA256SUMS`,`artifact-manifest`,`uboot-verify`,`u-boot-sweet.config`,`uboot-dtb`,ESP readback.
- **UTROOT**: `LABEL=UTROOT` missing/duplicate/`TYPE!=ext4`,`rootfstype`,`/sbin/init`,remount rw,firmware; `systemd` UNPROVEN.

## 6. Specific pre-first-boot risks

1 U1 partition + ABL header v0 + AVB UNPROVEN; `CONFIG_ANDROID_BOOT_IMAGE≠ABL`; `ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`; `os_version=0`; reference MAP-UBOOT-03 not byte-identical ours; no `CMD_ABOOTIMG`.
2 `tauchgang` not `tauchang`.
3 `esp.img` FAT32 no GPT; where ESP lives UNPROVEN; `EFI/boot` case; `default ubuntu`.
4 `console=null`+serial disabled → no logs; `/dev/console` static; diagnostics invisible.
5 **two DTBs** (U-Boot `43089b63…` vs kernel ESP `6f7a67ec…`); which wins runtime UNPROVEN; compatibles differ.
6 UTROOT `LABEL=UTROOT` uniqueness/ext4; not `PARTNAME=super`/`userdata`; `rootwait` + initramfs retry; no `mknod`; `root=LABEL=UTROOT` preserved.
7 `root=`+`rootfstype=ext4` order vs `console=null`; no `root` strip; DTB `chosen`.
8 kernel v7.2 `CONFIG_*` UFS/PHY/PMIC/clock/pinctrl/SPMI/RPMh all=y + no `=m` early (MAP-ESP-05) but **real UFS/PHY/PMIC/board/DTB/regulator/clock/firmware/console/node/mount runtime UNPROVEN**; `CONFIG_FW_LOADER*`,`firmware` after UTROOT `qcom/sm7150/sweet`,no early firmware. `CONFIG_SCSI_UFS_CDNS_PLATFORM=m`(kernel;Cadence no sweet node;not loaded); `CONFIG_REGULATOR_QCOM_PM8008=m`(no pm8008;not loaded); `CONFIG_NULL_TTY=m`(kernel;VT=y).
9 systemd-boot v255 vs UTROOT systemd version; `SYSTEMD` UNPROVEN.
10 `console=null`,no debug serial; `BOOT_RETRY`,`PANIC_HANG`.
11 **AVB/dm-verity**, `docs/00`, `vbmeta`, `dtbo`,`init_boot`,`vendor_boot`,`super`,`metadata`,`cache`,userdata untouched; **no Native LP; no HALIUM; no `mkfs`/`mknod`.**
12 `qcom,pm8008`/`cdns` not sweet; `serial@a88000` disabled; `qcom,geni-debug-uart`.
13 actual device partition map/offset UNPROVEN; no guesses; verify read-only first.

## GO / NO-GO (this stage)
**Read-only preparation completeness:**
- Artifacts + hashes + formats + DTB + EFI paths + loader + `root=LABEL=UTROOT` + recovery plan + risk list: **PASS-static**.
- **GO for read-only device verification** (user, recovery readiness, no writes).
**First-boot execution GO/NO-GO (NOT this task; user explicit permission + `docs/00`):**
- **NO-GO now**: read-only stage; not flashing; no device; partition map UNPROVEN; U1 target partition UNPROVEN; ESP placement UNPROVEN; ABL/AVB UNPROVEN; recovery not verified on device; `console=null` reduces logs; `esp.img` no GPT; actual `LABEL=UTROOT` not verified.
- **Conditional GO later** only if user separately authorizes and read-only checks show: sweet; recovery ready + backups; correct partition + no protected partition writes; U1 v0 correct target + AVB policy satisfied; ESP FAT32 correct partition + paths + `default ubuntu`; kernel/initramfs/DTB sha match; exactly one ext4 `LABEL=UTROOT`,`/sbin/init`,firmware; `root=LABEL=UTROOT rootfstype=ext4 rootwait`; `/dev/console`; safe recovery; no Native LP/HALIUM.
- **Blocker concrete**: none static artifact mismatch; **blocker = read-only stage + unverified device partition/ABL/AVB + no recovery-on-device proof**. **No runtime PASS.**

## Hard limits
Read-only; no write/flash/format/partition/reboot/OrangeFox/fastboot execution; no rebuild; no commit/push; no U-Boot/kernel/initramfs/ESP/UTROOT change; no pin change; no Native LP; no HALIUM; no `mknod`/`mkfs`; no guessed names/offsets; UNPROVEN marked. Only this report created. **Stopped after report.**
