# MAP-UBOOT-12 — ORANGEFOX RECOVERY VALIDATION (sweet / Ubuntu Touch Native Mainline)

Read-only. **Not booting recovery, not restore, not new backup from device, not format, not flash, not reboot, not GPT write, not repo change, no commit/push.** "Present" ≠ "tested". PASS/FAIL/UNPROVEN + GO/NO-GO. (MAP-UBOOT-07/11, MAP-30, STAGE-B1, `docs/00-KEBIJAKAN-TIDAK-FLASH`, `~/recovery_out`, `/sdcard/Download/FFiles`, pinned `docs/audits/MAP-19B`.)

## OrangeFox artifact inspected (read-only)
`~/recovery_out` unpacked recovery `kernel`,`ramdisk`,`recovery_dtbo` (no installer ZIP): `kernel` gzip(12,253,316→~7.9MB), `ramdisk` gzip cpio(30,982,391→~76MB) `...`, `recovery_dtbo`. Read-only `gzip -dc | cpio -it/-idm` extraction to `/tmp/ofox` (not repo; nothing executed).
- **OrangeFox identity PASS-static**: `system/etc/fox.cfg`,`system/bin/fox`,`sbin/foxstart.sh`,`sbin/fox_list_apps`,`twres/`,`DFox`,`fox.mkshrc`,`fox_fix_date`,`system/bin/fox`. `FFiles/`.
- **`fox.cfg`**: `FOX_BUILD_DATE=Sat Jun 22 08:53:43 2024`,`FOX_CODE_BASE=2024-06-07 (ed01acc9)`,`ro.build.fox_id`,`ro.build.date.utc_fox`,`ro.bootimage.build.date.utc_fox`,`ramdisk_size=0`,`SYSTEM_PARTITION=/dev/block/mapper/system`,`VENDOR_PARTITION=...vendor`.
- **`prop.default`**: `ro.product.system.name=fox_sweet`,`ro.product.system.device=sweet`,`ro.system.build.fingerprint=Redmi/fox_sweet/sweet:99.87.36/SP2A.220405.004/...test-keys`,`ro.build.display.id=fox_sweet-eng...`,`ro.product...fox_12.1` build source path → **OrangeFox `fox_sweet`, base TWRP `twres`, OrangeFox 12.1-style; `ro.twrp.version` not set; exact release number UNPROVEN**, test-keys; not Xiaomi stock recovery; **`recovery sda30 ANDROID!` partition present**.

## 1. Identity + sweet compatibility

**PASS-static; UNPROVEN runtime.** Built `fox_sweet`,`ro.product.system.device=sweet`,`fox_12.1`,`fox.cfg`,`sweet`; `recovery_out` sweet recovery; `FFiles` OrangeFox dirs; current Android device `sweet/M2101K6G` (MAP-UBOOT-07); **not proving runtime booted OFOX on this unit; no `fastboot`/recovery boot now; no `ro.product` read inside OFOX; `sweet` target in source + props; no claim for other sweet variants.** `recovery sda30 ANDROID!` not flashed. `HALIUM` not used; no Native LP.

## 2. Backup/restore capability (theoretical vs proven)

- OrangeFox/TWRP `twres`,`fox`,`foxstart`,`FFiles`, backup/restore applets + `e2fsck`,`tune2fs`,`mke2fs`,`resize2fs`,`mkfs.fat`,`fsck.f2fs`,`e2fsdroid`,`e2fsck`,`mkfs.ntfs`; **not run; no backup created; no restore tested.**
- **No local OrangeFox installer ZIP; no `META-INF/com/google/android/update-binary`,`updater-script`,`updater-script` OFOX; no `flash_all`; `MAP-30`,`MAP-UBOOT-11`.** `OF_BackupIMEI.zip` is **IMEI backup**, not partition backup; `/cache/backup` empty; `backup_stage` `efs`,`last_log`; **no full checksummed backup; no `sha256` per-partition; no GPT snapshot by OFOX in this stage.**
- **Theory PASS / actual proof UNPROVEN.** `docs/00`,`MAP-UBOOT-11`.

## 3. ext4 UTROOT support

- ext4 tools in ramdisk `system/bin`: `e2fsck`,`mke2fs`,`tune2fs`,`resize2fs`,`e2fsdroid`,`mkfs.fat`,`fsck.f2fs`,`mkfs.ntfs`,`e2fsck`,`mkfs.ext4`-style `mke2fs`; `docs` mention `mke2fs`,`blkid`,`debugfs`,`e2fsck`,`tune2fs`; **`blkid`/`debugfs` not found in this ramdisk read-only (PASS-static check; `blkid` on Android `/system/bin`, not OFOX); no actual ext4 mount/label check run.**
- **`userdata sda34` candidate UTROOT ext4 `LABEL=UTROOT`**: currently **f2fs**, no `LABEL=UTROOT`, no UTROOT; **would require later user-approved backup+format** (not now); `root=LABEL=UTROOT rootfstype=ext4`,`unique_label_device`,`TYPE=ext4`,`/sbin/init`,`mount ro→remount rw`,`switch_root`. `mke2fs` present but **not run**; **no `mknod`; no `mkfs`; `e2fsck -n` read-only later not run.** `Native LP` not used.
- **PASS-static ext4 capability; UNPROVEN actual UTROOT mount + label uniqueness + `/sbin/init`.**

## 4. GPT access + recovery limits

