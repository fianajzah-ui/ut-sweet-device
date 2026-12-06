# MAP-UBOOT-20 — AUTOMATED INSTALLER IMPLEMENTATION, OFFLINE TESTING & MICROSD DEPLOYMENT

**NOT READY.** No INSTALL; no GPT/partition write; no userdata format; no `fastboot flash/erase/boot`; no reboot; no pin/payload change; no commit/push; no pre-existing change reverted. Device read-only; **offline FS test only on `/tmp` copy** (MAP-UBOOT-19). `docs/00`. PASS/FAIL/UNPROVEN.

## A Implementation (what is proven; concrete solution; limits)

### update-binary protocol + wiring
- **OrangeFox `fox_sweet`** (`fox_12.1`,arm64 recovery); local **real `update-binary` ELF32 ARM static 190552** from OF_BackupIMEI; reads `META-INF/com/google/android/updater-script`; standard **`update-binary OUTFD ZIP ...`** (`$1=OUTFD`,`$2=ZIP`); Edify `ui_print`,`package_extract_file`,`package_extract_dir`,`set_perm`,`run_program`. **Runtime `update-binary` exec + arg evidence NOT fully proven on booted OFOX; no device test.**
- **Current buggy wiring** (`MAP-UBOOT-18A/19`,not re-tested deeply): `updater-script`→OFOX `update-binary`→`package_extract_file(installer.sh,/tmp/...)`→`run_program check-only`; `PKG_DIR=/tmp`; payload not extracted; `UT18A_ZIP` unset; no `OUTFD/ZIP` verified.
- **Concrete fix (specified; NOT applied to validated ZIP)**: **custom OrangeFox shell `update-binary`**:
```
#!/sbin/sh
OUTFD=${1:-1}
ZIP=${2:-}
[ -n "$ZIP" ] || { echo "FATAL no ZIP arg2"; exit 1; }
[ -f "$ZIP" ] || { echo "FATAL ZIP not found"; exit 1; }
[ "$OUTFD" != "$ZIP" ] || exit 1            # don't swap OUTFD/ZIP
case "$OUTFD" in ''|*[!0-9]*) exit 1;; esac
export UT18A_ZIP="$ZIP" UT18A_OUTFD="$OUTFD"
unzip -p "$ZIP" installer.sh > /tmp/ut18a-installer.sh || exit 1
chmod 0755 /tmp/ut18a-installer.sh
exec /sbin/sh /tmp/ut18a-installer.sh check-only
```
`updater-script` minimal `ui_print("...")`; don't `package_extract_dir payload`. **`installer.sh` uses `unzip -p "$UT18A_ZIP" payload/X`,`PKG_DIR`,`wc`,`sha256sum`,`cmp`,`tr`,`cat`,`mkfs.fat/mkfs.ext4/resize2fs`-later only.**
- **`OUTFD` not `ZIP`; `$1` fd `$2` zip.** no big temp; only tiny `installer.sh`. **PASS-static design; runtime UNPROVEN.**

### streaming payload no big internal extraction
`unzip -t`,**`unzip -p ZIP payload/X | sha256sum`**,`| cmp`,`| wc -c`,`| target` (not executed target). No `package_extract_dir`. no `/tmp` 6GiB. OrangeFox `unzip -p` + `sha256sum` present; host + OFOX streaming tested (MAP-UBOOT-18A/19/18B), full payload OrangeFox not re-run. `no mknod`.

### GPT ESP 64MiB
**No static ARM64 `sgdisk/gdisk/parted/fdisk` available; U-Boot `CONFIG_CMD_GPT`not set; no tool integrated.**
**Concrete solution** `gpt-esp-create` (choose one; not implemented inside ZIP; no runtime claim):
- **external static ARM64 `sgdisk`** preferred: `sgdisk -n :start:+64M -t :EF00 -c :ESP -u :R ...` on image copy/explicit target later, then `mkfs.fat -F32`,EFI copy; `sgdisk -p`,`--verify`,`-b`,`-r`; not now.
- or **custom `gpt-esp-create` shell + `dd` + `mkfs.fat` + `crc32`**; or **custom U-Boot later `CONFIG_CMD_GPT=y`** (`U/cmd/gpt.c`,not pinned build;no rebuild).
**Requirements**: `EFI PART`,LBS4K,`num/es`,`num_entries`,`first/last`,`first_usable`,`last_usable`,`my/alt`,diskGUID,`attrs`,`C12A7328-F81F-11D2-BA4B-00A0C93EC93B`,uniqueGUID,name `ESP`,4K-align,**64MiB**,`sde [243712,262138]`,`modem`,`boot sde49`,`sda`no space,not protected,not shift; **GPT backup + `gpt_*` snapshot; primary+backup `crc32`,readback; restore; FAT32 `mformat -F`/`mkfs.fat -F32`,`mdir`,`fatls`,`ls`,EFI `EFI/boot/BOOTAA64.EFI`,`EFI/systemd`,`loader`,`ubuntu.conf`,`vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`.**
**Offline test**: measured CRC on copied `sde` samples + `e2fsck`/`resize2fs`,**NOT `sgdisk` create/read/CRC/backup/restore full GPT PASS** → **FAIL/UNPROVEN**,not claiming.

