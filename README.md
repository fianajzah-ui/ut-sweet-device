# UT 24.04 untuk Redmi Note 10 Pro (sweet) — Jalur Termux

## Kenapa bisa di Termux (dicek langsung di HP kamu)

| Pemeriksaan | Hasil |
|---|---|
| `uname -m` | `aarch64` |
| Root KernelSU | `su -c id` → `uid=0(root) context=u:r:ksu:s0` |
| Bootloader | unlocked (`ro.boot.flash.locked=0`) |
| VNDK | `ro.vndk.version=30` → **Halium 11**, tanpa downgrade A11 |
| Free space | ~61 GB |
| Build tools UBports | **ada dukungan native aarch64/musl** (`AARCH64_HOST=true`, `linux_musl-arm64`) → cocok dengan Termux |
| `mke2fs -d` | berhasil (bisa bikin rootfs.img **tanpa loop mount**) |
| `mount -o loop` | gagal (I/O error) → makanya pakai `mke2fs -d` |

Kesimpulan: **tidak perlu PC, tidak perlu proot, tidak perlu TWRP.**
Kernel + image dibangun di GitHub Actions; flash lewat root `dd` di Termux.

## 1. Siapkan packages

```bash
pkg update
pkg install clang llvm git wget curl jq fakeroot e2fsprogs util-linux ncurses-utils bc bison flex xz-utils python
```

`clang`, `llvm`, `e2fsprogs`, `util-linux`, `bc`, `bison`, `flex`, `xz-utils`, `python` sudah terpasang.

## 2. boot.img — SUDAH DIDAPAT (tidak perlu download firmware 7 GB)

Karena HP sudah root KernelSU, `boot.img` di-dump langsung dari partisi:

```bash
su -c 'dd if=/dev/block/bootdevice/by-name/boot of=$HOME/boot_sweet.img bs=4M'
python3 $HOME/unpack_bootimg.py --boot_img $HOME/boot_sweet.img --out $HOME/boot_sweet_out
```

Hasil dump (sudah dipakai di `deviceinfo`):

| Parameter | Nilai |
|---|---|
| `boot magic` | `ANDROID!` |
| kernel size | 14405656 |
| kernel load address | `0x00008000` |
| ramdisk load address | `0x01000000` |
| second load address | `0x00000000` |
| kernel tags / dtb address | `0x00000100` / `0x001f00000` |
| page size | `4096` |
| os version / patch | `13.0.0` / `2023-02` |
| header version | `2` |
| dtb size | 344721 |

Boot image: 128 MB, md5 `dbfee80cbd3cb1edb060c21020482262`.
Cmdline stock dipakai + `console=tty0` + `systemd.unified_cgroup_hierarchy=0`.
`systempart` sengaja tidak dipakai.

Defconfig kernel yang benar: **`sweet_user_defconfig`** (ada di repo crdroid branch `11.0-20211214`).

## 3. Repositori

Semua file port (`deviceinfo`, `halium.config`, script build/flash) juga saya simpan di
repo milikmu: `https://github.com/fianajzah-ui/ut-sweet-device` (branch `main`).
Kalau ada yang perlu diperbaiki, edit di sana lalu `git commit` + `git push`.

```bash
mkdir -p ~/ut-sweet-build && cd ~/ut-sweet-build
git clone https://gitlab.com/ubports/porting/community-ports/halium-generic-adaptation-build-tools.git tools
cd tools
# build.sh akan clone kernel sendiri dari deviceinfo_kernel_source,
# jadi tidak perlu clone kernel manual ke sini.
```

Fork **sudah dibuat**: `https://github.com/fianajzah-ui/android_kernel_xiaomi_sm6150`
(dari `crdroidandroid/android_kernel_xiaomi_sm6150`).

Clone kerja ada di `~/ut-sweet-kernel/kernel-sm7150` (branch asal `11.0-20211214`,
sekarang sudah di branch `halium-11-sweet`). Clone disimpan di `$HOME`, bukan di
`/storage/emulated/0`, karena filesystem sdcard case-insensitive dan bisa merusak
file kernel yang namanya cuma beda huruf besar/kecil.
`build.sh` nanti otomatis meng-clone fork ini lagi ke `workdir/downloads/` dari
`deviceinfo_kernel_source` + `deviceinfo_kernel_source_branch`, jadi commit/push di
branch `halium-11-sweet` langsung dipakai build.
Yang sudah dilakukan: `halium.config` disalin ke `arch/arm64/configs/`, branch
`halium-11-sweet` dibuat, commit `4eac91d62` di-push ke fork.

