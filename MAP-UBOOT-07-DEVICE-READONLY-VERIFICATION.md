# MAP-UBOOT-07 — DEVICE READ-ONLY VERIFICATION (sweet / M2101K6G)

**Live on-device read-only inspection.** Only inspection commands (`getprop`,`cat /proc/*`,`ls`,`readlink`,`head/dd ... count=N` read to stdout,`su -c` reads,`/system/bin/blkid -c /dev/null`,`e2fsck` not run,`tune2fs` not run,`mkfs` not run,`fastboot devices`,`adb devices`). **No write, no `fastboot flash`, no `dd of=`, no `mkfs*`, no `mke2fs`, no `tune2fs -w`, no format, no partition change, no reboot, no OrangeFox action, no repo change, no rebuild, no commit/push.** `adb` started its local daemon (harmless; not a device write). `docs/00-KEBIJAKAN-TIDAK-FLASH`. Runtime evidence read now; still NOT a boot test. PASS/FAIL/UNPROVEN; **no guessing**; absent info marked UNPROVEN. (Companion MAP-UBOOT-06 plan.)

## Device identity (PASS read-only)
- **`ro.product.device=sweet`, `ro.product.model=M2101K6G`, Xiaomi Redmi Note 10 Pro**, ARM64 SM7150-AC; Android `ro.build.version.release=13`; `id=u0_a292`, **`su`→uid=0(root,ksu) available** for reads; read-only inspection. Stock Android system currently booted (NOT OrangeFox recovery, NOT U-Boot/UTROOT).
- Runtime `/proc/cmdline` returned **empty here** (app-sandbox/read restriction; via `su` empty too in this capture) → current cmdline **UNPROVEN**; not the U-Boot/systemd-boot/`root=LABEL=UTROOT` chain; current `/` = `dm-*` Android, not `LABEL=UTROOT`.

## 1. Actual partition map (read-only; NOT guessed) — PASS measured

Source `/proc/partitions`, `/dev/block/by-name/*` symlinks, `/sys/class/block/*/size` (512-byte sectors), `/sys/block/.../start`, `/proc/mounts`, `/system/bin/blkid -c /dev/null`. Multi-LUN UFS SCSI `sda`/`sdb`/`sdc`/`sdd`/`sde`/`sdf` + `zram0` + `loop*` + Android `dm-*`; `sda` whole ~123691008KiB. `/dev/block/bootdevice/by-name`→by-name. **No `mknod`.** Type = partition role + measured fs (blkid); **exact GPT type GUID not extracted (raw LBA1 GPT sig not found on `sde`); UNPROVEN**, partition table GPT on sweet inferred from Android layout + `/sys` partitions + `CONFIG_EFI_PARTITION`, not byte-dumped here.

