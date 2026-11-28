# Build GitHub Actions

Workflow: `.github/workflows/build-mainline.yml`
Trigger: **manual** (`workflow_dispatch`) agar tidak ada build/flash otomatis.

## Input yang dipakai

Semua pin ada di `configs/pins.env`:

| Variable | Nilai |
|---|---|
| `KERNEL_REPO` | `https://github.com/sm7150-mainline/linux.git` |
| `KERNEL_REF` | `v6.13.4` |
| `KERNEL_COMMIT` | `641573a636580b92a2bb293440d5affb2301e8cb` |
| `KERNEL_DEFCONFIG` | `sm7150.config` |
| `FIRMWARE_REPO` | `https://github.com/sm7150-mainline/firmware-xiaomi-sweet.git` |
| `FIRMWARE_REF` | `cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e` |
| `UBUNTU_BASE_VERSION` | `24.04.3` |
| `ROOTFS_CHANNEL` | `24.04-2.x` |

Pipeline tidak memakai branch floating untuk artifact final. Ubah pin hanya
setelah diverifikasi, lalu commit.

## Urutan step

1. Checkout repositori.
2. Install toolchain `gcc-aarch64-linux-gnu`, `qemu-user-static`, `e2fsprogs`,
   `cpio`, `device-tree-compiler`, dll.
3. `scripts/fetch-kernel.sh` — clone dangkal + checkout commit.
4. `scripts/build-kernel.sh`:
   - verifikasi SHA256 `configs/kernel/sm7150-pmos-6.13.4.config`,
   - pakai config lengkap referensi sweet sebagai base,
   - `merge_config.sh` dengan `configs/kernel/sm7150-ut.fragment`,
   - `olddefconfig`, build `Image.gz`, `dtbs`, `modules`.
5. `scripts/build-rootfs.sh`:
   - unduh & verifikasi Ubuntu Base 24.04.3,
   - apt install paket UT mainline + `linux-firmware` + `alsa-ucm-conf` + `upower`,
   - `scripts/fetch-firmware.sh`: unduh & verifikasi firmware sweet + ZAP GPU,
   - salin firmware ke path DTS, modul, DTB, deviceinfo, overlay sensorfw/
     repowerd/gpsd/location/UCM,
   - buat user phablet/grup,
   - `mke2fs -d ... ubuntu.img`.
6. `scripts/build-initramfs.sh` — busybox-static dari rootfs + `/init`.
7. `scripts/make_bootimg.py` — boot.img header v2.
8. Tulis `manifest.json` dan `SHA256SUMS`.
9. `scripts/verify-artifacts.sh`.
10. Cek ukuran boot < 96 MiB dan cek tidak ada perintah flash.
11. Upload artifact.

## Artifact

- `boot.img`
- `Image.gz`
- `initramfs.cpio.gz`
- `dtbs/qcom/sm7150-xiaomi-sweet.dtb`
- `ubuntu.img`
- `manifest.json`
- `SHA256SUMS`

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
python3 - <<'PY'
import struct
h = open('boot.img','rb').read(4096)
print('magic', h[:8])
print('kernel_size', struct.unpack_from('<I', h, 8)[0])
print('ramdisk_size', struct.unpack_from('<I', h, 16)[0])
print('header_version', struct.unpack_from('<I', h, 0x28)[0])
print('page_size', struct.unpack_from('<I', h, 0x24)[0])
PY
```

Harapan: `magic=b'ANDROID!'`, `header_version=2`, `page_size=4096`.
