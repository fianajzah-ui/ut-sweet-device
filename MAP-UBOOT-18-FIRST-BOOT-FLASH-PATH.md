# MAP-UBOOT-18 — FIRST BOOT FLASH PATH (sweet / Ubuntu Touch Native Mainline)

**Design + read-only dry-run. NOT executing.** No `fastboot flash/erase/boot`, no GPT write, no `mkfs`, no userdata format, no reboot, no device change, no commit/push, no pin/artifact change. Baseline MAP-UBOOT-01→17A + `docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`docs/00`, MAP-UBOOT-04/05/10/16 (not re-auditing PASS). Preserve architecture: **U-Boot Tauchgang `@f8c04469…@tauchgang` → ESP FAT32 → systemd-boot v255 → kernel v7.2 EFI → native initramfs → UTROOT ext4 `LABEL=UTROOT`.** `root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`/dev/console`. PASS/FAIL/UNPROVEN.

## Artifacts (no rebuild; already verified; not re-verified deeply)
- **U1** `u-boot-sm7150-xiaomi-sweet.img`, Android Boot Image **v0 `ANDROID!`**,`page_size=4096`,`kernel_size=619062`,`kernel_addr=0x8000`,`kernel_offset=4096`,padded **626688**, kernel=gzip raw U-Boot + appended sweet U-Boot DTB `d00dfeed` 95440,`xiaomi,sweet`,`qcom,sm7150`,empty cmdline,`os_version=0`, `ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR`,**sha256 `e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446`**,pin `sm7150-mainline/u-boot@f8c04469…`,`tauchgang`,`qcom_defconfig+qcom-phone+tauchgang`,`qcom,sm7150-xiaomi-sweet`.
- **ESP** `esp.img` FAT32 **64MiB=67108864**,**sha256 `a73d023d…610d`**,no-GPT-FS-image→target **real `C12A7328` FAT32 ESP partition**,`EFI/boot/BOOTAA64.EFI`,`EFI/systemd/systemd-bootaa64.efi`,`loader`,`ubuntu.conf`,`vmlinuz.efi`(kernel v7.2 `1fe3d262…`),`initramfs.cpio.gz`(`82f8ed7f…`),`dtbs/qcom/sm7150-xiaomi-sweet.dtb`(`6f7a67ec…`93591),`options root=LABEL=UTROOT rootfstype=ext4 rootwait`.
- **UTROOT** user says **UTROOT ext4 6 GiB**; actual device read-only **not created/no `LABEL=UTROOT`**; `userdata sda34` currently f2fs; `super` not UTROOT; **no Native LP**. `/sbin/init`,firmware `qcom/sm7150/sweet`,`orange`... `docs`. `LABEL=UTROOT` uniqueness runtime UNPROVEN.

## 1 Installation order (proposed; NOT now)

`docs/00`, recovery `docs`. **Phase A read-only preflight** → **Phase B `fastboot boot U1` temporary eval** → **Phase C GPT/ESP** → **Phase D UTROOT** → **Phase E temporary full-chain test `fastboot boot U1`** → **Phase F persistent `boot sde49`** → **Phase G post-validation + recovery fallback**.

