# MAP-UBOOT-19 — BLOCKER CLOSURE & OFFLINE VALIDATION

Continuation of MAP-UBOOT-18B. Not repeating PASS. Device read-only. **No INSTALL; no GPT/partition write; no userdata format; no flashing; no reboot; no pin/payload change; no commit/push.** `docs/00`. **FS/GPT tests offline on `/tmp` copies only.** PASS/FAIL/UNPROVEN.

## Offline tests executed (evidence)
- **FS resize on `/tmp/utroot-copy-test.ext4` copy** of `ut-sweet-sweet-utroot.ext4`: `cp`→`truncate -s 8G`→`e2fsck -fy`(copy only)→**`resize2fs`** → `e2fsck -n clean`,**block_size=4096,total_blocks=2097152(8192MiB),free=1167446(~4.45GiB),`LABEL=UTROOT`,`UUID=99ed7248…`,inodes→524288**. Copy removed. **Original unchanged sha256 `7ae7fa5e…c0`.** (On target later, `resize2fs` would grow FS; NOT run; not device.) `e2fsck -n` original clean. `docs/00`.
- **GPT offline read-only CRC** (baseline `MAP-UBOOT-09`, not rewriting): `EFI PART`,LBS4K,`num64/es128`,`my/alt`,`first/last`,**CRC32 hdr+entries==stored primary+backup `sde`**. Copied `sde_gpt4k.bin`,`sde_entries.bin`,`sde_backup.bin`.
- **No `sgdisk/gdisk/parted/fdisk` in device/OFOX; `CMD_GPT`not set U-Boot; no GPT-creation executed.** `mkfs.vfat/mformat/mkfs.fat/mke2fs` present offline but not for GPT.

## 1 updater-script → update-binary → installer.sh wiring

**Current wiring** `UT...zip/META-INF/com/google/android/updater-script`→real OFOX `update-binary`→`META-INF/com/google/android/updater-script`(Edify)→`package_extract_file(installer.sh,/tmp/ut18a-installer.sh)`→`set_perm(0,0,0755)`→`run_program(...,"check-only")`. `update-binary` reads `META-INF/...updater-script`, standard `update-binary OUTFD ZIP ...`,`package_extract_dir/file`, strings evidence.
**Problem**: `PKG_DIR=/tmp`, payload **not extracted**,`UT18A_ZIP` not set,`installer.sh` can't find `/tmp/payload`, real payload streaming not wired. `update-binary` arm32-static-on-OFOX-arm64 unproven.

**Concrete solution (not applied to PASS ZIP; no rebuild)**: prefer **custom OrangeFox shell `update-binary`**:
```
#!/sbin/sh
OUTFD=$1; ZIP=$2; shift 2 || true
export UT18A_ZIP="$ZIP"
unzip -p "$ZIP" installer.sh > /tmp/ut18a-installer.sh
chmod 0755 /tmp/ut18a-installer.sh
exec /tmp/ut18a-installer.sh check-only "$@"
```
**Edify alternative** `updater-script` above + `PKG_DIR=/tmp/ut18a` + `package_extract_dir("payload","/tmp/ut18a/payload")` (**big temp, conflicts no-big-temp; avoid**).
`installer.sh` reads `PKG_DIR` **or streams `unzip -p "$UT18A_ZIP" payload/X`**; `unzip -p ... | sha256sum`; no `package_extract_dir`. CHECK_ONLY default. **PASS-static structure; runtime OrangeFox NOT READY.**

## 2 GPT ESP creation solution OrangeFox

