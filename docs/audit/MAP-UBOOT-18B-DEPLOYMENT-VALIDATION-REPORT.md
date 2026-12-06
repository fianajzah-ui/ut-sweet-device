# MAP-UBOOT-18B — ORANGEFOX INSTALLER COMPATIBILITY & DEPLOYMENT VALIDATION

Read-only continuation of MAP-UBOOT-18A. No INSTALL; no GPT/partition write; no `mkfs`; no userdata format; no `fastboot flash/erase/boot`; no reboot; no device change; no repo source change; no commit/push; no pin/payload change. **No re-checking already-PASS items.** PASS/FAIL/UNPROVEN.

**ZIP baseline**: `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`, size **1,743,450,917**, sha256 **`ae7309d64c8e1e2309e0495fad22eae0ca8c26c8250d0865a7077cc0c89508db`** (MAP-UBOOT-18A `unzip -t` clean + `PASS=17 FAIL=0 UNPROVEN=8` CHECK ONLY; not re-testing full). Preserve pins/artifacts.

## New concrete read-only evidence (closes some UNPROVEN)

### 1 update-binary + OrangeFox `fox_sweet`
- `readelf -h` `META-INF/com/google/android/update-binary`: **ELF32 LSB ARM EABI5 EXEC, statically linked, stripped**,`entry=0x80C0`,**190552**,extracted from OrangeFox `OF_BackupIMEI.zip`,sha256 `f1f69355113bae12d048113e3763304bbf7ab4331ef614fd08dfabe1142641da`.
- OrangeFox `fox_sweet` **fox_12.1 ARM64 recovery** (`MAP-UBOOT-12`); **not claiming `CONFIG_COMPAT=y` in recovery; can't prove arm32 exec here; no booted OFOX test in this task.** update-binary `updater-script` Edify `ui_print`,`package_extract_file`,`set_perm`,`run_program` `check-only`. **`updater-script` uses no `package_extract_dir payload`; see streaming note.**
- OrangeFox ramdisk **`system/bin/unzip`,`system/bin/sha256sum`,`sbin/sh`** present. `sbin/parted`,`sgdisk`,`gdisk`,`fdisk` not found; `mke2fs`,`mkfs.fat`,`e2fsck`,`tune2fs`,`resize2fs` present `system/bin`.
- **OrangeFox `unzip -t ZIP`: no errors**; **`unzip -p ZIP payload/X` streaming works** tested `payload/sm7150-xiaomi-sweet.dtb`→`sha256sum==6f7a67ec…2cb` **without temp.** Full 6GiB UTROOT OFOX streaming not re-run (host `unzip -p` full proved `7ae7fa5e…c0`, MAP-UBOOT-18A).

### 2 streaming no big temp
- `unzip -p` host + **OFOX unzip `-p`** + `sha256sum`/`cmp`, `unzip -t`. No full payload extraction; only small `installer.sh`,`payload-manifest`,`update-binary`,`updater-script`,test DTB to `/tmp`. **CHECK ONLY no writes.**
- **Caveat real OrangeFox structure:** `updater-script` only `package_extract_file(installer.sh)`; `PKG_DIR=/tmp` default; `/tmp/payload` not auto-populated; **runtime full payload streaming/check via `unzip -p` not wired into `updater-script`, not executed → UNPROVEN.** No big temp in our CHECK ONLY tests. No `package_extract_dir`.
- INSTALL streaming to target not proven. `docs/00`.

