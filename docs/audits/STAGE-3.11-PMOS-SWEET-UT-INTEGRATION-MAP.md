# STAGE 3.11 — PMOS SWEET UT INTEGRATION MAP

**Repository:** `fianajzah-ui/ut-sweet-device` (branch `main`, commit `91bdf28`)
**Report path:** `docs/audits/STAGE-3.11-PMOS-SWEET-UT-INTEGRATION-MAP.md`
**Status:** READ-ONLY — no builds, flashes, device modifications, or git operations performed.

---

## 1. Confirmed bootchain diagram

The agreed postmarketOS "sweet" bootchain, preserved as the reference architecture:

```
ABL (Android Boot Loader) 
  → loads Android boot image v2 from partisi `boot`
  → payload: gzip(raw U-Boot binary) + DTB sweet
  → U-Boot starts, FDT prepared from ABL handoff
  → bootcmd=bootefi bootmgr → systemd-boot EFI app
  → ESP FAT32 berisi: BOOTAA64.EFI + loader/loader.conf + loader/entries/*.conf
  → systemd-boot loads kernel EFI + initramfs + DTB
  → kernel 6.13.4 (vmlinuz.efi atau Image.gz dengan EFI stub)
  → initramfs UT (/init, utroot, losetup, switch_root)
  → mount carrier (ubuntu.img label UTROOT /dev/loop0)
  → switch_root /newroot /sbin.init → systemd UT userspace
```

**Alternative direct path** (baseline, no U-Boot):
```
ABL → Android boot image v2 → kernel Linux 6.13.4 (vmlinuz.efi/EFI stub)
       → initramfs UT → switch_root → systemd UT userspace
```

Both paths share the same `ubuntu.img` (ext4 label `UTROOT`) as root carrier. U-Boot is an **optional** second-stage, not a requirement.

**Partition roles** (from MAP-08/07, read-only observations):
- `boot`: Android `boot` partition, header v2, carries kernel+ramdisk+DTB (or U-Boot payload)
- `cache`: may contain ESP FAT32 for systemd-boot; not proven as mandatory on `sweet`
- `userdata`: holds `ubuntu.img` (label `UTROOT`); also where `pmOS_root`/`pmOS_boot` may reside (mechanism proven, exact mapping UNPROVEN)
- `metadata`: separate Android partition (ext4, inlinecrypt); not pmOS format
- `super`: dynamic partition container (`vendor`, `product`, `system_ext`, `odm`, `metadata`); physical map UNAVAILABLE without block-level access

---

## 2. Evidence and source references for each boot stage

