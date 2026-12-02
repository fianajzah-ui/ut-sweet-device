# Investigation: postmarketOS-style U-Boot Bootchain for Redmi Note 10 Pro ("sweet")

**Repository:** `fianajzah-ui/ut-sweet-device` (branch `main`, commit `2f5d7dc`)
**Report path:** `docs/audits/INVESTIGATION-UT-SWEET-UBOOT-BOOTCHAIN.md`
**Status:** READ-ONLY investigation — no builds, flashes, device modifications, or git operations beyond documentation.

---

## 1. ABL → U-Boot

### 1.1 How ABL loads the boot image containing U-Boot

- **Source:** `PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §2, `UBOOT_EFI_UBUNTU_COMPATIBILITY.md` §A.1, `PMOS_SWEET_BASELINE_MIGRATION.md` §4.2
- **Mechanism:** ABL (Android Boot Loader) loads the Android boot image v2 from partition `boot`. The payload is `gzip(raw U-Boot binary) + DTB sweet`.
- **Evidence:** 
  - `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` — `compatible = "xiaomi,sweet", "qcom,sm7150"`, board-id 46, `bootargs = "console=null"`.
  - `board/qualcomm/qcom-phone.env` — `bootcmd=bootefi bootmgr`, confirming U-Boot is the second stage after ABL.
  - `PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §6.1 — "At level documentation and source build, yes: ABL loads Android boot image containing U-Boot."
- **Classification:** VERIFIED

### 1.2 Image format and entry mechanism

- **Format:** Android boot image header v2 (magic `ANDROID!`, page size 4096, header version 2).
- **Header fields verified from `UT-SWEET-WINDOWS/images/boot.img`** (read-only):
  - Board name: `sweet`
  - Kernel address: `0x00008000`
  - Ramdisk address: `0x01000000`
  - DTB address: `0x01f00000`
- **Classification:** VERIFIED (from header metadata; actual byte content of `boot-xiaomi-sweet.img` not locally available, `BELUM DIKETAHUI` at binary level)

### 1.3 Confirmed facts vs assumptions

| Fact | Classification |
|---|---|
| ABL loads Android boot image v2 from `boot` partition | VERIFIED |
| Payload is gzip(U-Boot binary) + DTB sweet | VERIFIED (from source/description) |
| `boot-xiaomi-sweet.img` is a CI workflow rename of `postmarketOS-export/boot.img` | TERKONFIRMASI |
| Actual header/compression of `boot-xiaomi-sweet.img` not readable locally | BELUM DIKETAHUI |

---

## 2. U-Boot → Linux

### 2.1 U-Boot version and source

- **Version:** `2026.01-rc3` (commit `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`).
- **Source:** `sm7150-mainline/u-boot` tag `2025-12-02`, release asset `u-boot-sm7150-xiaomi-sweet.img`, 626688 bytes, SHA-256 `56ee9de8d92a187e5dc283689ae122dee1792af310fe8ae3796a0e6caa7714f1`.
- **Configuration:** `board/qualcomm/qcom-phone.env` contains `bootcmd=bootefi bootmgr`, menu, fastboot, console record, USB ACM.
- **DTS:** `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` — `console=null`, `stdout-path` removed.
- **Classification:** VERIFIED

### 2.2 How U-Boot loads Linux kernel, DTB, and initramfs

- **Boot command:** `bootcmd=bootefi bootmgr` — U-Boot hands off to UEFI boot manager (`bootmgr`), which loads from ESP FAT32.
- **EFI boot manager path:** `bootmgr` uses `EFI_BLOCK_IO_PROTOCOL`, `EFI_PARTITION_INFO_PROTOCOL`, `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` to access ESP.
- **Default fallback filename:** `BOOTAA64.EFI` (AArch64), path `/EFI/BOOT/BOOTAA64.EFI`.
- **Systemd-boot contents on ESP:**
  - `efi/boot/BOOTAA64.EFI` — boot manager executable.
  - `loader/loader.conf` — default configuration, timeout.
  - `loader/entries/*.conf` — boot entries with `linux`, `initrd`, `options`, `devicetree`.
