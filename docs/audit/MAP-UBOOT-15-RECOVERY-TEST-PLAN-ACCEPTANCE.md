# MAP-UBOOT-15 — RECOVERY TEST PLAN & ACCEPTANCE CRITERIA (sweet)

Read-only **test plan**, NOT executed. Baseline MAP-UBOOT-11→14 (not repeated). No backup, no whole-partition read-to-copy, no restore test, no write/format/flash/reboot/GPT, no repo/rebuild/commit/push. **Writing procedure ≠ PASS; PASS = executed on device read-only/write only under separate permission + evidence.** Plan-status `PLANNED`, runtime `UNPROVEN`. Final `NO-GO`.

## Levels
`PASS-STATIC`=source/ROM/tool/measured read-only known; `PASS-RUNTIME`=test executed w/ evidence; `FAIL`; `UNPROVEN`. Here all runtime tests **not executed → UNPROVEN**; criteria below = what would prove PASS later. `docs/00` no-flash; `flash_all_lock.sh` forbidden; no Native LP/HALIUM.

## 1 Pre-test gate (all must hold; not now)
- `sweet`/`M2101K6G`,sm7150,booted OrangeFox `fox_sweet`,no screen issue; **explicit permission + `docs/00` override**; read-only re-check.
- Linux `fastboot`, fastboot mode reached, `fastboot devices`,`product:sweet`,unlocked `flash.locked=0`/`orange`,`flash_all_lock.sh` no. OFOX `fox_sweet`+`sweet`+storage+`e2fsck`+`tune2fs`+`mke2fs`+readback.
- **Stock sweet MIUI14 `V14.0.2.0.TKFIDXM`** ROM `.tgz` intact sha256 `1f57945a…dac40`,`images/*`,`flash_all.bat`,`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`. No `flash_all.sh` claim; no `.bat` run.
- **Space**: target backup volume free ≥ sum snapshot+metadata+GPT+overhead, checked `df`; not `userdata` backup on `userdata`; external storage; no writes in this task.
- **Protected baseline read-only hashes** saved; no `mknod`; `docs/00`. **GATE PLANNED; currently FAIL (no backup+no restore+no permission); UNPROVEN.**

## 2 Backup acceptance (plan; no backup created)
**Coverage (not guessed names; measured `docs/00`+MAP-UBOOT-09/13/14):** all LUNs `sda,sdb,sdc,sdd,sde,sdf` protected partitions + `dm-*` source `super`. Mandatory: `boot sde49`,`recovery sda30`,`dtbo sde45`,`vbmeta sde10`,`vbmeta_system sde12`,`vbmeta_vendor sde13`,`abl sde36`,`ablbak`,`xbl sdb2`,`xbl_config sdb1`,`xbl_configbak`,`xbl`,`xblbak`,`tz`,`tzbak`,`hyp`,`hypbak`,`devcfg`,`devcfgbak`,`storsec`,`storsecbak`,`multiimgoem`,`multiimgqti`,`imagefv`,`uefisecapp`,`uefisecappbak`,`uefivarstore`,`cate*`,`gsort`,`cmnlib*`,`keymaster*`,`keystore`,`misc`,`secdata`,`frp`,`persist*`,`metadata sda21`,`super sda25`,`cache sda31`,`userdata sda34`,`cust`,`modem sde52`,`modemst*`,`fsg`,`fsc`,`dsp sde48`,`bluetooth`,`logfs`,`splash`,`logo`,`aop*`,`qupfw*`,`multiimg*`,`misc`,`bk*`,`oops`,`minidump`,`logdump`,`rawdump`,`oem*`,`countrycode`,`vm-data`,`ssd`,`dbg`,`ffu`,`sda1..`,`sde*`,`sdf*`,`sdb*`,`sdd*`.
- **GPT all LUNs LBA1 + backup last + entries + backup entries.**
- **Image format**: raw partition `.img` (not sparse unless separately verified; `userdata` f2fs raw `.img`; `super` raw `.img` + LP `metadata`, not `super_empty`; `gpt_*.bin`; `.tar/.tar.gz` OFOX not proven). Size==`/sys/class/block/...size`*sector & `/proc/partitions`.
- **Crypto**: per-image **SHA256** `sha256sum`,size; `manifest`; optional `md5`,`crc32`,`b2sum`.
- **CRC32 GPT**: recompute primary+backup hdr (zero crc) + entries `num*es`, compare stored; `EFI PART`; MAP-UBOOT-09.
- **Readback**: read-back saved file `cmp`+`sha256`, `e2fsck -n` read-only, `blkid`, `lsblk`, `parted print`, `/proc`, `findmnt`, before+after. `fastboot fetch` capability noted but **not executed; not claiming**.
- **STOP if**: missing partition, mismatch name/size/GUID/start, no space, no permission, write error, `docs/00`. **UNPROVEN currently; no backup.**

