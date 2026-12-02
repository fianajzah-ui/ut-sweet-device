# Build GitHub Actions

Workflow: `.github/workflows/build-mainline.yml`
Trigger: **manual** (`workflow_dispatch`) agar tidak ada build/flash otomatis.

## Input yang dipakai

Semua pin ada di `configs/pins.env`:

| Variable | Nilai |
|---|---|
| `KERNEL_REPO` | `https://github.com/sm7150-mainline/linux.git` |
| `KERNEL_REF` | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| `KERNEL_COMMIT` | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| `KERNEL_DEFCONFIG` | `configs/kernel/sm7150-ut-v7.2.config` |
| `KERNEL_BASE_CONFIG_SHA256` | `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` |
| `KERNEL_RELEASE` | `7.1.0-sm7150+` |
| `KERNEL_COMPILER_VERSION` | `18.1.3` |
| `KERNEL_COMPILER_SUFFIX` | `-18` |
| `KERNEL_MODULE_COUNT` | `893` |
| `FIRMWARE_REPO` | `https://github.com/sm7150-mainline/firmware-xiaomi-sweet.git` |
| `FIRMWARE_REF` | `cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e` |
| `FIRMWARE_SHA512` | `b916f8761cf3e3390bdc4131125a65b808c9e46b6c5937196d8ab7c76ddc8f0923ba4f311cf11ba2ba0b41fd6d877282eeda66f5f787a4f4e0a2247390f6545f` |
| `UBUNTU_BASE_VERSION` | `24.04.3` |
| `ROOTFS_CHANNEL` | `24.04-2.x` |
| `ROOTFS_LABEL` | `pmOS_root` |
| `U_BOOT_REPO` | `https://github.com/sm7150-mainline/u-boot.git` |
| `U_BOOT_PIN` | `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` |

Pipeline tidak memakai branch floating untuk artifact final. Ubah pin hanya
setelah diverifikasi, lalu commit.

## Urutan step

1. Checkout repositori.
2. Install toolchain `clang-18`, `lld-18`, `llvm-18`, `build-essential`, `gcc-aarch64-linux-gnu`, `qemu-user-static`, `e2fsprogs`, `cpio`, `device-tree-compiler`, `libblkid-dev`, `uuid-dev`, `linux-firmware`, `busybox-static`, `qemu-user`, `binfmt-support`, `systemd`.
3. `scripts/fetch-kernel.sh` — clone dangkal + checkout commit pin `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`.
4. `scripts/build-kernel.sh`:
   - verifikasi `KERNEL_BASE_CONFIG_SHA256` pada `configs/kernel/sm7150-ut-v7.2.config`,
   - build `Image.gz`, `dtbs`, `modules` dari config apa adanya tanpa merge fragment,
   - menghasilkan `vmlinuz.efi` dengan EFI stub (`CONFIG_EFI_STUB=y`),
   - menghasilkan `dtbs/qcom/sm7150-xiaomi-sweet.dtb`.
5. `scripts/build-rootfs.sh`:
   - unduh & verifikasi Ubuntu Base 24.04.3,
   - apt install paket UT mainline + `linux-firmware` + `alsa-ucm-conf` + `upower`,
   - `scripts/fetch-firmware.sh`: unduh & verifikasi firmware sweet + ZAP GPU,
   - salin firmware ke path DTS, modul, DTB,
   - buat rootfs dengan label `pmOS_root` via `mke2fs -q -F -t ext4 -L pmOS_root`,
   - simpan ke `out/rootfs-xiaomi-sweet.img`.
6. `scripts/build-initramfs.sh` — busybox-static dari rootfs + `/init`, LABEL_WANTED=pmOS_root.
7. Build U-Boot Tauchgang (`.github/workflows/build-mainline.yml` step):
   - clone u-boot dari `https://github.com/sm7150-mainline/u-boot.git` branch `tauchgang` pin `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`,
   - build sm7150_sweet_defconfig,
   - package U-Boot sebagai Android boot image v2 untuk ABL (`u-boot-tauchgang.img`, berisi U-Boot saja, bukan kernel Linux).