### FAT32 ESP + EFI integration
`esp.img` FAT32 64MiB no-GPT; `mkfs.fat`/`mformat` offline, no run; `mformat -F`,`mdir`,`mcopy`,`fatload`,`ls`. `EFI/boot/BOOTAA64.EFI`,`EFI/systemd/systemd-bootaa64.efi`,`EFI/systemd/loader/{loader.conf,entries}`,`ubuntu.conf`,`linux`,`initrd`,`devicetree`,`options root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`default ubuntu`,`systemd-boot v255`,kernel `vmlinuz.efi`,native `initramfs.cpio.gz`,`qcom,sm7150-xiaomi-sweet`. **Not applied to device; not runtime PASS.**

### userdata UTROOT ext4 + write + resize2fs
Not applied. `userdata sda34` currently f2fs ~104GiB; not `super`,`metadata`,`modem`,`cache`,`cust`,protected; `docs/00`. Payload `ut-sweet-sweet-utroot.ext4`,**6GiB**,ext4,`LABEL=UTROOT`,unique,`sha 7ae7fa5e…`,`e2fsck`,`debugfs /sbin/init`,systemd255.
**Later only w/ permission+backup+recovery**: verify target `userdata`,size,type,no protected; write image (not executed); `e2fsck -f`,`e2fsck -n`,`tune2fs`,`blkid`,`resize2fs` **to partition capacity**; `LABEL=UTROOT`,`rootfstype=ext4`,`rootwait`,`/sbin/init`,firmware. `no mkfs` on device in this stage; `no userdata format`. **Offline `resize2fs` copy 6→8GiB PASS tested MAP-UBOOT-19; not on-device.** raw partition ≫6GiB; FS stays6GiB unless grown.

### protected + OrangeFox/ABL/fastboot recovery
`docs/00` protected `boot,init_boot,vendor_boot,dtbo,vbmeta*,super,system,vendor,product,odm,system_ext,metadata,userdata,cache,...`,`abl`,`xbl`,`xbl_config`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg*`,`imagefv`,`uefisecapp*`,`modem`,`dsp`,`bluetooth`,`misc`,`frp`,`persist`,`secdata`,`uefivarstore`,`keymaster`,`cust`,`recovery`,`fsc/fsg`,`modemst`,`countrycode`,`secdata`,`multiimg`,`super`,`Native LP`,`HALIUM`. **OrangeFox not broken; recovery `recovery sda30`,`fox_sweet`; Linux `fastboot` fallback; `flash_all.bat`,no `flash_all_lock.sh`,no `fastboot flashing lock`,no `edl`,no `lpd`,no `mknod`.** `docs/RECOVERY`,`docs/BACKUP`,MIUI14 `V14.0.2.0.TKFIDXM`,`AVB0`,`orange`,`unlocked`,no vbmeta change.

### STOP before destructive
`set -u`,`STOP`,`fail`,`docs/00`,no `set +e`,no `mknod`. `sweet`,`M2101K6G`,`product`,unlocked,recovery,backup,`docs/00` explicit,`C12A7328`,GPT+`CRC`,`num/es`,`first/last`,align,not protected,`boot sde49`,`userdata`,ESP capacity,`boot sde49` not shifted,payload size+`sha256`,`ANDROID!`,`orange`/`AVB0`,`root=`,`LABEL=UTROOT`,`TYPE=ext4`,unique,`/sbin/init`,firmware,`deps`,target verify. `STOP` no write; preserve evidence; `docs/RECOVERY`. `INSTALL` requires explicit consent (`docs/00`) **not executed.**

## B Offline testing (executed vs plan)