### 3 GPT ESP creation (not executed; no write)
- `U-Boot @f8c04469 @tauchgang`: `CONFIG_PARTITIONS`,`CMD_PART`,**`CONFIG_EFI_PARTITION=y`**,`CONFIG_FS_FAT`,`FAT32`,`CMD_FAT`,`CMD_FS_GENERIC`,`EFI`,`EFI_LOADER`,`EFI_BOOTMGR`,`CMD_BOOTEFI`,`CMD_BOOTEFI_BINARY`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFI*`,`UFS`,`QCOM_UFS`,`PHY_QCOM_QMP_UFS`,`SCSI`,`BLK`,**`CONFIG_EFI_PARTITION_ENTRIES_NUMBERS=128`,`GPT_ENTRY_SIZE=128`**,`PARTITION_SYSTEM_GUID`,**`CMD_GPT not set`**,`EFI_ESP not set`. `include/part_efi.h`.
- **`PARTITION_SYSTEM_GUID=C12A7328-F81F-11D2-BA4B-00A0C93EC93B`.**
- `sde` LBS4K; `EFI PART`; `num64 es128`; my1 alt262143 first6 last262138; `sde` **gap `[243712,262138]`4K len18427≈72MiB**,`modem last=243711`,backup entries `262139`,backup hdr `262143`,4K-align,not overlap; **ESP 64MiB=16384 4K** fits arithmetic + leftover; **`sda` no space.** `esp.img` no-GPT→target partition.
- `sde49 boot` not shifted; `modem`,`abl`,`vbmeta`,`dtbo`,`recovery`,`super`,`metadata`,`cache`,`userdata`,`cust`,protected not affected.
- **CRC32** `hdr`(zero crc)+entries==stored,`num*es`,primary+backup; snapshot; my/alt. **MAP-UBOOT-09 baseline measured; not repeating; not new snapshot.**
- **`CMD_GPT` not set** reading ok; **no GPT-edit command verified in OFOX ramdisk; no `parted/sgdisk/gdisk/fdisk`; no `fastboot flash gpt`; no `C12A7328` created.**
- **Recovery**: backup GPT primary+backup+`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`CRC`,`C12A7328`,readback; restore order `docs/RECOVERY.md`; `docs/00`; `mke2fs`+`mkfs.fat` OFOX present not run; **no `mknod`.**

### 4 `boot sde49` target + deployment
- `boot→/dev/block/sde49`,`sys class` size512=**262144**→**128MiB**,4K `[79872,112639]`,`start(512)=638976`,`start(4K)=79872`,`ANDROID!`,header v2 currently stock; `init_boot`/`vendor_boot` absent. `boot sde49` measured `docs/00`.
- **Deploy later (not now)**: `fastboot flash boot U1` (partition name `boot`, not `sde49`; `sde49` device path). U1 Android v0,`ANDROID!`,page4096,kaddr0x8000,ksize619062,padded626688,`kernel=gzip(u-boot-nodtb.bin)+sweet-DTB`,empty cmdline,os_version0,`ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR`,sha `e6c05bbd…`. `fastboot boot U1` temporary first.
- `boot sde49` `page=4096`; U1 size626688 <128MiB; no `init_boot`; no `vendor_boot`. **Not protected-until-permission; `docs/00`; not writing.**

### 5 UTROOT `userdata sda34` + space
- Actual `userdata sda34` ~104GiB **f2fs** Android; `super sda25` not UTROOT; **not created now.**
- UTROOT payload `ut-sweet-sweet-utroot.ext4`,**6442450944 B =6144 MiB=6GiB**,ext4 block4K,`total_blocks=1572864`,`free_blocks=652227`,`used≈920637`,**free≈2547 MiB inside image**,`LABEL="UTROOT"`,`TYPE=ext4`,`UUID=99ed7248-c80e-4949-8488-704d7d658096`,sha256 `7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0`,`e2fsck -n clean`,no full userdata backup mandatory but `docs/00` userdata protected.
- **Target partition `userdata` currently not this image.** Deploying image later would **replace userdata/f2fs** with UTROOT (no format now; no backup created; explicit permission; `docs/00`; recovery). **Space on raw partition**: `userdata` ~104GiB ≫6GiB image; **not re-checking live free `df`; no write; no resize.**
- **After install**: UTROOT FS remains **6GiB total / ~2.5GiB free** unless `resize2fs`/`e2fsck` later grows it; raw partition leftover not usable until expand; `resize2fs` OFOX present not run; `LABEL=UTROOT` uniqueness; `/sbin/init`+firmware inside 6GiB image **not re-read via `debugfs`(absent); baseline UTROOT PASS not repeated; `/sbin/init` inside payload UNPROVEN here**; `systemd` runtime UNPROVEN. `no mknod`.

### 6 AVB + ABL Android Boot Image v0 acceptance
- `AVB0`,`vbmeta sde10`,`vbmeta_system`,`vbmeta_vendor`,`dtbo`,`metadata`,`ro.boot.verifiedbootstate=orange`,`vbmeta_device_state=unlocked`,`flash.locked=0`,`veritymode=enforcing`,`ro.bootloader=unknown`.
- **Unlocked not `flash_all_lock.sh`; no relock; no `fastboot flashing lock`; no vbmeta re-sign; no protected change.** `flash_all_lock.sh` not used.
- `CONFIG_ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR`,`ANDR_BOOT_MAGIC ANDROID!`,`GPT_ENTRY_SIZE`,etc **U-Boot can read Android Boot Image v0; not proof Xiaomi ABL accepts U1.** U1 v0 + `ANDROID!` + kaddr + page + `kernel=gzip+DTB`,empty cmdline; `os_version=0`; `name` empty; reference match not identical SHA.
- **AVB policy for U1+ESP+UTROOT; ABL→U1 runtime; `fastboot boot` runtime; partition target; `orange`+unlocked effect; AVB0 restore; no `Native LP`; no `HALIUM`.**

