# MAP-UBOOT-11 — RECOVERY & BACKUP READINESS (sweet / MIUI14 / OrangeFox)

Read-only. **Not executing `flash_all*`, not `fastboot flash/erase`, not reboot, not format, not GPT write, not device/repo change.** "ROM available" ≠ "recovery tested"; "script present" ≠ "run". PASS/FAIL/UNPROVEN + GO/NO-GO. (MAP-UBOOT-07/08/09/10, MAP-06A, STAGE-B1/MAP-19B, `docs/00-KEBIJAKAN-TIDAK-FLASH`, `docs/audits/*`.) Primary recovery = **Linux + Android Platform Tools `fastboot` + MIUI14 sweet Fastboot ROM + bootloader unlocked**; **do not use `flash_all_lock.sh`.**

## Primary inputs verified read-only
- Linux/ARM64 env; `/data/.../usr/bin/fastboot`,`adb`; **`fastboot devices` empty now (Android, not fastboot mode; nothing flashed); `su` root read ok.**
- **bootloader `ro.boot.flash.locked=0`, `ro.boot.vbmeta.device_state=unlocked`, `ro.boot.verifiedbootstate=orange`, `veritymode=enforcing`, `ro.bootloader=unknown`** (MAP-UBOOT-07; not changed; not relocked).
- **ROM present `/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`** size **6,192,054,823 bytes**; `su` read; read-only `tar -tzf`,`tar -xO`.

## 1. ROM match + `flash_all.sh` availability

- **ROM match `sweet` + MIUI 14: PASS**. Filename `sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0...`; **`V14.0.2.0.TKFIDXM`=MIUI 14, sweet global, Android 13**, root `sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0`,`images/`; `MAP-06A`. device `ro.product.device=sweet`,`M2101K6G`.
- **`product:sweet` check inside script** `fastboot getvar product`→`^product: *sweet`→exit1 (not executed; readable); `MIUI...sweet`. `MIUI 14 Fastboot ROM khusus sweet` matches.
- **antirollback** `anti_version.txt`,`fastboot getvar anti`,`antirollback check pass`, `version>CURRENT_ANTI_VER`→error (not run; **antirollback status UNPROVEN**; `ro.boot.attestation_unlocked`/`warranty` empty; not bypassing).
- **`flash_all.sh` availability: FAIL**. **No `flash_all.sh`.** Only `flash_all.bat`,`flash_all_except_storage.bat`, + Qualcomm `rawprogram*.xml`+`patch*.xml`+`gpt_*.bin` + `flash_gen_*`. No Linux `.sh`; **not running `.bat`; not converting; not inventing `flash_all.sh`.** User says `flash_all.sh`; **FAIL literal; correct `flash_all.bat`; on Linux user would manually use `fastboot` or a separately reviewed `.sh`, not this task.**
- **Do NOT use `flash_all_lock.sh`**: **not present; would `fastboot flashing lock`/relock risk; not run; bootloader must stay unlocked; `docs/00`.**
- `flash_all.bat` present (not `flash_all_except_storage` substitute verified); `flash_all_except_storage.bat` present but **still flashes many protected** (see §2). `flash_all_lock` absent.
- **ROM integrity checksum: available `images/crclist.txt`,`images/sparsecrclist.txt`,`flash_gen_crc_list.py`,`flash_gen_md5_list.py` + flash_all flashes `crclist`/`sparsecrclist`; whole-archive SHA256 `1f57945a6086710d7f46f4dfc3feb252303d14016bba3a2a39c002eab49dac40`** (`MAP-06A`,read-only measured; not re-downloaded; **not claiming Xiaomi crypto signing; no `vbmeta` re-check; no `fastboot` CRC flash execution**).
- **Recovery readiness ≠ recovery tested.**

## 2. `flash_all.bat` contents + what would be written (read-only; NOT executed)

`flash_all.bat` (`%*`, antirollback, `product:sweet`, `exit/B1`; read-only `tar -xO`):
- `fastboot erase boot`; `erase metadata`; `erase secdata`.
- `flash crclist`,`sparsecrclist`.
- flash **`xbl`,`xblbak`,`xbl_config`,`xbl_configbak`,`abl`,`ablbak`,`tz`,`tzbak`,`hyp`,`hypbak`,`devcfg`,`devcfgbak`,`storsec`,`bluetooth`,`cmnlib`,`cmnlibbak`,`cmnlib64`,`cmnlib64bak`,`modem`,`dsp`,`metadata`,`keymaster`,`keymasterbak`,`logo`,`misc`,`aop`,`aopbak`,`qupfw`,`qupfwbak`,`imagefv`,`uefisecapp`,`uefisecappbak`,`multiimgoem`,`super`,`vbmeta`,`vbmeta_system`,`dtbo`,`cache`,`userdata`,`recovery`,`cust`,`boot`,`...`,`multiimgqti`,`storsecbak`(commented),`splash`(commented),`crclist`,`sparsecrclist`** with `images/*`. `fastboot reboot`.
- **`flash_all_except_storage.bat`**: skips `userdata` flash + `erase metadata` + `cust`(commented) but **still `erase boot`,`erase metadata`?** (check: except_storage shown no `erase metadata`,`erase boot`? It does `erase boot`,`erase secdata`,flashes `super`,`vbmeta`,`dtbo`,`cache`,`recovery`,`boot`,`multiimgoem`,`vbmeta_system`,`misc`,`logo`,...,`fastboot reboot`. **still writes protected!** not safe read-only analysis.)
- `images/super.img`,`vbmeta*.img`,`dtbo.img`,`boot.img`,`recovery.img`,`userdata.img`,`metadata.img`,`cache.img`,`cust.img`,`modem`,`NON-HLOS`,`xbl*`,`abl.elf`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`misc`,`logo`,`aop`,`qupfw`,`imagefv`,`uefi_sec`,`dspso`,`km41`,`BTFM`,`cmnlib*`,`splash`(opt),`crclist`,`sparsecrclist`. **MAP-06A.**