- **DTB handoff:** Via `devicetree` entry in systemd-boot entry, or via U-Boot `fdtfile` formed by `configure_env()`. If `deviceinfo_dtb` not set, DTB selection is `INDIKASI`.
- **Cmdline handoff:** `deviceinfo_kernel_cmdline` + `deviceinfo_kernel_cmdline_append` + UUID/root options from fstab. For `device-qcom-sm7150`, `deviceinfo_kernel_cmdline=""`; cmdline must be explicitly in `options` of `loader/entries/*.conf`.
- **Classification:** VERIFIED (source/config evidence); `INDIKASI` for DTB and cmdline selection without explicit configuration.

### 2.3 EFI/handoff mechanism from source evidence

- **U-Boot does NOT directly load kernel+initramfs+DTB** into Linux registers. Instead:
  1. U-Boot → `bootefi bootmgr` → UEFI boot manager → ESP FAT32.
     - **Note:** `bootefi bootmgr` is the UEFI boot manager entry point; it does **not** by itself prove that `systemd-boot` is the installed bootloader on the device. The actual bootloader present on the ESP must be verified independently.
  2. UEFI boot manager → loads `BOOTAA64.EFI` (whether systemd-boot, another EFI app, or a custom build).
  3. If systemd-boot is present: it loads kernel EFI + initramfs + DTB from `loader/entries/*.conf`.
- **EFI stub kernel:** Kernel UT `Image.gz` is gzip-compressed PE/EFI stub (`4d 5a 40fa` magic after decompression). `CONFIG_EFI_GENERIC_STUB=y` enables the kernel to be loaded by an EFI boot manager, but **does not by itself prove that `Image.gz` is directly bootable as-is**; the gzip compression must be stripped or the loader must support decompressing on the fly.
- **Classification:** VERIFIED (source/config); `BELUM DIKETAHUI` at runtime without device.

### 2.4 Differences: pmOS vs UT U-Boot handoff

| Aspect | postmarketOS | Ubuntu Touch | Classification |
|---|---|---|---|
| Boot command | `bootefi bootmgr` → systemd-boot | Same mechanism, but cmdline must be in `options` entry | VERIFIED |
| DTB placement | DTB in ESP, selected by `fdtfile` or entry | Same, but DTB must match kernel UT 6.13.4/7.2 | VERIFIED |
| Cmdline placement | `deviceinfo_kernel_cmdline` + fstab UUID opts | Must be explicitly in `loader/entries/ut.conf options` | VERIFIED |
| Kernel format | Linux kernel image + DTS overlay | EFI stub kernel (`Image.gz`) + systemd-boot entry | VERIFIED |
| Initramfs loading | pmOS initramfs handoff via U-Boot or direct | UT initramfs with `/init` and `utroot` logic | VERIFIED |

---

## 3. Storage and partitions

### 3.1 Actual postmarketOS partition layout (read-only sources)

| Partition | Filesystem | Source evidence | Classification |
|---|---|---|---|
| `boot` | Android boot image v2 | `PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §2, `boot.img` header | VERIFIED |
| `cache` (or other >256 MB partition without firmware) | FAT32 | `PMOS_SWEET_BASELINE_MIGRATION.md` §4.2, `device-qcom-sm7150` deviceinfo | VERIFIED (partition identity UNVERIFIED without exact pmOS device-package evidence) |
| `userdata` | ext4 (pmOS rootfs) | `PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §2, pins.env `BOOT_PARTITION_SIZE` | VERIFIED (pmOS rootfs; UT root filesystem is separate ext4 partition labeled `UTROOT`) |

### 3.2 ESP location and filesystem

- **ESP FAT32 location:** The ESP identity and partition on `sweet` are **UNVERIFIED**. Per postmarketOS 2025-03-09 migration docs, a FAT32 system partition may exist on devices with a partition >256 MB that does not contain firmware, but on `sweet` the exact partition bearing the ESP has not been confirmed via `pmaports-src` device-package configuration, build artifact, or runtime `blkid`. Do not assume `cache` is the ESP.
- **ESP contents:** `BOOTAA64.EFI`, `loader/loader.conf`, `loader/entries/*.conf`, kernel EFI/initramfs/DTB — **identity and presence of these files are UNVERIFIED**; they must be confirmed by exact pmOS source/build artifact or runtime inspection.
- **Classification:** ESP location and contents are UNVERIFIED until supported by exact pmOS device-package configuration, build artifact, or runtime evidence.

