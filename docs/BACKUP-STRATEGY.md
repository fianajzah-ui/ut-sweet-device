# Backup strategy — sweet / Ubuntu Touch Native Mainline

**No backup created here; no whole-partition read-to-copy; no write; no restore; no format/flash; no repo change.** `docs/00-KEBIJAKAN-TIDAK-FLASH.md`. PASS/FAIL/UNPROVEN.

## Priority partitions (measured names `docs`,`MAP-UBOOT-09/13`,not guessed)
**Mandatory read-only snapshot later**; not "full userdata backup".

**GPT all LUNs `sda sdb sdc sdd sde sdf`:** LBA1 primary + `alt` backup last + `num*es` entries + backup entries; LBS4K; `num64 es128`; `first_usable/last_usable`; `my/alt`; GUIDs; attrs; names; `EFI PART`; `gpt_*.bin`,`rawprogram*.xml`,`patch*.xml`,`partition.xml`.

**Critical protected:** `boot sde49`,`recovery sda30`,`dtbo sde45`,`vbmeta sde10`,`vbmeta_system`,`vbmeta_vendor`,`metadata`,`AVB0`,`abl sde36`,`ablbak`,`xbl sdb2`,`xblbak`,`xbl_config`,`xbl_configbak`,`tz`,`tzbak`,`hyp`,`hypbak`,`devcfg`,`devcfgbak`,`storsec`,`storsecbak`,`multiimgoem`,`multiimgqti`,`imagefv`,`uefisecapp`,`uefisecappbak`,`uefivarstore`,`cate*`,`gsort`,`cmnlib*`,`keymaster*`,`keystore`,`misc`,`secdata`,`frp`,`persist*`,`super sda25`,`cache`,`userdata sda34`,`cust`,`modem sde52`,`modemst*`,`fsg`,`fsc`,`dsp sde48`,`bluetooth`,`logfs`,`splash`,`logo`,`aop*`,`qupfw*`,`multiimg*`,`misc`,`bk*`,`oops`,`minidump`,`logdump`,`rawdump`,`oem*`,`countrycode`,`vm-data`,`ssd`,`dbg`,`ffu`,`fsc`,`fsg`,`persist`,`persistbak`,`multiimg`,`imagefv`,`uefivarstore`,`cate*`,`docs/00`. `init_boot`/`vendor_boot` **if present on a device** backed up too; on sweet measured absent, not invented.

**No `super`→UTROOT; no Native LP; no `mknod`.**

