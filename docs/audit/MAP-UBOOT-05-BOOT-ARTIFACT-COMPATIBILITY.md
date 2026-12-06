# MAP-UBOOT-05 — BOOT ARTIFACT COMPATIBILITY CHECK

Read-only. No rebuild, no file changes, no patch, no workflow, no commit/push, no flashing/partition/device. Uses already-built artifacts + prior reports (MAP-UBOOT-03/04, MAP-ESP-03/04/05/06). PASS/FAIL/UNPROVEN; runtime UNPROVEN. (This report is the only new file; nothing else modified.)

Artifacts inspected read-only:
- **U1** `/tmp/uboot04/u-boot-sm7150-xiaomi-sweet.img` (MAP-UBOOT-04 artifact, run `47531864082`, pinned `f8c04469…@tauchgang`, project `a19f6b7`).
- **U2** `/tmp/uboot04/{SHA256SUMS,artifact-manifest.json,uboot-verify.json,uboot-build.log,u-boot-sweet.config}`.
- **E1** `.../tmp/opencode/esp-integration-artifact/esp.img`; **E2** `.../esp-integration-work/esp-stage`; **E3** `.../esp-integration-work/esp-readback`.
- **B** `.../esp-integration-artifact/{systemd-bootaa64.efi,vmlinuz.efi,initramfs.cpio.gz,dtbs/qcom/sm7150-xiaomi-sweet.dtb}`.
- **K** `.../map-native-kernel` `vmlinuz.efi`, `K/artifacts/config-used.config`, sweet `.dtb`, `K/artifacts/SHA256SUMS`, `config-used` hash; **I** `.../map-native-initramfs/initramfs.cpio.gz`,`scripts/initramfs/init`,`scripts/build-initramfs.sh`,`scripts/make-esp.sh`,`scripts/build-systemd-boot.sh`,`scripts/build-kernel.sh`,`scripts/build-initramfs.sh`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`. No rebuild.

## Per-artifact format + checksum

| # | Artifact | Format | Size | sha256 (measured) | vs source | Status |
|---|---|---|---|---|---|---|
| U1 | `u-boot-sm7150-xiaomi-sweet.img` | Android Boot Image **v0** `ANDROID!`, no GPT inside; kernel=gzip raw U-Boot + appended sweet DTB | 626688 | `e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446` | `uboot-verify.json status=PASS`; `artifact-manifest`; `SHA256SUMS`; pin `f8c04469`; reproducible structure, **not** identical to MAP-UBOOT-03 ref `56ee9de8…` (not required) | PASS-static; UNPROVEN-ABL-runtime |
| U2 | U-Boot logs/config/hashes | json/txt; `=y`,no `=m`; `ANDROID!`,v0,page4096,kernel_size=619062,kernel_off4096,kaddr0x8000,ramdisk/second0,tags0x100,pad→626688; gzip `1f8b`,eof; gunzip==`u-boot-nodtb.bin`(1255400); DTB `d00dfeed` totalsize95440; appended==sweet U-Boot DTB(95440); kernel_size==gz523622+dtb95440; `xiaomi,sweet`+`qcom,sm7150` | — | `uboot-verify.json` `88f84f37…66`; `artifact-manifest`; `u-boot-sweet.config` `54132c23…bf3`; `uboot-build.log` `bb869dca…3a0`; `u-boot-nodtb.bin` `55057e4b…3142`; `.gz` `327e43e4…a453`; `uboot-dtb` `a45625fb…cdf3`; `43089b63…a279` | MAP-UBOOT-04 | PASS-static |
| B-sb | `systemd-bootaa64.efi` | PE/COFF **EFI arm64**; **systemd-boot version 255 aa64** (`strings`,`LoaderInfo`); `#### systemd-boot version: 255` | 163328 | `4d5f94e38b7791d5511cd21ff25569729a3f775ec34304093780a87779cc8962`; copies in ESP identical (read-back) | `scripts/build-systemd-boot.sh`→`make-esp.sh`; MAP-ESP | PASS-static; UNPROVEN-runtime |
| B-k | `vmlinuz.efi` | Linux **EFI-stub arm64** kernel **v7.2**; KVER `7.1.0-sm7150+`; `CONFIG_ARM64=y`,`CONFIG_ARCH_QCOM=y`,`CONFIG_EFI_STUB`,`CONFIG_EFI`; `CONFIG_OF_*` | 13038080 | `1fe3d26285fdb766f940fbdb13e8bf9c73ce817e4d3a42009e58cfb3bde638bb`; ESP `B` == `K/build/arch/arm64/boot/vmlinuz.efi`; `K/artifacts/SHA256SUMS` | `scripts/build-kernel.sh`; kernel untouched | PASS-static; UNPROVEN-runtime |
| B-i | `initramfs.cpio.gz` | gzip **cpio** (`/init`,busybox,blkid,libblkid,libc,ld; no modules/early-fw/mknod); `LABEL=UTROOT`,ext4,`MAX_RETRY=30`,devtmpfs; `/sbin/init`→systemd UTROOT not in initramfs | 2023281 | `82f8ed7f48301a3f8232d281549b359a63bde900c2c51da48c75107ab8c875ee`; ESP == `.../map-native-initramfs`; no rebuild | `scripts/build-initramfs.sh`; `scripts/initramfs/init`; MAP-ESP-04 | PASS-static; UNPROVEN-runtime |
| B-d | `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | flattened DTB; `qcom,sm7150-xiaomi-sweet`; `CONFIG_OF`,`OF_EARLY_FLATTREE`,`OF_RESERVED_MEM`,`DTC`; `CONFIG_DEVICE_TREE` not set; `chosen console=null`,`serial@a88000 disabled`,`serial@88c000 qcom,geni-uart ok`,`serial0`→disabled `qcom,geni-debug-uart`,UFS sweet,`xiaomi,sweet`... | 93591 | `6f7a67ec7542b04b61663c39f318fe4e2c4990703635d16ffe06eef9e11226cb`; ESP == `K/build/arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb`; `K/...SHA256SUMS`; `cmp UTROOT`(MAP-ESP-03); no rebuild | `scripts/build-kernel.sh` `sm7150-xiaomi-sweet`; MAP-ESP-05/06 | PASS-static; UNPROVEN-runtime |
| E1 | `esp.img` | **FAT32** (`mformat -F`, vol `ESP`), **64 MiB = 67108864**, **no partition table** (`mformat ::` superfloppy); paths below | 67108864 | `a73d023d5a96e1b071d75203a86c34732b1eb070567a85dcd305f2de9165610d` | `scripts/make-esp.sh:45-46`,`mtools` read-back `mdir`; stage==readback; `mkfs.vfat`/mformat not run here | PASS-static; **partition-on-device UNPROVEN**; **no GPT in image** |
| E2/E3 | ESP staging/readback | identical staged bytes read back (`mdir`,`mcopy`) | — | files as above | `scripts/make-esp.sh` readback | PASS-static |

## 1. U-Boot Android Boot Image v0 (MAP-UBOOT-04) compatibility

STATUS: PASS-static; UNPROVEN-ABL-runtime.
- `ANDROID!`, header_version=**0**,page_size=**4096**,kernel_size=**619062**,kernel_addr=**0x8000**,kernel_offset=**4096**,`--base 0x0 --kernel_offset 0x00008000 --pagesize 4096`,`ramdisk/second=0`,tags=0x100,page-padded→**626688**; kernel=gzip raw U-Boot + appended sweet DTB(`d00dfeed`,totalsize95440, appended==sweet U-Boot DTB, `kernel_size==gz+dtb`); `CONFIG_ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR=y`; no `=m`; pinned `f8c04469`. `uboot-verify.json` PASS; `SHA256SUMS`; `artifact-manifest`.
- **Not** FIT-alone, not `u-boot.bin`, not `u-boot.efi`, not Android-kernel. **Distinct handoff**: ABL→U-Boot (this v0 `.img`, partition `boot`,AVB sweet **UNPROVEN**, MAP-UBOOT-02/03) **separate** from U-Boot→ESP→systemd-boot→kernel (checked here); `CONFIG_ANDROID_BOOT_IMAGE=y`=reads Android, not ABL contract. No `Native LP`. No format mismatch found statically. Runtime **UNPROVEN**.

## 2. ESP 64 MiB + systemd-boot v255

STATUS: PASS-static; partition-on-device UNPROVEN.
- `esp.img` **64MiB FAT32 `ESP`**, `scripts/make-esp.sh` `dd bs=1M count=64`+`mformat -F`; read-only `mdir`. **No partition table in `esp.img`** (`mformat ::`); real device ESP partition (GUID `C12A7328-…`,`CONFIG_EFI_PARTITION=y`,U-Boot `EFI_PARTITION`,`BOOTAA64.EFI` fallback) **UNPROVEN/separate**; not a complete GPT disk image. Not `Native LP`.
- systemd-boot **v255 aa64**; `CONFIG_EFI=y`,`EFI_LOADER=y`,`EFI_BOOTMGR=y`,`CMD_BOOTEFI`,`CMD_BOOTEFI_BINARY`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFILOADER`,`BOOTMETH_EFI_BOOTMGR`,`BOOTSTD_FULL`,`EFI_PARTITION`,`FS_FAT` (U-Boot), `bootefi bootmgr`.

