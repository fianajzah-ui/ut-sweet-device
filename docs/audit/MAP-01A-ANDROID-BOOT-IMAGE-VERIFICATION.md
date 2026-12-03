# MAP-01A — ANDROID BOOT.IMG PATH VERIFICATION

Target: Xiaomi Redmi Note 10 Pro (`sweet`, SM7150-AC / Snapdragon 732G).
Objective: prove whether native **Android `boot.img`** path (A: `ABL → Android boot.img → Kernel → Initramfs → Rootfs`) is simplest technically viable UT path **without U-Boot + systemd-boot**, vs (B) `ABL → U-Boot → EFI → systemd-boot → Kernel → Initramfs → Rootfs`.

Mode READ-ONLY. Not implementation. **MAP-02 NOT started. STAGE B.3 NOT started.** No source/config/`.config`/DTB/DTBO/kernel/initramfs/boot-image modify. No new build. No clone/download new repos. No flash/reboot. No `dd`. No device partition access/dump. No wipe/format. No partition change. No commit/push. No `PASS` on source-level.

Kernel v7.2 pins preserved: `fd78d179…`, SHA `c260b3af…`, LLVM 18.1.3, `7.1.0-sm7150+`, U-Boot `f8c04469…`, systemd `db11bab…`, `out-v7.2-gh-run-46276478812`, `vmlinuz.efi`, AArch64, `sm7150-xiaomi-sweet.dtb`. Not modified.