1. **A safe preflight (non-write)**: `sweet`/`M2101K6G`,`sm7150`,recovery OFOX `fox_sweet`,Linux `fastboot`,`product:sweet`,unlocked `flash.locked=0`,`orange`,`AVB0`,not `flash_all_lock.sh`,`docs/00`,explicit permission. Verify U1+ESP+kernel+initrd+kernel-DTB+`esp` paths+`sha256`+sizes; stock sweet MIUI14 `V14.0.2.0.TKFIDXM` ROM.
2. **A backup gate**: full read-only checksummed snapshot + `sha256`,`crc32`,`manifest`,readback; **GPT all LUNs LBA1+backup+entries+`gpt_*`,`C12A7328`,`num/es`,`first/last`,CRC**; `boot sde49`,`recovery`,`dtbo`,`vbmeta*`,`abl/xbl*`,trust,`super`,`metadata`,`modem`,firmware,`userdata` (full userdata **not mandatory** but `docs/00`+permission for `userdata` write; **no format now**),`cache`,`misc`,...; tested restore `docs`. **No full backup made; not tested.**
3. **B `fastboot boot` temp** (eval,not executed): see §3.
4. **C GPT/ESP** (destructive later,not now): create **separate FAT32 ESP `C12A7328`** in proven free space **MAP-UBOOT-10 `sde [243712,262138]`4K len18427≈72MiB**,64MiB ESP + align,not overlap `modem`/`boot sde49`/`abl`/`vbmeta`/`dtbo`/`recovery`/`super`/`metadata`,backup GPT,recheck `parted print`,`CRC`,`num`,`name`,not protected,`docs/00`; place ESP contents. **No actual offset assumed executed; `sda` full; `esp.img` no-GPT→target partition; no `CMD_GPT`.**
5. **D UTROOT** (destructive later,not now): candidate **`userdata sda34`** per MAP-UBOOT-08/16; **create ext4 `LABEL=UTROOT`, size 6GiB per user, `/sbin/init`,firmware; NOT now; no `mkfs`; `docs/00`; backup; no `super`,no `Native LP`,no microSD,no `PARTNAME=super`,no `ubuntu.img`,no loop.** unique `LABEL=UTROOT`,`TYPE=ext4`,`root=`.
6. **E temp full chain** `fastboot boot U1` again after ESP+UTROOT; verify U-Boot→ESP→systemd-boot→kernel→initramfs→`LABEL=UTROOT`→`switch_root`→`/sbin/init`; `/dev/console`,`root=`,`mount`,no `mkfs`. **SYSTEMD UNPROVEN; no claim.**
7. **F persistent** replace stock `boot sde49` with U1 (protected `docs/00`+permission+backup+`ANDROID!`+AVB policy); **not `init_boot`/`vendor_boot`; `boot sde49` separate from ESP; no other protected.** `fastboot flash boot U1` is **NOT executed**.
8. **G** recovery.

## 2 Deployment per artifact (NOT executed)

| artifact | target | method (later;user-approved;not now) | verify | protected | status |
|---|---|---|---|---|---|
| U1 | `boot sde49` **after** temp `fastboot boot` + backup + `docs/00` | `fastboot flash boot U1` NOT now; `fastboot boot U1` temp not persistent | `ANDROID!`,v0,page4096,kaddr0x8000,ksize,padded,`sha256`,`ANDROID_BOOT_IMAGE`,`getvar`,`AVB0`,boot; backup restore | `boot sde49`,no `init_boot/vendor_boot`,`abl/xbl`,`vbmeta`,`docs/00` | PASS-artifact / UNPROVEN-ABL / NOT executed |
| ESP FAT32 `esp.img` | real `C12A7328` FAT32 ESP **sde trailing** or verified free; not `boot`,`super`,`cache`,`userdata`,`modem`,`recovery`,`metadata`; not `esp.img`-noGPT directly | partition+format+copy later,not now; `C12A7328`;`docs/00` | `parted`,`blkid`,`df`,`sha256`,readback,`EFI` paths,`fatls`,`loader`,`ubuntu.conf`,`root=`,`C12A7328`,GPT-CRC,no protected | `docs/00`,`boot sde49`,`modem`,`abl`,`vbmeta`,`dtbo`,`recovery`,`super`,`metadata`,`userdata`,`cache`,`cust`,... | PASS-artifact / UNPROVEN-target; no ESP placed |
| systemd-boot `systemd-bootaa64.efi`+`BOOTAA64.EFI` | inside ESP `EFI/systemd`,`EFI/boot/BOOTAA64.EFI` | via ESP image/copy later,not now | v255 aa64,`sha256`,readback,`BOOTAA64.EFI`,`EFI_PARTITION`,`BOOTMETH_EFI*`,`loader`,`default ubuntu`,`ubuntu.conf` | ESP only; no protected | PASS-static / UNPROVEN-runtime |
| kernel v7.2 `vmlinuz.efi` | ESP `/vmlinuz.efi` | copy later,not now; no kernel rebuild | `sha256 1fe3d262…`,EFI-stub,KVER7.1.0-sm7150+,`CONFIG_*`,`linux`,readback,`DTB`,no modify | no kernel change; `docs` | PASS-static / UNPROVEN-runtime |
| native initramfs `initramfs.cpio.gz` | ESP `/initramfs.cpio.gz` | copy later,not now; no rebuild | `82f8ed7f…`,size2023281,gzip-cpio,`initrd`,`LABEL=UTROOT`,ext4,readback | no initramfs change | PASS-static / UNPROVEN-runtime |
| kernel sweet DTB | ESP `/dtbs/qcom/sm7150-xiaomi-sweet.dtb` | copy later,not now; no rebuild | `6f7a67ec…`,93591,`qcom,sm7150-xiaomi-sweet`,`devicetree`,readback,`console=null`,`serial`...,`cmp`,no `mknod` | no DTB change; **U-Boot-DTB `43089b63…`≠kernel-ESP-DTB; which wins runtime UNPROVEN** | PASS-static / UNPROVEN-runtime |
| UTROOT ext4 6GiB `LABEL=UTROOT` | `userdata sda34` planned; not `super`; no Native LP | later backup+permission+`mkfs`-only-in-real-stage;not now;`docs/00` | `blkid LABEL="UTROOT" TYPE="ext4"`,unique,`e2fsck -n`,size6GiB,`rootfstype=ext4`,`rootwait`,`/sbin/init`,firmware,`mount`,`switch_root`,`root=`,no `mkfs`-hide | `userdata` protected `docs/00`; no delete now; no full-userdata-backup-mandatory `docs`; not `super`/`metadata`/`modem`/`cache`,**no Native LP** | UNPROVEN; not created |