Key partitions (name→device path, 512B-sector size, ~MiB, fs/type; all measured):
| name | device | size512 | ~MiB | type/fs | evidence |
|---|---|---|---|---|---|
| `boot` | `/dev/block/sde49` (`by-name/boot`) | 262144 | 128 | Android Boot Image **v2 `ANDROID!`** (current stock; not U-Boot yet); start `/sys...start=638976`; no `init_boot`,no `vendor_boot` | `cat size`,`head`,`dd count=1` parse; `mdir`no |
| `recovery` | `/dev/block/sda30` | 262144 | 128 | `ANDROID!` recovery image; OrangeFox artifacts `FFiles` on /sdcard; partition exists | read; not executed |
| `cache` | `/dev/block/sda31` | 786432 | 384 | **ext4** (`/cache`,no LABEL) | `/proc/mounts`,`blkid sda31`; pmOS `cache`=ESP reference **not proven here**; no ESP inside |
| `super` | `/dev/block/sda25` | 17825792 | ~8912 | LP/`Native LP` super; **not touched**; Android `dm-*` from `super` | `/proc/partitions`,`dm`,`blkid`; no LP read of contents |
| `userdata` | `/dev/block/sda34` (`/data` `dm-41` **f2fs**) | 224550872 | ~104344 | currently **f2fs** Android; **no `LABEL=UTROOT`, no ext4 UTROOT** | `/proc/mounts`,`blkid`,superblock magic `F2F52010`-style, not `0xEF53`; `blkid userdata` rc2 |
| `vbmeta` | `/dev/block/sde10` | 256 | 0.125 | **`AVB0`** AVB vbmeta | `head`,`size` |
| `vbmeta_system` | `/dev/block/sde12` | 16384 | 8 | AVB; untouched | by-name |
| `vbmeta_vendor` | `/dev/block/sde13` | 16384 | 8 | AVB; untouched | by-name |
| `dtbo` | `/dev/block/sde45` | 65536 | 32 | dtbo `d7b7ab1e`; untouched | `head`,`size` |
| `metadata` | `/dev/block/sda21` | 16384 | 8 | ext4 metadata; untouched | `blkid sda21` |
| `abl` | `/dev/block/sde36` | 4096 | 2 | ABL; `ablbak sde37`; untouched | by-name,`size` |
| `xbl` | `/dev/block/sdb2` | 14336 | 7 | XBL; untouched | by-name,`size`; `xbl_config sdb1`,`sdc1` |
| `cust` | `/dev/block/sda33` | 393216 | ~192 | ext4 `LABEL=cust`; untouched | `blkid` |
| `microSD` | `/dev/block/mmcblk0p1` | — | — | **exfat** `LABEL=""`,`UUID=6B5B-75B3`,`/mnt/exfat`(vfat mount); **not used for UTROOT** (initramfs excludes microSD); no `UTROOT` | `blkid`,`/proc/mounts` |
| `vendor_boot`/`init_boot` | **absent** | — | — | not in `by-name`; `status`... | readlink empty |
Full list also `sda1-34`,`sdb1-2`,`sdc1`,`sdd*`,`sde*`,`sdf*`,`dm-*`,`loop*`,`zram0`. `docs/00` protected list consistent. `super` Native LP **not read-modified**; no `lpd`.

## 2. Boot partition identity + ESP location

- **U-Boot target `boot` `/dev/block/sde49`** (not `boot` on sda; `boot->sde49`; `sde` boot LUN; `abl->sde36`; `xbl->sdb2`). `boot`=**128MiB** `ANDROID!`. **Current content = stock Android Boot Image header v2** (kernel_size=14405656 kernel_addr0x8000 ramdisk811008 ramdisk_addr0x1000000 tags0x100 page4096 header_version=2 os_version0x1a000172 cmdline `androidboot.hardware=qcom...`,`header_size` field `n/a`-as-parsed; `dtb_size`/`dtb_addr`=0 in v2 tail in this read); **not yet U-Boot v0 `u-boot-sm7150-xiaomi-sweet.img`**. Our U1 (MAP-UBOOT-04, **v0**,`ANDROID!`,626688,`e6c05bbd…`,kernel=gzip-U-Boot+sweetDTB,empty cmdline,os_version0) **format differs from current stock v2**; **whether sweet ABL accepts U1 v0 here not runtime-proven**; **not written**. `CONFIG_ANDROID_BOOT_IMAGE=y`(U-Boot reads); `_IGNORE_BLOB_ADDR=y`.
- **`init_boot`/`vendor_boot` absent**; `recovery` separate sda30.
- **ESP**: **no FAT32 ESP partition** in `by-name`; no `esp` partition; **no `esp.img` written on device**; `cache`=ext4 not ESP; `logfs`vfat sda15 `LABEL=LOGFS`,`modem`vfat sde52,`bluetooth`vfat sde27,`mmcblk0p1`exfat,`sda15`,`sde48 dsp`... **no `EFI/boot/BOOTAA64.EFI`, no `EFI/systemd`, no `vmlinuz.efi`,`initramfs.cpio.gz`,`dtbs` on any FAT32 ESP found read-only**; **ESP location UNPROVEN/absent in current Android layout**; project `esp.img` (MAP-UBOOT-05,FAT32-64MiB no-GPT) not placed; pmOS `cache`=ESP reference NOT proven on this unit; **not flashing**. **`EFI_PARTITION`/`BOOTAA64.EFI` require a real FAT32 ESP partition; none observed.**

