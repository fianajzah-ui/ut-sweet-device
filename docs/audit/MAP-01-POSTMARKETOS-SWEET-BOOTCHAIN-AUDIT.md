# MAP-01 — PostmarketOS Sweet Partition & Bootchain Mapping

Target: Xiaomi Redmi Note 10 Pro (`sweet`, SM7150-AC / Snapdragon 732G).
Objective: establish actual pmOS sweet partition layout + boot chain from existing sources. NOT UT adaptation.

Mode: **READ-ONLY**. No source/config modify. No clone/download new repos. No build. No flash/reboot. No device partition access. No commit/push. No implement. No B.3. No MAP-02. No `PASS` without evidence.

## Sources inspected (existing, read-only; no new clone)

- `~/ut-sweet-device-push` (UT repo, read-only; `d7ec44a` older) — `docs/audits/PMOS_SWEET_BASELINE_MIGRATION.md`, `docs/audits/PMOS_UBOOT_BOOTCHAIN_AUDIT.md`, `docs/audits/PMOS_*`, `docs/01-ARSITEKTUR.md`, `configs/*`.
- `nura/pmaports` (local clone `94b38592…`; read-only) — `device/community/device-qcom-sm7150/{APKBUILD,deviceinfo}` (`deviceinfo_boot_filesystem="fat32"`, `deviceinfo_rootfs_image_sector_size="4096"`, `deviceinfo_flash_method="fastboot"`, arch `aarch64`, codename `qcom-sm7150`, manufacturer `Qualcomm`); **no `device-xiaomi-sweet`, no `u-boot`, no `tauchgang`**; `device/community/firmware-xiaomi-sweet`.
- `sm7150-mainline/u-boot@tauchgang` `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` (local pinned clone; read-only) — `configs/qcom_defconfig`, `configs/tauchgang.config`, `board/qualcomm/qcom-phone.{config,env}`, `arch/arm/mach-snapdragon/board.c`, `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts`, `sm7150.dtsi`, `sm7150-xiaomi-common.dtsi`, `systemd-boot` refs.
- pmOS `sm7150-mainline/pmaports`, `pmaports@generic`, `device-qcom-sm7150`, `systemd-boot`, `mkinitfs`, `boot-deploy`, `firmware-xiaomi-sweet` — cited in existing audits; **not** newly cloned; **not** byte-verified here. **`sm7150-mainline/pmaports` not locally inspected.**

**No sweet-specific pmOS image downloaded; no actual pmOS sweet runtime; no device partitions read.** Canonical pmOS sweet device package not available in inspected local repos. pmOS references are **doc/source-level**, not proof on this sweet unit.

## Evidence classification
`VERIFIED` = direct source/config evidence in inspected files. `PARTIAL` = some dependency proven. `UNPROVEN` = insufficient evidence. `BLOCKED` = key dependency missing/conflicting. (Not `PASS`.)

---

## 1. Executive summary

pmOS sweet in the inspected evidence uses **mainline Linux + UFS + firmware**, with a **post-ABL second-stage U-Boot** and **ESP + systemd-boot** in the newer `pmaports@generic` SM7150 migration. There is a **not-fully-reconciled** split in recorded evidence: **older Kanishka sweet** = Android `boot` kernel + pmOS rootfs, no U-Boot/systemd-boot; **newer pmOS SM7150 generic** = U-Boot second stage + `boot`/`cache`(ESP) + `userdata`, U-Boot `bootefi bootmgr`. **No `device-xiaomi-sweet`, no sweet partition GPT, no `BootOrder`, no byte-verified ESP contents, no runtime, no `pmOS_boot`+`pmOS_root` two-partition proof** in inspected local sources.

**Actual pmOS sweet partition map + boot chain: PARTIAL, not `PASS`.** Naming/location of ESP + rootfs + precise `mkinitfs` + `rootfstype` + `fstab` + `BootOrder` + `/ubootefi.var` + whether `pmOS_root` vs `userdata` + `pmOS_boot` are used = **UNPROVEN**. SM7150 family support ≠ sweet-specific.

## 2. Actual partition map (MAP-01.1)

Physical vs logical not fully separable from inspected source; no device GPT read. Precise sizes/order not proven.