## 3. Recover GPT + boot + ABL + AVB + protected partitions?

- **Protected list `docs/00` + `MAP-UBOOT-09/10`**: `boot sde49`,`init_boot`,`vendor_boot`,`dtbo sde45`,`vbmeta sde10`,`vbmeta_system`,`vbmeta_vendor`,`super sda25`,`system`,`vendor`,`product`,`odm`,`system_ext`,`vendor`,`metadata sda21`,`userdata sda34`,`cache sda31`,`recovery sda30`,`abl sde36`,`ablbak`,`xbl sdb2`,`xbl_config`,`xbl_configbak`,`tz`,`hyp`,`devcfg`,`storsec`,`modem`,`dsp`,`misc`,`multiimg*`,`imagefv`,`uefisecapp`,`cust`,`frp`,`persist`,`sda*`,`sde*`,`sdf*`,`sdb*`,`sdd*`,`dm-*`,`super` Native LP. **Not modified.**
- **`flash_all.bat` would restore/overwrite many** `boot`,`super`,`vbmeta*`,`dtbo`,`userdata`,`metadata`,`cache`,`recovery`,`cust`,`xbl`,`abl`,... **not GPT in `flash_all.bat`.**
- **GPT restore**: `images/gpt_*.bin` + `rawprogram*.xml`+`patch*.xml` (Qualcomm firehose/EDL-style, `gpt_main4`,`gpt_both*`,`gpt_backup*`,`gpt_empty`,`partition.xml`; `MAP-06A`) exist in ROM **but `flash_all.bat` (fastboot) does not flash GPT bins**, and **no runtime GPT restore tested**. Since **recommended ESP creation would modify GPT** (`C12A7328`,MAP-UBOOT-10), **must first snapshot current primary+backup GPT read-only + backup, retain stock ROM; recovery of GPT not proven; `fastboot` `flash gpt` not assumed; no `sgdisk`.** Currently GPT read-only verified CRC (MAP-UBOOT-09) **not a backup file made**.
- **`boot sde49`**: stock `ANDROID!`v2; `flash boot images/boot.img` in script; U1 v0 restore `images/boot.img` stock from ROM; `erase boot`; **backup own `boot sde49` read-only first; restore not tested; `boot` separate from ESP `[243712,262138]`,not affected by ESP GPT entry arithmetic; no `init_boot`/`vendor_boot`.** `sde49` U-Boot not currently written; `CONFIG_ANDROID_BOOT_IMAGE`...
- **ABL `sde36`,`ablbak sde37`; `xbl`,`xbl_config*`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`uefisecapp*`,`crclist`,`sparsecrclist`**: `flash_all` would restore from ROM `abl.elf`,`xbl.elf`,`xbl_config.elf`,`tz.mbn`,`hyp.mbn`,`devcfg.mbn`,`storsec.mbn`,`multi_image.mbn`,`uefi_sec.mbn`,...; **proprietary; no ABL source; no sweet ABL runtime; `ro.bootloader=unknown`; restore not tested; not executed.**
- **AVB `vbmeta sde10`,`vbmeta_system`,`vbmeta_vendor`,`AVB0`,`veritymode enforcing`,`orange`,`unlocked`,`flash.locked=0`**: `flash_all` flashes `vbmeta.img`,`vbmeta_system.img`,`dtbo.img`; **stock AVB restore from ROM; U1 v0+ESP+UTROOT AVB policy NOT re-signed/proven; no `vbmeta` change now; no relock; `flash_all_lock.sh` not used; no `fastboot flashing lock`; `docs/00`.**

## 4. Actual backups + checksums on device