## 3. ABL / AVB status (read-only props; no proof of policy satisfaction)

PASS read-only (values), UNPROVEN contract:
- `ro.boot.verifiedbootstate=orange`, `ro.boot.vbmeta.device_state=unlocked`, **`ro.boot.flash.locked=0`, `ro.boot.veritymode=enforcing`, `ro.boot.avb_version=`(empty), `ro.boot.attestation_unlocked=`(empty), `ro.boot.warranty_bit=`(empty), `ro.bootloader=unknown`**; `vbmeta`=`AVB0`,`vbmeta_system`,`vbmeta_vendor`,`dtbo`,`misc`.
- **ABL proprietary (`abl`,`xbl`,`xbl_config`); no Xiaomi ABL source; `ro.bootloader=unknown`; no ABL console/dmesg; no proof ABL accepts U1 v0 `ANDROID!`; no `ANDROID_BOOT_IMAGE`→ABL inference; `CONFIG_ANDROID_BOOT_IMAGE=y`=U-Boot reading.**
- **AVB**: bootloader **unlocked** + verifiedbootstate `orange`; `vbmeta` `AVB0`; veritymode `enforcing` current Android; **whether sweet ABL will boot unsigned/unverified U1 + new ESP + UTROOT with these AVB settings runtime UNPROVEN; no `vbmeta` re-signing verified; nothing written; no `vbmeta` change.** `docs/00`. `sweet AVB policy UNPROVEN`.

## 4. UTROOT label/filesystem/uniqueness (read-only `blkid`; not modified)

- `/system/bin/blkid -c /dev/null` full scan + per-device. **No `LABEL="UTROOT"`, no `TYPE="ext4" LABEL=UTROOT`, no unique UTROOT** (grep UTROOT=none).
- Current ext4 devices **without** UTROOT: `sda21`(metadata),`sda31`(cache),`sda33`(cust LABEL=cust),`sde48`(dsp LABEL=dsp),`sdf7`,`sda15...`, loop*; `sda15`vfat LOGFS; `mmcblk0p1`exfat; **userdata currently `f2fs`, not ext4**; `cache`ext4 no label.
- Requirement chain needs **exactly one physical ext4 `LABEL=UTROOT`** (initramfs `unique_label_device`,`TYPE=ext4`,`root=LABEL=UTROOT`,`/sbin/init`,`rootfstype=ext4`,`rootwait`). **Currently FAIL (not yet satisfied on this device read-only); UNPROVEN after any later user-approved preparation.** UTROOT would be **planned on `userdata` sda34** (MAP-29/30) but **not currently ext4/UTROOT; no `PARTNAME=super`,no `Native LP`,no loop,no microSD,no hardcoded `/dev/sdX`; not modified; not formatted; no `mkfs`.** `/sbin/init`→systemd on UTROOT can't be verified (no UTROOT). `root=LABEL=UTROOT` not in current `/proc/cmdline`.

## 5. OrangeFox + fastboot recovery readiness (read-only; not executed)