- OrangeFox `twres`,`fox`,`f2fs`,`ext4`,`mke2fs`,`tune2fs`,`e2fsck`,`resize2fs`,`mkfs.fat`; `MAP-30`,`docs/00`.
- **No proof `CMD_GPT`/`sgdisk`/`gdisk`/`parted` inside OFOX ramdisk read-only; no GPT-edit tool verified; `docs/00` no GPT write; `recovery` doesn't remove `docs/00` no-flash stage.** GPT read-only `parted print`/`ls` later user; not now.
- **GPT created `C12A7328` ESP (MAP-UBOOT-10) would need recovery restoring `gpt_*`** (`MAP-UBOOT-11` stock ROM `images/gpt_*.bin`,`rawprogram*`,`patch*`,`partition.xml`) + protected snapshot; **not proven; not executing; no `sgdisk`; no `fastboot flash gpt`.**
- **`super`,`Native LP`,`dm-*`,`metadata`,`vbmeta`,`userdata`,`cache`,`boot`,`recovery`,`abl`,`xbl`,`dtbo`,protected not restorable in this task; not touched.**

## 5. Restore `boot`,`recovery`,`dtbo`,`vbmeta`,ABL + protected

`docs/00` + `MAP-UBOOT-11` stock MIUI14 sweet `flash_all.bat` + OFOX:
- `boot sde49` restore stock `images/boot.img` / own backup; `recovery sda30` `images/recovery.img`; `dtbo sde45` `images/dtbo.img`; `vbmeta sde10` `images/vbmeta.img`; `vbmeta_system`,`vbmeta_vendor`; **ABL `sde36`+`ablbak`,`xbl`,`xbl_config*`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`uefisecapp*`,`modem`,`dsp`,`metadata`,`super`,`userdata`,`cache`,`cust`,`misc`,`frp`,`persist`,`multiimgoem`,`imagefv`,`aop`,`qupfw`,`logo`,`keymaster`,`bluetooth`,`cmnlib*`,`splash`,`fsc/fsg/modemst*`,`persist`,`persistbak`,`sda/sde/sdf...`.**
- **`flash_all.bat` (fastboot) would write; not run; `flash_all_lock.sh` not used; no `fastboot flashing lock`; no AVB re-sign; `AVB0` restore from ROM; `verifiedbootstate=orange`+unlocked currently; no `vbmeta` change.**
- **Not `Native LP`; no `mknod`/`mkfs`; `no flash`.**
- **Ablation proprietary; no ABL source; no runtime restore proof; `CONFIG_ANDROID_BOOT_IMAGE`=U-Boot reading not ABL recovery; `docs/00`.**

## 6. Installer/image usable now

**`recovery_out` unpacked NOT installer; no local OrangeFox recovery `.img` flashable in this task; no `META-INF`; `recovery sda30` already has recovery; no OFOX flash image executed; no `fastboot boot`; no `fastboot flash recovery`.** `recovery_out` components `kernel/ramdisk/recovery_dtbo` + `fox_sweet` enough to identify OFOX, not proof a bootable `recovery.img` repackaged. `FFiles` OFOX applets. Stock `images/recovery.img` in ROM `MAP-UBOOT-11` ≠ OrangeFox.

## 7. Limitations + Linux Fastboot fallback

**OrangeFox limitations:** no full backup proof; no restore test; no GPT-edit proof; no `blkid`/`debugfs` found in ramdisk; no `C12A7328` proof; `mke2fs`/`mkfs.fat` present but not run; test-keys; recovery itself protected; `docs/00`; no `mknod`.
**Linux fastboot fallback (MAP-UBOOT-11):** `/usr/bin/fastboot`; **Linux**; sweet MIUI14 `V14.0.2.0.TKFIDXM` Fastboot ROM; unlocked; `flash_all.bat`(not `flash_all.sh`,not `flash_all_lock.sh`); `crclist/sparsecrclist`,`gpt_*`; `product:sweet`,`anti`; **protected; full backup; GPT backup; no write here.** `fastboot devices` not in fastboot mode.

## PASS/FAIL/UNPROVEN + recommendation + GO/NO-GO
**PASS-static:** OrangeFox `fox_sweet`/sweet source; `recovery sda30`; ext4 tools `mke2fs/e2fsck/tune2fs/resize2fs`,`mkfs.fat`,`fsck.f2fs`,`e2fsdroid`; TWRP/OFOX UI `twres`; Linux fastboot fallback + sweet MIUI14 ROM + unlocked + no-flash docs.
**FAIL:** no actual full backup; no restore test; no local OFOX installer/flashable image; `flash_all.sh`/`flash_all_lock.sh` not used; no `blkid`/`debugfs` found; no GPT-edit proof; can't restore in read-only.
**UNPROVEN:** runtime booted OFOX on sweet; exact OFOX release; backup/restore; `blkid` inside OFOX; `debugfs`; GPT restore; ext4 `LABEL=UTROOT`; `/sbin/init`; ABL/AVB restore; `C12A7328` restore; `userdata` data preservation; no `docs/00` override.
**Recommendation:** **primary recovery = OrangeFox `fox_sweet`** for read-only inspect + later backup/restore after explicit approval, **with Linux `fastboot` + sweet MIUI14 `flash_all.bat` + stock `gpt_*` + full backup as fallback**; never `flash_all_lock.sh`; protect `boot/recovery/dtbo/vbmeta/ABL/super/metadata/userdata/...`.
**GO/NO-GO:** **read-only inspection GO; implementation/recovery NO-GO.** Conditional later only w/ explicit permission + `docs/00` + full checksummed backup + GPT snapshot + recovery-on-device restore test + sweet verify + unlocked + no protected impact.

## Hard limits
Read-only; no boot recovery; no restore; no new backup from device; no format; no flash; no reboot; no GPT change; no repo change; no commit/push; no `mkfs*`/`mke2fs`/`mknod`,`fastboot flash`,`reboot`,`lpd`; no `flash_all_lock.sh`; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