Can't prove `parted/sgdisk/gdisk` in OFOX ramdisk; U-Boot `CONFIG_CMD_GPT`not set (read ok). **Concrete**:
- Prefer **external `sgdisk`/`gdisk` static ARM64 binary inside OrangeFox recovery** (not present; not downloaded/built; test offline `sgdisk -p`,`--verify`,`-n`,`-t`,`-c`,`-Z`on copy NOT now); **or** custom **ARM64 static `gpt-esp-create`** helper; **or** custom U-Boot later `CONFIG_CMD_GPT=y` (`U/cmd/gpt.c`,not current pin build;no change;no rebuild) `gpt write`; **or** `mkfs.fat` only formats existing partition not GPT.
- `sde` candidate `[243712,262138]`4K len18427≈72MiB,not protected; ESP64MiB+4K; no `sda`.
- Create later w/ explicit `docs/00`+backup+recovery: GPT snapshot primary+backup+`gpt_*`,`rawprogram`,`patch`,`CRC`,`num/es`,`first/last`,`my/alt`,readback; **type `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`,name,uniqueGUID,attrs0,not shift protected,backup entries+headers preserved,not overwrite `boot sde49`,`modem`,`abl`,`vbmeta`,`dtbo`,`recovery`,`super`,`metadata`,`userdata`,`cache`,`cust`,`modem`,protected; then `mkfs.fat -F32`,`mformat -F`,`EFI/...`,`mdir`,`fatls`,`ls`,readback.**
- **CRC32 recompute + restore test on image copy before device; NOT executed.** **`C12A7328` not created.**

## 3 U-Boot `boot sde49` deployment + ABL acceptance

`boot sde49`,128MiB,`ANDROID!`,v2 stock,4K `[79872,112639]`,`docs/00`. `boot sde49` not `sde49` fastboot name; `fastboot flash boot U1`. U1 pinned `f8c04469…@tauchgang`,`ANDROID!`v0,page4096,kaddr0x8000,ksize619062,padded626688,`kernel=gzip+sweetDTB`,empty cmdline,`os_version=0`,sha `e6c05bbd…`,`ANDROID_BOOT_IMAGE*`,no `=m`.
**Deployment** (not now): backup `boot sde49`+GPT+vbmeta+AVB; `fastboot boot U1` **temporary** then `fastboot flash boot U1`; readback; restore stock `images/boot.img`/backup; `init_boot`/`vendor_boot` absent; `docs`.
**ABL acceptance evidence still required**: actual `fastboot boot` on sweet; ABL logs; `product:sweet`,unlocked,`orange`,`AVB0`,`veritymode`; `ANDROID!`v0 target `boot sde49`; page/kaddr/ksize;`kernel=gzip+DTB`; `ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR` effect; appended-DTB policy; no `CMD_ABOOTIMG`; no `BOOTMETH_ANDROID`; stock restore; `docs`. **ABL source proprietary; no claim; NOT executed.**

## 4 AVB strategy (unlocked; vbmeta not changed)

`AVB0`,`vbmeta sde10`,`vbmeta_system`,`vbmeta_vendor`,`dtbo`,`metadata`,**`ro.boot.verifiedbootstate=orange`,`vbmeta_device_state=unlocked`,`flash.locked=0`,`veritymode=enforcing`,`ro.bootloader=unknown`.** Bootloader unlocked `docs/00`.
**Don't modify vbmeta; no re-sign; no `fastboot flashing lock`; no `flash_all_lock.sh`; no `vbmeta` change; no `dm-verity` disable; no `mknod`.**
- With **unlocked**, U-Boot U1 test/flash later possible after `docs/00`+backup; **`orange`+unlocked ≠ AVB policy success for U1+ESP+UTROOT.**
- Keep `vbmeta*`,`dtbo`,`metadata`,`abl/xbl`,`super` stock backup; `docs/RECOVERY`.
- If `veritymode=enforcing`, ensure no protected modification that breaks verification; UTROOT `userdata` not under Android vbmeta system rootfs; **UTROOT not `super`.**
- **AVB policy UNPROVEN runtime; no `vbmeta` change.** `docs/00`.

## 5 UTROOT write + ext4 grow (offline tested on copy)