## 3. Kernel EFI v7.2

STATUS: PASS-static; UNPROVEN-runtime. `vmlinuz.efi`,EFI-stub,`CONFIG_EFI_STUB`,ARM64 `CONFIG_ARM64=y`,`CONFIG_ARCH_QCOM=y`,KVER `7.1.0-sm7150+`,`kernel v7.2 PASS`, sha `1fe3d262…bb`, ESP copy identical, referenced `linux /vmlinuz.efi`. `CONFIG_EFI`/`EFI_STUB` kernel-side not contradicted; `console=null` DTB. No kernel rebuild; untouched.

## 4. Native initramfs

STATUS: PASS-static; UNPROVEN-runtime. gzip cpio,`initrd /initramfs.cpio.gz`, sha `82f8ed7f…75ee`,size2023281, ESP identical; `/init`,busybox1.36.1 static,`/sbin/blkid`2.39.3,libblkid+libc+ld,no modules,no early firmware,no mknod; `LABEL=UTROOT`,`FSTYPE=ext4`,`MAX_RETRY=30`,devtmpfs→blkid→mount→switch_root (MAP-ESP-04); `root=LABEL=UTROOT`. No initramfs rebuild; untouched.

## 5. DTB sweet consistency

STATUS: PASS-static target-consistent; **not byte-identical across layers**; UNPROVEN runtime which-table-wins.
- **Kernel sweet DTB (ESP→systemd-boot→kernel)**: `dtbs/qcom/sm7150-xiaomi-sweet.dtb`,`qcom,sm7150-xiaomi-sweet`,size93591,sha256`6f7a67ec…2cb`, identical K↔ESP, `devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb`, kernel sweet source; `chosen console=null`. `cmp UTROOT`(MAP-ESP-03). No rebuild.
- **U-Boot appended DTB (ABL→U-Boot)**: `.output/...sm7150-xiaomi-sweet.dtb`,`xiaomi,sweet`,`qcom,sm7150`,size95440,sha256`43089b63…a279`, appended inside U1 kernel; **separate U-Boot DTS `dts/upstream/...`, NOT byte-equal to kernel sweet DTB**; different compatible (`xiaomi,sweet,qcom,sm7150` vs `qcom,sm7150-xiaomi-sweet`); no `qcom,sm7150-xiaomi-sweet` compatible in U-Boot DTS.
- Board consistently **sweet/SM7150**; **not one single DTB file for both layers**; systemd-boot `devicetree` supplies kernel DTB; U-Boot uses own for U-Boot runtime; EFI which-table + systemd-boot `devicetree` precedence runtime UNPROVEN (MAP-UBOOT-01). **No clear format mismatch; note layer split.** No DTB edits.