Branch `halium-11-sweet` itulah yang dipakai di `deviceinfo_kernel_source_branch`.
Kalau nanti ada yang perlu diperbaiki (defconfig, dtb, panel, dll):

```bash
cd ~/ut-sweet-kernel/kernel-sm7150
# edit file yang perlu
git add <file>
git commit -m "kernel: perbaikan ..."
git push
```

Build tools akan otomatis memakai versi terbaru dari branch ini.

Salin `deviceinfo` **dan** `sweet-stock.dtb` dari folder ini ke root `tools/`
sebelum build:

```bash
cp ~/ut-sweet-port/deviceinfo ~/ut-sweet-port/sweet-stock.dtb ~/ut-sweet-build/tools/
```

`deviceinfo_bootimg_prebuilt_dtb="sweet-stock.dtb"` dipakai karena boot header v2
wajib membawa DTB; memakai DTB stock membuat vendor Android 13 tetap cocok.

Kerangka port Xiaomi Halium 11 untuk referensi:
`https://gitlab.com/ubports/porting/community-ports/android11/xiaomi-redmi-note-10s/xiaomi-rosemary`

## 4. Build kernel + device tarball

### Cara sekarang: GitHub Actions (build lokal di Termux sudah dihentikan)

Workflow: `.github/workflows/build-sweet.yml`. Jalan otomatis saat `deviceinfo`,
`sweet-stock.dtb`, script, atau workflow itu sendiri di-push ke `main`, dan bisa juga
dijalankan manual:

```bash
gh workflow run build-sweet.yml --repo fianajzah-ui/ut-sweet-device
gh run list --repo fianajzah-ui/ut-sweet-device --workflow build-sweet.yml
gh run watch <RUN_ID> --exit-status --repo fianajzah-ui/ut-sweet-device
```

Artifact berisi `boot.img`, `rootfs.img`, dan `device_sweet.tar.xz`. Download dari
Termux:

```bash
gh run download <RUN_ID> -R fianajzah-ui/ut-sweet-device \
  -D ~/ut-sweet-build/images
```

Lalu lanjut ke langkah flash di bawah. Kalau kernel perlu diperbaiki, push ke branch
`halium-11-sweet` lalu jalankan ulang workflow — runner akan mengambil branch terbaru.

### Cara lokal di Termux (opsional, tidak dipakai sekarang)

```bash
cd ~/ut-sweet-build/tools
./build.sh -b workdir
```

Di aarch64, script otomatis memakai clang native arm64 + build-tools `linux_musl-arm64`.
Hasil: `out/device_sweet.tar.xz` dan `workdir/tmp/partitions/boot.img`.

## 5. Build rootfs.img (tanpa loop mount)

```bash
cd ~/ut-sweet-port
chmod +x build-image-termux.sh flash-termux.sh
./build-image-termux.sh
```

Script ini mendownload rootfs **24.04-2.x** + Halium GSI **11.0**, menumpuk device tarball,
lalu membuat `rootfs.img` memakai `mke2fs -d` (teruji di HP kamu).

Hasil: `~/ut-sweet-build/images/boot.img` dan `rootfs.img`.

## 6. Flash dari Termux

```bash
./flash-termux.sh
```

Script hanya menimpa `boot` dan menulis `/data/ubuntu.img`.
`system`, `vendor`, `product` Android **tidak disentuh** — jadi jalur kembali masih ada.

## 7. Kalau belum boot

- Cek `dmesg | tail` lewat `su`.
- Pastikan boot.img < 128 MB (ukuran partisi boot kamu `134217728` byte).
- Pastikan `console=tty0` masih ada di cmdline.
- Kalau bootloader menolak os-version, coba `deviceinfo_bootimg_os_version="13"` (dari boot.img stok) lalu build ulang.
- Patch khusus sweet (vibrator aw8624, cutout, baterai) ada di
  `https://github.com/CraftParking/ubuntu-touch-sweetin` — tapi itu untuk UT 16.04/Unity8,
  harus disesuaikan ke Lomiri 24.04.

## Referensi

- https://docs.ubports.com/en/latest/porting/build_and_boot/standalone_kernel_build.html
- https://docs.ubports.com/en/latest/porting/build_and_boot/standalone_kernel_install.html