**Executed read-only offline now:** current ZIP `unzip -t`+streaming+`CHECK ONLY` baseline (not repeating full); **`e2fsck -n`; `e2fsck -fy` copy; `resize2fs` copy**; **`debugfs`+`readelf`;** `cp`; `sha256sum`. **GPT `EFI PART`+`CRC32` read-only**; no `sgdisk`.
**NOT executed**: `INSTALL`,`fastboot boot`,`fastboot flash`,`erase`,`reboot`,`GPT`,`mkfs` on device,`format`,**`sgdisk` create/read/CRC/backup/restore**,`mkfs.fat` GPT+ESP integration on full copy,`update-binary` runtime,`updater-script` runtime,**microSD copy** (gate not met).
**Concrete offline test plan (later; no device)**: image copy `cp`; `sgdisk -n`,`-t EF00`,`C12A7328`,`-b/-r`,`--verify`,CRC recompute; `mkfs.fat -F32`,`mdir`,`mcopy`,`fatls`; `e2fsck -n`,`truncate`,`resize2fs`,`e2fsck`,`blkid`,`debugfs`; `unzip -t`,`unzip -p`→`sha256sum`,`cmp`,`wc`; simulate `update-binary OUTFD ZIP`,`UT18A_ZIP`,no `OUTFD/ZIP` swap,no `package_extract_dir`,`CHECK_ONLY`,STOP; `sha256`.

## Matrix PASS/FAIL/UNPROVEN

PASS-static baseline; new concrete wiring design; **streaming tool + tests**; `docs`; `fox_sweet`; U1; `ANDROID_BOOT_IMAGE*`; `AVB0/orange/unlocked`,no vbmeta; `boot sde49`; `C12A7328`;`sde` gap;`PARTITION_SYSTEM_GUID`; UTROOT;systemd255;libs;firmware;`/sbin/init`.
**Offline**: `e2fsck`,`resize2fs`,`debugfs`,`readelf`,CRC read,`unzip`.
**FAIL**: no `sgdisk/gdisk/parted/fdisk`,`CMD_GPT`,no full GPT create/restore,no `package_extract_dir`,no applied installer,**microSD copy not done**.
**UNPROVEN**: `update-binary` runtime,`OUTFD` live,OrangeFox arm32 exec,streaming real install,`C12A7328`,`mkfs.fat`,`FAT32 ESP`,`CRC32` write/restore,ABL,AVB policy,`fastboot boot/flash`,`boot sde49`,`userdata`,on-device `resize2fs`,`root=`,`/dev/console`,`switch_root`,**SYSTEMD**,stock restore.

## C microSD deployment (gate + actual detection)

**Gate**: only copy after final ZIP + **all offline PASS**; `docs`. **NOT met (GPT/update-binary runtime offline gaps + `C12A7328` etc).**

**microSD actual read-only detection (this device):** `/dev/block/mmcblk0p1`,`/dev/block/vold/public:179,1`, mounted **`/mnt/media_rw/6B5B-75B3`** (not guessed; `/proc/mounts` `su`; earlier `/mnt/exfat` not currently present; app user can't access, `su` can); **exfat** (not vfat; not UTROOT/ESP),**UUID `6B5B-75B3`,`LABEL=""`**,rw,nosuid,nodev,noexec,**`/mnt/media_rw/6B5B-75B3`,total15G,used3.7G,avail11G**. 16GB microSD readable/writable root; **no format; no fs change.**
- **Would copy later**: `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`→`/mnt/media_rw/6B5B-75B3/...`,`*.sha256`,`MAP-UBOOT-*.md`,`map-*`,`docs`,`manifest`,readback `cmp`,`sha256sum`.
- **NOT copied.** `microSD status=UNPROVEN-for-install`; `available+writable root=PASS-static`, **gate=FAIL**; no `mkfs`,no change.
**(If user wants unconditional copy notwithstanding gate, not done; user said after PASS.)** No invented mount.

## Final ZIP
`UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip` remains **existing validated 18A artifact**; **no final rebuilt ZIP claimed**; no pin/payload change; no `mknod`. `docs/00`. **GPT utility/update-binary fixes specified concrete, not applied** because can't prove runtime + no `sgdisk`. **No new checksum output claimed; no microSD checksum.**

## Runtime blocker list (only real-device/OFOX proof)
`fox_sweet` live,update-binary OUTFD/ZIP,arm32,Edify,streaming,`C12A7328`,`sgdisk`,FAT32,CRC restore,backup,`docs/00`,ABL v0,AVB `orange/unlocked`+`AVB0`,`fastboot boot`,`fastboot flash boot sde49`,`boot sde49`,`userdata`/UTROOT,`resize2fs`,`root=LABEL=UTROOT rootfstype=ext4 rootwait`,`/dev/console`,`switch_root`,**`SYSTEMD`**,stock MIUI14 restore.

## Decision
**READY? NOT READY.** Offline e2fsck/resize/debugfs + static designs + microSD detection + docs, but **microSD copy gate + concrete runtime gaps not closed.** No `mknod`,`mkfs`,GPT/flash/reboot/`INSTALL`,no commit/push,no pin/payload change. `docs/00`. **Stopped.**
