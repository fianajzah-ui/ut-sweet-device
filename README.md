# Ubuntu Touch for Xiaomi Redmi Note 10 Pro (`sweet`)

Artifact-only build repository for Ubuntu Touch 24.04 mainline on the Xiaomi
Redmi Note 10 Pro (`sweet`, SM7150). This repository prepares build outputs;
it never writes to device partitions.

## Official status

**Stage 4D.1 — New-Generation Bootchain: Artifacts Generated and Verified (host-side only, no device boot test)**

This status applies to the new-generation bootchain (U-Boot Tauchgang → EFI
System Partition → systemd-boot → kernel). It does **not** mean that Ubuntu Touch
has booted on the device. See the [status matrix](#status-matrix) for the exact
boundary.

## New-Generation Boot Architecture

The verified boot chain for SM7150 follows this sequence:

```
Xiaomi ABL
→ U-Boot Tauchgang (u-boot.bin, U-Boot Tauchgang payload; ABL loads this U-Boot)
→ EFI System Partition (esp.img, FAT32, systemd-boot + vmlinuz.efi + initramfs.cpio.gz + DTB)
→ systemd-boot loader entry (booting kernel with root=LABEL=pmOS_root rootfstype=ext4 rootwait)
→ UT kernel v7.2 (vmlinuz.efi, EFI stub) + sweet DTB + UT initramfs
→ Ubuntu Touch rootfs on internal storage (ext4, label pmOS_root, discovered via blkid)
```

**Key distinctions:**

- **ABL loading U-Boot**: The repository builds the U-Boot Tauchgang payload
  (`u-boot.bin`) from the pinned upstream source. The ABL (Xiaomi, proprietary)
  is responsible for loading this U-Boot Tauchgang payload. The repository does
  not fabricate an Android boot image; the payload contains U-Boot only, **not**
  the Linux kernel.

- **U-Boot locating EFI**: U-Boot (via the `tauchgang` branch) discovers the EFI
  System Partition (FAT32) and can launch systemd-boot loader entries. The ESP
  (`esp.img`) contains the boot files; the ABL only loads `u-boot.bin`.

- **systemd-boot loading kernel**: systemd-boot (EFI boot manager) loads `vmlinuz.efi`
  (kernel EFI image with stub), `initramfs.cpio.gz` (initrd), and
  `dtbs/qcom/sm7150-xiaomi-sweet.dtb` with `root=LABEL=pmOS_root rootfstype=ext4 rootwait`
  from the loader entry.

- **UT initramfs root discovery**: The initramfs uses `blkid -s LABEL -o value pmOS_root`
  to discover the root filesystem device, then mounts it at `/sysroot` before
  `switch_root /sysroot /sbin/init`. No `ubuntu.img`, no loop device, no
  microSD.

- **Ubuntu Touch rootfs**: ext4 filesystem on internal storage with label
  `pmOS_root`. Installed via `mke2fs -q -F -t ext4 -L pmOS_root`. Discovered
  by `blkid`, not by uuid, not by `/dev/mmcblk0p2`, not by `losetup`.

## Validated kernel inputs and outputs

| Item | Value |
|---|---|
| Kernel source | `sm7150-mainline/linux` |
| Kernel source commit | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| Kernel release | `7.1.0-sm7150+` |
| Config | `configs/kernel/sm7150-ut-v7.2.config` |
| Config SHA-256 | `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` |
| Toolchain | Clang, LLD and LLVM `18.1.3` |
| Build mode | `ARCH=arm64 LLVM=-18 LLVM_IAS=1` |
| Modules | `893` files with the `.ko.zst` suffix |
| EFI stub support | `CONFIG_EFI_STUB=y`, `CONFIG_EFI_PARTITION=y` (verified in kernel config) |
| Workflow source | `.github/workflows/build-mainline.yml` |
| Final successful workflow run | See Actions tab |
| Artifact name pattern | `ut-sweet-24.04-mainline-<run_id>` |

The pipeline builds `Image`, `vmlinuz.efi`, all `dtbs` and `modules` from one
commit and one config. `modules_install` writes into the same artifact tree.
`Image.gz` is produced from that `Image` with `gzip -9 -n` and verified by a
decompression round trip. The pinned config is restored byte-for-byte after
`make` rewrites compiler metadata; only compiler metadata symbols change in
the raw build config. The workflow binds commit, config hash, compiler,
kernel release, module count and vermagic, and output hashes in
`manifest.json`, then verifies `SHA256SUMS` before the artifact is uploaded.

Further technical detail is in
[`docs/kernel/KERNEL_V7_2_PIPELINE.md`](docs/kernel/KERNEL_V7_2_PIPELINE.md).

## Reference artifact hashes

The following SHA-256 values are produced by the current workflow build:

| Artifact | SHA-256 (example from latest run) |
|---|---|
| `Image` | verified per-run in `manifest.json` |
| `Image.gz` | verified per-run in `manifest.json` |
| `vmlinuz.efi` | verified per-run in `manifest.json` |
| `sm7150-xiaomi-sweet.dtb` | verified per-run in `manifest.json` |
| `initramfs.cpio.gz` | verified per-run in `manifest.json` |
| `rootfs-xiaomi-sweet.img` | verified per-run in `manifest.json`, label=pmOS_root |
| `u-boot.bin` | verified per-run in `manifest.json`, magic 0x27051956 (U-Boot) |
| `esp.img` | verified per-run in `manifest.json`, FAT32 with EFI files |

Every run binds its own hashes in that run's `manifest.json` and `SHA256SUMS`;
those per-run values are authoritative.

## Status matrix

| Area | Status | Note |
|---|---|---|
| New-generation bootchain (4D.1) | **HOST-SIDE ARTIFACTS CONSISTENT** | Stage 4D.1; workflow run; U-Boot→ESP→systemd-boot→kernel artifacts verified (host-side only, no device boot test) |
| Kernel artifact audit (4D.2) | NOT STARTED | Planned independent audit of the kernel outputs |
| Rootfs (4D.3) | NOT READY | Rootfs label pmOS_root verified; modules/firmware/DTB integration pending |
| CPIO / initramfs | NOT READY | Initramfs rebuilt for v7.2 artifacts with LABEL_WANTED=pmOS_root |
| Kernel cmdline | UPDATED | `root=LABEL=pmOS_root rootfstype=ext4 rootwait` (was `root=LABEL=UTROOT`) |
| Firmware integration | NOT DONE | v7.2 DTS firmware prefix requires rootfs-side work |
| `u-boot.bin` | REBUILT | New artifact: U-Boot Tauchgang payload (`u-boot.bin`) for ABL |
| `esp.img` | NEW | EFI System Partition FAT32 with systemd-boot |
| `rootfs-xiaomi-sweet.img` | REBUILT | Label pmOS_root instead of UTROOT, ext4 directly on userdata |
| QEMU validation | NOT RUN | No emulation boot has been performed |
| Flashing | NOT PERFORMED | No device partition has been modified |
| Boot on device | NOT VERIFIED | No successful Ubuntu Touch boot is claimed |

## Roadmap

1. **4D.2 — Kernel artifact audit:** independently re-check the kernel
   manifest, hashes, module tree and DTB identity from the published artifact.
2. **4D.3 — Rootfs preparation:** prepare a rootfs that matches the v7.2
   kernel, including modules, firmware, DTB and `pmOS_root` label.
3. **4D.4 — Boot integration:** integrate cmdline, initramfs/CPIO and
   `u-boot.bin`/`esp.img` with the audited kernel artifacts.
4. **4D.5 — Boot validation:** validate the integrated image in a safe,
   non-destructive environment before any device interaction.
5. **4D.6 — Hardware bring-up:** only after explicit approval and a
   documented procedure, bring up the device on hardware.

## Warning and safety policy

**A passing build does not mean Ubuntu Touch boots.** Stage 4D.1 proves only
that the new-generation bootchain artifacts (U-Boot Tauchgang, EFI partition,
kernel, initramfs, rootfs) are internally consistent and correctly named.

Do **not** flash the device or modify any partition (`boot`, `init_boot`,
`vendor_boot`, `dtbo`, `vbmeta`, `super`, `system`, `vendor`, `product` or
`data`) without a documented procedure and explicit approval. This repository
is artifact-only and contains no flashing step.

## Reproducing the build

1. Open **Actions → build UT 24.04 mainline sweet (no flash) → Run workflow**
   in this repository.
2. Download the resulting artifact.
3. Verify it locally:

   ```sh
   sha256sum --check SHA256SUMS
   ```

4. Check critical artifacts:

   ```sh
   # Verify u-boot.bin (U-Boot Tauchgang payload; magic 0x27051956)
   xxd -l 4 u-boot.bin  # should show U-Boot magic (0x27051956)
   
   # Verify rootfs label
   sudo blkid -s LABEL -o value pmOS_root  # should return device node
   
   # Verify esp.img structure
   mkdir -p /tmp/esp_test && sudo mkdir -p /tmp/esp_test/EFI/systemd
   sudo mount -o loop,ro esp.img /tmp/esp_test  # or extract manually
   ls /tmp/esp_test/EFI/systemd/
   ```

## Old architecture (removed)

The old bootchain (`ABL → boot.img (Linux kernel direct) → initramfs → rootfs`)
has been **removed** from this repository. All documentation, scripts, and
workflows have been corrected to the new generation:
`ABL → u-boot.bin (U-Boot Tauchgang) → esp.img (systemd-boot) → kernel → rootfs`.

The following are no longer active paths in this repository:

- `ROOTFS_MODE=microsd`
- `ubuntu.img` loop mount
- `LABEL=UTROOT` root label
- `make_bootimg.py` packaging the Linux kernel directly for ABL
- `direct-Android boot.img` as final boot artifact

## Contact and repository

This is an artifact-only build repository. For issues, discussion, or
contribution, please refer to the repository metadata.

**pmOS is used ONLY as the reference for the new-generation SM7150 bootloader
and boot architecture. The final operating system components must be Ubuntu Touch:**

- UT kernel v7.2
- UT device tree
- UT initramfs
- Ubuntu Touch root filesystem
- Ubuntu Touch userspace and services

Never install or ship a pmOS rootfs or pmOS userspace as the project output.
