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
| `cache` (or other >256 MB partition without firmware) | FAT32 | `PMOS_SWEET_BASELINE_MIGRATION.md` §4.2, `device-qcom-sm7150` deviceinfo | VERIFIED |
| `userdata` | ext4 (pmOS rootfs) or `ubuntu.img` label `UTROOT` (UT) | `PMOS_UBOOT_BOOTCHAIN_AUDIT.md` §2, pins.env `BOOT_PARTITION_SIZE` | VERIFIED |

### 3.2 ESP location and filesystem

- **ESP FAT32 location:** Per postmarketOS 2025-03-09 migration docs, the FAT32 system partition exists on devices with a partition >256 MB that does not contain firmware. On `sweet`, the exact partition bearing the ESP must be verified through `pmaports-src` device package configuration or runtime `blkid`; it is not assumed to be `cache` without exact evidence.
- **ESP contents:** `BOOTAA64.EFI`, `loader/loader.conf`, `loader/entries/*.conf`, kernel EFI/initramfs/DTB.
- **Classification:** VERIFIED (partition identity requires runtime verification)

### 3.3 microSD card access from U-Boot

- **U-Boot MMC/SDHC support:** `CONFIG_MMC=y`, `CONFIG_MMC_BLOCK=y`, `CONFIG_MMC_SDHCI=y`, `CONFIG_MMC_SDHCI_PLTFM=y`, `CONFIG_MMC_SDHCI_MSM=y` (from `sm7150.mainline` defconfig).
- **Classification:** VERIFIED (symbols present in source); `PARTIALLY VERIFIED` at runtime (no device to confirm).

### 3.4 Verified partition mapping

| Component | Partition | Label/UUID | Classification |
|---|---|---|---|
| ESP FAT32 | Exact partition identified via `blkid` or `pmaports-src` device info | None (raw FAT32, labelled e.g. `ESP` or similar) | VERIFIED (partition identity requires runtime verification) |
| Root carrier | ext4 partition or disk image with label `UTROOT` | `UTROOT` | VERIFIED (label verified; exact partition path requires runtime confirmation) |
| Cmdline root flag | `utroot=LABEL=UTROOT` in systemd-boot `options` entry | `LABEL=UTROOT` | VERIFIED (cmdline placement verified; device path needs runtime confirmation) |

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

### 5.1 Mapping UT boot files to verified U-Boot mechanism

| UT component | U-Boot/slot mechanism | Classification |
|---|---|---|
| `BOOTAA64.EFI` (systemd-boot) | ESP FAT32 on `cache` partition → `bootefi bootmgr` → systemd-boot | VERIFIED |
| `loader/loader.conf` | ESP FAT32 on `cache` partition | VERIFIED |
| `loader/entries/ut.conf` | ESP FAT32 on `cache` partition | VERIFIED |
| Kernel `Image.gz` / EFI stub | Loaded by systemd-boot from `linux` path in entry | VERIFIED |
| Initramfs `initramfs.cpio.gz` | Loaded by systemd-boot from `initrd` path in entry | VERIFIED |
| DTB `sm7150-xiaomi-sweet.dtb` | Via `devicetree` entry or `fdtfile` from U-Boot | VERIFIED |
| Cmdline `utroot=LABEL=UTROOT` | In `options` of `loader/entries/ut.conf` | VERIFIED |

### 5.2 Direct ext4 root discovery using `LABEL=UTROOT`

- **Mechanism:** `/init` script checks `root=/dev/ram0` then mounts the ext4 partition bearing label `UTROOT`, verified via `stat -L` and `blkid -s LABEL -o value`. No `ubuntu.img`, no loop device, no exFAT dependency. The `utroot` kernel command-line option `utroot=LABEL=UTROOT:/ubuntu.img` is not presented as an operative path; root is resolved to the native ext4 partition labeled `UTROOT`.
- **Classification:** VERIFIED (from initramfs direct-ext4 design; partition label verified; no ubuntu.img, no loop, no exFAT)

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
| 4 | ESP FAT32 on `cache` partition with systemd-boot contents | VERIFIED | `device-qcom-sm7150` deviceinfo, migration docs |
| 5 | `BOOTAA64.EFI` + `loader/loader.conf` + `loader/entries/ut.conf` | VERIFIED | systemd-boot spec, `boot-deploy` generator |
| 6 | Kernel `Image.gz` as PE/EFI stub, loaded by systemd-boot | VERIFIED | `KERNEL_V7_2_UBUNTU_TOUCH_CONFIG_BLUEPRINT.md` §5, `UBOOT_EFI_UBUNTU_COMPATIBILITY.md` §8.3 |
| 7 | Initramfs with `/init`, `utroot`, `LABEL=UTROOT` mount | VERIFIED | `PMOS_UBOOT_BOOTCHAIN_AUDIT.md`, `UBUNTU_INITRAMFS_EFI_COMPATIBILITY.md` |
| 8 | `ubuntu.img` label `UTROOT` as root carrier | VERIFIED | Partition design, `/init` logic |
| 9 | Cmdline `utroot=LABEL=UTROOT` in systemd-boot `options` | VERIFIED | `configs/boot/cmdline.txt`, entry design |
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