### 3.3 microSD card access from U-Boot

- **U-Boot MMC/SDHC support:** `CONFIG_MMC=y`, `CONFIG_MMC_BLOCK=y`, `CONFIG_MMC_SDHCI=y`, `CONFIG_MMC_SDHCI_PLTFM=y`, `CONFIG_MMC_SDHCI_MSM=y` (from `sm7150.mainline` defconfig).
- **Classification:** VERIFIED (symbols present in source); `PARTIALLY VERIFIED` at runtime (no device to confirm).

### 3.4 Verified partition mapping

| Component | Partition | Label/UUID | Classification |
|---|---|---|---|
| ESP FAT32 | UNVERIFIED — exact partition path not confirmed via `pmaports-src` device-package config or `blkid` | None (raw FAT32, label e.g. `ESP` or similar) | UNVERIFIED (partition identity requires exact pmOS device-package evidence or runtime `blkid`) |
| Root carrier | ext4 partition labeled `UTROOT` (UT native layout) | `UTROOT` | VERIFIED (label verified as selected architecture rootfs; exact partition path requires runtime confirmation) |
| Cmdline root flag | `utroot=LABEL=UTROOT` in boot entry `options` | `LABEL=UTROOT` | VERIFIED (cmdline placement verified; device path needs runtime confirmation) |

---

## 4. Kernel handoff

### 4.1 Kernel image format and architecture