## 3 GPT acceptance (no GPT write; kandidat ESP validated not created)
- `EFI PART`,**LBS4096**,rev1,hdr92,`num64`,`es128`,`num` extra,`first_usable`,`last_usable`,`my_lba`,`alt_lba`,`part_entry_lba`,disk GUID,`name`,`attrs`. **Primary LBA1; backup `alt` last; backup entries `alt-1`-style; my/alt swap.**
- `sda` my1/alt30922751 first6 last30922746 num64 es128 `61fdc8c6…`; `sde` my1/alt262143 first6 last262138 `26b7cb4a…`; CRC measured MAP-UBOOT-09. **not new snapshot.**
- `sde` ESP candidate `[243712,262138]`4K len18427≈72MiB inside `last_usable`,not overlap `modem`/`boot sde49`/`abl`/`vbmeta`/`dtbo`/`recovery`/`super`/`modem`/backup,4K align,zero-filled scan; **64MiB `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`,`PARTITION_SYSTEM_GUID`,FAT32** later; `sda` no space; `CMD_GPT`not set; `EFI_PARTITION`. **`C12A7328` not created; `boot sde49` not shifted; no `parted -s`/`sgdisk`/`fdisk`/`fastboot flash gpt`.**
- **GPT acceptance later**: snapshot→`CRC32`→readback; after change,CRC,readback,protected,no protected,`C12A7328`,`first/last`,then boot recovery. **not executed.**

## 4 Restore acceptance (separate tests; not executed)

**Global per test**: backup+sha256+size; target `partition-type`,`partition-size`,`start`,GUID; explicit permission; `docs/00`; readback `sha256`+`cmp`; no protected impact; `docs/00`.