## 3 `fastboot boot` temporary before replacing stock `boot`

**Evaluate; NOT execute.** `fastboot boot KERNEL [RAMDISK [SECOND]]` (tool help) downloads+boots **one-time temporary** image, **does not flash/write `boot`**; but **reboots** → not allowed here; **not persistent; recovery stock `boot sde49` needed; runtime UNPROVEN.**
- `fastboot boot U1` after preflight (and optionally ESP/UTROOT) before `fastboot flash boot U1`; stock `boot sde49` untouched until proven.
- U1 v0 `ANDROID!`+`kernel=gzip+DTB`,empty ramdisk,`kaddr0x8000`,page4096; `fastboot boot` temp compatible statically; **ABL may reject; `init_boot/vendor_boot` absent; AVB policy; sweet ABL UNPROVEN; no claim.**
- After temp, validate U-Boot no write (`scsi scan`,`part`,`ls`,`fatls`,`fdt`,`bootefi bootmgr`,`fw`,`dmesg`,`blkid` in U-Boot/UTROOT; no `fastboot` writes from U-Boot `preboot`! `qcom-phone.env preboot=scsi scan; part...; blkmap...` `blkmap` U-Boot-internal `userdata` mapping not Linux `dm`,not ESP; `bootcmd=bootefi bootmgr`. **not claiming blkmap→ESP.**
- **No `fastboot boot` executed.**

## 4 Installer design + validation (NOT executed)

`fastboot boot`/`flash` **not** run. **A script exists read-only dry-run** `scripts/map-uboot-18-dry-run.sh`; **a full destructive installer is NOT emitted as runnable** because **ABL/AVB/GPT-restore runtime + full backup + `docs/00` + permission not proven**. If emitted later, it MUST: `set -eu`, `flock`, `trap` no rollback-write, default `--dry-run`, `STOP`.

**Validation** `MAP-UBOOT-18-DRY-RUN-VALIDATION.md` + `scripts/map-uboot-18-dry-run.sh`. Criteria: `sweet`,`M2101K6G`,`product`,unlocked,`orange`,`AVB0`,`docs/00`; artifact presence; **size==626688 U1,67108864 ESP**; **`sha256`==`e6c05bbd…` U1,`a73d023d…` ESP,kernel `1fe3d262…`,initrd `82f8ed7f…`,kernel-DTB `6f7a67ec…`,readback `cmp`,manifest; `ANDROID!`,v0,page4096,kaddr0x8000,ksize,padded,`ANDROID_BOOT_IMAGE`; `C12A7328`,FAT32,`EFI...`,`loader`,`root=`,`CRC32`-GPT,`num/es`,`first/last`,backup,not protected; `LABEL=UTROOT`,`TYPE=ext4`,6GiB,unique,`/sbin/init`,firmware; backup; recovery; `rootfstype=ext4`,`rootwait`; target `boot sde49`,`userdata`,`sde-gap`,not `super`,not `cache`,not `modem`,not `metadata`,not `vbmeta`,not `abl`,not `xbl`,not `dtbo`,not `recovery`,not protected; `boot sde49` not protected-until-permission; no `mknod`/`mkfs` in dry-run.**

## 5 STOP conditions (no continue)

No explicit permission; `docs/00`; `sweet`/model/product mismatch; no recovery; no full backup/`sha256`+`crc32`+readback; GPT not verified `EFI PART`,`my/alt`,`num/es`,`first/last`,`CRC`,backup,`C12A7328`,alignment,overlap/protected; `boot sde49`/`userdata`/ESP target unverified; `super`,`metadata`,`modem`,`vbmeta`,`abl`,`xbl`,`dtbo`,`recovery`,`cache`,`cust`,protected would change; size mismatch; `sha256` mismatch; `ANDROID!`,v0,page,kaddr,`kernel=gzip+DTB`,`crclist`,`sparsecrclist`,`AVB0`,`orange/unlocked`,`veritymode`,`getvar` fail; `fastboot` mode not reached; `fastboot boot` result fail; `EFI` path/`loader`/`ubuntu.conf`/`vmlinuz.efi`/`initramfs.cpio.gz`/`devicetree` missing; `root=LABEL=UTROOT`,`rootfstype=ext4`,`rootwait` lost; `console=null`≠root; `/dev/console`; `LABEL=UTROOT`/`TYPE=ext4`/unique/`/sbin/init`/firmware/mount/`remount rw`/`switch_root`; `e2fsck`; `mkfs`-to-hide; `Native LP`/`HALIUM`. **STOP, no write, preserve evidence, recovery `docs`.**

## 6 Recovery to MIUI14 + protected not changed

`docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`docs/00`, MAP-UBOOT-11→15. **MIUI14 sweet `V14.0.2.0.TKFIDXM`,`flash_all.bat`(not `.sh`,not `flash_all_lock.sh`,not `flash_all_except_storage` auto-safe),`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`images/*`.** `fastboot boot` temp doesn't replace stock; backup before `fastboot flash boot U1`. Recovery order GPT→trust→`dtbo`/`vbmeta`→`super`/firmware→`boot sde49`→`recovery`→`userdata`→ESP→UTROOT; readback; boot stock. `docs/00`. **Not executing.**

## 7 Safe non-write vs destructive

**Safe read-only (done/planned):** `git diff`,`status`,`sha256sum`,`stat`,`cmp`,`dd if=...`read,`od`,`dtc`,`mdir`/`mcopy`-to-/tmp-readonly (not now; we used readback artifacts),`fastboot devices`,`getvar`,`fastboot --help`,`getprop`,`ls`,`cat /proc`,`parted print`,`lsblk`,`blkid`,`findmnt`,`e2fsck -n`,`tune2fs`-read,`crc32`,GPT-CRC,`fatls`,`ls`,**dry-run `scripts/map-uboot-18-dry-run.sh --dry-run`**,**`fastboot boot` evaluation NOT executed**,**no `mknod`.**
**Destructive NOT now (explicit permission + `docs/00` + backup + recovery + verified target):** `fastboot boot`,`fastboot flash*`,`flashall`,`update`,`erase`,`format`,`wipe-super`,`set_active`,`flashing lock/unlock`,`oem`,`gsi`,`snapshot-update`,`create/delete/resize-logical-partition`,`fastboot fetch`-to-backup(NOT now; capability only; reads partition→local would not write device but **not making backup**; requirement no backup creation!),GPT write,`mkfs*`,`mke2fs`,`mknod`,`dd of=`,`parted -s`,`fdisk`,`sgdisk`,`gdisk`,`lpd`,`mformat`,`mkfs.vfat`,`format userdata`,`flash_all*`,`flash_all_lock.sh`,`reboot`,`mkfs`-to-hide.
- `docs/00` no-flash until user explicit.

## Final status
**NO-GO execution.** `PASS` static artifacts; `FAIL` currently no real ESP/no `LABEL=UTROOT`/UTROOT6GiB/no backup+recovery proof; `UNPROVEN` ABL/AVB/`fastboot boot`,GPT runtime,`boot sde49`,ESP/UTROOT runtime,SYSTEMD. **One read-only dry-run produced `PASS=9 FAIL=1 UNPROVEN=5`.** No installer executed.

## Outputs
- `MAP-UBOOT-18-FIRST-BOOT-FLASH-PATH.md`.
- `scripts/map-uboot-18-dry-run.sh` (read-only dry-run; no writes; **not full destructive installer because not provable**; no `fastboot boot/flash`; default safe; no device).
- `MAP-UBOOT-18-DRY-RUN-VALIDATION.md`.
No commit/push; no pin/artifact change; no device action; stopped.