**Not applied to device.** `userdata sda34` currently f2fs ~104GiB,no `LABEL=UTROOT`,no UTROOT; `userdata` protected `docs/00`.
- payload `ut-sweet-sweet-utroot.ext4`,**6442450944=6GiB**,`ext4`,4K,`LABEL=UTROOT`,`TYPE=ext4`,`UUID=99ed7248…`,`e2fsck clean`,**sha `7ae7fa5e…c0`**,`total=1572864`,`used=920637`,`free=652227`→6144MiB/~2547MiB free.
- **Procedure later (NOT now)**: `docs/00`+explicit permission+backup+recovery; verify target `userdata sda34`,size,type,no protected; `fastboot flash userdata ...`? **`fastboot flash userdata UTROOT` is a write not used; `dd of=` not; `mkfs` not; no `format`**; better OrangeFox streaming `unzip -p ... payload/utroot.ext4 | dd ...` later target not executed; no big temp.
- **`resize2fs`**: offline copy `truncate 8G; e2fsck -f; resize2fs` **PASS tested**; target later `e2fsck -f`,`resize2fs`,`e2fsck -n`,`tune2fs`,`df`,`blkid`; `LABEL=UTROOT`,`TYPE=ext4`,unique,`/sbin/init`,firmware; no claim on-device. **Raw partition ~104GiB; FS stays 6GiB unless grown; not `mkfs`; `super`not.** `no full userdata backup mandatory but `docs/00` no write.**

## 6 UTROOT `/sbin/init`, systemd, dependencies (`debugfs`, read-only; no mount)

- `debugfs` `/data/.../usr/bin/debugfs`. **`stat /sbin/init`**: `/sbin`→symlink `usr/sbin`,**`/sbin/init` symlink→`../lib/systemd/systemd`,`mode 0777`.** **`/lib/systemd/systemd` regular mode0755 size133456`.**
- Extracted read-only `/tmp/systemd-from-utroot`,`readelf`: **ELF64 AArch64 systemd**,`NEEDED libsystemd-core-255.so`,`libsystemd-shared-255.so`,`libc.so.6`,`ld-linux-aarch64.so.1`,**RUNPATH `/usr/lib/aarch64-linux-gnu/systemd`.** libs `/usr/lib/aarch64-linux-gnu/systemd/{libsystemd-core-255.so,libsystemd-shared-255.so}` in image; `libc.so.6`,`ld-linux-aarch64.so.1`; **systemd 255.**
- `/lib/firmware/qcom/sm7150/sweet/a615_zap.mbn` + `/lib/firmware/qcom/a615_zap.mbn` regular inside payload. baseline `qcom/sm7150/sweet`.
- `mount ro→remount rw`,`switch_root`,`/sbin/init`. **systemd runtime NOT claimed; no `mknod`.**

## 7 `docs/00` + recovery docs