| Partition | pmOS purpose (evidence) | Source | Status |
|---|---|---|---|
| `boot` | **sweet older**: Android boot image kernel payload; **SM7150-U-Boot**: Android-boot-wrapped U-Boot (`kernel`=gzip raw U-Boot + sweet DTB) second-stage; `ABL→boot`. (Not Android kernel in new-gen.) | `PMOS_UBOOT_BOOTCHAIN_AUDIT` §7; `PMOS_SWEET_BASELINE` L159/162; pmOS edge `sm7150-generic-migration`; U-Boot `qcom-phone.env` | PARTIAL |
| `cache` | **SM7150-U-Boot**: boot partition / **ESP FAT32** (systemd-boot + kernel + initrd + DTB); `deviceinfo_boot_filesystem="fat32"`. **not necessarily `cache` for sweet** | pmOS edge; `PMOS_SWEET_BASELINE` L159; `device-qcom-sm7150/deviceinfo` | PARTIAL |
| `userdata` | **root filesystem** (pmOS rootfs `pmOS_root`, or pmOS generic rootfs; **not** necessarily `pmOS_boot`+`pmOS_root` split). `userdata` not created/modified. U-Boot `blkmap` maps `userdata`. | `PMOS_SWEET_BASELINE` L160; `qcom-phone.env preboot`; `userdata_start/size` | PARTIAL |
| `pmOS_boot` | classic pmOS FAT boot partition (non-sweet generic; not proven sweet-U-Boot new-gen) | pmOS classic; **not in sweet evidence** | UNPROVEN |
| `pmOS_root` | rootfs ext4/f2fs label (`pmOS_root`); rootfs image; not partition name necessarily. (Our UT uses `pmOS_root`.) | pmOS classic; `PMOS_*`; target repo `configs` | PARTIAL |
| `pmOS_system` | (not shown) | — | UNPROVEN |
| `super`,`system`,`vendor`,`product`,`odm`,`system_ext`,`metadata`,`vendor_boot`,`init_boot`,`dtbo`,`vbmeta`,`misc`,`recovery`,`boot_a/b`,`userdata` | Android physical + logical/dynamic; **not modified**; pmOS sweet not proven to keep/remove all | `docs/00-KEBIJAKAN-TIDAK-FLASH.md`,`AVB_*`,`DTBO_*`; sweet DTS not layout | UNPROVEN/PARTIAL |
| dynamic/logical | `super` contains `system`,`vendor`,`product`,`odm`,`system_ext` on Android; pmOS sweet actual removal not proven | generic Android; `AVB_*` | UNPROVEN |

No `device-xiaomi-sweet` partition map; no `fstab` in inspected pmOS sweet source; no device GPT. **not** infer from generic Qualcomm/Android.

## 3. Boot sequence diagram