- `docs/00-KEBIJAKAN-TIDAK-FLASH`,`MAP-30`: no-flash stage.
- **fastboot** binary `/data/.../usr/bin/fastboot`; **`fastboot devices` empty** (device in Android, not fastboot mode; not run in fastboot); nothing flashed. **adb** `adb devices` empty list while in Termux Android (we are on-device, not via adb); local daemon started; not used for writes.
- **OrangeFox**: currently **not** booted OFOX; no executed `META-INF`,`update-binary`,`updater-script`, installer ZIP; `~/recovery_out` unpacked OFOX `kernel`/`ramdisk`/`recovery_dtbo` (not installer; MAP-30); **`recovery` partition sda30 `ANDROID!`** present; **OrangeFox on-screen `sweet` + storage + `blkid` + `e2fsck` read-only + restore + `mke2fs`-user-approved-later not verified runtime**; `/sdcard/Download/FFiles` `OF_BackupIMEI`,`OF_DelFiles`,... OrangeFox artifacts; `/system/bin/{fastboot,e2fsck,tune2fs,mkfs.ext4,blkid}` exist (Android; not OFOX; **`mkfs.ext4` present but NOT run**; `tune2fs` read not run write). **Recovery readiness on device = partial PASS (partition + FFiles + tools + fastboot binary + unlocked), full GO UNPROVEN.**

## Concrete blockers (no guessing)
**PASS (read-only measured):** sweet/M2101K6G; root read available; partition map (names/sizes/paths) measured; `boot sde49 ANDROID!`,`recovery sda30`,`cache ext4`,`super`,`userdata sda34`,`vbmeta AVB0`,`dtbo`,`abl/xbl`,`no init_boot/vendor_boot`; AVB props `orange/unlocked/flash.locked=0/veritymode=enforcing`; `recovery`+FFiles+fastboot+e2fsck/tune2fs/mkfs.ext4/blkid present.
**FAIL (concrete, current state):** **no FAT32 ESP partition** (`esp.img` not placed; `cache` ext4; `microSD` exfat; no `EFI/` `BOOTAA64.EFI`); **no `LABEL=UTROOT` + ext4 uniqueness** (userdata f2fs); **`boot` currently stock v2, not U1 v0**; **not booted U-Boot/systemd-boot/UTROOT**; **`fastboot` not in fastboot mode**; **OrangeFox not currently booted**.
**UNPROVEN:** GPT type GUIDs (not byte-extracted; scheme GPT inferred); current `/proc/cmdline` (empty/not readable here); ABL→U1 v0 acceptance; AVB policy for U1+ESP+UTROOT; exact sweet ABL header expectations; `cache`=ESP; any `EFI/` path; U-Boot runtime; systemd-boot runtime; UTROOT `/sbin/init`; `root=LABEL=UTROOT`; `switch_root`; systemd; recovery full restore test; `e2fsck -n` read-only not run (not needed; nothing to check on UTROOT).

## GO / NO-GO for first-boot test (this task = read-only verification only)
**NO-GO** to actually boot flash/change anything now.
- Reasons: read-only stage; **`esp.img` not on a real FAT32 ESP; `boot` still stock v2 not U1; no `LABEL=UTROOT` ext4; userdata f2fs; ABL/AVB for U1+ESP+UTROOT unproven; recovery not fully verified in OFOX/fastboot mode; nothing written**.
- **GO for further read-only inspection** (already partly done).
- **Conditional GO later** only with **separate explicit user permission + `docs/00` override**, verified recovery + backups, read-only re-check, correct `boot` target `/dev/block/sde49`, real FAT32 ESP, AVB policy, **unique ext4 `LABEL=UTROOT`,`/sbin/init`,firmware**, `root=LABEL=UTROOT rootfstype=ext4 rootwait`, `console`, no protected-partition writes, no Native LP/HALIUM. No `mkfs`/`mknod`.
- No automatic repair; no writes executed; no Native LP; no HALIUM.

## Hard limits
Read-only; no write/flash/format/partition/reboot/OrangeFox/fastboot-write; no `mkfs*`/`mke2fs`/`tune2fs`-write/`mknod`/`dd of=`/`lpd`; no repo change; no rebuild; no commit/push; no pin change; no U-Boot/kernel/initramfs/ESP/UTROOT/Native LP/HALIUM modification. Only this report created. **Stopped after report.**