`docs/00-KEBIJAKAN-TIDAK-FLASH.md` **no write until explicit permission;** `docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`MAP-UBOOT-11→15`,`MAP-UBOOT-16`. Protected `boot,init_boot,vendor_boot,dtbo,vbmeta,super,system,vendor,product,odm,system_ext,metadata,userdata,cache,...`,`abl`,`xbl`,`tz`,`hyp`,`devcfg`,`storsec`,`multiimg`,`imagefv`,`uefisecapp`,`modem`,`dsp`,`multiimgoem`,`cust`,`frp`,`misc`,`persist`,`secdata`,`uefivarstore`,`keymaster`,`recovery`,`sda/sde...`,`dm-*`,`super`. **no `fastboot flash/erase`,`edl`,`lpd`,`dd of=`,`mke2fs /dev`,`mkfs`,`flash_all_lock.sh`,`fastboot flashing lock`.**
Recovery `docs/RECOVERY`: STOP→read-only→OrangeFox `fox_sweet`→Linux `fastboot` MIUI14 sweet `V14.0.2.0.TKFIDXM` `flash_all.bat`(not `.sh`,not `lock`,not auto-safe)→GPT+CRC+`gpt_*`,`rawprogram`,`patch`,not protected→trust→`dtbo`/`vbmeta`→`super`/firmware→`boot sde49`→`recovery`→`userdata`→ESP→UTROOT→readback→boot stock. `docs/00`.

## Per-blocker concrete solution

1 **update-binary/updater-script** (18B-OFOX-02/03): custom shell `update-binary`+streaming `unzip -p "$UT18A_ZIP"` + `PKG_DIR`; no `package_extract_dir`; real OFOX test. **Not applied; NOT READY.**
2 **full streaming wiring** (STREAM-02): `UT18A_ZIP=$ZIP`,`unzip -p`→`sha256sum`/`cmp`/`wc`,no big temp; no payload extract; `update-binary` pass `$ZIP`. **PASS tool; runtime UNPROVEN.**
3 **GPT ESP** (GPT-03/04): external static ARM64 `sgdisk`,or custom `gpt-esp-create`,or `CMD_GPT=y` custom U-Boot; `C12A7328`,4K,64MiB,`sde` gap,CRC+backup,restore offline copy; no current tool; **NOT executed.**
4 **backup/recovery** (MAP-UBOOT-11→15): full snapshot+`sha256`+`crc32`,`gpt_*`,MIUI14,`docs/00`,restore tested; no backup made.
5 **boot sde49** (BOOT-01/02): backup,`fastboot boot`,`fastboot flash boot`,ABL logs,readback,stock restore.
6 **AVB** (AVB-01): unlocked `orange`,`AVB0`,no vbmeta change,no relock,no `flash_all_lock`,policy tested.
7 **ABL v0** (ABL-01): real `fastboot boot U1`,ABL logs,`ANDROID_BOOT_IMAGE`,no `CMD_ABOOTIMG`,appended-DTB policy,stock restore.
8 **UTROOT** (UTROOT-01..04): apply image later+`resize2fs` offline-tested,`e2fsck`,`blkid`,`LABEL=UTROOT`,unique,`/sbin/init`,systemd255,libs,firmware; not applied.
9 **runtime chain** (CHAIN-01): on-device `U-Boot→ESP→systemd-boot→vmlinuz.efi→initramfs→LABEL=UTROOT→switch_root→systemd`,`root=`,`console=null`,`/dev/console`,`dmesg`,`mountinfo`,`blkid`,`UT-INITRAMFS`,no `mknod`.

## Matrix

PASS-static: pinned ZIP baseline; `update-binary` format; `updater-script` Edify; `unzip`/`sha256sum`; `fox_sweet`; GPT `C12A7328`,CRC,geometry,`boot sde49`,`userdata`,protected; U1 v0; `ANDROID_BOOT_IMAGE*`; UTROOT ext4 `LABEL=UTROOT`,sha,clean; **`/sbin/init`→systemd255,libs,firmware**; `resize2fs`; docs/00+recovery.
**Offline executed**: `e2fsck -n`,`e2fsck -fy` copy,**`resize2fs` copy 6→8GiB PASS**,original sha intact,`debugfs`,`readelf`,`unzip -t`,`unzip -p`,GPT CRC read.
**FAIL**: no `sgdisk/gdisk/parted/fdisk`,`CMD_GPT`,`package_extract_dir`,`PKG_DIR`,UT18A_ZIP wiring; no GPT edit; no INSTALL; no apply UTROOT.
**UNPROVEN**: OFOX flash,arm32-exec,Edify runtime,streaming runtime,`C12A7328`,GPT restore,backup,ABL/AVB,`fastboot boot/flash`,`boot sde49`,`userdata`,on-device resize,`root=`,`/dev/console`,`switch_root`,**runtime `SYSTEMD`**,stock restore.

## READY / NOT READY
**NOT READY.** Offline closures improved, but **OrangeFox update-binary/streaming flash, `C12A7328`,GPT restore,backup,ABL/AVB,`boot sde49`,`userdata`,runtime chain remain.** Concrete actions above. No install, no write, no commit/push, no pin/payload change. `docs/00`. **Stopped.**