## 6. EFI paths + loader config match

STATUS: PASS-static (read inside `esp.img` + `make-esp.sh`); UNPROVEN runtime.
`scripts/make-esp.sh`:
- `EFI/systemd/systemd-bootaa64.efi` + `EFI/boot/BOOTAA64.EFI` (both systemd-boot v255; `BOOTAA64.EFI` **fallback `EFI/BOOT/BOOTAA64.EFI`**, `EFI_BOOTMGR`; `BOOTEFI_NAME BOOTAA64.EFI`; `CONFIG_CMD_BOOTEFI_BOOTMGR`; `bootcmd=bootefi bootmgr` `qcom-phone.env`; U1 `EFI/systemd/systemd-bootaa64.efi` separate U-Boot artifact, **not** this ESP path).
- `EFI/systemd/loader/loader.conf` `default ubuntu`,`timeout 3`. `EFI/systemd/loader/entries/ubuntu.conf`.
- `ubuntu.conf` (161 bytes, read-only): `title Ubuntu Touch`; `linux /vmlinuz.efi`; `initrd /initramfs.cpio.gz`; `devicetree /dtbs/qcom/sm7150-xiaomi-sweet.dtb`; `options root=LABEL=UTROOT rootfstype=ext4 rootwait`.
- On-image: `/vmlinuz.efi`,`/initramfs.cpio.gz`,`/dtbs/qcom/sm7150-xiaomi-sweet.dtb`,`EFI/boot/BOOTAA64.EFI`,`EFI/systemd/systemd-bootaa64.efi`,`EFI/systemd/loader/...`. **Kernel & initramfs referenced from ESP root**, present; **kernel DTB referenced**, present; **entry name `ubuntu`==`default ubuntu`==`ubuntu.conf`**; **case `BOOTAA64.EFI`**; FAT32. No `U-Boot`-native script replacing EFI; `CONFIG_BOOTMETH_EFI_BOOTMGR`. No path mismatch statically. `loader/entries`,`options`.

## 7. Kernel command line + `root=LABEL=UTROOT`