## Sources
1. **Actual-device read-only snapshot** (later,user-approved; NOT created now): raw `.img`,`.bin`,`gpt`,size,manifest; read-back `cmp`+`sha256`; `e2fsck -n`,`blkid`. `fastboot fetch P OUT_FILE` capability noted,not executed.
2. **Stock sweet MIUI14 `V14.0.2.0.TKFIDXM` Fastboot ROM** `/sdcard/...sweet...tgz` 6,192,054,823 sha256 `1f57945a6086710d7f46f4dfc3feb252303d14016bba3a2a39c002eab49dac40`,`images/*`,`flash_all.bat`,`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`product:sweet`,`anti`,`images/boot.img`,`recovery.img`,`dtbo.img`,`vbmeta*.img`,`metadata.img`,`super.img`,`userdata.img`,`cache.img`,`cust.img`,`abl.elf`,`xbl.elf`,`xbl_config.elf`,`tz.mbn`,`hyp.mbn`,`devcfg.mbn`,`storsec.mbn`,`multi_image.mbn`,`uefi_sec.mbn`,`NON-HLOS`,`dspso`,`BTFM`,`misc`,`aop`,`qupfw`,`imagefv`,`multiimg`,`imagefv`,`logo`,`splash`,`multiimg`,`multiimgoem`,`uefivarstore`,`km41`,`cmnlib*`,`frp`,`misc`,`countrycode`,`modemst`,`fsg`,`fsc`,`persist`,`multiimg`,`secdata`,`crclist`,`sparsecrclist`,`...`. **`flash_all.sh` no; `flash_all_lock.sh` no; `flash_all_except_storage` no.**
3. **OrangeFox `recovery_out` + installed `fox_sweet`** read-only inspect + recovery; `recovery sda30`.

**ROM stock bukan snapshot aktual perangkat.** Factory ≠ current `boot/super/vbmeta/userdata/GPT/...`; no runtime restore proof.

## Media
- **OrangeFox `/sdcard`,`FFiles`,`/cache`,microSD** + **computer** + **ROM**.
- **microSD 16GB bisa dibaca Android + OrangeFox → kandidat media backup.** **Verifikasi ruang kosong/`df`,filesystem (`exfat`/`fat32`/`vfat`/`f2fs`/`ext4`),dapat menyimpan file besar (`large-file`/`vfat4GiB`?),readback,`sha256`,mount read-only/read-write later; tidak dipastikan.**
- **microSD NOT for UTROOT root** (initramfs rejects microSD root; UTROOT physical userdata). **Super/firmware besar**: `super`,`modem`,`dsp`,`super.img`,`NON-HLOS`,... storage/space + **computer** + matching **MIUI14 sweet ROM**; don't rely on 16GB SD alone.
- `cache` ext4 not ESP; not backup media proof.
- **No backup created.**

## Verification (checksum + integritas)
- per-partition **`sha256sum`,size,manifest,`md5`,`crc32`,`b2sum`**.
- **`CRC32` GPT** recompute hdr(zero crc)+entries `num*es`,==stored,**primary+backup**; `EFI PART`; my/alt; `num/es`; `C12A7328`. `docs`,`MAP-UBOOT-09`.
- **readback** read saved file `cmp`,`sha256`,`e2fsck -n`,`tune2fs`-read,`blkid`,`lsblk`,`parted print`,`/proc`,`/sys`,`findmnt`,`mountinfo`.
- `crclist`,`sparsecrclist`,`flash_gen_crc_list.py`,`flash_gen_md5_list.py`,`fastboot flash crclist/sparsecrclist`(not now),`gpt_*`.
- boot `ANDROID!`,`AVB0`,`page4096`,`kaddr0x8000`,`ANDROID_BOOT_IMAGE`,`getvar`,`orange/unlocked`,`veritymode`.
- **PASS/FAIL/UNPROVEN; backup/restore not claimed tested.**

## Limitations
`docs/00`; **no `flash_all_lock.sh`; no `fastboot flashing lock`; no `edl`; no `lpd`; no `mkfs`; no `mknod`; no `dd of=`; no `Native LP`; no `HALIUM`.** OrangeFox no full proof,no `blkid`/`debugfs` found,no `C12A7328` restore proof; fastboot `fetch` not tested; `microSD` not guaranteed; `userdata` f2fs not backed-up now.

## Final minimum before implementing ESP + UTROOT
**NO-GO; explicit permission+`docs/00`; OFOX+`fastboot`+`sweet`+unlocked; stock MIUI14; space; full read-only snapshot §Priority+GPT+`super`+`metadata`+`modem`+firmware+`userdata`+`vbmeta`+`AVB0`+`abl/xbl*`+trust; `sha256`+`crc32`; readback; tested restore (GPT/`C12A7328`,`boot`,`recovery`,`dtbo`,`vbmeta`,`abl/xbl`,firmware,`super`,`userdata`,protected; OFOX+`fastboot`,either-or both available); no protected change; `AVB0`; no relock; ESP `C12A7328`; `boot sde49`;** then **UTROOT unique ext4 `LABEL=UTROOT`+`/sbin/init`+`root=LABEL=UTROOT rootfstype=ext4 rootwait`** (userdata backup not mandatory as full backup; **design≠delete now**; no `mkfs` in this task). **No `Native LP`.**

No backup/restore executed; no device/repo change. `docs/RECOVERY.md`.