| ID | partisi/jalur | pre | metode(later;not now) | expected + evidence | status |
|---|---|---|---|---|---|
| R-GPT | `sda/sde/...` primary+backup | GPT snapshot+CRC+backup; perm | recover `gpt_*`+`rawprogram`+`patch`,not protected,not now | `EFI PART`,CRC,`C12A7328`,readback,boot,no protected | UNPROVEN |
| R-BOOT | `boot sde49` | backup + `ANDROID!`v2 + sha | restore stock `boot.img`/own,not `init_boot/vendor_boot`,not `esp gap` | `ANDROID!`,hdr,`page4096`,`kaddr0x8000`,sha readback,`bootcmd`,`root=`,`/dev/console`,boot | UNPROVEN |
| R-REC | `recovery sda30`+OFOX | backup `ANDROID!`,OFOX artifacts | restore `recovery.img`/OFOX,not now | `ANDROID!`,`fox_sweet`,`sweet`,tools,`twres`,readback,booted OFOX storage | UNPROVEN |
| R-DTBO | `dtbo sde45` | backup `d7b7ab1e`,`dtbo.img` | restore `dtbo.img`,not `vbmeta` confusion | `d7b7ab1e`,`dtbo`,sha,readback,`orange`,boot | UNPROVEN |
| R-VBMETA | `vbmeta`,`vbmeta_system`,`vbmeta_vendor`,`AVB0`,`metadata` | `AVB0`,`vbmeta*`,`metadata`,backup | restore `vbmeta*.img`,`metadata.img`,`dtbo`,not relock,not re-sign,not now | `AVB0`,`orange/unlocked`,`veritymode`,`getvar`,sha,readback,boot | UNPROVEN |
| R-ABL-XBL | `abl`,`ablbak`,`xbl`,`xblbak`,`xbl_config`,`xbl_configbak`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`uefisecapp*`,`imagefv`,`uefivarstore`,`cmnlib*`,`keymaster*`,`crclist`,`sparsecrclist`,`secdata`,`multiimgoem`,`aop`,`qupfw`,`imagefv` | proprietary backup+stock | restore `abl.elf`,`xbl.elf`,`xbl_config.elf`,`tz.mbn`,`hyp.mbn`,`devcfg.mbn`,`storsec.mbn`,`multi_image.mbn`,`uefi_sec.mbn`,`km41`,...; `crclist`/`sparsecrclist`,not relock,not now | `abl/xbl`,`tz/hyp`,`AVB0`,`crclist`,sha,readback,`ABL→U-Boot`,boot,no `CMD_ABOOTIMG` claim | UNPROVEN |
| R-FW/firmware | `modem sde52`,`modemst*`,`fsg`,`fsc`,`dsp`,`bluetooth`,`misc`,`multiimg`,`countrycode`,`persist`,`oem`,`imagefv`,`cust`,`multiimg`,`fw`,`NON-HLOS`,`dspso`,`BTFM`,`multiimg`,`cust`,`countrycode`,`modem`,`dsp`,`logo`,`aop`,`qupfw`,`imagefv`,`misc`,`multiimg`,`storsec`,`secdata`,`uefivarstore`,`keymaster`,`frp`,`persist`,`multiimg`,`crclist`,`sparsecrclist`,`modem` | backup+stock | restore `NON-HLOS`,`dspso`,`BTFM`,`multiimg`,`cust`,`misc`,`aop`,`qupfw`,`imagefv`,`storsec`,`secdata`,...;not now | readback,sha,`modem/dsp`,`firmware_mnt`,`bt_firmware`,`blkid`,`e2fsck`,`fsc/fsg`,boot; **kernel early-fw separate MAP-ESP UTROOT `qcom/sm7150/sweet`,not OFOX** | UNPROVEN |
| R-SUPER | `super sda25`,`metadata`,`system/vendor/...`,`dm-*`,`Native LP` | `super.img`+`metadata`+LP backup,`docs/00` | restore `super.img`,`metadata.img`,read-only LP verify later;no `lpd`,no `Native LP`,not now | `super`,`metadata`,LP,`dm-*`,readback,sha,boot,`Native LP` no | UNPROVEN |
| R-USERDATA | `userdata sda34` f2fs; later UTROOT ext4 not created | full `userdata` backup + no `LABEL=UTROOT` + space + perm + `docs/00` | restore `userdata.img`/snapshot,not now; later separate `mkfs`+`LABEL=UTROOT` NOT recovery proof | `f2fs`/`ext4`,`LABEL`,`sha`,`e2fsck -n`,`/sbin/init`,`userdata`,no `super`,not `mkfs`-hide | UNPROVEN |
| R-CACHE/CUST/etc | `cache`,`cust`,`misc`,`metadata`,`persist`,`frp`,`secdata`,`multiimg`,`imagefv`,`multiimgoem`,`aop`,`qupfw`,`imagefv`,`imagefv`,`misc`,`aop`,`qupfw`,`imagefv`,`logo`,`splash`,`countrycode`,`oem`,`countrycode`,`modem`,`dsp`,`bluetooth`,`multiimg`,`cust`,`cache`,`userdata`,`metadata`,`super`,`docs`,`sda`,`sde`,`sdf`,`sdb`,`sdd` | backup+stock | restore + readback not now | sha,readback,protected,`docs/00` | UNPROVEN |

## 5 Recovery path order + fallback

