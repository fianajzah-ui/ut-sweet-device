# Ubuntu Touch for Xiaomi Redmi Note 10 Pro (`sweet`)

Artifact-only build repository for Ubuntu Touch 24.04 mainline on the Xiaomi
Redmi Note 10 Pro (`sweet`, SM7150). This repository prepares build outputs;
it never writes to device partitions.

## Official status

**Stage 4D.1 — Kernel Pipeline v7.2: PASS.**

This status applies to the kernel pipeline only. It does **not** mean that
Ubuntu Touch has booted on the device. See the [status matrix](#status-matrix)
for the exact boundary.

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
| Workflow source | `.github/workflows/build-kernel-v7.2.yml` |
| Final successful workflow run | [`46365991798`](https://github.com/fianajzah-ui/ut-sweet-device/actions/runs/46365991798) |
| Workflow source commit | `97733300eb3d951ea4eedf143fba1bd4c2ad7fef` |
| Artifact | `ut-sweet-kernel-v7.2-46365991798` |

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

The following SHA-256 values were recorded in the Stage 4D.1 report after
verification of the kernel artifact from workflow run `46360691716`:

| Artifact | SHA-256 |
|---|---|
| `Image` | `8eb2be27b11d613ef6cd59d6926e67177f91c9f4b6606e19394c1ee2b3b5d032` |
| `Image.gz` | `cfc8b47f7d6f7ca9b8b72f4b0b8b65970adf6e31fbd869c0c9a9df7d711b2ff1` |
| `vmlinuz.efi` | `afc247919dc342334debe6bae5412d878b2fb38163558dcda6639704fe4c485b` |
| `sm7150-xiaomi-sweet.dtb` | `6f7a67ec7542b04b61663c39f318fe4e2c4990703635d16ffe06eef9e11226cb` |
| `modules.sha256` | `29576f826c6f0bce7d7fd1ee284f4b1051f19e685441d83b451dcbae9e799fd7` |

The sweet DTB hash above is identical to the Stage 4C.3 reference
(`6f7a67ec…11226cb`). The decoded DTB identifies model `Xiaomi Redmi Note 10
Pro`, compatible values `xiaomi,sweet` and `qcom,sm7150`, and the v7.2
firmware prefix `qcom/sm7150/xiaomi/sweet/`.

The `Image` and `vmlinuz.efi` hashes may differ from run to run because the
kernel `UTS_VERSION` embeds the builder identity (`user@host`), and GitHub
Actions runners are ephemeral. This is a metadata difference, not a change in
the pinned source or config. Every run binds its own hashes in that run's
`manifest.json` and `SHA256SUMS`; those per-run values are authoritative.

## Status matrix

| Area | Status | Note |
|---|---|---|
| Kernel pipeline v7.2 | **PASS** | Stage 4D.1; workflow run `46365991798` |
| Kernel artifact audit (4D.2) | NOT STARTED | Planned independent audit of the kernel outputs |
| Rootfs (4D.3) | NOT READY | Old rootfs lacks `UTROOT`, modules, firmware and DTB integration |
| CPIO / initramfs | NOT READY | Initramfs has not been rebuilt for the v7.2 artifacts |
| Kernel cmdline | NOT UPDATED | Still legacy; target is `console=tty0 ro root=LABEL=UTROOT rootfstype=ext4 rootwait init=/init` |
| Firmware integration | NOT DONE | v7.2 DTS firmware prefix requires rootfs-side work |
| `boot.img` | NOT REBUILT | Existing `boot.img` has not been replaced |
| QEMU validation | NOT RUN | No emulation boot has been performed |
| Flashing | NOT PERFORMED | No device partition has been modified |
| Boot on device | NOT VERIFIED | No successful Ubuntu Touch boot is claimed |

## Roadmap

1. **4D.2 — Kernel artifact audit:** independently re-check the kernel
   manifest, hashes, module tree and DTB identity from the published artifact.
2. **4D.3 — Rootfs preparation:** prepare a rootfs that matches the v7.2
   kernel, including modules, firmware, DTB and `UTROOT` labeling.
3. **4D.4 — Boot integration:** integrate cmdline, initramfs/CPIO and
   `boot.img` payloads with the audited kernel artifacts.
4. **4D.5 — Boot validation:** validate the integrated image in a safe,
   non-destructive environment before any device interaction.
5. **4D.6 — Hardware bring-up:** only after explicit approval and a
   documented procedure, bring up the device on hardware.

## Warning and safety policy

**A passing kernel build does not mean Ubuntu Touch boots.** Stage 4D.1
proves only that the pinned v7.2 kernel artifacts are internally consistent.

Do **not** flash the device or modify any partition (`boot`, `dtbo`, `vbmeta`,
`super`, `system`, `vendor`, `product` or `data`) without a documented
procedure and explicit approval. This repository is artifact-only and
contains no flashing step.

## Reproducing the kernel build

1. Open **Actions → build kernel v7.2 Ubuntu Touch sweet (EFI, no flash) →
   Run workflow** in this repository.
2. Download the resulting `ut-sweet-kernel-v7.2-<run_id>` artifact.
3. Verify it locally:

   ```sh
   sha256sum --check SHA256SUMS
   ```