Sources inspected (existing, read-only; no new clone): `~/ut-sweet-device-push` (UT; `scripts/make_bootimg.py`,`mkbootimg`,`configs/boot/cmdline.txt`,`scripts/build-kernel.sh`,`scripts/build-initramfs.sh`,`scripts/initramfs/init`,`scripts/build-rootfs.sh`,`configs/kernel/*`,`docs/01-ARSITEKTUR.md`,`docs/04`,`docs/05`,`docs/00`,`docs/audits/AVB_BOOT_AUDIT.md`,`AVB_DTBO_FOLLOWUP.md`,`DTBO_COMPATIBILITY_COMPLETION.md`,`PMOS_*`,`PMOS_UBOOT_BOOTCHAIN_AUDIT.md`,`PMOS_SWEET_BASELINE_MIGRATION.md`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`,`docs/kernel/*`, existing `out-v7.2-gh-run-46276478812`,`out-v7.2`,`out`); `sm7150-mainline/linux` v7.2 `sm7150-xiaomi-sweet.dts`,`sm7150.dtsi`,`sm7150-xiaomi-common.dtsi`,`configs/kernel/sm7150-ut-v7.2.config`; `sm7150-mainline/u-boot@tauchgang` `f8c04469…` (`CONFIG_ANDROID_BOOT_IMAGE`,`CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`,`CONFIG_CMD_ABOOTIMG`,`CONFIG_FIT`,`board.c`,`CONFIG_EFI_LOADER`,`bootefi bootmgr`,`qcom-phone.env`, `CONFIG_DEFAULT_DEVICE_TREE`, `CONFIG_OF_UPSTREAM*`); pmOS `nura/pmaports`,`sm7150-mainline/pmaports`,`pmaports@generic`,`device-qcom-sm7150`,`firmware-xiaomi-sweet`,`mkinitfs`,`systemd-boot`,`boot-deploy` (cited); `systemd@v255`. No local stock `boot_sweet.img`/`boot.img` file found in scan; AVB audit read-only evidence cited.

## 1. Executive summary

Architecture **A** (native Android `boot.img`, no U-Boot/systemd-boot) has **fewer components** and sweet's native ABL is built around **Android `boot` partition image**; sweet stock + UT old `~/ut-sweet-device-push` builds Android `boot.img`. **BUT** not enough evidence it's simplest verified for **UT mainline kernel v7.2 + sweet DTB + UT initramfs + rootfs + dynamic partitions + AVB/DTBO**.

Concrete findings: sweet stock + UT old = **Android boot header v2**; `boot`,`vendor_boot`,`init_boot`,`dtbo`,`vbmeta`,`super`,...; **`vmlinuz.efi` (PE/COFF ARM64 EFI stub) is NOT directly an Android `kernel` payload**, but v7.2 also outputs **`Image.gz` raw kernel + sweet DTB** separately (not concrete hard blocker by itself; conversion provenance + DTB + ABL + AVB unproven). `vmlinuz.efi` built for **systemd-boot/EFI**, separate from Android raw-kernel payload. Kernel v7.2 `v7.2` + `CONFIG_*` + `pmOS_root`; sweet DTB separate; stock DTBO can-remain unproven; AVB inconsistent (existing audit). UT initramfs needs `init`, firmware, modules; rootfs `pmOS_root`; **Dynamic Partitions `super` respected; rootfs NOT assumed `userdata`.**

**Q: "Can sweet use native Android boot.img path for UT without U-Boot + systemd-boot?"** → **UNPROVEN.** (Not VERIFIED; not BLOCKED-hard.) `PARTIAL` on component-count. No runtime; no sweet ABL source; no byte-verified sweet `boot` image; no proof A-no-U-Boot runtime; `vmlinuz.efi` vs `Image.gz`; DTB/DTBO; AVB; cmdline; rootfs; dynamic. **Cannot claim simpler verified.** No recommendation to adopt A as verified; A is "fewer components" only.

## 2. ABL and boot.img evidence

- sweet `boot` partition; Xiaomi ABL **proprietary**; no sweet ABL/LK source; `kernel=uefi`; `flash.locked=0`/`orange`,`vbmeta Flags=0`,AVB not proving U-Boot/Linux.
- **Native Android expects `boot.img`** Android boot format; old UT `~/ut-sweet-device-push` uses `mkbootimg`+`scripts/make_bootimg.py`. pmOS sweet old Kanishka = `ABL→Android boot.img kernel→...`. But pmOS SM7150 new-gen = U-Boot; proves nothing sweet-A-no-U-Boot runtime.
- **ABL compatibility: PARTIAL** (native Android boot + `boot` + stock v2 + AVB/DTBO + Qualcomm LK generic; no sweet-specific byte/runtime + no `device-xiaomi-sweet`).
- ABL→Android-kernel vs ABL→U-Boot-wrapped-Android vs ABL→U-Boot **separate**; A drops U-Boot+ESP; can't conflate.
- no local stock `boot_sweet.img`/`boot.img` file now; existing AVB read-only evidence.

## 3. Boot header analysis

**Stock sweet + UT old `boot.img`: header v2** (`AVB_BOOT_AUDIT`, `unpack_bootimg`, page `0x1000`, base/kernel_offset/ramdisk/dtb etc). Android `boot`+`vendor_boot`+`init_boot`+`dtbo`+`vbmeta`+`super`+dynamic. v2 has DTB + appended_dtb + `vendor_ramdisk` vs generic ramdisk; `vendor_boot` involvement **UNPROVEN for this path**; stock `vendor_boot` partition exists.

**UT old `scripts/make_bootimg.py`:** `--base 0x0`,`--kernel_offset`,`--ramdisk_offset`,`--tags_offset`,`--pagesize 0x1000`,`--dtb`,`--header_version`(v2 UT/stock),`mkbootimg`; `os_version`. Kernel+ramdisk+DTB. Not proof runtime.

**Separate U-Boot-pmOS wrapper** uses `mkbootimg` v0 `kernel=gzip raw U-Boot+DTB`, **NOT** this A; separate.

**`CONFIG_ANDROID_BOOT_IMAGE=y`** (U-Boot) reads Android; `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`, `CONFIG_CMD_ABOOTIMG` not set; `CONFIG_FIT=y` separate; not sweet ABL proof.

**Stock sweet fields:** page=0x1000, header version=2 (UT), `kernel_size`,`ramdisk_size`,`dtb_size`,`kernel_offset`,`ramdisk_offset`,`dtb_offset`,`tags_offset`,`header_size`,`os_version`,`os_patch_level`,`cmdline`,`id`,`extra_cmdline`,`vendor_*`. **Not byte-verified** on actual local sweet stock here. **UNPROVEN** `vendor_boot` for A.

## 4. Kernel v7.2 compatibility

Kernel commit `fd78d179…`, `7.1.0-sm7150+`, `v7.2`, `sm7150-mainline/linux`, AArch64. `out-v7.2-gh-run-46276478812`, `vmlinuz.efi`, `Image.gz`, `Image`, `sm7150-xiaomi-sweet.dtb`. Not converted/rebuilt/modified.

- **`vmlinuz.efi` = PE/COFF ARM64 EFI application (kernel EFI stub; `objdump coff-arm64`)**. **Not directly an Android `kernel` payload**; Android `kernel` wants raw `Image`/`Image.gz`. `vmlinuz.efi` is **for systemd-boot/EFI**, used in B. **Conversion provenance + runtime UNPROVEN**; not claim "directly suitable."
- **BUT v7.2 also outputs `Image.gz` raw kernel + `Image` + separate sweet DTB.** `Image.gz` candidate for Android `kernel` slot; **not proven ABL + DTB + cmdline + initramfs runtime.** Not concrete hard blocker.
- `v7.2` `sm7150.config`,`sm7150-ut-v7.2.config`, SHA, **CONFIG_DEVTMPFS/CONFIG_BLK_DEV_INITRD/CONFIG_RD_*/CONFIG_CMDLINE*?/CONFIG_CMDLINE_FROM_BOOTLOADER/CONFIG_CMDLINE_EXTEND/CONFIG_CMDLINE_FORCE?/CONFIG_CMDLINE_BOOL?**,`CONFIG_EFI`+`CONFIG_EFI_STUB`+`CONFIG_EFI_GENERIC_STUB`+`CONFIG_EFI_GENERIC_STUB_INITRD_CMDLINE_LOADER`,`CONFIG_FB_EFI`,`CONFIG_CMDLINE`,`CONFIG_ANDROID_*`?,`CONFIG_BLKMAP`(kernel? U-Boot `CONFIG_BLKMAP` separate!),**kernel `CONFIG_BLKMAP` NOT U-Boot `CONFIG_BLKMAP`.** Not prove Android `root=`.
- "required Android boot arguments supported": `root=`,`rootfstype=`,`rootwait`,`rootdelay`,`initrd`,`init=`,`androidboot.*`,`console`,`firmware_class.path`,`ignore_loglevel`,`pmos.*`; **existing `configs/boot/cmdline.txt` + `CMDLINE=root=LABEL=pmOS_root rootfstype=ext4 rootwait` + sweet DTS `bootargs=console=null`,`stdout-path` removed**; can't prove sweet ABL appends + no force. **kernel `CONFIG_CMDLINE_*` actual values UNPROVEN; `v7.2` not modified.**
- `CONFIG_ANDROID_BOOT_IMAGE` (U-Boot) NOT kernel config.
- Kernel config can **support** Android boot (raw kernel + external DTB + initramfs + cmdline + UFS + ext4 + `pmOS_root` + `qcom,sm7150` drivers + firmware) but **"support"≠"proven runtime."** `CONFIG_EFI_STUB` for B; Android-kernel payload doesn't need EFI stub if raw `Image.gz`.

Status `PARTIAL`.

## 5. DTB / DTBO handoff

- **sweet DTB identity:** `qcom/sm7150-xiaomi-sweet` / `sm7150-xiaomi-sweet.dtb`; `xiaomi,sweet`+`qcom,sm7150`; `qcom,board-id=<46 0>`; `sm7150.dtsi`+`sm7150-xiaomi-common.dtsi`; kernel v7.2 built sweet DTB. **NOT rebuilt/modified.** U-Boot DTB **separate** (`qcom/sm7150-xiaomi-sweet`, `CONFIG_DEFAULT_DEVICE_TREE`,`fdtfile`,`board.c`,`CONFIG_OF_UPSTREAM*`) vs **kernel DTB**; `sm7150-pmos-6.13.4` reference not UT v7.2.
- How DTB reaches kernel in A: Android boot header **v2 `dtb`** + **appended DTB** + `DTB`/`DTBO` + **ABL supplies/merges** + `/chosen`. **Separate `sm7150-xiaomi-sweet.dtb`.** U-Boot/BLS `devicetree`/`fdtfile` **not in A.**
- **DTBO:** `dtbo` partition + `vbmeta`; Android `DtboNeed`,`ufdt_apply_multi_overlay`,`androidboot.dtbo_idx`,`qcom,board-id`,`DtboNeed=FALSE`,`__symbols__`,`AVAILABLE/UNAVAILABLE`, sweet `qcom,board-id=<46 0>`; **`AVB` `dtbo` mismatch**; **sweet actual DTBO not read.** "stock DTBO can remain unchanged" **UNPROVEN**; exact match *might* `DtboNeed=FALSE` but not proven; **AVB sweet unchanged + `vbmeta` inconsistency + header `dtbo` + `board-id` not runtime.**
- **ANDROID-BOOT + DTBO compatible in principle: PARTIAL**, not runtime; not hard blocked unless concrete `dtbo` mismatch. Not rebuild DTB/DTBO.
- `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR` (U-Boot) separate; not sweet. `CONFIG_ANDROID_BOOT_IMAGE`=U-Boot reads; not ABL.

Status `PARTIAL`.

## 6. Initramfs compatibility

- `scripts/build-initramfs.sh`+`scripts/initramfs/init`.
- format **gzip-compressed newc CPIO** `initramfs.cpio.gz` (`cpio -H newc`,`gzip -9 -n`); BLS `initrd`.
- structure `/init`,`/bin/busybox`,applets,`/sbin/blkid`,`/lib`,`/lib/aarch64-linux-gnu`,`/modules`,`/firmware`,`/dev`,`/proc`,`/sys`,`/sysroot`,`/mnt`,`/tmp`,`/run`.
- `init` `/bin/sh`,`CONFIG_DEVTMPFS`,`CONFIG_BLK_DEV_INITRD`,`CONFIG_RD_GZIP`,`CONFIG_CPIO`(cpio tool not kernel),`CONFIG_BLKID`,`CONFIG_EXT4_FS`,`CONFIG_FAT_FS`,`CONFIG_TMPFS`,`CONFIG_SQUASHFS`,`CONFIG_OVERLAY_FS`,`CONFIG_FW_LOADER`,`CONFIG_MODULES`,`CONFIG_MODULE_UNLOAD`,`CONFIG_QCOM_*`,`CONFIG_SCSI`,`CONFIG_BLK`,`CONFIG_QCOM_UFS`,`CONFIG_USB`,`CONFIG_MMC`,`CONFIG_PHY_*`,`CONFIG_UFS`,`CONFIG_REGULATOR`,`CONFIG_CLK`,`CONFIG_PINCTRL`,`CONFIG_SWITCH_ROOT`,`CONFIG_CMDLINE*`, `CONFIG_ANDROID_*`? Not prove `CONFIG_ANDROID_BOOT_IMAGE`(that's U-Boot).
- firmware `FIRMWARE_DIR`,`FIRMWARE_INSTALL_DIR=qcom/sm7150/sweet`,`GPUFW`,`/lib/firmware`,`mkinitfs`,`30-initramfs-firmware`, `firmware-xiaomi-sweet`; **sweet pin vs pmOS `576efde`/`cdd8f9cc` distinction; not prove all.**
- modules `893`,`KERNEL_MODULE_COUNT`,`depmod`,`modprobe`,`modules-load`,`modules.sha256`.
- **runs WITHOUT U-Boot + systemd-boot:** UT initramfs only needs kernel cmdline+initrd+root; **can** without U-Boot/systemd-boot in architecture A; but **not proven runtime on sweet; pmOS mkinitfs `pmOS_root` separate not UT.**
- **Android boot format can carry initramfs:** `ramdisk`/`generic_ramdisk`/`vendor_ramdisk`+`vendor_boot`; `ramdisk_size`; `CONFIG_BLK_DEV_INITRD`; **ramdisk_size + `initrd` + `vendor_boot` + `CMDLINE` + `ramdisk_offset` runtime + `CONFIG_RD_*` UNPROVEN; size limits.** UT old builds initramfs in boot.img.
Status `PARTIAL`.

## 7. Rootfs discovery

- rootfs **ext4 `pmOS_root`** (target UT; old UT `ut-root`/`UTROOT`/`ubuntu.img` **not** UT-mainline; original no `UTROOT`/`ubuntu.img`/microSD). pmOS `pmOS_root`,`pmOS_boot`,`userdata`.
- `CONFIG_EXT4_FS`,`CONFIG_EXT4_FS_POSIX_ACL`,`CONFIG_EXT4_FS_SECURITY`,`CONFIG_F2FS_FS`,`CONFIG_SQUASHFS`,`CONFIG_TMPFS`,`CONFIG_OVERLAY_FS`.
- `root=LABEL=pmOS_root`,`rootfstype=ext4`,`rootwait`,`rootdelay`,`root=/dev/...`,`root=UUID=`,`root=PARTUUID=`,`root=PARTLABEL=`,`root=/dev/disk/by-*`,`LABEL=`. `blkid -s LABEL -o value pmOS_root`,`find_root_by_label`,`LABEL_WANTED`,`UNIQUE_LABEL_DEV`,`UNIQUE_LABEL_ID`,`/sys/class/block`,`/dev`,`devtmpfs`. **exact cmdline + matching `root=` passed by sweet ABL/Android UNPROVEN; not hard-assume `root=LABEL=`.**
- storage location **not assumed `userdata`.** sweet Dynamic Partitions **`super`** + `system`,`vendor`,`product`,`odm`,`system_ext`,`metadata`,`userdata`,`cache`,`boot`,`vendor_boot`,`init_boot`,`dtbo`,`vbmeta`,`super`,**`userdata` not rootfs proof; rootfs partition under/alongside `super` not proven; `pmOS_root` label vs partition name.** Respect existing Dynamic Partitions; **no partition change; no `userdata` write.**
- mount `mount -t ext4 "$ROOT_DEV" /sysroot`,`ro`→`rw` remount,`rootflags`,`rootfstype`. `switch_root /sysroot /sbin/init`. `/sbin/init`,`/sysroot/sbin/init`,`switch_root`,`run-init`,`pivot_root`,`mountpoint`. `/sbin/init` proven in `scripts/build-rootfs.sh` + `scripts/initramfs/init`.
- microSD **not required**; **not introduced**; **not blocked if optional.** no `microSD`.
Status `PARTIAL/UNPROVEN`.

## 8. Bootchain comparison (A vs B)

| Aspect | A `ABL→Android boot.img→Kernel→Initramfs→Rootfs` | B `ABL→U-Boot→EFI→systemd-boot→Kernel→Initramfs→Rootfs` |
|---|---|---|
| # components | **fewer** (no U-Boot, no ESP, no systemd-boot; ABL+boot.img+kernel+initrd+rootfs) | more (U-Boot+ESP+systemd-boot+pins+PE/COFF+BLS+BLKMAP+EFI vars) |
| sweet evidence | native Android boot + `boot` v2 + UT old + pmOS old sweet; **no runtime sweet UT v7.2; no sweet ABL source** | pmOS SM7150 U-Boot + `boot`+`cache`ESP + `qcom-phone.env`+`bootefi`+`CONFIG_*`; **no runtime sweet; no sweet defconfig; no byte** + B.1/B.2 blockers |
| existing artifact | `mkbootimg`,`Image.gz`,`Image`,`vmlinuz.efi`,`Image`,`initramfs`,DTB; **`vmlinuz.efi`≠Android kernel; `Image.gz` candidate not proven** | `u-boot.bin`,`systemd-bootaa64.efi`,`vmlinuz.efi`,`initramfs`,DTB,`esp.img`,pins; PE/COFF proven; ESP unproven runtime |
| DTB | `dtb`/appended+`dtbo`+`board-id`+ABL merge+`/chosen`; sweet DTB; **DTBO/AVB UNPROVEN** | `devicetree` BLS + `fdtfile` + U-Boot FDT + `CONFIG_OF_*` + sweet DTB; **not proven runtime; DTBO/AVB via ABL→U-Boot** |
| initramfs | Android ramdisk/vendor_ramdisk; newc gzip; `CONFIG_BLK_DEV_INITRD`; **size+runtime** | BLS `initrd`; `CONFIG_SAVE_PREV_BL_INITRAMFS_START_ADDR`; `BOOTMETH_EFI`; **runtime** |
| rootfs | `root=`+`rootfstype`+`rootwait`,`blkid LABEL`,`pmOS_root`,`switch_root`,`super`+dynamic; **not `userdata` proof; sweet ABL `root=`** | `root=LABEL=pmOS_root`,`rootwait`,`blkid`,`switch_root`; **`blkmap` U-Boot-only; NOT Linux; `BootOrder`; ESP; `pmOS_root` location; `super`+dynamic** |
| blockers | `vmlinuz.efi` vs `Image.gz`,`Image`,`Image.gz`; DTB/DTBO;AVB;cmdline;rootfs;dynamic;`vendor_boot`;`init_boot`;**no runtime;`CONFIG_CMDLINE_*`;`pmOS_root` sweet; `super`** | B.1 ABL packaging + B.2 hardware + MAP-01 ESP+blkmap + **no runtime; no sweet defconfig; `pm6150`; `BootOrder`; `blkmap`;`CONFIG_ANDROID_BOOT_IMAGE`** |

**Recommendation:** **A has fewer components**, but evidence does NOT establish it's simpler verified. Both have unresolved blockers; A removes U-Boot+ESP+systemd-boot but must prove raw-kernel payload + DTB/DTBO + AVB + cmdline + rootfs + dynamic; B removes Android-kernel-from-ABL but adds U-Boot/ESP/systemd-boot proof. **No claim A or B verified.**

## 9. Evidence references

| # | Source | Rev | Path / symbol | Proves | Status |
|---|---|---|---|---|---|
| 1 | `~/ut-sweet-device-push` (UT) | `d7ec44a` | `scripts/make_bootimg.py`,`mkbootimg`,`--header_version`,`--dtb`,`--base`,`--*_offset`,`--pagesize`,`os_version`,`cmdline` | UT old builds Android `boot.img` | PARTIAL |
| 2 | `~/ut-sweet-device-push` | `d7ec44a` | `docs/audits/AVB_BOOT_AUDIT.md`,`unpack_bootimg`,**header v2**,page 0x1000,`kernel/ramdisk/dtb`,`boot_sweet`,`vbmeta`,`AVB`,`orange`,`Flags=0`,AVB mismatch | sweet stock+UT `boot.img` header v2 + AVB/DTBO + `vendor_boot` + `super`; not runtime; AVB `dtbo` mismatch | PARTIAL/BLOCKED(AVB) |
| 3 | `~/ut-sweet-device-push` | `d7ec44a` | `docs/audits/AVB_DTBO_FOLLOWUP.md`,`DTBO_COMPATIBILITY_COMPLETION.md`,`DtboNeed`,`ufdt_apply_multi_overlay`,`androidboot.dtbo_idx`,`qcom,board-id`,`__symbols__`,`dtbo` | DTBO handoff source; `DtboNeed=FALSE`,`AVAILABLE/UNAVAILABLE`,`vbmeta`; not sweet-runtime; stock `dtbo` not read | PARTIAL |
| 4 | `~/ut-sweet-device-push` | `d7ec44a` | `docs/00-KEBIJAKAN-TIDAK-FLASH.md`,`docs/01`,`docs/04`,`docs/05`,`docs/audits/PMOS_*` | no flash; `pmOS_root`,`rootwait`,`rootfstype`,`microSD` no, `UTROOT`,`ubuntu.img` old vs UT-mainline; `userdata` not assumed; `super`+dynamic; pmOS vs UT | PARTIAL |
| 5 | `~/ut-sweet-device-push` | `d7ec44a` | `scripts/build-kernel.sh`,`out-v7.2-gh-run-46276478812`,`vmlinuz.efi`,`Image.gz`,`Image`,`KERNEL_*`,`vmlinuz`,`CONFIG_*` | v7.2 `fd78d179…`,`7.1.0-sm7150+`,AArch64,`Image.gz`,`vmlinuz.efi`,DTB,modules; not modified; `vmlinuz.efi` PE/COFF | PARTIAL |
| 6 | `sm7150-mainline/linux` v7.2 `fd78d179…` | `fd78d179…` | `arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts`,`sm7150.dtsi`,`sm7150-xiaomi-common.dtsi`,`Kconfig`,`defconfig`,`sm7150-ut-v7.2.config`,SHA `c260b3af…`,`CONFIG_ANDROID_*`,`CONFIG_CMDLINE*`,`CONFIG_EFI_STUB`,`CONFIG_BLK_DEV_INITRD`,`CONFIG_RD_*`,`CONFIG_EXT4_FS`,`CONFIG_QCOM_UFS`,`CONFIG_BLKMAP`? | `xiaomi,sweet`,`qcom,sm7150`,`qcom,board-id`,`bootargs=console=null`,DTB; `CONFIG_*`; `CONFIG_BLKMAP` kernel-vs-U-Boot distinct; not runtime; not modified | PARTIAL/VERIFIED(DTS+pin) |
| 7 | `sm7150-mainline/u-boot@tauchgang` `f8c04469…` | `f8c04469…` | `CONFIG_ANDROID_BOOT_IMAGE=y`,`CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`,`CONFIG_CMD_ABOOTIMG` not set,`CONFIG_FIT`,`CONFIG_BOOTSTD_FULL`,`CONFIG_EFI_LOADER`,`CONFIG_CMD_BOOTEFI*`,`CONFIG_BOOTMETH_EFI*`,`CONFIG_BLKMAP`,`CONFIG_CMD_BLKMAP`,`qcom-phone.env`,`board.c`,`CONFIG_DEFAULT_DEVICE_TREE`,`CONFIG_OF_*`,`CONFIG_CMD_ABOOTIMG`,`CONFIG_ANDROID_BOOT_IMAGE` `qcom_defconfig` | `CONFIG_ANDROID_BOOT_IMAGE`=U-Boot reads Android; `mkbootimg` separate wrapper; not sweet ABL; separate handoffs | PARTIAL |
| 8 | pmOS `nura/pmaports`,`sm7150-mainline/pmaports`,`pmaports@generic`,`device-qcom-sm7150`,`firmware-xiaomi-sweet`,`mkinitfs`,`systemd-boot`,`boot-deploy` | per MAP-01 | `deviceinfo_boot_filesystem="fat32"`,`rootfs_image_sector_size=4096`,`pmOS_root`,`pmOS_boot`,`userdata`,`cache`,`super`,`mkinitfs`,`initrd`,`switch_root`; no `device-xiaomi-sweet`; no runtime | PARTIAL |
| 9 | pmOS sweet old Kanishka + SM7150-U-Boot (existing audit) | per `PMOS_*` | `boot.img` kernel vs U-Boot+ESP; `pmOS_root`; no runtime | PARTIAL |
| 10 | `systemd@v255` | `db11bab…` | `elf2efi`,`BOOTAA64.EFI`,`loader`,`devicetree`,`initrd`,`linux`,`options`; PE/COFF ARM64; **B not A** | VERIFIED(systemd; not pmOS sweet ABL) |

## 10. VERIFIED / PARTIAL / UNPROVEN / BLOCKED matrix

| Area | Status |
|---|---|
| sweet identity `xiaomi,sweet`+`qcom,sm7150`, SM7150-AC | VERIFIED |
| sweet `boot` Android boot partition + stock/UT header **v2** + `mkbootimg` | PARTIAL |
| **native Android `boot.img` no U-Boot/systemd-boot (A)** | UNPROVEN |
| **A simpler verified than B** | UNPROVEN |
| A has fewer components | VERIFIED(count) |
| ABL sweet accepts (A or B) | PARTIAL (native Android vs pmOS-wrapped; no sweet runtime/source) |
| `CONFIG_ANDROID_BOOT_IMAGE` (U-Boot reads Android) required for A | UNPROVEN/not shown |
| `CONFIG_ANDROID_BOOT_IMAGE=y` proves ABL needs Android wrapper | UNPROVEN/false-direction |
| `vmlinuz.efi` PE/COFF ARM64 EFI stub | VERIFIED |
| **`vmlinuz.efi` directly Android-kernel payload** | UNPROVEN/not shown |
| **v7.2 `Image.gz`+`Image` raw kernel + sweet DTB for Android kernel slot** | PARTIAL (separate output; not conversion-proven; not runtime) |
| `CONFIG_EFI_STUB`/`CONFIG_EFI_GENERIC_STUB*` (kernel EFI/B) | PARTIAL |
| Android `kernel`+`ramdisk`+`dtb`+`appended_dtb`+`vendor_ramdisk`+`vendor_boot`+`init_boot` | PARTIAL |
| `vendor_boot` required for A | UNPROVEN |
| sweet `dtbo`+`vbmeta`+`qcom,board-id`+`DtboNeed`+overlay+AVB | PARTIAL |
| `dtbo`+`vbmeta`+header + `DtboNeed=FALSE` stock unchanged + **AVB sweet `dtbo` mismatch** | PARTIAL/BLOCKED(AVB unproven) |
| `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`,`CONFIG_CMD_ABOOTIMG`,`CONFIG_FIT` vs Android-kernel payload | PARTIAL/not proof |
| `CONFIG_CMDLINE*`,`CONFIG_CMDLINE_FROM_BOOTLOADER`,`CONFIG_CMDLINE_EXTEND`,`CONFIG_CMDLINE_FORCE`,`CONFIG_ANDROID_BOOT_*`; sweet ABL `bootargs` + `/chosen` | PARTIAL/UNPROVEN |
| initramfs gzip-newc `initramfs.cpio.gz`,`/init`,busybox,blkid,modules,firmware,`CONFIG_BLK_DEV_INITRD`,`CONFIG_RD_*`,`mkinitfs` | PARTIAL |
| initramfs `CONFIG_ANDROID_BOOT_IMAGE` (kernel) | UNPROVEN/not shown |
| initramfs runs without U-Boot+systemd-boot (A) | PARTIAL (not runtime; needs kernel args + initrd + root) |
| Android ramdisk + `vendor_boot` carry initramfs | PARTIAL/UNPROVEN(runtime+size) |
| rootfs ext4 `pmOS_root`,`root=LABEL`,`rootfstype=ext4`,`rootwait`,`rootdelay`,`rootflags`,`mount`,`switch_root /sysroot /sbin/init`,`/sbin/init`,`blkid` | PARTIAL |
| rootfs in `userdata` (not proven) / Dynamic `super`+`metadata`+dynamic `system`/`vendor`/`product`/`odm`/`system_ext` + `cache`/`boot`/`vendor_boot`/`init_boot`/`dtbo`/`vbmeta` | **respect; not change; `super`+dynamic UNPROVEN for A; rootfs location not `userdata`-assumed; `pmOS_root` label** |
| microSD required | UNPROVEN; **not introduced**; not blocked if optional |
| `CONFIG_BLKMAP` kernel vs U-Boot `CONFIG_BLKMAP` | distinct |
| **B.1 ABL→U-Boot** vs **B U-Boot→ESP** vs **A ABL→kernel** | separate; not conflated |
| runtime on sweet; sweet ABL; `PASS` | UNPROVEN |
| **Final Q native A no U-Boot+systemd-boot** | **UNPROVEN** |

## 11. Remaining blockers

1. **No sweet ABL source + no byte-verified sweet `boot`/`vendor_boot`/`init_boot`/`dtbo`/`vbmeta` + no runtime**; `kernel=uefi`; `orange`,`Flags=0`,AVB not proof.
2. **`vmlinuz.efi` vs Android raw kernel**: `vmlinuz.efi` PE/COFF EFI-stub; Android `kernel`=raw `Image`/`Image.gz`; `Image.gz`/`Image` separate, conversion provenance not proven; `CONFIG_EFI_STUB` B.
3. **`CONFIG_CMDLINE*` actual** + sweet ABL append + `root=`; `CONFIG_ANDROID_BOOT_*`.
4. **DTB/DTBO**: `dtbo`+`vbmeta`+`qcom,board-id`+`DtboNeed`+overlay+`__symbols__`,`AVB dtbo mismatch`,`DtboNeed=FALSE`,`appended_dtb`,`CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`,`CONFIG_OF_*`; sweet `dtbo` not read; no rebuild.
5. **AVB** sweet `vbmeta`,`dtbo`,`boot`,`orange`,`flash.locked=0`,`Flags=0`,AVB mismatch; no flash.
6. **initramfs** size + `ramdisk`/`vendor_ramdisk`+`vendor_boot`,`CONFIG_RD_*`,firmware/module proof; no modify.
7. **rootfs + Dynamic `super`**: `pmOS_root` sweet; `userdata` not proven; `super`+dynamic `system`/`vendor`/`product`/`odm`/`system_ext`,`metadata`,`cache`,`userdata`; `root=`+`rootfstype`,`rootwait`,`mount`,`switch_root`; **`super` not changed; `userdata` not written.**
8. **A vs B blockers**; **`CONFIG_ANDROID_BOOT_IMAGE` not sweet-A proof**; B.1/B.2/MAP-01 blockers.
9. **No runtime, no new build, no clone, no device.**

## 12. Final recommendation

**Q: "Can sweet use native Android `boot.img` path for UT without U-Boot + systemd-boot?"** → **UNPROVEN.**

- **A has fewer components** and sweet native Android `boot` + header v2 + UT-old + pmOS-old suggest possibility.
- **Not VERIFIED:** no sweet ABL + no byte + no runtime + **`vmlinuz.efi`≠Android kernel (but `Image.gz` separate; not proven)** + DTB/DTBO + AVB + cmdline + initramfs + **rootfs + Dynamic `super` + `pmOS_root` + `userdata` not proven** + no `device-xiaomi-sweet`.
- **Not BLOCKED-hard** unless a concrete incompatibility (e.g. `vmlinuz.efi` passed as kernel, `AVB dtbo` mismatch) is confirmed; here blockers are **unproven**, not definite.
- **No claim `PASS`.** Not recommending adopting A as verified. Not implementing. Not starting MAP-02/B.3.

**Final answer: UNPROVEN.**

## Confirmations
- **No repo file modified; read-only; no new clone/download; no new build; no `dd`; no flash/reboot; no device partition; no wipe/format; no partition change; no boot-image/DTB/DTBO/kernel/initramfs modification; no commit/push.**
- **No `userdata`/`super`/`dtbo`/`vbmeta`/`cache`/`boot`/`vendor_boot`/`init_boot` changed; Dynamic Partitions respected.**
- **Kernel v7.2 `fd78d179…` + `c260b3af…` + LLVM 18.1.3 + `7.1.0-sm7150+` + `out-v7.2-gh-run-46276478812` + `vmlinuz.efi` + sweet DTB + U-Boot `f8c04469…` + systemd `db11bab…` + all pins unchanged.**
- **Only `~/MAP-01A-ANDROID-BOOT-IMAGE-VERIFICATION.md` created (outside repo).** STOP; no MAP-02; no B.3.

## Read-only artifact check (this session, after report)
`out-v7.2-gh-run-46276478812` NOT present locally; `out/` empty; no `vmlinuz.efi`,`Image.gz`,`Image`,`dtb` byte-read now.
- `vmlinuz.efi` **PE/COFF ARM64 EFI-stub**: proven mechanism (`objdump coff-arm64`,`file PE32+`,`Magic 020b`; `scripts/efi-verify.sh`,`scripts/verify-artifacts.sh`) + `scripts/build-kernel.sh`; **not** byte-read of `out-v7.2-gh-run-46276478812`.
- `Image.gz` raw kernel: `scripts/build-kernel.sh` output; **not** byte-read here; not proven Android-payload runtime.
- `sm7150-xiaomi-sweet.dtb` sweet: source `sm7150-mainline/linux` v7.2 + U-Boot; **not** byte-read of `out-v7.2-gh-run-46276478812`.
**Final Q remains UNPROVEN.** no modify; no clone; no build; no commit/push.