Not executed.
**Stop conditions first**: no permission; `docs/00` violation; no backup/hash; no recovery; no `product:sweet`; not unlocked; no space; integrity/CRC/sha mismatch; GPT CRC/backup invalid; readback fail; protected change; `AVB0`/`vbmeta`/`abl`/`xbl` risk; unknown; **STOP, preserve evidence, don't write more.**
**Order (later,user-approved)**: (1) stop+read-only evidence+`dmesg`+`cmdline`+`getvar`+`parted print`+GPT-CRC+sha; (2) recovery reach (`OrangeFox` first; else **Linux `fastboot`**); (3) **GPT snapshot+CRC+`gpt_*`,not protected**; (4) trust `xbl`,`xbl_config`,`abl`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg`,`uefisecapp`,`cmnlib`,`crclist`,`sparsecrclist`; (5) `dtbo`,`vbmeta*`,`metadata`,`AVB0`; (6) `super`,`modem`,`dsp`,`multiimg`,`imagefv`,`misc`,`aop`,`qupfw`,`imagefv`,`multiimg`,`cust`,`cache`,`multiimg`,...; (7) `boot sde49`; (8) `recovery`; (9) `userdata`; (10) **ESP `C12A7328` `EFI/boot/BOOTAA64.EFI`,`systemd-boot`,`vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`,`root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console`,`/dev/console`; `UTROOT` `LABEL=UTROOT` ext4 + `/sbin/init` + firmware;** (11) readback + post-validation + **boot stock**.
**If OrangeFox unavailable**: **Linux `fastboot` + stock MIUI14 + `flash_all.bat`(not `.sh`,not `flash_all_lock.sh`)+backup**; not `fastboot flashing lock`; no write in this task.
**If fastboot unavailable**: OrangeFox; no `edl` claim. **If both unavailable**: STOP, preserve GPT/ROM/backup, no write, no claim. **not executed.**

## 6 Post-restore validation (later; not executed)
- `sweet`/`M2101K6G`,`ro.boot*`,`product:sweet`,`orange`,`unlocked`,`flash.locked=0`,`veritymode`,`AVB0`,`ro.bootloader`,no `docs/00`,no relock.
- `/proc/partitions`,`by-name`,`/sys`,`parted print`,`lsblk`,`blkid`,`findmnt`,`mountinfo`,`ls /dev/block`,LBS4K,`first/last`,`num/es`,`C12A7328`,GPT CRC,no protected changes `sha256`,readback `cmp`.
- partition `type`,`size`,`start`,`name`,`GUID`,`AVB0`,`ANDROID!`,`dtbo`,`vbmeta`,`abl/xbl`,`super`,`metadata`,`modem`,`userdata`,`cache`,`recovery`,`boot sde49`.
- `fastboot getvar`,`dmesg`,`cmdline`,`/proc/cmdline`,`console`,`/dev/console`,**boot stock Android + `AVB0`+`orange`+unlocked**; `e2fsck -n`,`tune2fs` read-only,`sha256`,`crclist`,`sparsecrclist`; `Native LP` no; **not claiming `SYSTEMD`; not `Native LP`.**
- protected partitions **unchanged vs baseline hash + GPT**; only intended partition(s) changed.

## 7 Failure handling + evidence
**STOP** on any: no permission/`docs/00`; no backup; `sha256`/CRC/readback mismatch; `product`; not unlocked; no space; `EFI PART`/CRC/`my/alt`/`C12A7328`/`first/last`/`num/es`/GUID error; protected impact; `AVB0`/`vbmeta`/`abl`/`xbl`/`dtbo`/`metadata`; readback; boot fail; `blkid`/`e2fsck`; `LABEL=UTROOT`; `/sbin/init`; `root=`; `console`; unknown.
**Save (later)**: logs `dmesg`,recovery/OFOX/fastboot,`getvar`,`cmdline`,`parted`,`blkid`,`lsblk`,`findmnt`,GPT primary+backup dumps+CRC,`sha256sums`,manifests,`crclist`,`sparsecrclist`,`gpt_*`,stock ref,`dm`,`mountinfo`,readback `cmp`,`e2fsck -n`,`modem`,`boot`,`AVB` outputs,`docs`. **No `mkfs`-to-hide; no `mknod`.**
**Forbidden to continue if integrity or recovery unproven.** Not executing.

## 8 Acceptance matrix (every test ID; runtime UNPROVEN, nothing marked PASS-RUNTIME)

ID | pre | method | expected + evidence | status. Baseline `PASS-STATIC` where noted.
- `PT-00` permission/no-flash | `docs`,user | check | explicit+`docs/00` | PASS-STATIC + UNPROVEN action.
- `PT-01` sweet | `sweet` | `getprop`,`product` | sweet/M2101K6G | PASS-STATIC/UNPROVEN live.
- `PT-02` recovery OFOX | `fox_sweet`,`recovery sda30`,tools | later boot read-only | `fox_sweet`,`sweet`,storage | `PASS-STATIC`+UNPROVEN.
- `PT-03` fastboot | `/usr/bin/fastboot` | `--help`,`devices`(not executed write) | `product`,`unlocked` | `PASS-tool`,`UNPROVEN` mode. `fetch` noted not used.
- `PT-04` ROM | `V14.0.2.0.TKFIDXM`,ROM sha,`images`,`flash_all.bat`,`crclist`,`sparsecrclist`,`gpt_*` | `tar`,`sha256`,`crclist` | intact stock sweet | `PASS-static`,`UNPROVEN` restore. no `.sh`/`lock`.
- `PT-05` space | df | check | backup space | UNPROVEN.
- `BA-01` coverage | §2 | snapshot later | all partitions+LUN+GPT+super+userdata | UNPROVEN.
- `BA-02` image+size | `/sys`,`/proc`,stock | raw `.img`/`.bin`,`gpt`,size | size match | UNPROVEN.
- `BA-03` SHA256 | `sha256sum`,manifest | hash saved | match | UNPROVEN.
- `BA-04` readback | `cmp`,`sha256`,`e2fsck -n`,`blkid` | readback later | match | UNPROVEN.
- `BA-05` `fetch` | `fastboot fetch` help | not used | capability only | `PASS-tool`/UNPROVEN.
- `GPT-01` primary | `EFI PART` LBA1 | read-only parse | rev1,hdr92,my/alt,num/es,first/last,GUID | `PASS-static` MAP-09.
- `GPT-02` backup | `alt`+backup entries | parse | `EFI PART`,swap,not overwritten | `PASS-static`.
- `GPT-03` CRC32 | `crc32` recompute | check | hdr+entries==stored,primary+backup | `PASS-static`.
- `GPT-04` geometry | LBS4K,start/end,`/sys`,`/proc` | check | 4K align,`first/last`,protected | `PASS-static`.
- `GPT-05` ESP candidate | `sde` gap `[243712,262138]`,18427,`C12A7328`,FAT32 64MiB,`PARTITION_SYSTEM_GUID`,`CONFIG_EFI_PARTITION_ENTRIES_NUMBERS`,`CONFIG_EFI_PARTITION`,`CONFIG_FS_FAT`,`FAT32`,`EFI_LOADER`,`EFI_BOOTMGR`,`CMD_BOOTEFI`,`BOOTMETH_EFI*`,`QCOM_UFS`,`SCSI`,`boot sde49`,`docs` | `C12A7328`,not overlap,not shift,`boot` separate | `PASS-static` MAP-10; `UNPROVEN` no created.
- `GPT-06` GPT restore | snapshot+`gpt_*`+`rawprogram`+`patch`,CRC,readback,not protected | restore later not now | CRC+readback+boot | UNPROVEN.
- `R-GPT`,`R-BOOT`,`R-REC`,`R-DTBO`,`R-VBMETA`,`R-ABL-XBL`,`R-FW`,`R-SUPER`,`R-USERDATA`,`R-CACHE`,`R-CUST`,`R-FRP`,`R-METADATA`,`R-PERSIST`,`R-SECDATA`,`R-KEYMASTER`,`R-MISC`,`R-MULTIIMG`,`R-IMAGEFV`,`R-AOP`,`R-QUPFW`,`R-LOGO`,`R-SPLASH`,`R-MODEM`,`R-DSP`,`R-BLUETOOTH`,`R-LOGFS`,`R-NON-HLOS`,`R-BTFM`,`R-DSPSO`,`R-KM41`,`R-CRCLIST`,`R-SPARSECRC`,`R-RAWPROGRAM`,`R-PATCH`,`R-PARTITION.XML`,`R-GPT-ALL`,`R-SUPER-LP`,`R-USERDATA-F2FS`,`R-UTROOT`,`R-ESP`,`R-SYSTEMD-BOOT`,`R-KERNEL`,`R-INITRAMFS`,`R-DTB`,`R-CMDLINE`,`R-ROOT`,`R-CONSOLE`,`R-ABL`,`R-XBL`,`R-TZ`,`R-HYP`,`R-DEVCFG`,`R-STORSEC`,`R-MULTIIMGOEM`,`R-UEFISECAPP`,`R-UEFIVARSTORE`,`R-CMNLIB`,`R-IMAGEFV`,`R-AOP`,`R-QUPFW`,`R-CRCLIST`,`R-SPARSECRC`,`R-MODEMST`,`R-FSG`,`R-FSC`,`R-PERSIST`,`R-SECDATA`,`R-COUNTRY`,`R-OM`,`R-CUST`,`R-CACHE`,`R-MISC`,`R-SPLASH`,`R-LOGO`,`R-BK`,`R-OOPS`,`R-LOGDUMP`,`R-MINIDUMP`,`R-RAWDUMP`,`R-SUPER`,`R-METADATA`,`R-USERDATA`,`R-RECOVERY`,`R-BOOT` | §4 pre | separate restore not now | §4 expected | UNPROVEN.
- `PV-01..PV-08` post-validation | §6 | later | §6 | UNPROVEN.
- `FH-01` failure | §7 | stop+evidence | no continue | `PASS-static` policy.
- `RT-01` **recovery restore tested** | §4+§5+§6 | executed later on device | all PASS-RUNTIME | **UNPROVEN (not executed).**

## 9 Final gate before implementing ESP + UTROOT

**Strict minimum; currently FAIL; nothing executed; no `docs/00`.**
1 §1 preflight + explicit permission.
2 `fox_sweet` + Linux `fastboot`,sweet,unlocked,ROM,no `flash_all_lock`.
3 full read-only backup §2 + `sha256`+`crc32`,readback,space.
4 GPT snapshot all LUNs + `CRC32` + backup + `gpt_*`,`rawprogram`,`patch`,`C12A7328`,`num/es`,`first/last`,`boot sde49`,`modem`,protected.
5 **tested restore acceptance §4 R-GPT,R-BOOT,R-REC,R-DTBO,R-VBMETA,R-ABL-XBL,R-FW,R-SUPER,R-USERDATA + `AVB0`,no protected change,post-validation §6 + boot stock.**
6 **Recovery fallback tested both OFOX + Linux fastboot** (one minimum + fallback plan); if one unavailable other proven.
7 ESP prereq MAP-UBOOT-10 + `C12A7328`,`FAT32`,`boot sde49`,protected,`root=LABEL=UTROOT`.
8 UTROOT prereq MAP-UBOOT-08 + backup userdata + unique ext4 `LABEL=UTROOT`,`/sbin/init`,firmware,`rootfstype=ext4`,`rootwait`,no `super`,no Native LP.
**PASS-RUNTIME final only after actual executed tests; currently `UNPROVEN` + `FAIL-current` + `NO-GO`.**

## Explicit status
**Plan vs executed:** this document contains test descriptions only. **No `PASS-RUNTIME`; no backup; no restore test; no GPT write; no device write; no format; no flash; no reboot; no repo change; no commit/push; no rebuild.** Baseline `PASS-STATIC` items retain original evidence; everything new is `UNPROVEN`. **NO-GO implementation ESP/UTROOT.**

## Hard limits
Read-only; no backup; no whole-partition read-to-copy; no restore test; no write; no format; no flash; no reboot; no GPT change; no repo/rebuild/commit/push; no `mkfs*`,`mke2fs`,`mknod`,`fastboot flash/erase/format/fetch`,`fastboot flashing lock`,`fastboot reboot`,`reboot`,`lpd`,`sgdisk`,`gdisk`,`parted -s`,`fastboot update/flashall`,`oem`,`wipe-super`,`set_active`,`snapshot-update`,`gsi`,`fastboot boot`,`flash_all*`,`flash_all_lock.sh`; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