### 7 kernel EFI → initramfs → UTROOT → systemd
Preserve. `ESP`→`systemd-boot v255`→`linux /vmlinuz.efi`,`initrd /initramfs.cpio.gz`,`devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb`,`options root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`/dev/console`. Kernel **v7.2 EFI-stub ARM64** `CONFIG_ARM64`,`CONFIG_ARCH_QCOM`,`CONFIG_EFI_STUB`,KVER7.1.0-sm7150+,sweet DTB,`CONFIG_OF`,UFS/PHY/PMIC/clock/pinctrl/SPMI/RPMh/interconnect=y no `=m`,`CONFIG_DEVTMPFS`,`PROC`,`SYSFS`,`EXT4_FS`,`SCSI_UFS_QCOM`,`PHY_QCOM_QMP_UFS`,`CLK_QCOM_SM7150`,`PINCTRL_SM7150`,`FW_LOADER`. Native initramfs `LABEL_WANTED=UTROOT`,`FSTYPE=ext4`,`MAX_RETRY=30`,devtmpfs→blkid→`LABEL=UTROOT`→ro ext4→`mounted_at`+`mount_source_matches`→`/sbin/init`→`remount,rw`→`switch_root -c /dev/console /newroot /sbin/init`,no modules/early-fw/mknod. UTROOT `/sbin/init`→systemd baseline; `qcom/sm7150/sweet`; `root=LABEL=UTROOT rootfstype=ext4 rootwait`. **`switch_root` PASS-static; runtime `SYSTEMD=UNPROVEN`.** no `mknod`. `docs`.

## Matrix (PASS / FAIL / UNPROVEN; baseline PASS not repeated)

| ID | area | evidence | status |
|---|---|---|---|
| OFOX-01 | `fox_sweet` OrangeFox sweet | `prop.default`,`fox.cfg`,`twres`,`recovery`,installed user | PASS-static; runtime booted not re-tested |
| OFOX-02 | `update-binary` | ELF32 ARM static 190552 sha; `updater-script` Edify; OFOX source binary | PASS-format; **arm32-exec-on-OFOX-arm64 UNPROVEN; flash runtime UNPROVEN** |
| OFOX-03 | `updater-script` check-only | `package_extract_file`,`set_perm`,`run_program check-only`,no `package_extract_dir` | PASS-read; **full runtime payload check UNPROVEN** |
| OFOX-04 | tools | OFOX `unzip`,`sha256sum`,`mke2fs`,`mkfs.fat`,`e2fsck`,`tune2fs`,`resize2fs`,`sh`; no `parted/sgdisk/gdisk/fdisk` | PASS-static; GPT-edit UNPROVEN |
| STREAM-01 | `unzip -t` | host+OFOX no errors | PASS |
| STREAM-02 | `unzip -p` streaming | host full UTROOT sha; OFOX small DTB sha; no big temp | PASS-tool; **OFOX full payload + installer wiring UNPROVEN** |
| GPT-01 | `EFI PART`,LBS4K,`num64 es128`,`first/last`,`my/alt`,GUID | `sde`,`sda`,`MAP-UBOOT-09`,`docs/00` | PASS-static |
| GPT-02 | CRC32 | hdr+entries==stored,primary+backup,recompute method | PASS-static; **no new snapshot** |
| GPT-03 | ESP `C12A7328` | `PARTITION_SYSTEM_GUID`,`EFI_PARTITION`,`ENTRIES128`,`GPT_ENTRY_SIZE128` | PASS-source; **not created** |
| GPT-04 | candidate `sde [243712,262138]`,18427≈72MiB,64MiB ESP | `modem`,`boot sde49`,backup,4K align,zero scan,not protected | PASS-static; **no write; no restore test; no `CMD_GPT`; no `parted`** |
| BOOT-01 | `boot sde49` | 128MiB,`ANDROID!`,v2,4K `[79872,112639]`,`docs/00`,separate ESP | PASS-measured; **not replaced; stock restore unverified runtime** |
| BOOT-02 | `fastboot flash boot` | partition `boot`,U1 target,not `sde49` name,`ANDROID_BOOT_IMAGE`,`AVB` | PASS-plan; **not executed; `fastboot boot` UNPROVEN** |
| UTROOT-01 | ext4 `LABEL=UTROOT`,6GiB | `blkid`,`e2fsck -n`,block4K,6144MiB,used/free,UUID,sha,`docs` | PASS-static payload; **target not applied** |
| UTROOT-02 | `userdata sda34` | currently f2fs ~104GiB; `super` no; not created | PASS-measured; **write + `docs/00` + recovery UNPROVEN; no format** |
| UTROOT-03 | space after install | 6GiB image + raw partition; internal free ~2547MiB; `resize2fs` present not run | PASS-arithmetic; **no `df`,no `resize2fs`,no write; no claim full partition capacity** |
| UTROOT-04 | `/sbin/init`→systemd | baseline UTROOT; `qcom/sm7150/sweet`; `switch_root`; no `mknod` | PASS-static baseline; **inside-payload + `SYSTEMD` runtime UNPROVEN** |
| AVB-01 | AVB0/unlocked/orange/verity | props `AVB0`,`orange`,`unlocked`,`flash.locked=0`,`veritymode`,`docs/00`,no relock | PASS-measured; **policy U1+ESP+UTROOT UNPROVEN** |
| ABL-01 | U1 v0 ABL | `ANDROID!`,v0,page4096,kaddr,ksize,padded,gzip+DTB,`ANDROID_BOOT_IMAGE*`,`fastboot boot/flash`,pin | PASS-static; **ABL runtime UNPROVEN; no `CMD_ABOOTIMG`** |
| CHAIN-01 | ESP→systemd-boot→kernel→initramfs→UTROOT→systemd | `ubuntu.conf`,`EFI`,`vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`,`root=`,`console=null`,`/dev/console`,`switch_root`,`/sbin/init`,`mount` | PASS-static; **runtime UNPROVEN; SYSTEMD UNPROVEN** |

## Remaining blockers + concrete actions (not executed)

1. **OFOX runtime flash compatibility**: booted `fox_sweet` on sweet; run `unzip -t`,`unzip -p`,`sha256sum`,`e2fsck`,`mknod`-no,`update-binary` check-only; no write. Prove arm32-exec + `update-binary`+`updater-script`+streaming.
2. **Wire streaming**: update-binary pass `UT18A_ZIP=$2`,`PKG_DIR`,`unzip -p`→`sha256sum`,`cmp`,`wc`,target; avoid `package_extract_dir` big copy; CHECK ONLY first.
3. **GPT**: read-only snapshot all LUNs + `CRC`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`parted print`; verify `C12A7328`,64MiB FAT32,`sde` gap,4K,not protected,`boot sde49`,backup; restore test in recovery. No `CMD_GPT`; user-approved + `docs/00`.
4. **Backup/recovery**: full checksummed backup + `docs/RECOVERY`,`docs/BACKUP`,MIUI14 sweet,`flash_all.bat`,`AVB0`,`orange/unlocked`,no `flash_all_lock`,GPT restore,tested `boot/recovery/dtbo/vbmeta/abl/xbl/...`,STOP.
5. **Target `boot sde49`**: backup; `fastboot boot` temp; `fastboot flash boot` later; prove ABL+AVB+stock restore.
6. **UTROOT `userdata sda34`**: backup; no format now; `docs/00`; verify `userdata`,6GiB→`LABEL=UTROOT`,unique ext4,`/sbin/init`,`qcom/sm7150/sweet`,`root=`,`e2fsck`,`df`,optional `resize2fs`,no `super`.
7. **Runtime chain**: U-Boot logs,`scsi`,`C12A7328`,`fatls`,`bootefi`,`cmdline`,`console`,`blkid`,`mountinfo`,`UT-INITRAMFS`,`switch_root`,`systemd`,`dmesg`,AVB.
**No `mknod`,`mkfs`,no `Native LP`,no `HALIUM`.**

## Final: READY / NOT READY
**NOT READY.** `PASS-static` artifacts + real read-only OFOX/unzip + GPT measured + `boot sde49` + UTROOT ext4 + kernel/initramfs chain, but **remaining runtime blockers** (OFOX update-binary flash, full streaming wiring, `C12A7328`,GPT restore,backup,ABL/AVB,`boot sde49`,`userdata`/UTROOT apply,`/sbin/init`,`switch_root`,`SYSTEMD`). No install; no write; no commit/push. `docs/00`. **Stopped.**