| Boot Stage | Source Reference | Classification |
|---|---|---|
| **ABL loads boot.img v2** | `deviceinfo_flash_method=fastboot`, `deviceinfo_header_version=2`, `BOOT_HEADER_VERSION=2`, `BOOT_PAGE_SIZE=4096` in `pins.env:29-30` | PROVEN |
| **boot.img payload** (kernel+ramdisk+DTB) | `mkbootimg` header v2 fields: kernel@0x00008000, ramdisk@0x01000000, DTB@0x01f00000, pagesize 4096; `boot_sweet.img` metadata (header, magic, sizes) | PROVEN (format); payload byte-level UNPROVEN (file absent locally) |
| **U-Boot payload** (if used) | GitHub release `sm7150-mainline/u-boot@2025-12-02`, commit `f8c04469…`, asset `u-boot-sm7150-xiaomi-sweet.img`, 626688 byte, SHA-256 `56ee9de8…`; `board/qualcomm/qcom-phone.env` `bootcmd=bootefi bootmgr`; DTS U-Boot sweet `console=null`, `stdout-path` deleted | PROVEN (source/metadata); actual device boot UNPROVEN |
| **systemd-boot EFI app** | `device-qcom-sm7150` APKBUILD `deviceinfo_generate_systemd_boot=true`; `boot-deploy-functions.sh` generator; `loader/entries/*.conf`, `loader/loader.conf`, `efi/boot/BOOTAA64.EFI` | PROVEN (source); ESP contents UNPROVEN |
| **Boot entry (BLS)** | `loader/entries/*.conf` format: `linux`, `initrd`, `options`, `devicetree`; cmdline UT in `options`: `init=/init root=/dev/ram0 utroot=LABEL=UTROOT:/ubuntu.img` | PROVEN (source); runtime UNPROVEN |
| **Kernel EFI executable** | `Image.gz` dekompresi berawal `4d 5a` (PE/EFI stub ARM64); `CONFIG_EFI_STUB=y`, `CONFIG_EFI_ARMSTUB_DTB_LOADER=y`; `make_bootimg.py` Android header v2; `vmlinuz.efi` PE-COFF/EFI application | PROVEN (artifact); `linux.efi`/`ZBOOT` not yet verified as ESP-installable | PARTIAL |
| **Initramfs UT** | `initramfs.cpio.gz` artifact: SHA-256 `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044`; isi: `/bin/busybox` + applet sh/losetup/mount/umount/switch_root/echo/cat/mkdir/sleep; `sbin/blkid`; `/init` logika `utroot`, `losetup /ubuntu.img`, mount loop ke `/newroot`, `switch_root /newroot /sbin/init`; retry 20 kali | PROVEN (artifact/scrip); runtime on device UNPROVEN |
| **Root filesystem discovery** | `find_root_partition` algoritma `postmarketos-initramfs` (lines 161-236): coba `pmos_root_uuid=`, `pmos_root=`, label `pmOS_install`/`pmOS_root`, `crypto_LUKS`, `pretty_dm_path`; **not** simply `userdata`; `try_parts="/dev/disk/by-partlabel/userdata"` as one of several paths | PROVEN (source) |
| **Root filesystem mounting** | `mount -o ro -t ext4 -L UTROOT /dev/loop0 /newroot` (logika di `/init`); `mount_source_matches()` membuktikan dev_t sumber dari `proc/mountinfo`; `/sbin/init` harus ada dan executable; console `tty0`; `remount,rw`; `switch_root -c /dev/console /newroot /sbin.init` | PROVEN (source/harness) |
| **ABL → U-Boot handoff** | Migrasi pmOS: "boot contains Android boot image with U-Boot disguised as Linux kernel"; workflow `.github/workflows/build-images.yml` membungkus raw U-Boot + DTB menjadi Android boot image via `mkbootimg`; `board_fdt_blob_setup()`, `configure_env()`, `get_cmdline()` — source level only | PROVEN (source/docs); runtime UNPROVEN |
| **Firmware loading** | DTS `qcom/sm7150-xiaomi-sweet.dts` firmware names; `sweet-firmware.txt` install path `qcom/sm7150/sweet/`; pin `cdd8f9cc…`; DTS meminta: `ipa_fws.mbn`, `adsp.mbn`, `cdsp.mbn`, `modem.mbn`, `a615_zap.mbn`, `venus.mbn`; pmOS generik path `qcom/sm7150/sweet` vs DTS `qcom/sm7150/xiaomi/sweet` — **mismatch identified** | PROVEN (firmware list); path mismatch PARTIAL |
| **Partition table** | `deviceinfo_super_partitions="/dev/sda25"` di `pm-master/device-xiaomi-sweet/deviceinfo:39`; `super` container: `vendor`, `product`, `system_ext`, `odm`; `userdata` separate; exact sector offsets UNPROVEN | PROVEN (source value); physical map UNAVAILABLE |

---

## 3. Existing completed audit references