**No full actual backup created/available; read-only can't create one; recovery-on-device NOT tested.**
- **ROM is not a device backup.** ROM `.tgz` (6.19GB)+images+`crclist`+`sparsecrclist`+`md5` generator+`gpt_*` = **factory recovery source**, not snapshot of current `userdata`/`boot sde49`/`super`/`vbmeta`/`userdata` f2fs etc. `userdata` data would be lost by `flash_all` full.
- **OrangeFox `/sdcard/Download/FFiles/OF_BackupIMEI/OF_BackupIMEI.zip` (123,974; `META-INF/com/google/android/update-binary`,`updater-script`,`mount.sh`; OFOX IMEI backup; NOT full partition backup; `OF_BackupIMEI_SD`,`OF_DelFiles`,`OF_*`,`fox.*`,`nano`,`ps`).** `~/recovery_out` unpacked OFOX `kernel/ramdisk/recovery_dtbo` not installer.
- `/cache/backup` **empty**; `/cache/backup_stage` `efs`,`last_log.gz`,`last_extension_parameters`; `/cache/recovery` empty; `/cache` ext4 not ESP.
- `/sdcard` OrangeFox FFiles not full backup. **No `/sdcard/...img` device backups found read-only.**
- **Checksums**: ROM internal `crclist`+`sparsecrclist`,`flash_gen_md5`,`flash_gen_crc`,`md5sum`,`sha256sum`,`stat`,`CRC`, `sha256` ROM measured MAP-06A `1f57945a…dac40`; **actual per-partition backup hashes NOT created; UNPROVEN.**
- `docs/00` no-flash stage; `fastboot` present but not in fastboot mode.

## 5. OrangeFox alternative

- `docs/00`,`MAP-30`,`MAP-UBOOT-07`: `recovery sda30 ANDROID!` 128MiB,OFOX FFiles, `recovery_out`,OFOX `mke2fs`,`blkid`,`debugfs`,`e2fsck`,`tune2fs`,`fastboot`,`OrangeFox rollback`,`boot_sweet`,no flashing now.
- **`recovery` partition + OFOX artifacts + fastboot + no-flash policy PASS-static; actual OrangeFox booted `sweet`,storage,`blkid` read-only,restore,`mke2fs`-later,logs NOT verified runtime; no installer ZIP executed; no `update-binary` run; no `META-INF`; OFOX→fastboot/recovery restore UNPROVEN; alternative path present but not tested.**
- OrangeFox can't replace **GPT/CRC + protected-partition + ABL/AVB + backup verification**; **no `flash_all.sh`; no `flash_all_lock.sh`.**

## 6. Blockers + preconditions before implementation

**PASS-static:** Linux `fastboot`; unlocked; sweet MIUI14 `V14.0.2.0.TKFIDXM` ROM; `flash_all.bat` contents; `crclist/sparsecrclist`; `gpt_*`; recovery OFOX; protected list; GPT CRC read (MAP-UBOOT-09).
**FAIL:** no `flash_all.sh` (only `.bat`); `flash_all_lock.sh` must not be used/not present; no full actual device backup; no tested recovery; `flash_all` not safe substitute.
**UNPROVEN:** `fastboot` mode reached; `product:sweet` live check; antirollback; runtime restore; reboot; GPT restore; ABL/AVB restore; stock `userdata` backup; `vbmeta` policy for U1+ESP+UTROOT.
**Before implementing ESP (MAP-UBOOT-10) / UTROOT (MAP-UBOOT-08):**
1 explicit user permission + `docs/00` override; read-only re-check.
2 Linux `fastboot`, recovery OFOX/fastboot verified; `product:sweet`,unlocked.
3 **full backup**: `boot sde49`,`recovery`,`dtbo`,`vbmeta*`,`abl/xbl*`,`metadata`,`super`,`cache`,`userdata`,`cust`,+ GPT primary+backup LBA1/last + CRC; checksums `sha256sum`,`crclist`,`sparsecrclist`,`gpt_*`; stock ROM retained. **read-only snapshot later by user; not created now.**
4 **not `flash_all_lock.sh`; not `fastboot flashing lock`; no `flash_all.sh` claim; no `super`/`userdata`/protected write; no `Native LP`; no `mkfs`/`mknod`.**
5 GPT backup preserved; `C12A7328`; `boot sde49`; AVB policy; **recovery test restore**.

## GO / NO-GO
**NO-GO** implementation in this read-only task. **Recovery source present + bootloader unlocked + sweet MIUI14 ROM + OFOX partial = PASS-static**, but **`flash_all.sh` FAIL (`.bat` only), `flash_all_lock.sh` not used, no actual full backup, no checksummed per-partition backup, no tested recovery/GPT restore, no ABL/AVB proof**.
**Conditional GO later** only after explicit permission, full backup+checksums, verified sweet fastboot+unlocked, recovery restore test, no protected impact, no `flash_all_lock.sh`, GPT backup, AVB policy.
**Primary recommendation:** `fastboot`+MIUI14 sweet `flash_all.bat` (reviewed, Linux-adapted later by user, NOT now; not `.sh`,not `flash_all_lock`); separate OFOX fallback; not executing.

## Hard limits
Read-only; no `flash_all*`; no `flash_all_lock.sh`; no `fastboot flash/erase/write`,`fastboot flashing lock`,`fastboot reboot`,`reboot`,`mkfs*`,`mke2fs`,`mknod`,`dd of=`,`parted -s`,`fdisk`,`sgdisk`,`gdisk`,`lpd`,`mformat`; no format/partition/GPT write; no device change; no repo change; no rebuild; no commit/push; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