8. `scripts/build-all.sh` — generate semua artifact new-generation:
   - `u-boot-tauchgang.img` (ABL boot image, U-Boot only)
   - `boot.img` (Android boot image v2 dari build-kernel, berisi kernel + initramfs + DTB untuk ABL)
   - `Image.gz` (dari kernel build),
   - `initramfs.cpio.gz` (dari initramfs build),
   - `dtbs/qcom/sm7150-xiaomi-sweet.dtb`,
   - `rootfs-xiaomi-sweet.img` (ext4, label pmOS_root),
   - `esp.img` (FAT32 EFI System Partition, berisi systemd-boot, vmlinuz.efi, initramfs.cpio.gz, DTB, loader entry),
   - `manifest.json`, `SHA256SUMS`, `kernel-manifest.json`, `vmlinuz.efi`.
9. `scripts/verify-artifacts.sh` — verifikasi semua artifact wajib ada dan hash cocok, cek label pmOS_root via blkid.
10. Cek ukuran boot < 96 MiB dan cek tidak ada perintah flash.
11. Upload artifact.

## Artifact

- `u-boot-tauchgang.img` — U-Boot Tauchgang packaged as Android boot image v2 for ABL
- `boot.img` — Android boot image v2 dari kernel build (kernel + initramfs + DTB)
- `Image.gz` — kompresi dari Image
- `initramfs.cpio.gz` — initramfs CPIO archive
- `dtbs/qcom/sm7150-xiaomi-sweet.dtb` — device tree blob untuk sweet
- `rootfs-xiaomi-sweet.img` — root filesystem ext4 dengan label `pmOS_root`
- `esp.img` — EFI System Partition FAT32 berisi systemd-boot, vmlinuz.efi, initramfs.cpio.gz, DTB, loader entry
- `manifest.json` — manifest lengkap dengan pin semua sumber
- `SHA256SUMS` — verifikasi hash semua artifact
- `kernel-manifest.json` — manifest kernel terpisah
- `vmlinuz.efi` — kernel EFI image dengan stub

Nama artifact: `ut-sweet-24.04-mainline-<sha>`.

## Build di perangkat/Termux

Build penuh di Termux tidak direkomendasikan (butuh sudo chroot, toolchain
cross, qemu, dan ruang besar). Perangkat dipakai untuk:

```sh
bash scripts/device-preflight.sh
```

yang hanya membaca status. Semua build berat terjadi di GitHub Actions.

Jika ingin mencoba build lokal di device yang sudah root:

```sh
export WORK_DIR=$PWD/work OUT_DIR=$PWD/out
bash scripts/build-all.sh
```

Script tidak pernah menulis ke `/dev/block/*`.

## Verifikasi

```sh
cd <artifact>
sha256sum --check SHA256SUMS
```

Cek kritikal:
- `u-boot-tauchgang.img` ada dan hash cocok (ABL boot image)
- `rootfs-xiaomi-sweet.img` ada, terformat ext4, dan label-nya `pmOS_root`
- `esp.img` ada dan berisi file systemd-boot
- `vmlinuz.efi` ada dan berukuran valid
- `manifest.json` sama dengan pin di `configs/pins.env`

---

**Catatan Penting**: `boot.img` di artifact baru ini adalah output dari `scripts/build-kernel.sh`, bukan output dari `scripts/make_bootimg.py` dengan kernel userspace. `make_bootimg.py` masih tersedia namun hanya digunakan jika diperlukan untuk pengembangan khusus; pipeline build utama menggunakan `boot.img` dari kernel build yang sudah benar diintegrasikan dengan initramfs dan DTB.

**Catatan Penting 2**: `esp.img` adalah output baru dari langkah Generate systemd-boot ESP image di workflow. Ini adalah partisi EFI FAT32 yang berisi systemd-boot dan file boot Linux. ABL tidak memakainya; ia hanya memakau `u-boot-tauchgang.img`. Sistem boot lengkap membutuhkan keduanya: ABL memuat U-Boot, lalu U-Boot (atau otomatisme) memuat EFI boot environment.