**(A) pmOS SM7150-U-Boot generic (doc/source level, `PARTIAL`, NOT runtime/sweet-specific):**
```
Xiaomi ABL (proprietary)
  → Android boot image on `boot`
      payload "kernel" = gzip(raw U-Boot) + sweet DTB   [mkbootimg v0; not Android kernel]
  → U-Boot Tauchgang (qcom_defconfig + tauchgang + qcom-phone + olddefconfig; `CONFIG_*`)
      `preboot`: `scsi scan`; `part start/size scsi 0 userdata ...`;
                 `blkmap create root`; `blkmap map root … linear scsi 0 …`
      `bootcmd=bootefi bootmgr`
  → EFI System Partition FAT32 (ESP)  [pmOS SM7150: `cache`; not proven sweet-U-Boot location]
      systemd-boot `EFI/boot/BOOTAA64.EFI` / `EFI/systemd/...`;
      `loader/loader.conf`; `loader/entries/*.conf`
  → systemd-boot loads kernel EFI + initrd + DTB
  → Linux + initramfs (mkinitfs; BLS `initrd`)
  → rootfs discovery + mount `/sysroot` + `switch_root`
  → pmOS userspace (`pmOS_root` on `userdata`; not pmOS as UT rootfs)
```

**(B) pmOS sweet older Kanishka (`PARTIAL`, NOT U-Boot/systemd-boot):**
`ABL → Android boot.img kernel → initramfs → rootfs pmOS`. **Not** proof of new-gen pmOS sweet.

## 4. U-Boot to kernel handoff (MAP-01.2 + MAP-01.3 + MAP-01.4)

**MAP-01.2 U-Boot impl + config:** `sm7150-mainline/u-boot@tauchgang` `f8c04469…`; `qcom_defconfig` (+`tauchgang`+`qcom-phone`+`olddefconfig`); `CONFIG_ARCH_SNAPDRAGON`,`CONFIG_CLK_QCOM_SM7150`,`CONFIG_PINCTRL_QCOM_SM7150`,`CONFIG_UFS`,`CONFIG_QCOM_UFS`,`CONFIG_PHY_QCOM_QMP_UFS`,`CONFIG_FIT`,`CONFIG_BOOTSTD_FULL`,`CONFIG_BLKMAP`,`CONFIG_CMD_BLKMAP`,`CONFIG_EFI_LOADER`,`CONFIG_CMD_BOOTEFI`,`CONFIG_CMD_BOOTEFI_BOOTMGR`,`CONFIG_BOOTMETH_EFILOADER`,`CONFIG_BOOTMETH_EFI_BOOTMGR`,`CONFIG_ANDROID_BOOT_IMAGE`,`CONFIG_SCSI`,`CONFIG_BLK`,`CONFIG_CMD_SCSI`,`CONFIG_CMD_UFS`,`CONFIG_QCOM_RPMH`,`CONFIG_DM_REGULATOR_QCOM_RPMH`,`CONFIG_PMIC_QCOM`,`CONFIG_SPMI_MSM`,`CONFIG_QCOM_COMMAND_DB`,`CONFIG_ENV_USE_DEFAULT_ENV_TEXT_FILE`,`CONFIG_ENV_DEFAULT_ENV_TEXT_FILE="board/qualcomm/qcom-phone.env"`. **`qcom-phone.env`**: `bootdelay`,`bootretry`,`preboot`,`bootcmd=bootefi bootmgr`,`menucmd`,`bootmenu_*`,`fastboot`,`serial_gadget`,`ums`,`button_cmd_*`. `qcom_defconfig` `CONFIG_DEFAULT_DEVICE_TREE="qcom/sdm845-db845c"`. **`CONFIG_ANDROID_BOOT_IMAGE=y` ≠ ABL needs it; ≠ kernel-from-ABL; `CONFIG_CMD_ABOOTIMG` not set.** `CONFIG_FIT=y` ≠ sweet FIT. `CONFIG_ANDROID_BOOT_IMAGE`=U-Boot reads Android image (separate from ABL→U-Boot). Not sweet runtime. Status `PARTIAL`.

**MAP-01.3 EFI handoff:** U-Boot **provides EFI** (`CONFIG_EFI_LOADER`,`CONFIG_CMD_BOOTEFI`,`CONFIG_CMD_BOOTEFI_BOOTMGR`,`CONFIG_BOOTMETH_EFI_BOOTMGR`,`CONFIG_BOOTSTD_FULL`) + `bootefi bootmgr`. **EFI boot manager**: pmOS **systemd-boot** `BOOTAA64.EFI`; `loader/loader.conf`; `loader/entries/*.conf`. `bootefi bootmgr` does NOT freely scan all partitions: reads `BootNext/BootOrder/Boot####`; `EFI_NOT_FOUND` if no `BootOrder`; fallback `/EFI/BOOT/BOOTAA64.EFI` only when load option device-path has no filename; EFI vars may be `/ubootefi.var` on ESP if `CONFIG_EFI_VARIABLE_FILE_STORE`. `BootOrder/Boot####/ubootefi.var` **UNPROVEN** (not read). systemd-boot reads `loader/loader.conf`+entries. Status `PARTIAL`. (ABL→U-Boot separate from U-Boot→EFI.)

**MAP-01.4 Kernel + DTB:** kernel **EFI stub** `vmlinuz.efi` (`vmlinuz`+EFI stub); `systemd-boot` `linux`+`initrd`; **DTB separate** `devicetree` (BLS) → `sm7150-xiaomi-sweet.dtb`; OR DTB via `fdtfile` + U-Boot FDT/external-FDT/`/chosen`. **sweet-specific DTB**: `qcom/sm7150-xiaomi-sweet` `xiaomi,sweet`+`qcom,sm7150`, `sm7150-xiaomi-sweet.dtb`; `CONFIG_DEFAULT_DEVICE_TREE`,`CONFIG_OF_UPSTREAM`,`CONFIG_OF_UPSTREAM_VENDOR="qcom"`,`CONFIG_OF_UPSTREAM_BUILD_VENDOR`,`board.c configure_env fdtfile=qcom/sm7150-xiaomi-sweet.dtb`,`get_cmdline`,`board_fdt_blob_setup`. **Not** embedded in kernel; **not** appended; **not** pmOS-kernel DTB reused as U-Boot DTB; **not** ABL DTBO proof. Kernel DTB (`sm7150-xiaomi-sweet.dtb` from kernel v7.2) **separate** from U-Boot DTB. pmOS actual `devicetree` line **not byte-verified**. Status `PARTIAL`.

## 5. Initramfs (MAP-01.5)

- Format pmOS **mkinitfs** (initramfs; pmOS mkinitfs/systemd; not necessarily compressed cpio; pmOS actual `initrd` not byte-read).
- Location **ESP** (`initrd` BLS on `cache`/ESP) in SM7150-U-Boot; older pmOS `boot.img` ramdisk; not byte-verified sweet-U-Boot.
- `systemd-boot` BLS `initrd`. U-Boot `CONFIG_SAVE_PREV_BL_INITRAMFS_START_ADDR`.
- cmdline supplied by `systemd-boot` `options` + `root=` + `rootfstype=` + `rootwait`, not `CONFIG_BOOTARGS` only; `get_cmdline()` reads `/chosen/bootargs`; `board.c`.
- root discovery pmOS uses **`pmOS_root`**; `rootfstype=ext4`,`rootwait`,`root=LABEL=...` (not proven exact `root=` string in pmOS sweet-U-Boot; our UT uses `root=LABEL=pmOS_root`). `pmOS_boot`. Not proven `root=/dev/...`.
- mount `/sysroot`, `switch_root`.

Status `PARTIAL`.

## 6. Rootfs discovery + mounting (MAP-01.6)

- `userdata` rootfs pmOS; `pmOS_root` label; `userdata` `pmOS_root`.
- `preboot` `blkmap` `userdata` + `blkmap0` **internal U-Boot only**; NOT Linux block device.
- **`blkmap` NOT automatically passed to Linux; not proof `root=LABEL=pmOS_root`.**
- `bootefi`→kernel→initramfs→Linux must find root separately.
- rootfs storage = `userdata` pmOS (not `cache`/ESP `boot`).
- `userdata` not changed.
- pmOS actual `fstab`, `rootfstype`, `root=` string, `pmOS_boot`+`pmOS_root`, `switch_root`, `mkinitfs` exact **not in inspected local source**.

**UNPROVEN.**

## 7. Evidence references

(URL/repo, commit, file path, relevant entries; what proven.)

| # | Source | Rev | Path / symbol | Proves | Status |
|---|---|---|---|---|---|
| 1 | `~/ut-sweet-device-push` (UT; read-only) | `d7ec44a` | `docs/audits/PMOS_SWEET_BASELINE_MIGRATION.md` L159/160/162,L317/331/333,L421/424/425,L505 | `boot`/`cache`ESP/`userdata`; `preboot blkmap`; `bootefi bootmgr`; `BootOrder`;`/ubootefi.var`; systemd-boot; mkinitfs; `pmOS` vs UT rootfs; not runtime | PARTIAL |
| 2 | `~/ut-sweet-device-push` | `d7ec44a` | `docs/audits/PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §7/8,L217,L233,L24/34-44,L70/150/179/195/225/265/305-346 | Android-boot-wrapped U-Boot; `mkbootimg`; not FIT; `boot`+`cache`ESP;`userdata`; `bootefi bootmgr`; `BootOrder`; `CONFIG_*`; no runtime; `u-boot-sm7150-xiaomi-sweet.img`; `CONFIG_ANDROID_BOOT_IMAGE`; `CONFIG_CMD_ABOOTIMG` not set; pmOS `sm7150-mainline/pmaports` `device-qcom-sm7150` `systemd-boot` `boot-deploy` `mkinitfs` `firmware-xiaomi-sweet`; `sm7150-mainline/pmaports` not cloned here | PARTIAL |
| 3 | `nura/pmaports` | `94b38592…` | `device/community/device-qcom-sm7150/APKBUILD`,`deviceinfo` | `deviceinfo_boot_filesystem="fat32"`,`rootfs_image_sector_size=4096`,`flash_method=fastboot`,`arch=aarch64`,`codename=qcom-sm7150`,`manufacturer=Qualcomm`; no sweet device; no u-boot pkg | PARTIAL |
| 4 | `nura/pmaports` | `94b38592…` | `device/community/firmware-xiaomi-sweet/APKBUILD` | `firmware-xiaomi-sweet`,`sm7150-mainline/firmware-xiaomi-sweet`, pinned commit; firmware only | VERIFIED(firmware only) |
| 5 | `sm7150-mainline/u-boot@tauchgang` | `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | `configs/qcom_defconfig`,`configs/tauchgang.config`,`board/qualcomm/qcom-phone.config`,`board/qualcomm/qcom-phone.env`,`qcom-phone.env preboot/bootcmd`,`CONFIG_*` | U-Boot impl + config + `blkmap`+`bootefi bootmgr`+`CONFIG_ANDROID_BOOT_IMAGE`+`CONFIG_FIT`+EFI; `CONFIG_DEFAULT_DEVICE_TREE=qcom/sdm845-db845c`; `CONFIG_EFI_VARIABLE_FILE_STORE`; no sweet defconfig | PARTIAL |
| 6 | `sm7150-mainline/u-boot@tauchgang` | `f8c04469…` | `arch/arm/mach-snapdragon/board.c` `board_fdt_blob_setup`,`configure_env`,`get_cmdline`; `CONFIG_OF_UPSTREAM*`,`CONFIG_OF_BOARD_SETUP`,`CONFIG_USE_PREBOOT` | external FDT; `fdtfile=qcom/sm7150-xiaomi-sweet.dtb`; `/chosen/bootargs`; not runtime; no sweet board | PARTIAL |
| 7 | `sm7150-mainline/u-boot@tauchgang` | `f8c04469…` | `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts`,`sm7150.dtsi`,`sm7150-xiaomi-common.dtsi` | `xiaomi,sweet`+`qcom,sm7150`,`qcom,sm7150-xiaomi-sweet`,`ufs_mem_hc`,`ufs_mem_phy`,chosen; sweet DTB; `CONFIG_DEFAULT_DEVICE_TREE` can point; not runtime | VERIFIED(source DTS) |
| 8 | pmOS `sm7150-mainline/pmaports`,`pmaports@generic`,`device-qcom-sm7150`,`systemd-boot`,`mkinitfs`,`boot-deploy`,`firmware-xiaomi-sweet` | per audit | (cited; not newly cloned/verified) | pmOS SM7150-U-Boot design | UNPROVEN(local) |
| 9 | postmarketOS edge `2025-03-09 sm7150-generic-migration` | 2025-03-09 | article | U-Boot second stage; `boot` U-Boot-as-kernel; `cache` ESP; not sweet runtime | PARTIAL |
| 10 | `sm7150-mainline/u-boot` release `2025-12-02` | `2025-12-02`/`f8c04469…` | `u-boot-sm7150-xiaomi-sweet.img`,626688B,sha256`56ee9de8…` | artifact exists metadata; not byte-read | PARTIAL |
| 11 | `systemd/systemd@v255` | `db11bab38ccf1ed257f310d29070843d4c58ea01` | `elf2efi.py`,`systemd-bootaa64.efi`,`loader/loader.conf`,`loader/entries`,`devicetree` | systemd-boot PE/COFF ARM64; BLS; not pmOS sweet | VERIFIED(systemd) |

**`device-xiaomi-sweet` not present** in inspected `nura/pmaports`. **Xiaomi ABL proprietary.** **No `BootOrder`/`ubootefi.var`.** **No byte-read of `u-boot-sm7150-xiaomi-sweet.img`.** **No runtime.**

## 8. VERIFIED / PARTIAL / UNPROVEN / BLOCKED matrix

| Area | Status |
|---|---|
| sweet identity `xiaomi,sweet`+`qcom,sm7150`, SM7150-AC | VERIFIED(source DTS) |
| U-Boot Tauchgang pin + `qcom_defconfig`+`tauchgang`+`qcom-phone`+order + `CONFIG_*` | PARTIAL |
| UFS + `qcom,sm7150-ufshc` + `qcom,sm7150-qmp-ufs-phy` node + `CONFIG_QCOM_UFS`+`CONFIG_PHY_QCOM_QMP_UFS` | PARTIAL |
| sweet firmware repo `firmware-xiaomi-sweet` | VERIFIED(firmware only) |
| sweet-specific DTB `sm7150-xiaomi-sweet.dtb` source + compile | VERIFIED(source DTS; not runtime) |
| pmOS SM7150 U-Boot second stage + Android-boot-wrapped U-Boot | PARTIAL |
| `CONFIG_ANDROID_BOOT_IMAGE=y` (U-Boot reads Android) vs ABL→U-Boot | PARTIAL |
| `CONFIG_ANDROID_BOOT_IMAGE` required for proposed U-Boot→ESP path | UNPROVEN/not required (shown NOT for U-Boot→kernel; not sweet ABL) |
| `boot` partition = U-Boot | PARTIAL |
| `cache` = ESP FAT32 | PARTIAL(pmOS SM7150; not sweet-U-Boot-verified) |
| ESP contains `BOOTAA64.EFI`+`loader`+`vmlinuz.efi`+`initrd`+`devicetree` | PARTIAL |
| `bootefi bootmgr` + `CONFIG_EFI_LOADER`+`CONFIG_CMD_BOOTEFI_BOOTMGR` | PARTIAL |
| `BootNext/BootOrder/Boot####`,`/ubootefi.var`,`CONFIG_EFI_VARIABLE_FILE_STORE`,`EFI_NOT_FOUND`,`/EFI/BOOT/BOOTAA64.EFI` fallback | PARTIAL(source; runtime UNPROVEN) |
| kernel `vmlinuz.efi` EFI stub | PARTIAL |
| DTB separate `devicetree` `sm7150-xiaomi-sweet.dtb` vs `fdtfile`/external FDT | PARTIAL |
| DTB embedded/appended | UNPROVEN/not shown |
| pmOS initramfs mkinitfs + BLS `initrd` | PARTIAL |
| cmdline `options`+`root=`+`rootwait`,`/chosen/bootargs`,`get_cmdline` | PARTIAL |
| `blkmap` `userdata` `blkmap0` U-Boot-only + `userdata_start/size` | PARTIAL(source; NOT Linux device) |
| `blkmap`→Linux automatically | BLOCKED/UNPROVEN |
| rootfs `userdata` + `pmOS_root` | PARTIAL |
| `pmOS_boot`+`pmOS_root` split | UNPROVEN |
| rootfstype + `root=` exact + `fstab` + `switch_root` | UNPROVEN |
| `cache`/ESP vs `userdata`/rootfs distinct | PARTIAL |
| physical vs logical `super`+dynamic `system`/`vendor`/`product`/`odm`/`system_ext` | UNPROVEN(sweet pmOS) |
| no `device-xiaomi-sweet`, no sweet partition GPT | BLOCKED(local evidence) |
| runtime on sweet / `BootOrder` runtime | UNPROVEN |
| **overall MAP-01** | **PARTIAL** (not `PASS`) |

## 9. Remaining unknowns

1. Actual pmOS sweet partition table (names, sizes, GPT order, `boot`/`cache`/`userdata` rest, dynamic `super`, `pmOS_boot`+`pmOS_root`, `boot_a/b`).
2. Whether sweet-U-Boot pmOS uses `cache` ESP or other; `BootOrder`/`Boot####`/`BootNext`,`/ubootefi.var`,`CONFIG_EFI_VARIABLE_FILE_STORE`, `EFI_NOT_FOUND`,`/EFI/BOOT/BOOTAA64.EFI` runtime.
3. Exact byte content of `u-boot-sm7150-xiaomi-sweet.img` + `u-boot-nodtb.bin.gz+dtb` + `mkbootimg` args + ABL sweet accept + AVB/DTBO.
4. Exact pmOS `mkinitfs` + `root=`+`rootfstype=`+`rootwait`+`fstab`+`switch_root` + `pmOS_root` label + `userdata` root device runtime.
5. `BootOrder` written at install vs fallback; `systemd-boot` pin in pmOS.
6. `CONFIG_DEFAULT_DEVICE_TREE` vs `fdtfile` vs BLS `devicetree` interplay at runtime; `kernel=uefi`.
7. `CONFIG_ANDROID_BOOT_IMAGE` actual need on sweet-U-Boot pmOS.
8. No `device-xiaomi-sweet` locally + no `sm7150-mainline/pmaports` local inspect.
9. No runtime + no sweet hardware proof (see B.2 pm6150 gap).

## Final status

**PARTIAL.** Not `PASS`, not `VERIFIED`. pmOS SM7150 U-Boot+ESP design `PARTIAL`; sweet `UNPROVEN`; partition map `PARTIAL`; BLKMAP→Linux `BLOCKED`; no new evidence fabricated. No source modified; no new clone; no build; no flash; no device; no commit/push. **STOP. Wait for review before MAP-02.**