STATUS: PASS-static; UNPROVEN runtime `/proc/cmdline`.
- `ubuntu.conf options root=LABEL=UTROOT rootfstype=ext4 rootwait`.
- `scripts/initramfs/init` `LABEL_WANTED=UTROOT`(8),`FSTYPE_WANTED=ext4`(9),`ROOT_SPEC="LABEL=UTROOT"`(675),`pc_fs=ext4`,`rootfstype=ext4` enforce(678-679),`root=LABEL=UTROOT`→`ROOT_KIND=label`,`ROOT_VALUE=UTROOT`,`unique_label_device LABEL="UTROOT"`,`mount -o ro -t ext4`→`remount,rw`,`switch_root`.
- **`root=LABEL=UTROOT` preserved**: not in Android header (`cmdline` empty in U1; v0 no cmdline here), not stripped by U-Boot EFI `LoadOptions`, systemd-boot appends `options`, kernel appended `root=...`, DTB `console=null` added not overriding `root=`. **No `root=` override; no `root=` loss; `rootwait` additive; `rootfstype=ext4`.** `console=null`+`serial@a88000 disabled` = log-visibility only, not root loss (MAP-ESP-06); `console=null` doesn't delete `/dev/console`. **UTROOT ext4 LABEL uniqueness + `/sbin/init` + mount are runtime initramfs checks (MAP-ESP-04/05), not proven on device here.** Not touching UTROOT.

## 8. Cross-artifact compatibility matrix + blockers

**PASS-static (no clear format/dependency mismatch):** U1 v0 `ANDROID!` + gzip-U-Boot + sweet DTB + `ANDROID_BOOT_IMAGE*` + pin; ESP FAT32-64MiB + systemd-boot255 + BOOTAA64 fallback + loader + `options root=LABEL=UTROOT...` + paths + `default ubuntu`; kernel v7.2 EFI-stub ARM64 + sha; native initramfs gzip-cpio + sha + no modules + `root=LABEL=UTROOT`; kernel DTB sweet sha + ESP identical + `devicetree`; ESP↔K↔initramfs↔DTB hashes consistent; U-Boot→ESP→systemd-boot→kernel→initramfs→UTROOT chain static; no kernel/initramfs/ESP/UTROOT rebuild.
**Caveats (not hard FAIL; UNPROVEN/structural):**
- `esp.img` has **no GPT/partition table** (FAT32 FS image, not complete disk; device ESP partition UNPROVEN).
- **two distinct sweet DTBs**: U-Boot appended (`xiaomi,sweet,qcom,sm7150`,95440,`43089b63…`) vs kernel ESP (`qcom,sm7150-xiaomi-sweet`,93591,`6f7a67ec…`); consistent board, not byte-equal; which table runtime wins UNPROVEN.
- `console=null`+`qcom,geni-debug-uart` disabled + no serial `console=`: no early log visibility; `/dev/console`+`switch_root` statically ok; diagnostics not visible; **not a format blocker**.
- ABL→U-Boot `CONFIG_ANDROID_BOOT_IMAGE=y`≠ABL contract; `boot` partition + **AVB/vbmeta** + sweet ABL header `kernel_addr/page_size` runtime UNPROVEN (v0 measured); not in scope of "artifact compatibility".
- U1 `os_version=0`,`name/cmdline empty`,`tags0x100`,`ramdisk_addr`...,`kernel_size`619062 vs reference620561 (structure same; not identical SHA; not required).
**FAIL (concrete):** none for static artifact-format/dependency mismatch; would be FAIL if e.g. non-v0/non-`ANDROID!` U1, non-gzip-U-Boot+DTB, wrong mkbootimg flags, `=m` pre-root, `root≠LABEL=UTROOT`, ESP path/name/`default` mismatch, non-FAT32/non-64MiB, `vmlinuz.efi`/`initramfs.cpio.gz`/kernel-DTB sha mismatch, non-`qcom,sm7150-xiaomi-sweet`, missing `BOOTAA64.EFI`, non-sweet DTB — **none observed**.
**UNPROVEN:** all runtime (no device; no `/proc/cmdline`; no `/dev/console` proof; no ESP read by U-Boot; no `efi_bootmgr` order; no DTB precedence; no EFI boot; no systemd-boot; no kernel; no UTROOT mount; no LABEL=UTROOT uniqueness; no `/sbin/init`; no `switch_root`; no ABL/AVB; no `mkfs`/`mknod` run; no rebuild).

## Hard limits
Read-only; no artifact changed; no rebuild; no patch; no workflow; no commit/push; no flashing; no partition; no device; no U-Boot pin change; no kernel/initramfs/systemd-boot/ESP/UTROOT modification; no Native LP; no HALIUM; no U-Boot... (U-Boot artifact inspected read-only). Only this report created. **Stopped after report.**

## Levels
Source capability PASS; configured PASS; build artifact PASS (existing, hashes verified); **static compatibility PASS**; runtime **UNPROVEN**. No runtime PASS from inspection.