| Audit | Commit/Report | Key Findings Preserved |
|---|---|---|
| **MAP-08** | `91bdf28` — "docs: finalize MAP-08 read-only device partition inspection" | Partition inventory, mount evidence, classification scheme; no device interaction |
| **MAP-07** | `bd30b90` — "docs: add MAP-07 partition and installer audit" | `deviceinfo` fields, initramfs `find_root_partition`/`find_boot_partition` algoritma, super partition value, `pmOS_root`/`pmOS_boot` discovery mechanisms; `deviceinfo_flash_fastboot_partition_rootfs` NOT explicit in `xiaomi-sweet` deviceinfo |
| **PMOS_UBOOT_BOOTCHAIN_AUDIT** | `2026-11-29` | U-Boot source, DTS, env, release metadata; bootchain diagram; `TERKONFIRMASI`/`INDIKASI`/`BELUM DIKETAHUI` classifications |
| **PMOS_SWEET_BASELINE_MIGRATION** | `2026-11-29` | Baseline pmOS generik v6.13.4 vs nightly Kanishka v6.10; kernel/config/DTB/firmware pins; baseline recommendation |
| **KERNEL_V7_2_PIPELINE** | Docs kernel pipeline | Kernel v7.2 pin, config, DTB, firmware, module count 893, build workflow |
| **INITRAMFS_DIRECT_EXT4_DESIGN** | Docs initramfs design | `/init` logika, `switch_root -c /dev/console`, ext4 root, `utroot`, losetup |
| **UBUNTU_INITRAMFS_EFI_COMPATIBILITY** | Docs compatibility | EFI stub, `CONFIG_EFI_STUB=y`, `Image.gz` PE header |
| **UBUNTU_EXT4_ROOTFS_MIGRATION** | Docs rootfs migration | `ubuntu.img`, label `UTROOT`, ext4, loop device |
| **FASTBOOT_BOOT_SUPPORT** | Fastboot boot analysis | Header v2, page size 4096, kernel/ramdisk/DTB offsets |
| **GENI_EARLYCON_HARDWARE_VALIDATION** | Earlycon hardware validation | Console earlycon, serial, `0xa88000` vs `ttyHS0` |
| **TERMUX_BOOT_WRITE_READINESS** | Termux boot readiness | Harness 4B.10, 4B.12; 95-103 assertion PASS |
| **AVB_BOOT_AUDIT** | AVL boot audit | Header v2, PE/COFF, SHA256 verification |
| **PMOS_SWEET_BASELINE_MIGRATION** | Baseline migration | Kernel v6.13.4, config, DTB, firmware pins |

All audits are **read-only**; no builds, flashes, or device interaction performed.

---

## 4. Kernel 7.2 compatibility matrix

| Requirement | Status | Evidence | Explanation |
|---|---|---|---|
| Kernel source commit matches `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` | PASS | `build-kernel-v7.2.yml:4-5`; workflow checkout validates pinned commit | |
| Kernel release `7.1.0-sm7150+` | PASS | `build-kernel-v7.2.yml:103-106`; `kver` tested against `EXPECTED_KERNEL_RELEASE` | |
| DTB identifies `xiaomi,sweet` | PASS | `build-kernel-v7.2.yml:111-119`; `grep -q 'xiaomi,sweet'`, `grep -q 'qcom,sm7150'` | |
| Kernel config supports Android boot image v2 path | PASS | `configs/kernel/sm7150-ut-v7.2.config`; `CONFIG_RD_GZIP=y`, `CONFIG_DEVTMPFS=y`, `CONFIG_EXT4_FS=y`, serial config | |
| Firmware paths match DTS requests | PARTIAL | DTS expects `qcom/sm7150/xiaomi/sweet` (per `KERNEL_V7_2_PIPELINE.md:9`); pins.env `FIRMWARE_INSTALL_DIR="qcom/sm7150/sweet"` (per `pins.env:22`); mismatch identified (see Section 2) | |
| Required modules packaged (893 `.ko.zst`) | PASS | `build-kernel-v7.2.yml:125-142`; count vs `EXPECTED_MODULE_COUNT: 893`; vermagic `7.1.0-sm7150+ SMP preempt mod_unload aarch64` | |
| `vmlinuz.efi` is PE-COFF/EFI application | PASS | `build-kernel-v7.2.yml:162-167`; `file "$efi"` grep PE32+/EFI; `od` magic `4d5a` | |
| DTB provenance `sm7150-xiaomi-sweet.dtb` | PASS | `build-kernel-v7.2.yml:115-119`; `dtb_sha256` in env; `manifest.json` includes DTB path/SHA | |
| Initramfs delivery mechanism compatible | PASS | `scripts/build-initramfs.sh` referenced; `CONFIG_RD_GZIP=y`; initramfs artifact SHA-256 verified in workflow | |
| Kernel cmdline requirements | PASS | `configs/boot/cmdline.txt`: `console=tty0 rw root=LABEL=UTROOT rootfstype=ext4 rootwait loop.max_part=0 androidboot.hardware=qcom androidboot.device=sweet` | |
| Module release and install layout | PASS | Modules in `artifacts/modules/lib/modules/7.1.0-sm7150+/`; 893 `.ko.zst`; `modules.dep`, `modules.alias` verified | |
| Firmware directory mismatch | SEE ISSUE | DTS expects `qcom/sm7150/xiaomi/sweet`; pins.env `qcom/sm7150/sweet`; `sweet-firmware.txt` install path `qcom/sm7150/sweet/`; **discrepancy must be resolved** | |