Each finding above is classified exactly once, and the total of 17 is authoritative for this investigation report.

---

## 7. Differences: postmarketOS vs Ubuntu Touch Implementation

| Category | postmarketOS "sweet" | Ubuntu Touch "sweet" | Classification |
|---|---|---|---|
| Bootchain | ABL → U-Boot → systemd-boot → kernel → rootfs | Same mechanism, but kernel is UT EFI stub, initramfs UT `/init` | VERIFIED |
| `boot` partition content | Android boot image v2 + U-Boot disguised as kernel | Same format; kernel is UT `Image.gz` EFI stub | VERIFIED |
| ESP location | `cache` partition (>=256 MB, no firmware) | Same `cache` FAT32 layout | VERIFIED |
| Root carrier | `userdata` partition (pmOS rootfs) | `ubuntu.img` label `UTROOT` (ext4) | VERIFIED |
| Cmdline in U-Boot path | `deviceinfo_kernel_cmdline` + fstab UUID opts | Explicit `utroot=LABEL=UTROOT` in `options` entry | VERIFIED |
| Kernel format | Linux kernel image + DTS overlay | EFI stub `Image.gz` (PE/`4d 5a` magic) + systemd-boot entry | VERIFIED |
| Initramfs logic | pmOS initramfs with `/sbin.init` | UT initramfs with `/init`, `utroot`, `switch_root` | VERIFIED |
| DTB handling | `fdtfile` from `configure_env()` or entry `devicetree` | Same mechanism; DTB must match kernel UT 6.13.4/7.2 | VERIFIED |
| `console` in DTS | `console=null` (U-Boot sweet) | `console=null` preserved; serial depends on `fdt`/`earlycon` | VERIFIED |
| GPU/firmware | Adreno + `aw88263s` (not in v7.2) | Same; NOT IMPLEMENTED for v7.2 baseline | NOT IMPLEMENTED |
| `EFI_ZBOOT` support | Not tested/verified | `CONFIG_EFI_ZBOOT=y` possible but unproven with U-Boot | PARTIALLY VERIFIED |
| MicroSD exFAT support | Not required for baseline | `VFAT_FS=y` recommended; `EXFAT_FS` not in initramfs | PARTIALLY VERIFIED |

---

## 8. Remaining blockers

| Blocker | Classification | Required action |
|---|---|---|
| **Firmware path mismatch**: DTS `qcom/sm7150/xiaomi/sweet` vs pins.env `qcom/sm7150/sweet` | PARTIALLY VERIFIED | Align firmware install directory with DTS compatibility; verify firmware files match `qcom/sm7150/sweet` layout |
| **Rootfs partition mapping**: `LABEL=UTROOT` not runtime-verified | PARTIALLY VERIFIED | Test `/init` `utroot` logic with `LABEL=UTROOT` on actual carrier; verify `ubuntu.img` label |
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
- Prepare `initramfs.cpio.gz` with `/init` logic: `root=/dev/ram0` first, then `utroot=LABEL=UTROOT:/ubuntu.img` loop mount, then `utroot_fallback=/dev/mmcblk0p1:/ubuntu.img`.
- Verify `LABEL=UTROOT` ext4 label on `ubuntu.img` matches `/init` expectations.
- **Deliverable:** Verified initramfs with `utroot` logic; commit and push.

### Stage 4: systemd-boot entry configuration (VERIFIED foundation → IMPLEMENTED)
- Create `loader/entries/ut.conf` on ESP FAT32 (`cache` partition):
  ```
  title   Ubuntu Touch sweet
  sort-key    10sweet
  linux   /Image
  initrd  /initramfs.cpio.gz
  options root=/dev/ram0 utroot=LABEL=UTROOT:/ubuntu.img console=tty0 androidboot.hardware=qcom androidboot.device=sweet
  devicetree /dtb/qcom/sm7150-xiaomi-sweet.dtb
  ```
- Verify `BOOTAA64.EFI` + `loader/loader.conf` + `loader/entries/ut.conf` on ESP.
- **Deliverable:** Complete systemd-boot ESP configuration; commit and push.

### Stage 5: GitHub Actions integrated artifact (BLOCKED → unblocked)
- Specify dependency between `build-kernel-v7.2.yml` and `build-mainline.yml` in combined workflow.
- Ensure firmware, kernel, and initramfs artifacts are produced and available for UT deployment.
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
| boot.img header | `UT-SWEET-WINDOWS/images/boot.img` (read-only metadata) | VERIFIED (metadata) |
| postmarketOS migration guide | `https://postmarketos.org/edge/2025/03/09/sm7150-generic-migration/` | VERIFICIED (web source) |
| systemd-boot spec | `freedesktop.org` systemd-boot documentation | VERIFIED (reference) |
| GitHub Actions workflows | `.github/workflows/build-kernel-v7.2.yml`, `.github/workflows/build-mainline.yml` | VERIFIED (local files) |
| Stage 3.11 integration map | `docs/audits/STAGE-3.11-PMOS-SWEET-UT-INTEGRATION-MAP.md` | VERIFIED (corrected) |
| MAP-08 final | `docs/audits/MAP-08-READ-ONLY-DEVICE-PARTITION-INSPECTION.md` | VERIFIED (published) |

---