# MAP-UBOOT-13 — BACKUP & RESTORE STRATEGY (sweet / Ubuntu Touch Native Mainline)

Read-only **strategy**. **Not creating a backup, not reading whole partitions to copy, not restoring, not writing device, not restore/format/flash/reboot, not GPT change, not repo change, no rebuild, no commit/push.** PASS/FAIL/UNPROVEN + tables + GO/NO-GO. (MAP-UBOOT-07/08/09/10/11/12, MAP-30, MAP-06A, `docs/00`, `docs/audit/MAP-*`, stock MIUI14 `V14.0.2.0.TKFIDXM` sweet Fastboot ROM.)

## Core distinction
**Stock image (ROM) ≠ actual-device snapshot.** Stock MIUI `flash_all.bat` + `images/*` restores *factory*; **actual current `sde49`,`sda`,`sde`,`super`,`userdata`,`vbmeta`,`boot`,`recovery`,`dtbo`,`abl`,GPT state may differ; UTROOT/ESP changes need own backup.** `docs/00`.

## 1. Required backup list (before implementing ESP + UTROOT)

Minimum mandatory; nothing created now. `docs/00` protected + `MAP-UBOOT-09/10`.

| class | partitions (measured names; don't guess) | source stock | source actual | verify |
|---|---|---|---|---|
| **GPT** | `sda` `sdb` `sdc` `sdd` `sde` `sdf` primary LBA1 + backup last LBA + entries + `gpt_*`, `partition.xml`,`rawprogram*`,`patch*`,`first_usable/last_usable`,`num/es`,GUIDs,CRCs; current `sda`(my1/alt30922751/first6/last30922746/num64/es128/`61fdc8c6…`;CRC ok),`sde`(my1/alt262143/first6/last262138/num64;`26b7cb4a…`;CRC ok) | `images/gpt_*.bin`,`rawprogram*.xml`,`patch*.xml` | read-only snapshot of LBA1 + backup + entries + `parted print`; `MAP-UBOOT-09` measured + CRC recompute | `crc32` hdr+entries; before/after compare; `docs/00`. **not created** |
| **boot** | `boot sde49` 128MiB `ANDROID!`v2; `init_boot`/`vendor_boot` absent | `images/boot.img` | `boot sde49` snapshot + header parse | `ANDROID!`,hdr,kernel/ramdisk/...,`sha256sum`,`crclist`. **not read whole/copied now** |
| **recovery** | `recovery sda30` 128MiB `ANDROID!`; OFOX `fox_sweet` recovery components | `images/recovery.img`; `recovery_out` not installer; OFOX `recovery` | `recovery sda30` snapshot | `ANDROID!`,`sha256`,OFOX `fox.cfg`. **not executed** |
| **dtbo** | `dtbo sde45` 32MiB `d7b7ab1e` | `images/dtbo.img` | snapshot | magic,`sha256`,`dtc` read-only. protected |
| **AVB/vbmeta** | `vbmeta sde10` `AVB0`,`vbmeta_system sde12`,`vbmeta_vendor sde13`,`dtbo`,`verifiedbootstate=orange`,`unlocked`,`flash.locked=0`,`veritymode=enforcing`,`metadata` | `images/vbmeta.img`,`vbmeta_system.img`,(vbmeta_vendor if in ROM),`dtbo.img`,`metadata.img` | snapshot `AVB0`+vbmeta+metadata; AVB state `getvar` | `AVB0`,`sha256`,`fastboot getvar`,**not re-sign; not relock; no `flash_all_lock.sh`** |
| **ABL/XBL/trust** | `abl sde36`,`ablbak sde37`,`xbl sdb2`,`xblbak`,`xbl_config sdb1`,`xbl_configbak sdc1`,`tz`,`tzbak`,`hyp`,`hypbak`,`devcfg`,`devcfgbak`,`storsec`,`storsecbak`,`multiimgoem`,`multiimgqti`,`imagefv`,`uefisecapp`,`uefisecappbak`,`uefivarstore`,`cate*`,`gsort`,`hyp`,`cmnlib*`,`keymaster*`,`misc`,`secdata`,`frp`,`persist`,`persistbak`,`crclist`,`sparsecrclist` | `images/abl.elf`,`xbl.elf`,`xbl_config.elf`,`tz.mbn`,`hyp.mbn`,`devcfg.mbn`,`storsec.mbn`,`multi_image.mbn`,`imagefv.elf`,`uefi_sec.mbn`,`cmnlib*.mbn`,`km41.mbn`,`misc.img`,`crclist`,`sparsecrclist`,... | snapshot + stock | `sha256`,CRC,proprietary no source; not runtime proven |
| **super (Native LP)** | `super sda25` ~8.7GiB `97d7b011…`,`system`,`vendor`,`product`,`odm`,`system_ext`,`vendor`,`dm-*`,`metadata`; `Native LP` **untouched/not reverse-mapped** | `images/super.img`,`metadata.img`,`super_empty`(no),`gpt`,`rawprogram`,LP `lpunpack`-later not now | snapshot `super` + `metadata` read-only later | `sha256`,`lp` metadata check read-only; **not `Native LP`; not run**; protected. **userdata-UTROOT not on `super`.** |
| **modem/others protected** | `modem sde52`,`dsp sde48`,`bluetooth sde27`,`dsp`,`logfs`,`cust`,`countrycode`,`modemst1/2`,`fsg`,`fsc`,`persist`,`oops`,`logdump`,`minidump`,`rawdump`,`cache`,`misc`,`countrycode`,`vm-data`,`oem_misc1`,`bk*`,`ffu`,`frp`,`keystore`,`dbg`,`ssd`,`splash`,`imagefv`,`logo`,`multiimg*`,`sde*`... | `images/NON-HLOS.bin`,`dspso.bin`,`BTFM.bin`,`cust.img`,`cache.img`,`misc.img`,`multi_image.mbn`,... | snapshot | `sha256`,CRC. protected. `modem` sde trailing gap protected. |
| **userdata / UTROOT** | currently `userdata sda34` ~104GiB **f2fs** Android `/data`, no `LABEL=UTROOT`; **UTROOT candidate ext4 separate NOT created; ESP NOT created**; `cache sda31` ext4; `userdata` data! | `images/userdata.img`,`metadata.img`,`cache.img` (factory; **would erase data**; `flash_all` full) | **full userdata snapshot REQUIRED later**; for UTROOT, separate backup + label check; `docs/00` | `sha256`,f2fs/ext4 check,label,`/sbin/init`,firmware. **not created; not formatted; no UTROOT yet.** |
| **cache** | `cache sda31` 384MiB ext4 no-label `/cache`; not ESP; not UTROOT | `images/cache.img` | snapshot if needed | `sha256`. protected. `cache`-ESP not proven. |

## 2. Stock images vs actual snapshot

**Stock MIUI14 sweet `V14.0.2.0.TKFIDXM` Fastboot ROM `/sdcard/...sweet...tgz` 6,192,054,823 sha256 `1f57945a…dac40` + `images/` + `flash_all.bat` + `flash_all_except_storage.bat` + `crclist`+`sparsecrclist`+`flash_gen_md5_list.py`+`flash_gen_crc_list.py` + `gpt_*` + `rawprogram*`+`patch*`. `PASS` available + checksums; `anti` rollback; `product:sweet`.**
- `flash_all.bat` (not `.sh`,not `flash_all_lock.sh`,not `flash_all_except_storage` safe) would flash **factory** + erase + `reboot`. **not run; no `fastboot`.**
- `flash_all_except_storage` still writes `super`,`vbmeta`,`dtbo`,`cache`,`recovery`,`boot`,`metadata`+`secdata`; not minimal.
- **Stock restores versioned factory but not current snapshot; NOT proof userdata/`super`/`vbmeta`/`boot`/GPT preservation; no runtime restore.** Actual snapshot **not created; nothing read fully to copy; UNPROVEN.**
- `MAP-UBOOT-12` OFOX not installer.

## 3. Checksum + integrity verification

- Per artifact `sha256sum`,`md5sum`,`b2sum`,size,`stat`,`cmp`,`sha256sums`; manifest.
- ROM internal **`crclist`/`sparsecrclist`,`flash_gen_crc_list.py`,`flash_gen_md5_list.py`,`fastboot flash crclist/sparsecrclist`,`sparsecrclist`** + `product` + `anti`. **`fastboot`/OFOX `e2fsck -n` read-only, `tune2fs` read, `e2fsdroid`, `resize2fs` later not now, `blkid`,`lsblk`,`parted print`,`sgdisk -p` read,`mkfs` NOT for verification.**
- **GPT `crc32` header+entries + backup**; `C12A7328`,`num/es`,`first_usable`,`last_usable`,`alt`,disk GUID; `MAP-UBOOT-09`.
- Android Boot v0 U1 `ANDROID!`,hdr,page,kernel_size,kaddr0x8000,page-padded,kernel=gzip+DTB,`e6c05bbd…`,`uboot-verify`,`SHA256SUMS`,`artifact-manifest`,`u-boot-sweet.config`,`uboot-build.log`. Kernel `1fe3d262…`,initramfs `82f8ed7f…`,kernel-DTB `6f7a67ec…`,U-Boot-DTB `43089b63…`,ESP `a73d023d…`. `docs/00`.
- **Recovery test + readback + `fastboot getvar` + `e2fsck -n` + `blkid` + `sha256` + `dmesg`** later; not now.

## 4. OrangeFox limits

`fox_sweet`,`sweet`,`FOX_*`,`twres`,`recovery_out`, no installer. OFOX can inspect + `e2fsck`,`mke2fs`,`tune2fs`,`resize2fs`,`mkfs.fat`,`e2fsdroid`,`fsck.f2fs`,`mkfs.ntfs`,`mkfs.ext4`-style; **no `mknod`; not run.**
- **Not proven: full backup/restore, `blkid`/`debugfs` inside OFOX ramdisk (not found), GPT `C12A7328` restore, ABL/AVB, Native LP, runtime.** OFOX **not a substitute for GPT+stock+checksum+Linux fallback.** `docs/00`,`MAP-UBOOT-12`.
- Not modifying `recovery`; not flashing OFOX; not booted.

## 5. Linux Fastboot fallback

**`/usr/bin/fastboot`, Linux; `product:sweet`,unlocked `flash.locked=0`,`orange`; no write now; `fastboot devices` separate fastboot mode.** `flash_all.bat` manually reviewed/adapted later (not now,not `.sh`,not `flash_all_lock.sh`,not `fastboot flashing lock`); `crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,stock `images/`. `fastboot flash <part>`,`erase`,`reboot`,`getvar` are **recovery write/read commands NOT used here**; `fastboot getvar` read-only only later.
**OrangeFox + fastboot recovery restore UNPROVEN; not `edl` claimed; no `Native LP`.**

## 6. Recover GPT primary + backup (strategy; NOT executed)

- `sda` primary LBA1 + backup `30922751`, entries LBA2 + backup `30922747`, first/last,num64/es128,GUID; `sde` primary1 + backup `262143`,entries2+backup `262139`,`243712...262138` ESP gap,`last_usable=262138`; `sdb/sdc/sdd/sdf`.
- **snapshot read-only first**; backup `gpt_*`+`rawprogram/patch`+`partition.xml`+custom snapshot.
- `docs/00`, no `sgdisk`/`gdisk`/`parted -s`/`fdisk`/`CMD_GPT`.
- **later user-approved recovery order (not now): recover `xbl/xbl_config`,`abl`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`uefisecapp`,`crclist`,`sparsecrclist`, restore **GPT backup/entries first + `C12A7328`, verify `crc32`, not protected data**, then `dtbo`,`vbmeta`,`super`,`metadata`,`modem`,...; not claiming Qualcomm exact sequence; `gpt_*`+`rawprogram` source.**
- **not proven on device; no execution.**

## 7. Recovery order if ESP/UTROOT install or boot fails

Not executing; later with permission + backups. `docs/00`.
1 **Stop; don't write more.** Check console/logs; `fastboot` recovery + OrangeFox; read-only `dmesg`,`cmdline`,`blkid`,`lsblk`,`findmnt`,`parted print`,GPT-CRC,`mountinfo`.
2 **If no boot:** `boot sde49` restore backup/stock `boot.img`; `abl/xbl`,`vbmeta`,`dtbo`,`misc`,`metadata`,`recovery`,`initrd`,ESP paths `EFI/boot/BOOTAA64.EFI`,`loader`,`ubuntu.conf`,`vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`,`root=LABEL=UTROOT rootfstype=ext4 rootwait`,`/dev/console`.
3 **If ESP/GPT:** verify `C12A7328`+FAT32+`EFI`; restore GPT backup + `CRC`,not protected; `boot sde49` not `ESP gap`; `modem`; backup GPT preserved; `docs/00`.
4 **If UTROOT:** `LABEL=UTROOT`+ext4+uniqueness,`userdata` backup,`/sbin/init`,`remount rw`,`switch_root`,firmware `qcom/sm7150/sweet`,no Native LP; `systemd` UNPROVEN; **don't `mkfs` to hide; restore snapshot.**
5 **If AVB/ABL:** stock `vbmeta`,`AVB0`,`abl`,`xbl`,`tz`,`hyp`,`devcfg`,`multiimg*`,`uefisecapp`,`crclist`,`sparsecrclist`,restore `vbmeta`,`dtbo`,`metadata`,`super`; unlocked; no relock.
6 **If partition/protected:** restore protected from snapshot+stock; `super`,`userdata`,`cache`,`recovery`,`metadata`,`vbmeta`,`abl`,`xbl`,`boot`,`dtbo`,`modem`,... ; not claim.
7 **Recovery readiness PASS-static only; runtime UNPROVEN.**

## Minimum before implementing ESP (MAP-UBOOT-10) / UTROOT (MAP-UBOOT-08)

**Explicit user permission + `docs/00` override + Linux `fastboot` + unlocked sweet + OrangeFox ready + recovery restore test + full read-only snapshot + `sha256`+`crc32` + stock sweet MIUI14 ROM + GPT snapshot + no protected impact + AVB policy + no `flash_all_lock.sh`.** Minimum **must already be available read-only**:
- `sda`+`sde`+other GPT snapshots + `gpt_*`+`rawprogram/patch`, `partition.xml`,`first/last`,CRC,`C12A7328`;
- `boot sde49`,`recovery`,`dtbo`,`vbmeta*`,`AVB0`,`abl/xbl*`,`tz/hyp/devcfg/storsec/multiimg/uefisecapp/cmnlib/keymaster`,`crclist/sparsecrclist`,`misc`,`metadata`,`super`,`modem`,`dsp`,`userdata`,`cache`,`cust`,`persist`,`multiimg`,`imagefv`,`logo`,`aop`,`qupfw`,`frp`,`multiimgoem`,`fsc/fsg`,`countrycode`,`secdata`,`uefivarstore`,`xbl_config`,..., + `sha256`,`crc32`;
- `userdata` full backup + current f2fs info + no UTROOT yet + future ext4 `LABEL=UTROOT` + `/sbin/init`,firmware; `super` `metadata`;
- stock sweet MIUI14 `V14.0.2.0.TKFIDXM` + `flash_all.bat` (not lock) + `images/*`;
- `recovery_out`/OFOX ready + `recovery sda30` + FFiles + tools; `fastboot`.
**Not created in this task.**

## PASS/FAIL/UNPROVEN + GO/NO-GO
**PASS-static strategy + stock ROM + GPT measured + tools + protected list + recovery order.**
**FAIL-current:** no actual snapshot created; no full backup; no per-partition sha256; no restore test; no `flash_all.sh`; `flash_all_lock.sh` not used; no OFOX installer; no `C12A7328` restoration proof; no `LABEL=UTROOT` currently; no ESP/UTROOT.
**UNPROVEN:** actual snapshot integrity; recovery restore; GPT restore; ABL/AVB; Native LP (not touched); userdata preservation; runtime.
**GO/NO-GO:** read-only analysis **GO; implementation NO-GO**. **NO-GO to implement ESP/UTROOT** until minimum backups + checksums + GPT snapshot + tested recovery + explicit permission + `docs/00`.
**Recommendation:** use **stock sweet MIUI14 `V14.0.2.0.TKFIDXM` ROM + own full checksummed read-only snapshot + GPT backup + OrangeFox `fox_sweet` + Linux `fastboot` fallback; never `flash_all_lock.sh`; no `flash_all.sh` claim; no `Native LP`.**

## Hard limits
Read-only; no backup created; no whole-partition read-to-copy; no write; no restore; no format; no flash; no reboot; no GPT change; no repo change; no rebuild; no commit/push; no `mkfs*`/`mke2fs`/`mknod`,`fastboot flash/erase`,`reboot`,`lpd`,`parted -s`,`sgdisk`,`gdisk`,`fastboot flashing lock`,`flash_all*`; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