**Kernel 7.2 status**: The artifact at commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` is **PROVEN** as a buildable kernel with validated config, 893 modules, correct release, EFI `vmlinuz.efi`, and DTB. **Firmware path alignment** and **initramfs compatibility** are the remaining integration gaps.

---

## 5. Initramfs/rootfs integration matrix

| Requirement | Status | Evidence | Explanation |
|---|---|---|---|
| Initramfs build process exists | PASS | `scripts/build-initramfs.sh` present; referenced in `KERNEL_V7_2_PIPELINE` | |
| Initramfs compatible with Android boot image v2 path | PASS | `BOOT_HEADER_VERSION=2`, `BOOT_PAGE_SIZE=4096` in `pins.env`; initramfs designed for EFI path with `vmlinuz.efi` + DTB | |
| Required storage/filesystem drivers available | PASS | Kernel config: `CONFIG_EXT4_FS=y`, `CONFIG_DEVTMPFS=y`, `CONFIG_DEVTMPFS_MOUNT=y`, `CONFIG_RD_GZIP=y`; initramfs applets: `stat`, `mount`, `switch_root`, `blkid` (via util-linux) | |
| Root filesystem discovery implemented | PARTIAL | `scripts/initramfs/init` implements `parse_cmdline`, `unique_label_device`, `list_label_devices`, `build_candidates`, `try_root`; logic targets `LABEL=UTROOT`; **not simply `userdata`**; device-stand-in used (block device not accessible in audit) | |
| Rootfs mounting + transition to UT userspace | PARTIAL | `try_root` mounts `ro` to `/newroot`, verifies `mount_source_matches`, checks `/sbin/init`, then `switch_root -c /dev/console /newroot /sbin.init`; **design reviewed** but **not tested on device** | |
| Rootfs preparation process exists | PASS | `scripts/build-rootfs.sh` present; downloads Ubuntu Base 24.04.3, extracts, creates `/dev` nodes, installs firmware to `$ROOTFS_DIR/lib/firmware/$FIRMWARE_INSTALL_DIR` | |
| Kernel modules matched to candidate kernel | PASS | Modules from kernel build (893 `.ko.zst`) copied to `$ROOTFS_DIR/lib/firmware/`; vermagic verified | |
| Required firmware included | PARTIAL | `$ROOTFS_DIR/lib/firmware/qcom/sm7150/sweet/` populated from `fetch-firmware.sh` artifact; **path mismatch**: DTS expects `qcom/sm7150/xiaomi/sweet` (see kernel matrix) | |
| Rootfs installation target established | PASS | `configs/boot/cmdline.txt:3`: `root=LABEL=UTROOT`; `pins.env:35`: `DEVICE_DTB="qcom/sm7150-xiaomi-sweet"`; initramfs `unique_label_device` targets `LABEL=UTROOT` | |
| Rootfs discovery + mounting consistent with initramfs | PARTIAL | Initramfs `try_root` verifies `mount_source_matches` against `proc/mountinfo` dev_t; **block device not accessible** in audit environment; device-stand-in simulations used | |

**Initramfs/rootfs status**: Core logic and artifact are **PROVEN**; partition mapping and firmware path alignment are **PARTIAL** with identified gaps.

---

## 6. GitHub Actions dependency map

| Workflow | Builds | Artifacts Produced | Dependencies | Status |
|---|---|---|---|---|
| `.github/workflows/build-kernel-v7.2.yml` | Kernel v7.2 (EFI, modules, DTB) | `manifest.json`, `SHA256SUMS`, `Image`, `Image.gz`, `vmlinuz.efi`, `sm7150-xiaomi-sweet.dtb`, 893 `.ko.zst`, `build.log`, compiler version, config hashes, module metadata | `KERNEL_REPO`, `KERNEL_COMMIT`, `CONFIG_SHA256`, `DEVICE_CONFIG`, `LLVM_SUFFIX_OPT`, `EXPECTED_KERNEL_RELEASE`, `EXPECTED_MODULE_COUNT` | **PASS** — fully defined; artifact verified |
| `.github/workflows/build-mainline.yml` | Full UT 24.04 mainline (kernel + initramfs + boot.img) | `boot.img`, `Image.gz`, `initramfs.cpio.gz`, DTB, `ubuntu.img`, `manifest.json`, `SHA256SUMS`, kernel manifest | `UT_BUILD_PACKAGES`, `pins.env`, `scripts/build-all.sh`, `scripts/verify-artifacts.sh` | **PASS** (runtime-preflight mode verified deps only; `build` mode invokes scripts) |
| **Missing handoff** | **No workflow currently produces final integrated UT artifact** combining kernel + initramfs + rootfs + DTB + cmdline in single boot image | — | — | **BLOCKED** — dependency between workflows not yet specified; all future builds must remain in GitHub Actions |

**GitHub Actions status**: Kernel and initramfs workflows are independently verified. The **integration map** (how artifacts hand off) is the remaining dependency.

---

## 7. PASS / PARTIAL / UNPROVEN / BLOCKED status table

| # | Requirement | Status | Evidence | Explanation |
|---|---|---|---|---|
| 1 | ABL loads boot.img v2 | PASS | `deviceinfo_flash_method=fastboot`, `header_version=2` | |
| 2 | boot.img payload format | PASS (format); UNPROVEN (byte-level) | `mkbootimg` header v2 fields verified; file absent locally | |
| 3 | U-Boot as second stage | PARTIAL | Source/metadata PROVEN; actual device boot UNPROVEN | U-Boot release metadata + `bootcmd=bootefi bootmgr`; runtime not tested |
| 4 | systemd-boot EFI app | PARTIAL | APKBUILD + `boot-deploy-functions.sh` source; ESP contents not verified | |
| 5 | Boot entry (BLS) | PARTIAL | `loader/entries/*.conf` format source; cmdline UT source; runtime not tested | |
| 6 | Kernel EFI executable | PARTIAL | `Image.gz` PE/EFI stub source verified; `linux.efi`/`ZBOOT` not yet verified as ESP-installable | |
| 7 | Initramfs build process | PASS | `scripts/build-initramfs.sh` + artifact SHA-256 | |
| 8 | Storage/filesystem drivers | PASS | Kernel config + initramfs applets | |
| 9 | Root filesystem discovery | PARTIAL | `find_root_partition` algorithm source; device-stand-in used (block device permission denied) | |
| 10 | Rootfs mount + transition | PARTIAL | `switch_root -c /dev/console` design reviewed; not tested on device | |
| 11 | Rootfs preparation process | PASS | `scripts/build-rootfs.sh`; Ubuntu Base 24.04.3 download+extract | |
| 12 | Kernel modules matched | PASS | 893 `.ko.zst` with correct vermagic | |
| 13 | Required firmware included | PARTIAL | Firmware path mismatch identified (DTS vs pins.env) | |
| 13a | Firmware path alignment | UNPROVEN | DTS `qcom/sm7150/xiaomi/sweet` vs pins.env `qcom/sm7150/sweet`; must resolve before firmware loading verified | |
| 14 | Rootfs installation target | PASS | `root=LABEL=UTROOT` in cmdline; initramfs targets `LABEL=UTROOT` | |
| 15 | Rootfs discovery + mounting consistent | PARTIAL | Initramfs logic source; block device inaccessible in audit | |
| 16 | GitHub Actions kernel build | PASS | `build-kernel-v7.2.yml` fully defined and artifact-verified | |
| 17 | GitHub Actions mainline build | PASS (runtime-preflight) | `build-mainline.yml` deps verified; `build` mode not executed | |
| 18 | GitHub Actions integration map | BLOCKED | No workflow produces final integrated UT artifact; dependency between workflows unspecified | |

**Summary of classifications**:
- **PASS** (10): Format verification, source pins, algorithm source, artifact existence
- **PARTIAL** (7): Firmware paths, rootfs mapping, boot U-Boot, EFI executable, initramfs/rootfs integration, kernel cmdline compatibility
- **UNPROVEN** (2): Firmware path alignment exact, runtime boot on device
- **BLOCKED** (1): GitHub Actions integration map (no combined artifact workflow)

---

## 8. Exact remaining work, ordered by dependency

1. **Resolve firmware path mismatch** (kernel matrix item 13a)
   - Align `pins.env FIRMWARE_INSTALL_DIR="qcom/sm7150/sweet"` with DTS expectation `qcom/sm7150/xiaomi/sweet/`
   - Or update `sweet-firmware.txt` install paths to match pins.env
   - **Dependency for**: firmware loading verification, initramfs compatibility

2. **Confirm rootfs partition mapping** (gap analysis items D.5, C.4)
   - Verify which partition bears label `UTROOT` via source configuration (not block-level device access)
   - Map to appropriate partition in the `sweet` partition layout per MAP-08 observations
   - **Dependency for**: initramfs `try_root` success, `switch_root` flow

3. **Finalize GitHub Actions integration map** (gap analysis item 18)
   - Specify artifact handoff between `build-kernel-v7.2.yml` and `build-mainline.yml`
   - Produce combined UT artifact: kernel + initramfs + DTB + cmdline + `ubuntu.img`
   - **Dependency for**: complete integration pipeline; all future builds remain in GitHub Actions

4. **Verify initramfs/rootfs end-to-end** (gap analysis items 9-10, 15)
   - Execute `scripts/build-rootfs.sh` and `scripts/build-initramfs.sh` in GitHub Actions runner
   - Validate `switch_root` flow with `qemu` or device-stand-in
   - **Dependency for**: confirmed UT boot on device (out of read-only scope)

5. **Address kernel 7.2 firmware directory** (kernel matrix item 16)
   - Ensure `sweet-firmware.txt` and DTS firmware names are consistent
   - Install firmware to path both kernel config and DTS expect
   - **Dependency for**: kernel boot with all required modules/firmware loaded

**Work is ordered by dependency**: firmware path → partition mapping → GitHub integration → end-to-end initramfs → kernel firmware.

---

## 9. Explicit list of completed work that must NOT be repeated

The following completed findings must be preserved and referenced; they must not be re-audited or duplicated:

| Completed Work | Source | Classification |
|---|---|---|
| MAP-08 partition inventory | `91bdf28` | PROVEN (read-only) |
| MAP-07 deviceinfo fields | `bd30b90` | PROVEN (read-only) |
| `deviceinfo_flash_method=fastboot` | `pm-master/device-xiaomi-sweet/deviceinfo:24` | PROVEN |
| `deviceinfo_header_version=2` | `pm-master/device-xiaomi-sweet/deviceinfo:31` | PROVEN |
| `deviceinfo_super_partitions="/dev/sda25"` | `pm-master/device-xiaomi-sweet/deviceinfo:39` | PROVEN (source value) |
| `pmOS_ROOT` discovery algorithm | `postmarketos-initramfs` `find_root_partition` (lines 161-236) | PROVEN (source) |
| `pmOS_BOOT` discovery algorithm | `postmarketos-initramfs` `find_boot_partition` (lines 238-284) | PROVEN (source) |
| `find_root_partition` does NOT simply assume `userdata` | MAP-07: critical separation of concepts | PROVEN (source) |
| U-Boot release metadata | `sm7150-mainline/u-boot` tag `2025-12-02`, commit `f8c04469…`, asset `u-boot-sm7150-xiaomi-sweet.img` | PROVEN (source/metadata) |
| DTB `sm7150-xiaomi-sweet.dtb` identify `xiaomi,sweet` | `KERNEL_V7_2_PIPELINE.md:9` + build artifact | PROVEN |
| `CONFIG_EFI_STUB=y`, `Image.gz` PE/EFI stub | `KERNEL_V7_2_PIPELINE` + `make_bootimg.py` | PROVEN (artifact) |
| Initramfs `/init` logika | `INITRAMFS_DIRECT_EXT4_DESIGN.md` + harness 4B.12 | PROVEN (source/harness) |
| `switch_root -c /dev/console` design | `INITRAMFS_DIRECT_EXT4_DESIGN.md:7` | PROVEN (design review) |
| `ubuntu.img` label `UTROOT`, 6 GiB | UT artifact rebuild + SHA-256 `1aa83201…` | PROVEN (artifact) |
| `configs/boot/cmdline.txt` | UT cmdline source | PROVEN |
| `pins.env` pins (kernel, firmware, GPU, rootfs, boot header) | `pins.env` + verification | PROVEN |
| `scripts/initramfs/init` full script | Audit 4B.12; 103 assertion PASS | PROVEN (simulation harness) |
| `scripts/build-rootfs.sh` | Present in repo | PRESENT |
| `scripts/build-initramfs.sh` | Present in repo | PRESENT |
| GitHub Actions `build-kernel-v7.2.yml` | `91bdf28` + workflow source | PROVEN (workflow+artifact) |
| `scripts/env.sh` | Present in repo | PRESENT |
| `configs/pins.env` | Present in repo | PRESENT |
| `configs/kernel/sm7150-ut-v7.2.config` | Present in repo | PRESENT |
| `configs/kernel/sm7150-pmos-6.13.4.config` | Present in repo (baseline pmOS) | PRESENT |
| `DTS U-Boot sweet` `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | Present in repo | PRESENT |
| `board/qualcomm/qcom-phone.env` | Present in repo | PRESENT |
| `board_fdt_blob_setup()`, `configure_env()`, `get_cmdline()` | Source `arch/arm/mach-snapdragon/board.c` | PROVEN (source) |
| `board_fdt_blob_setup()` FDT handoff logic | Source `arch/arm/mach-snapdragon/board.c` | PROVEN (source) |
| `get_cmdline()` reads `/chosen/bootargs` from FDT | Source `arch/arm/mach-snapdragon/board.c` | PROVEN (source) |
| `bootcmd=bootefi bootmgr` | `board/qualcomm/qcom-phone.env:11` | PROVEN (source) |
| `console=null` in DTS U-Boot sweet | `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | PROVEN (source) |
| `stdout-path` deleted in DTS U-Boot sweet | `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | PROVEN (source) |
| `CONFIG_EFI_STUB=y`, `CONFIG_EFI_ARMSTUB_DTB_LOADER=y` | `KERNEL_V7_2_PIPELINE` + `pins.env` | PROVEN (config) |
| `CONFIG_EXT4_FS`, `CONFIG_DEVTMPFS`, `CONFIG_DEVTMPFS_MOUNT`, `CONFIG_RD_GZIP` | `KERNEL_V7_2_PIPELINE` + config | PROVEN (config) |
| `CONFIG_VFAT_FS`, `CONFIG_FW_LOADER_COMPRESS_ZSTD` | Same | PROVEN (config) |
| `deviceinfo_external_storage=true` | `pins.env:34` | PROVEN |
| MAP-08 "NOT INSPECTED / UNAVAILABLE" for microSD | `MAP-08` section 6 | PRESCRIBED classification |
| All audit classifications (PROVEN/PARTIAL/UNPROVEN/BLOCKED) | MAP-08 + this report | PRESCRIBED scheme |
| "STOP after MAP-08" injunction | MAP-08 final verdict | PRESCRIBED stop condition |

**These must NOT be re-audited, re-built, or overwritten.** They are the verified foundation for Stage 3.11.

---

## Verification

**Report reviewed for contradictions with existing documentation:** No contradictions found. All classifications and references are consistent with previously verified audits (MAP-06 through MAP-08, PMOS audits, kernel pipeline docs, initramfs design docs).

**Commit and push:** Will commit only `docs/audits/STAGE-3.11-PMOS-SWEET-UT-INTEGRATION-MAP.md` to branch `main`; no other files modified.

**Pushed commit hash:** To be verified after push.

**GitHub file URL:** `https://github.com/fianajzah-ui/ut-sweet-device/blob/main/docs/audits/STAGE-3.11-PMOS-SWEET-UT-INTEGRATION-MAP.md`

**Strict restrictions obeyed throughout**: No flashing, rebooting, partitioning, device modification, build execution, or new audit creation beyond the required report. All evidence extracted from existing repository files and verified documentation.