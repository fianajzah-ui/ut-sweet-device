# Recovery — sweet / Ubuntu Touch Native Mainline

Status bahasa **PASS / FAIL / UNPROVEN**. Jalur ini **dokumen**; **tidak dieksekusi di sini**; **tidak ada restore/backup teruji diklaim**. **`docs/00-KEBIJAKAN-TIDAK-FLASH.md` berlaku sampai izin eksplisit baru.** No `mknod`,`mkfs`,`fastboot flash/erase`,`edl`,`lpd`,`dd of=`,`reboot`,`flash_all_lock.sh`,`Native LP`,`HALIUM`.

Arsitektur dipertahankan: **U-Boot Tauchgang `sm7150-mainline/u-boot@f8c04469…@tauchgang` → ESP FAT32 → systemd-boot v255 → kernel v7.2 EFI → native initramfs → UTROOT ext4 `LABEL=UTROOT`.** `root=LABEL=UTROOT rootfstype=ext4 rootwait`. Tidak mengubah pin/desain.

## OrangeFox (primary recovery)
- **OrangeFox `fox_sweet` sudah terpasang & digunakan normal** (MAP-UBOOT-12; baseline user). `recovery sda30 ANDROID!`,`twres`,`e2fsck`,`tune2fs`,`mke2fs`,`resize2fs`,`e2fsdroid`,`mkfs.fat`,`fsck.f2fs`,`mkfs.ntfs`. **`mke2fs`/`mkfs.fat` ada tapi tidak untuk pemulihan read-only; tidak ada `mknod`.**
- **Tidak** klaim backup/restore teruji; `microSD`/`FFiles`/`OF_BackupIMEI` = IMEI bukan partisi; no installer; **no `flash_all_lock.sh`.**
- `docs/BACKUP-STRATEGY.md`.

## Linux Fastboot (fallback)
- `/usr/bin/fastboot`, Linux, `product:sweet`,unlocked `flash.locked=0`,`orange`,`AVB0`. `fastboot devices`,`getvar`,`getvar all`,`partition-type`,`partition-size`,`current-slot`,`unlocked`,`anti`,`flashing get_unlock_ability`. `fastboot fetch PARTITION OUT_FILE` **capability** tetapi **tidak dipakai; tidak membuat backup**.
- `sweet MIUI14 V14.0.2.0.TKFIDXM Fastboot ROM`,`images/*`,**`flash_all.bat`**(bukan `flash_all.sh`,bukan `flash_all_lock.sh`,bukan `flash_all_except_storage` otomatis-aman),`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`. **ROM stock bukan snapshot.**
- `fastboot flash/flashall/update/erase/format/wipe-super/set_active/flashing lock/unlock/...` **ada tapi tidak dipakai; no relock; no `flash_all_lock`.**
- **Jika OrangeFox tak tersedia** → Linux fastboot+ROM+backup; **jika fastboot tak tersedia** → OrangeFox; **jika keduanya tidak** → **STOP**.

## Recovery order (later; not now)
1 **STOP**; no write more. save `dmesg`,`cmdline`,`getvar`,`parted print`,`blkid`,`lsblk`,`findmnt`,`mountinfo`,GPT dumps+CRC,sha256,manifests,`crclist`,`sparsecrclist`,`gpt_*`,`modem`,`boot`,`AVB`.
2 **recovery reach** OrangeFox→else Linux fastboot.
3 **GPT recover primary+backup + entries; `EFI PART`; `num/es`; `first/last`; `my/alt`; GUID; `C12A7328`; `CRC32` hdr+entries==stored; `gpt_*`+`rawprogram`+`patch`; not protected; readback.**
4 trust: `xbl`,`xbl_config`,`abl`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`uefisecapp*`,`imagefv`,`uefivarstore`,`cmnlib*`,`keymaster`,`crclist`,`sparsecrclist`,`secdata`,`multiimgoem`.
5 `dtbo`,`vbmeta*`,`metadata`,`AVB0`.
6 `super`(`super.img`+`metadata`+LP read-only later; no `Native LP`/`lpd`),`modem`,`dsp`,`multiimg`,`imagefv`,`misc`,`aop`,`qupfw`,`imagefv`,`multiimg`,`cust`,`cache`,`multiimg`,... `modemst`,`fsg`,`fsc`,`persist`,`countrycode`,`multiimg`,`dsp`,`bluetooth`,`multiimg`,`imagefv`,`logo`,`splash`,`aop`,`qupfw`,`imagefv`,`multiimg`,`cust`,`cache`,`misc`,`metadata`,`secdata`,`uefivarstore`,`keymaster`,`frp`,`multiimg`,`multiimgoem`,`countrycode`,`modem`,`dsp`,`multiimg`,`imagefv`,`multiimg`,`multiimgoem`,`crclist`,`sparsecrclist`.
7 `boot sde49`. 8 `recovery`. 9 `userdata` (if needed; not in read-only; no format now).
10 **ESP**: `C12A7328`,FAT32,`EFI/boot/BOOTAA64.EFI`,`EFI/systemd`,`loader`,`ubuntu.conf`,`vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`,`options root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`/dev/console`,`boot sde49`,not protected.
11 **UTROOT**: `userdata`→ext4 `LABEL=UTROOT`,unique,`/sbin/init`,firmware `qcom/sm7150/sweet`,`rootfstype=ext4`,`rootwait`,`switch_root`,`mount`; `mount ro→remount rw`; no `mkfs`-to-hide.
12 readback+post-validation+boot stock. `SYSTEMD` not claimed.

## Post-restore validation
`sweet`,`AVB0`,`orange`,`unlocked`,`flash.locked=0`,`veritymode`,`product`,`getvar`; `/proc/partitions`,`by-name`,`/sys`,`parted print`,`lsblk`,`blkid`,`findmnt`,`mountinfo`,4K,`first/last`,`num/es`,`C12A7328`,CRC; `sha256`,readback `cmp`,`crclist`,`sparsecrclist`,`e2fsck -n`,`blkid`,`tune2fs` read-only; **protected unchanged vs baseline; only intended changed; `AVB0`; `ANDROID!`; `dtbo`; `vbmeta`; `abl/xbl`; `super`; `metadata`; `modem`; `userdata`; `boot sde49`; `recovery`; `cache`; boot stock.**

## STOP conditions (do not continue if recovery/integrity unproven)
No permission; `docs/00`; no backup; `sha256`/CRC/readback mismatch; `product`; not unlocked; no space; `EFI PART`/`CRC32`/`my/alt`/`C12A7328`/`first/last`/`num/es`/GUID error; protected impact; `AVB0`/`vbmeta`/`abl`/`xbl`/`dtbo`/`metadata`; readback; boot; `e2fsck`; `LABEL=UTROOT`; `/sbin/init`; `root=`; `console`; unknown; `fastboot`/OFOX unavailable on both; **any `mkfs`-to-hide**. **No Native LP; no HALIUM.**

## Minimum before implementing ESP + UTROOT (`docs/BACKUP-STRATEGY.md` §Final)
**NO-GO now**; explicit permission+`docs/00`; OFOX+`fastboot`+sweet+unlocked; stock ROM; backup; `docs/BACKUP-STRATEGY.md`; tested restore; protected; `C12A7328`; `boot sde49`; ESP; `LABEL=UTROOT`+`/sbin/init`.

No backup created; no restore; no write; no commit/push.