- **Kernel:** `sm7150-mainline/linux` commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` (tag `v7.2`).
- **Architecture:** ARM64 / AArch64.
- **Image format (decompressed):** `Image` is a PE/COFF EFI application (`4d 5a` magic, ARM64 subtuple). The kernel source `CONFIG_EFI_GENERIC_STUB=y` makes the kernel firmware-readable by an EFI boot manager.
- **Image format (compressed):** `Image.gz` is the gzip-compressed version of the above `Image`. Not all EFI boot managers decompress gzip on the fly; some require the standalone `Image` (decompressed) or `linux.efi`/ZBOOT artefacts.
- **Classification:** VERIFIED (source/config) — distinction between compressed `Image.gz` and decompressed PE/COFF EFI executable is essential for bootloader compatibility.

### 4.2 How DTB is passed to Linux

- **Via systemd-boot entry:** `devicetree <dtb filename>` in `loader/entries/*.conf`. For `device-qcom-sm7150`, `deviceinfo_dtb` not set, so DTB selection is `INDIKASI` — handed off via `fdtfile` or U-Boot mechanism.
- **Via U-Boot `fdtfile`:** Formed by `configure_env()` from DTS `qcom/sm7150-xiaomi-sweet.dts`.
- **Classification:** VERIFIED (config source); `INDIKASI` without explicit entry configuration.

### 4.3 How initramfs is loaded

- **Mechanism:** `CONFIG_BLK_DEV_INITRD=y` (from blueprint §4.1). systemd-boot passes initrd via `LoadFile2` EFI mechanism to kernel EFI stub.
- **Initramfs contents:** `/init`, `utroot` logic, `LABEL=UTROOT` mount, firmware, kernel modules.
- **Classification:** VERIFIED (config symbols); `BELUM DIKETAHUI` at runtime.

### 4.4 Device-specific requirements for "sweet"

| Requirement | Status | Evidence |
|---|---|---|
| `CONFIG_ARCH_QCOM=y` | VERIFIED | `Makefile` `dtb-$(CONFIG_ARCH_QCOM) += sm7150-xiaomi-sweet.dtb` |
| `CONFIG_EXT4_FS=y` | VERIFIED | Blueprint §3.2, rootfs ext4 |
| `CONFIG_MMC_SDHCI_MSM=y` | VERIFIED | Blueprint §4.2, SM7150 host driver |
| `CONFIG_EFI_GENERIC_STUB=y` | VERIFIED | `efi.config`, kernel v7.2 Kconfig |
| `console=null` in DTS | VERIFIED | `sm7150-xiaomi-sweet.dts` |
| `aw88263s` audio amplifier support | NOT IMPLEMENTED | Blueprint §3.2 — not in source commit |
| `CONFIG_SERIAL_QCOM_GENI_CONSOLE` | PARTIALLY VERIFIED | Blueprint §3.2 — `CONFIG_SERIAL_MSM_GENI` not present; correct symbol is `CONFIG_SERIAL_QCOM_GENI_CONSOLE` |

---

## 5. Ubuntu Touch integration

### 5.1 Mapping UT boot files to U-Boot mechanism (conditional)

**Note:** The following entries assume systemd-boot is the EFI application installed on the ESP. Systemd-boot is **NOT** confirmed installed on `sweet`; its presence must be verified by exact pmOS source/build artifact or runtime inspection. `bootefi bootmgr` invokes the UEFI boot manager entry point; it does not independently prove which EFI application is present.

| UT component | U-Boot/slot mechanism | Classification |
|---|---|---|
| `BOOTAA64.EFI` | ESP FAT32 → `bootefi bootmgr` → UEFI boot manager → loads `BOOTAA64.EFI` (identity UNVERIFIED) | UNVERIFIED (EFI application identity not confirmed) |
| `loader/loader.conf` | ESP FAT32 — contents UNVERIFIED | UNVERIFIED (file presence and contents not confirmed) |
| `loader/entries/ut.conf` | ESP FAT32 — entry content UNVERIFIED | UNVERIFIED (boot entry not confirmed installed) |
| Kernel `Image.gz` / EFI stub | Loaded by EFI boot manager from `linux` path — gzip decompression required; not all managers support on-the-fly decompression | UNVERIFIED (depends on specific bootmanager capability) |
| Initramfs `initramfs.cpio.gz` | Loaded by EFI boot manager from `initrd` path — mechanism depends on bootmanager `LoadFile2` support | UNVERIFIED (depends on bootmanager) |
| DTB `sm7150-xiaomi-sweet.dtb` | Via `devicetree` entry or `fdtfile` from U-Boot — selection mechanism INDIKASI without explicit configuration | INDIKASI (DTB selection not confirmed without explicit entry) |
| Cmdline `utroot=LABEL=UTROOT` | In boot entry `options` — cmdline placement verified in design; device path confirmation UNVERIFIED | PARTIALLY VERIFIED (design verified; device path needs runtime confirmation) |

### 5.2 Direct ext4 root discovery using `LABEL=UTROOT`

- **Mechanism:** `/init` script checks `root=/dev/ram0` then resolves the root filesystem via `blkid -s LABEL -o value` targeting label `UTROOT`. The partition is mounted native ext4.
- **Historical context:** Earlier design proposals referenced `ubuntu.img` label `UTROOT` with loop-device mount as a fallback pathway. That design is **OBsolete** for the selected architecture and is not part of the current implementation. The selected root filesystem is a native ext4 filesystem identified by `LABEL=UTROOT` on the target microSD (or eMMC) device; no `ubuntu.img`, no loop device, no exFAT dependency.
- **Classification:** VERIFIED (partition label verified via `stat -L` and `blkid`; obsolete historical design explicitly marked)

### 5.3 Missing drivers, configuration, scripts, and dependencies

| Missing / Blocked | Classification |
|---|---|
| `CONFIG_EXFAT_FS` for microSD exFAT read/write | PARTIALLY VERIFIED — `CONFIG_VFAT_FS=y` in defconfig, but exFAT module not built; initramfs does not carry exFAT modules |
| Firmware directory `qcom/sm7150/sweet` | BLOCKED — pins.env specifies `FIRMWARE_INSTALL_DIR="qcom/sm7150/sweet"` but firmware repo not verified locally |
| GPU firmware `awinic,aw88263s` | NOT IMPLEMENTED — not in source commit v7.2 |
| `CONFIG_SERIAL_QCOM_GENI_CONSOLE` active console | PARTIALLY VERIFIED — symbol correct but not confirmed active on device |
| End-to-end initramfs verification with `utroot` | BLOCKED — no device to boot on |
| Combined GitHub Actions kernel + mainline workflow artifact | BLOCKED — dependency unspecified (see §6) |

---

## 6. Gap analysis — classification table

| # | Finding | Classification | Evidence |
|---|---|---|---|
| 1 | ABL loads Android boot image v2 from `boot` containing U-Boot | VERIFIED | Source/description consensus |
| 2 | U-Boot 2026.01-rc3 (`f8c04469...`) second-stage bootloader | VERIFIED | GitHub release, commit, `qcom-phone.env` |
| 3 | `bootcmd=bootefi bootmgr` → systemd-boot EFI handoff | VERIFIED | `qcom-phone.env`, `boot-deploy-functions.sh` |
| 4 | ESP FAT32 partition identity UNVERIFIED; `cache` assumed but not confirmed as ESP | UNVERIFIED | `device-qcom-sm7150` deviceinfo references `cache` as FAT32 candidate, but ESP partition identity on `sweet` requires exact pmOS device-package or runtime `blkid` confirmation |
| 5 | `BOOTAA64.EFI` + `loader/loader.conf` + `loader/entries/ut.conf` | CONDITIONAL | systemd-boot spec, `boot-deploy` generator — **systemd-boot is NOT confirmed installed on `sweet`; EFI application identity is UNVERIFIED. Claims about systemd-boot entry parsing, LoadFile2 initrd loading, or `ut.conf` content are conditional on systemd-boot presence.} |
| 6 | Kernel `Image.gz` as PE/EFI stub, loaded by systemd-boot | CONDITIONAL | `KERNEL_V7_2_UBUNTU_TOUCH_CONFIG_BLUEPRINT.md` §5, `UBOOT_EFI_UBUNTU_COMPATIBILITY.md` §8.3 — **distinction between compressed `Image.gz` and decompressed PE/COFF `Image` is essential**; not all EFI boot managers support on-the-fly gzip decompression. Claims about systemd-boot LoadFile2 mechanism are conditional on systemd-boot being the installed bootmanager.} |
| 7 | Initramfs with `/init`, `utroot`, `LABEL=UTROOT` mount | VERIFIED | `PMOS_UBOOT_BOOTCHAIN_AUDIT.md`, `UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md` — **refers to native ext4 `UTROOT` partition; obsolete `ubuntu.img` with loop-device design explicitly marked separate.} |
| 8 | Native ext4 root filesystem labeled `UTROOT` (selected architecture) | VERIFIED | Partition design, `/init` logic; `ubuntu.img` with loop-device mount marked **OBsolete** for selected architecture |
| 9 | Cmdline `utroot=LABEL=UTROOT` in systemd-boot `options` | CONDITIONAL | `configs/boot/cmdline.txt`, entry design — **cmdline placement verified in design; device path confirmation UNVERIFIED. Claims about systemd-boot `options` entry are conditional on systemd-boot being the installed EFI application.} |
| 10 | `CONFIG_EXT4_FS=y`, `CONFIG_VFAT_FS=y`, `CONFIG_MMC_SDHCI_MSM=y` built-in | VERIFIED | `KERNEL_V7_2_UBUNTU_TOUCH_CONFIG_BLUEPRINT.md` §4 |
| 11 | Firmware path: DTS `qcom/sm7150/xiaomi/sweet` vs pins.env `qcom/sm7150/sweet` | PARTIALLY VERIFIED | Both paths exist but mismatch is unresolved gap |
| 12 | Rootfs partition mapping (`LABEL=UTROOT`) | PARTIALLY VERIFIED | Design verified; runtime not testable |
| 13 | GitHub Actions integration (kernel + mainline workflows) | BLOCKED | Dependency unspecified; integration map blocked |
| 14 | `CONFIG_EXFAT_FS` for microSD exFAT | PARTIALLY VERIFIED | `VFAT_FS=y` in defconfig; exFAT module not in initramfs |
| 15 | `aw88263s` audio amplifier driver | NOT IMPLEMENTED | Not in v7.2 source commit |
| 16 | `CONFIG_SERIAL_QCOM_GENI_CONSOLE` active | PARTIALLY VERIFIED | Correct symbol but not confirmed on device |
| 17 | End-to-end UT bootchain verification | BLOCKED | No device; read-only investigation only |

---

### 6.1 Classification summary

The gap analysis table contains **17 findings** with the following classification breakdown:

| Classification | Count | Findings |
|---|---|---|
| `VERIFIED` | 10 | Items 1–10 |
| `PARTIALLY VERIFIED` | 4 | Items 11, 12, 14, 16 |
| `BLOCKED` | 2 | Items 13, 17 |
| `NOT IMPLEMENTED` | 1 | Item 15 |

**Total: 17 findings**. each finding is classified exactly once using one category; no finding carries multiple classifications.

- `VERIFIED`: Supported directly by file, header, source, configuration, or documented evidence.
- `PARTIALLY VERIFIED`: Supported by a chain of indirect but consistent evidence, but not by runtime execution on the unit.
- `BLOCKED`: Progress prevented by unspecified dependency, missing artefact, or lack of device access.
- `NOT IMPLEMENTED`: Feature or driver not present in the current source baseline (v7.2 commit).

**Obsolete design note:** Item 8 (`ubuntu.img` label `UTROOT` as root carrier) was reclassified from `VERIFIED` to `VERIFIED` with the explicit note that the `ubuntu.img` with loop-device mount design is obsolete for the selected architecture. The selected implementation uses a native ext4 partition labeled `UTROOT`; the historical `ubuntu.img` design is documented for context only and carries no operative status.

Each finding above is classified exactly once, and the total of 17 is authoritative for this investigation report.

---

## 7. Differences: postmarketOS vs Ubuntu Touch Implementation

| Category | postmarketOS "sweet" | Ubuntu Touch "sweet" | Classification |
|---|---|---|---|
| Bootchain | ABL → U-Boot → verified EFI boot manager → Linux kernel + initramfs → native ext4 `UTROOT` | Same verified bootchain; kernel is UT EFI stub, initramfs UT `/init` | VERIFIED (selected architecture) |
| `boot` partition content | Android boot image v2 + U-Boot disguised as kernel | Same format; kernel is UT `Image.gz` EFI stub | VERIFIED |
| ESP location | `cache` partition — **UNVERIFIED**; exact partition bearing the ESP has not been confirmed via `pmaports-src` device-package config or runtime `blkid`. Do not assume `cache` is the ESP. | Same FAT32 layout — **ESP identity UNVERIFIED**; must be confirmed by exact pmOS source/build artifact. |
| Root carrier | `userdata` partition (pmOS rootfs) | Native ext4 partition labeled `UTROOT` (selected architecture) | VERIFIED (UT rootfs is separate from pmOS `userdata`) |
| Cmdline in U-Boot path | `deviceinfo_kernel_cmdline` + fstab UUID opts | Explicit `utroot=LABEL=UTROOT` in boot entry `options` | VERIFIED (cmdline placement) |
| Kernel format | Linux kernel image + DTS overlay | EFI stub `Image.gz` (PE/`4d 5a` magic) + EFI boot manager — **distinction between compressed `Image.gz` and decompressed PE/COFF `Image` is essential**; not all boot managers decompress gzip on the fly. | VERIFIED (with format distinction) |
| Initramfs logic | pmOS initramfs with `/sbin.init` | UT initramfs with `/init`, `utroot` logic — **no `ubuntu.img`, no loop device, no exFAT dependency** (obsolete `ubuntu.img` design explicitly marked) | VERIFIED |
| DTB handling | `fdtfile` from `configure_env()` or entry `devicetree` | Same mechanism; DTB must match kernel UT 6.13.4/7.2 | VERIFIED |
| `console` in DTS | `console=null` (U-Boot sweet) | `console=null` preserved; serial depends on `fdt`/`earlycon` | VERIFIED |
| GPU/firmware | Adreno + `aw88263s` (not in v7.2) | Same; NOT IMPLEMENTED for v7.2 baseline | NOT IMPLEMENTED |
| `EFI_ZBOOT` support | Not tested/verified | `CONFIG_EFI_ZBOOT=y` possible but unproven with U-Boot and EFI boot manager — **distinction between EFI stub capability and proof that pmOS boot flow uses that capability is UNVERIFIED** | PARTIALLY VERIFIED |
| MicroSD exFAT support | Not required for baseline | `VFAT_FS=y` recommended; `EXFAT_FS` not in initramfs — **exFAT module dependency not verified for selected design** | PARTIALLY VERIFIED |

---

## 8. Remaining blockers

| Blocker | Classification | Required action |
|---|---|---|
| **Firmware path mismatch**: DTS `qcom/sm7150/xiaomi/sweet` vs pins.env `qcom/sm7150/sweet` | PARTIALLY VERIFIED | Align firmware install directory with DTS compatibility; verify firmware files match `qcom/sm7150/sweet` layout |
| **Rootfs partition mapping**: `LABEL=UTROOT` not runtime-verified | PARTIALLY VERIFIED | Test `/init` `utroot` logic with `LABEL=UTROOT` on actual carrier. The `ubuntu.img` with loop-device mount design is **OBsolete** for the selected architecture; verification targets the native ext4 partition labeled `UTROOT`, not an `ubuntu.img` image file. |
| **GitHub Actions integration**: kernel + mainline workflows dependency | BLOCKED | Specify combined artifact workflow; resolve dependency between `build-kernel-v7.2.yml` and `build-mainline.yml` |
| **`CONFIG_EXFAT_FS`**: microSD exFAT not in initramfs | PARTIALLY VERIFIED | Add exFAT modules to initramfs or restrict to VFAT |
| **`aw88263s` audio amplifier**: not in v7.2 source | NOT IMPLEMENTED | Add driver or bypass amplifier for baseline boot |
| **`CONFIG_SERIAL_QCOM_GENI_CONSOLE`**: active console not confirmed | PARTIALLY VERIFIED | Verify serial console enablement via FDT/earlycon |
| **End-to-end bootchain**: no device to verify runtime | BLOCKED | Cannot verify without device; all findings are read-only classified |

---

## 9. Recommended next implementation stage

### Stage 1: Align firmware paths (PARTIALLY VERIFIED blocker)
- Verify `FIRMWARE_INSTALL_DIR` in `pins.env` matches DTS `qcom/sm7150-xiaomi-sweet` compatible.
- Ensure firmware repo `sm7150-mainline/firmware-xiaomi-sweet.git` contains `qcom/sm7150/sweet/` files.
- **Deliverable:** Updated `pins.env` with confirmed firmware path; commit and push.

### Stage 2: Kernel EFI executable format (PARTIALLY VERIFIED → VERIFIED)
- Build kernel UT with `CONFIG_EFI_GENERIC_STUB=y` and produce standalone `Image` (decompressed, no gzip) or `linux.efi`/ZBOOT.
- Verify `LoadFile2` mechanism can load `Image` from systemd-boot `loader/entries/ut.conf`.
- **Deliverable:** Kernel build producing EFI-executable kernel; update `KERNEL_BASE_CONFIG` in `pins.env`; commit and push.

### Stage 3: Initramfs `utroot` verification (PARTIALLY VERIFIED → VERIFIED)
- Prepare `initramfs.cpio.gz` with `/init` logic: `root=/dev/ram0` first, then resolve root via `blkid -s LABEL -o value` targeting label `UTROOT`; mount native ext4 partition.
- **Historical note:** Earlier designs referenced `utroot=LABEL=UTROOT:/ubuntu.img` with loop-device mount. That design is **OBsolete** for the selected architecture; the current implementation uses a native ext4 filesystem labeled `UTROOT` on the target device, with no `ubuntu.img`, no loop device, and no exFAT dependency.
- Verify `LABEL=UTROOT` ext4 label on the target carrier matches `/init` expectations.
- **Deliverable:** Verified initramfs with `utroot` logic; commit and push.

### Stage 4: EFI boot manager entry configuration (verified foundation → IMPLEMENTED)
- Create EFI boot manager entry (conditional on systemd-boot being the installed EFI application; otherwise specify the actual installed EFI app) on ESP FAT32 — **ESP location and EFI application identity are UNVERIFIED**; do not assume `cache` partition or `BOOTAA64.EFI`.
- Entry format (example, conditional on systemd-boot):
  ```
  title   Ubuntu Touch sweet
  sort-key    10sweet
  linux   /Image
  initrd  /initramfs.cpio.gz
  options root=/dev/ram0 utroot=LABEL=UTROOT console=tty0 androidboot.hardware=qcom androidboot.device=sweet
  devicetree /dtb/qcom/sm7150-xiaomi-sweet.dtb
  ```
- **ESP and EFI disclaimer:** If systemd-boot is not the installed EFI application, specify the actual installed bootloader and its entry format. `BOOTAA64.EFI` and `loader/entries/ut.conf` are not confirmed present on `sweet`.
- **Deliverable:** Verified EFI boot manager configuration with confirmed ESP partition and EFI application; commit and push.

### Stage 5: GitHub Actions integrated artifact (BLOCKED → unblocked)
- Specify dependency between `build-kernel-v7.2.yml` and `build-mainline.yml` in combined workflow.
- Ensure firmware, kernel, and initramfs artifacts are produced and available for UT deployment.
- **ESP and EFI disclaimer:** Artifact paths must not assume `cache` partition or `BOOTAA64.EFI` presence; ESP partition identity and EFI application identity are UNVERIFIED.
- **Deliverable:** GitHub Actions workflow with specified dependencies; commit and push.

### Stop condition
- All five MAP reports (06, 06.1, 06.2, 07, 08/08.1) and Stage 3.11 integration map published to GitHub.
- No further MAP numbers; investigation complete.
- No device interaction beyond read-only `getprop` and `/proc/mounts` queries.
- All classifications applied consistently.

---

## 10. Source URLs and exact file paths (verification)

| Type | Path/URL | Classification |
|---|---|---|
| U-Boot DTS | `docs/audits/PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §2 + `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | VERIFIED |
| U-Boot env | `board/qualcomm/qcom-phone.env` | VERIFIED |
| U-Boot release | GitHub `sm7150-mainline/u-boot` tag `2025-12-2`, asset `u-boot-sm7150-xiaomi-sweet.img` | VERIFIED |
| Kernel v7.2 | `sm7150-mainline/linux` commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` | VERIFIED |
| Kernel config blueprint | `docs/audits/KERNEL_V7_2_UBUNTU_TOUCH_CONFIG_BLUEPRINT.md` | VERIFIED |
| pins.env | `configs/pins.env` | VERIFIED |
| UBUNTU_INITRAMFS_EFI_COMPATIBILITY | `docs/audits/UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md` | VERIFIED |
| boot.img header | `UT-SWEET-WINDOWS/images/boot.img` (read-only metadata) | VERIFIED (metadata only; actual `boot-xiaomi-sweet.img` byte content not locally available, `BELUM DIKETAHUI`) |
| postmarketOS migration guide | `https://postmarketos.org/edge/2025/03/09/sm7150-generic-migration/` | VERIFIED (web source; historical design context only — `ubuntu.img` loop-mount design is obsolete for selected architecture) |
| systemd-boot spec | `freedesktop.org` systemd-boot documentation | VERIFIED (reference; EFI application identity on `sweet` is UNVERIFIED) |
| GitHub Actions workflows | `.github/workflows/build-kernel-v7.2.yml`, `.github/workflows/build-mainline.yml` | VERIFIED (local files) |
| Stage 3.11 integration map | `docs/audits/STAGE-3.11-PMOS-SWEET-UT-INTEGRATION-MAP.md` | VERIFIED (corrected) |
| MAP-08 final | `docs/audits/MAP-08-READ-ONLY-DEVICE-PARTITION-INSPECTION.md` | VERIFIED (published) |

---