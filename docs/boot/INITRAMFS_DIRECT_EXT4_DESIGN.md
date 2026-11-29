# INITRAMFS_DIRECT_EXT4_DESIGN

Status dokumen: **DESIGNED / BLOCKED** — rancangan final TAHAP 4B.2. Belum diimplementasikan, belum dibangun, belum diuji pada perangkat sweet.

Label status yang dipakai:

- **VERIFIED**: dibuktikan langsung oleh pemeriksaan read-only repository dan artefak.
- **DESIGNED**: keputusan rancangan, belum diuji.
- **NOT TESTED**: belum ada uji runtime.
- **BLOCKED**: ada penghambat sebelum implementasi/boot.

---

## 1. Tujuan dan ruang lingkup

**DESIGNED**

Dokumen ini meresmikan rancangan initramfs direct-ext4 untuk Ubuntu Touch 24.04.5 pada Redmi Note 10 Pro (sweet) dengan kernel branch v7.2 commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`.

Ruang lingkup:

- Menggantikan jalur lama `ubuntu.img` + loop device dengan partisi ext4 langsung berlabel `UTROOT`.
- Menetapkan sumber kebenaran root = `LABEL=UTROOT` + `TYPE=ext4`, bukan nama device.
- Menjaga proses resolusi root bersifat read-only sampai root terverifikasi.
- Menyediakan failure path yang diagnostik dan tidak melakukan `fsck` otomatis.
- Menjadi acara dokumentasi sebelum implementasi `scripts/initramfs/init`, `build-initramfs.sh`, cmdline, rootfs, dan pipeline.

Di luar ruang lingkup:

- Build/repack CPIO.
- Build rootfs atau modul.
- QEMU, flash, reboot, penulisan microSD.
- Klaim boot sukses pada hardware sweet.

---

## 2. Arsitektur UEFI → kernel → initramfs → UTROOT → systemd

**VERIFIED untuk artefak statis / DESIGNED untuk alur / NOT TESTED untuk runtime**

```text
UEFI (ESP p1, FAT32)
  vmlinuz.efi (PE32+ ARM64, zboot gzip)
  initramfs.cpio.gz
  DTB sm7150-xiaomi-sweet.dtb
        │
        │ bootefi / LoadFile2 / Boot####
        ▼
Kernel 7.1.0-sm7150+ (Image hasil dekompresi zboot)
  initramfs diekstrak menjadi rootfs tmpfs
  devtmpfs /proc /sys tersedia
        │
        ▼
/init (PID 1, BusyBox sh)
  mount /dev /proc /sys
  parse cmdline
  blkid -c /dev/null → tepat satu LABEL=UTROOT, lalu pastikan TYPE=ext4
  mount -o ro /dev/<p2> /newroot
  verifikasi /newroot/sbin/init
  mount pseudo-fs di /newroot
  mount -o remount,rw /newroot
        │
        ▼
exec switch_root -c /dev/console /newroot /sbin/init
  hapus isi rootfs lama
  mount --move /newroot → /
  chroot, buka kembali /dev/console dari root baru
  exec /sbin/init
        │
        ▼
systemd (UT 24.04.5) → modules/firmware → sesi Ubuntu Touch
```

Catatan:

- `vmlinuz.efi` terverifikasi sebagai PE32+ ARM64 EFI application dengan payload gzip yang mendekompresi menjadi `Image` + padding nol. **VERIFIED**
- `Image` mentah bukan PE/COFF; jalur EFI memakai `vmlinuz.efi`. **VERIFIED**
- Initrd dan DTB dikirim lewat UEFI LoadFile2 / argumen `bootefi`, bukan header Android. **DESIGNED**, **NOT TESTED** pada sweet.
- Handoff ke systemd belum pernah dijalankan. **NOT TESTED**

---

## 3. Layout ESP p1 dan UTROOT p2

**DESIGNED / BLOCKED**

| Partisi | Filesystem | Label | Peran |
|---|---|---|---|
| 1 | FAT32 | ESP | UEFI executable, initramfs, DTB |
| 2 | ext4 | `UTROOT` | Root filesystem Ubuntu Touch, modul, firmware |

Aturan:

- ESP p1 **dilarang** dipilih sebagai root. Ia akan gugur karena `TYPE` bukan `ext4` dan/atau `LABEL` bukan `UTROOT`.
- Kandidat fallback eksplisit hanya `/dev/mmcblk0p2` dan `/dev/mmcblk1p2`.
- Nama device bersifat hint; keputusan tetap `LABEL=UTROOT` + `TYPE=ext4`.
- microSD tidak disentuh pada tahap audit ini. **BLOCKED** untuk penulisan.

---

## 4. Alur resolusi dan verifikasi root

**VERIFIED (perilaku `blkid`/ash) / DESIGNED (rancangan `/init`)**

1. Mount `/dev`, `/proc`, `/sys` di initramfs.
2. Baca `/proc/cmdline`. Token yang dikenal: `root=`, `rootfstype=`.
3. `rootfstype` selain `ext4` ditolak; default `ext4`.
4. `root=` diparse secara tegas. Tidak ada token `root=` → `LABEL=UTROOT`. `root=` kosong atau tidak dikenal → ditolak.
5. Probe `blkid` memakai `-c /dev/null` agar cache lama tidak memengaruhi hasil.
6. Hitung **semua** device yang memiliki `LABEL="UTROOT"`, **tanpa** filter `TYPE`.
7. Jika lebih dari satu device → pencarian root dihentikan, diagnostik ditampilkan, recovery shell. Tidak ada pemilihan acak.
8. Jika nol device → retry 30×1 detik.
9. Jika tepat satu device → verifikasi `TYPE=ext4`; bila bukan ext4 → gagal.
10. Daftar kandidat dibangun dari `root=` (lihat "Semantik `root=`"). `root=` benar-benar menentukan kandidat, bukan hanya dibaca.
11. Setiap kandidat wajib lolos: `[ -b "$dev" ]`, `LABEL=UTROOT`, `TYPE=ext4`, dan UUID cocok bila `root=UUID=...`.
12. Mount `ro` ke `/newroot`.
13. Verifikasi `/newroot/sbin/init` adalah file reguler dan executable.
14. Mount `/newroot/dev`, `/newroot/proc`, `/newroot/sys`, `/newroot/run`.
15. `mount -o remount,rw /newroot`.
16. `exec switch_root ...`.

### Duplikasi label

**VERIFIED (perilaku `blkid` dan ash) / DESIGNED (mitigasi)**

- `blkid` dalam CPIO adalah util-linux dinamis. Help string di biner memuat `-c, --cache-file <file>` dengan keterangan `-c /dev/null means no cache`; manual `blkid(8)` juga menyatakan `/dev/null` memberi cache bersih. Rancangan memakai `blkid -c /dev/null` untuk semua probe.
- Manual `blkid(8)` menyatakan bahwa `blkid -L` mengembalikan satu device prioritas tertinggi/pertama bila beberapa device cocok. Karena itu `blkid -L UTROOT` **tidak** dipakai sebagai satu-satunya keputusan.
- Output default `full` berbentuk `/dev/<dev>: LABEL="..." UUID="..." TYPE="..." ...`. Parser ash memotong nama device dengan `${line%%:*}` dan mencocokkan tag memakai `case "$line" in *"LABEL=\"UTROOT\""*)`. Uji dengan BusyBox 1.36.1 ash asli dari CPIO berhasil memparse contoh baris ext4 **dan** contoh baris vfat berlabel `UTROOT`.
- Penghitungan dilakukan terhadap tag `LABEL` saja; `TYPE` tidak dipakai sebagai filter saat menghitung. Uji ash menunjukkan dua baris `LABEL="UTROOT"` (satu `ext4`, satu `vfat`) terhitung sebagai **2**.
- Aturan akhir:
  - `> 1` → gagal segera + diagnostik + recovery.
  - `= 0` → retry sampai 30 detik.
  - `= 1` → `TYPE` device itu harus `ext4`; jika bukan, gagal.

### Semantik `root=`

**DESIGNED / VERIFIED (parser ash)**

| Cmdline | Perilaku |
|---|---|
| tidak ada `root=` | Default `LABEL=UTROOT`; kandidat = device unik `UTROOT` + fallback p2 |
| `root=LABEL=UTROOT` | Diterima; tetap wajib lolos keunikan label dan `TYPE=ext4` |
| `root=UUID=...` | Diterima sebagai identifikasi kandidat; device hasil resolusi UUID harus sama dengan device unik `LABEL=UTROOT`, UUID harus cocok, dan `TYPE=ext4` |
| `root=/dev/...` | Diterima sebagai kandidat; harus merupakan block device yang sama dengan device unik `LABEL=UTROOT`, serta lolos `LABEL`/`TYPE` |
| `root=LABEL=<lain>`, `root=` kosong, atau spesifikasi tidak dikenal | Ditolak dengan pesan jelas; tidak diubah diam-diam menjadi `UTROOT` |

Kandidat `UUID=` dan `/dev/...` digabungkan dengan pemeriksaan keunikan sebagai berikut:

1. Pemeriksaan keunikan `LABEL=UTROOT` berjalan lebih dulu dan menetapkan satu device acuan.
2. `root=UUID=...` di-resolve lewat `blkid -U`; bila berbeda dari device acuan, gagal.
3. `root=/dev/...` diverifikasi sebagai block device; bila berbeda dari device acuan, gagal.
4. Fallback `/dev/mmcblk0p2` dan `/dev/mmcblk1p2` hanya dipakai pada mode label/default. Untuk `UUID=`/`/dev/` eksplisit, fallback dinonaktifkan agar `root=` tidak diabaikan.

Uji parser ash terhadap tujuh kasus cmdline menunjukkan: default, `LABEL=UTROOT`, `UUID=abc-123`, dan `/dev/mmcblk1p2` diterima; `LABEL=OTHER`, `root=bogus`, `root=`, `UUID=` kosong, dan `/dev/` tidak lengkap ditolak.

### Pemilihan device fallback

**DESIGNED**

```text
/dev/mmcblk0p2
/dev/mmcblk1p2
```

Keduanya hanya diprobes pada mode label/default, tetap wajib lolos `LABEL=UTROOT` dan `TYPE=ext4`. Tidak ada `mmcblk*p1` dalam daftar root. Untuk `root=UUID=...` atau `root=/dev/...` eksplisit, fallback tidak dipakai.

---

## 5. Kebijakan read-only lalu remount rw

**DESIGNED**

- Selama pencarian dan verifikasi, `blkid` hanya membaca superblock dan mount root memakai `-o ro`.
- Tidak ada `fsck`, `e2fsck`, atau perbaikan otomatis.
- `rw` hanya diterapkan setelah:
  1. device unik ditemukan,
  2. tipe dan label terverifikasi,
  3. mount `ro` berhasil,
  4. `/sbin/init` ada dan executable,
  5. pseudo-filesystem root baru berhasil dipasang.
- BusyBox 1.36.1 `mount` mendukung `remount` sebagai action flag (`MS_REMOUNT`) dan menerima `-o remount,rw`. **VERIFIED** dari sumber BusyBox 1.36.1.

---

## 6. Penanganan kegagalan dan recovery

**DESIGNED**

Kegagalan yang ditangani di dalam skrip:

| Kegagalan | Penanganan |
|---|---|
| `/dev`, `/proc`, atau `/sys` gagal dipasang | `fail()` + diagnostik + recovery shell |
| Device belum muncul | retry 30×1 detik |
| Label duplikat | gagal segera, diagnostik, recovery |
| Bukan block device | kandidat ditolak, diagnostik |
| `TYPE` bukan `ext4` | kandidat ditolak, diagnostik |
| `LABEL` bukan `UTROOT` | kandidat ditolak, diagnostik |
| mount `ro` gagal | kandidat ditolak, kandidat lain/retry |
| `/sbin/init` tidak ada/tidak executable | cleanup mount, kandidat ditolak |
| mount pseudo-fs `/newroot` gagal | cleanup berurutan, `fail()` |
| remount `rw` gagal | cleanup, `fail()` |
| `chdir /newroot` gagal | cleanup, `fail()` |
| `exec switch_root` gagal dikembalikan ke shell | cleanup, `fail()` |

Aturan cleanup:

- Urutan pembongkaran: `/newroot/sys`, `/newroot/proc`, `/newroot/dev`, lalu `/newroot`.
- `cd /` dilakukan sebelum umount agar mountpoint tidak dipakai sebagai cwd.
- Setelah handoff dimulai, skrip **tidak** kembali ke loop retry. Tidak ada mount tertinggal yang dipakai ulang.

### Console

**VERIFIED (sumber BusyBox) / DESIGNED (penanganan)**

Sumber `util-linux/switch_root.c` BusyBox 1.36.1 menunjukkan urutan:

```text
xchdir(new_root)
verifikasi new_root mountpoint dan beda device
verifikasi /init reguler dan rootfs ramfs/tmpfs
delete_contents("/", rootdev)
mount(".", "/", NULL, MS_MOVE, NULL)
xchroot(".")
if (console) open_or_warn(console, O_RDWR) → stdio
execv(argv[0], argv)
```

Konsekuensi:

- `-c /dev/console` dibuka **setelah** `chroot`, sehingga merujuk ke `/dev/console` di root baru.
- Oleh karena itu `/newroot/dev/console` wajib tersedia dan dapat dibuka sebelum handoff.
- `open_or_warn` hanya memberi peringatan bila gagal; ia tidak menghentikan `switch_root`. Stdio dapat tetap mengarah ke console lama yang sudah dihapus.
- Skrip mengecek keberadaan dan keterbukaan `/newroot/dev/console` sebelum memakai `-c`.
- Recovery shell mengecek `/dev/console` initramfs. Jika tidak dapat dibuka, skrip memakai stdio bawaan kernel dan mencatat status dengan jujur; tidak mengklaim sesi interaktif yang tidak benar.

### Batas switch_root

**VERIFIED / BLOCKED**

- BusyBox `switch_root` mensyaratkan PID 1, newroot sebagai mountpoint, old root ramfs/tmpfs, dan `/init` reguler. **VERIFIED**
- Jika `execv` gagal setelah `mount --move` dan `chroot`, BusyBox memanggil `bb_perror_msg_and_die`; PID 1 berhenti dan tidak ada recovery dari skrip. **BLOCKED** untuk penanganan runtime; mitigasi adalah verifikasi `/sbin/init` sebelum handoff dan uji statis/QEMU.

---

## 7. Dependensi BusyBox dan blkid

**VERIFIED**

Dari CPIO canonical initramfs:

- BusyBox: `ELF64 AArch64`, `EXEC`/static, versi `1.36.1 (Ubuntu 1:1.36.1-6ubuntu3.1)`.
- Applet yang dibutuhkan dan terbukti ada di biner: `ls`, `find`, `mount`, `umount`, `switch_root`, `sh`, `sleep`, `cat`, `mkdir`.
- Symlink yang sudah ada: `bin/cat`, `bin/echo`, `bin/losetup`, `bin/mkdir`, `bin/mount`, `bin/sh`, `bin/sleep`, `bin/switch_root`, `bin/umount`.
- **Koreksi wajib:** `bin/ls` dan `bin/find` belum punya symlink; harus ditambahkan saat implementasi nanti.
- `sbin/blkid`: ELF64 AArch64 dinamis, `PT_INTERP /lib/ld-linux-aarch64.so.1`.
- `NEEDED`: `libblkid.so.1`, `libc.so.6`, `ld-linux-aarch64.so.1`.
- Path library di CPIO:
  - `lib/ld-linux-aarch64.so.1`
  - `lib/aarch64-linux-gnu/libc.so.6`
  - `lib/aarch64-linux-gnu/libblkid.so.1 -> libblkid.so.1.1.0`
  - `lib/aarch64-linux-gnu/libblkid.so.1.1.0`
- `blkid` mendukung `-c`, `-L`, `-U`, `-s`, `-o`. **VERIFIED** dari strings biner dan manual.
- Help string biner menyatakan `-c /dev/null means no cache`; manual `blkid(8)` menyatakan `/dev/null` memberi cache bersih. **VERIFIED**
- BusyBox `sh` dari CPIO dapat dieksekusi pada lingkungan audit (`aarch64`, static ELF) dan menerima skrip final dengan `sh -n`. Skrip tidak memakai `local`, `function`, `[[ ]]`, atau ekspansi bash lain; hanya konstruksi ash/POSIX. **VERIFIED**
- Parser `case`/parameter expansion pada output `blkid` diuji dengan baris contoh ext4 dan vfat; keduanya terdeteksi sebagai `LABEL=UTROOT`. **VERIFIED**
- Tidak ada RPATH/RUNPATH; resolver mengandalkan path multiarch bawaan loader. Path di atas harus dipertahankan persis.

Tidak boleh dipakai: `losetup`, loop device, `CONFIG_BLK_DEV_LOOP`, exFAT, `ubuntu.img`.

---

## 8. Hubungan dengan artefak kernel v7.2

**VERIFIED**

| Item | Nilai |
|---|---|
| Commit kernel | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| Workflow | `.github/workflows/build-kernel-v7.2.yml` |
| Run final | `46276478812`, sukses |
| SHA-256 `.config` | `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` |
| SHA-256 `Image` | `8f5bad2eb92f99258ded48f3a4eb54799e00f4a0b814df9d42dc02f5cd759c2d` |
| SHA-256 `vmlinuz.efi` | `f082cca2722b170485756dfd97f9f09dddea76f43fd0ea3e4a890a675a3cade3` |
| Modul | 893 file `.ko`, vermagic `7.1.0-sm7150+ SMP preempt mod_unload aarch64` |
| DTB | `sm7150-xiaomi-sweet.dtb` |

Konfigurasi yang relevan dari `config-used.config`:

```text
CONFIG_RD_GZIP=y
CONFIG_DEVTMPFS=y
CONFIG_DEVTMPFS_MOUNT=y
CONFIG_EXT4_FS=y
CONFIG_VFAT_FS=y
CONFIG_MMC_SDHCI_MSM=y
CONFIG_VIRTIO_BLK=y
CONFIG_SERIAL_AMBA_PL011=y
CONFIG_SERIAL_AMBA_PL011_CONSOLE=y
```

Tidak ada: `CONFIG_VIRTIO_MMIO`, `CONFIG_VIRTIO_PCI`, `CONFIG_EXFAT_FS`, `CONFIG_BLK_DEV_LOOP` aktif.

---

## 9. Kebutuhan modul dan firmware

**BLOCKED**

- Rootfs lama adalah ext2 tanpa label `UTROOT` dan memiliki 0 file `.ko`; hanya skeleton `4.14.254-sigmaKernel-v1.0`.
- Rootfs final wajib dibuat dengan `mke2fs -t ext4 -L UTROOT` dan mengintegrasikan 893 modul dari run `46276478812`.
- `depmod -a 7.1.0-sm7150+` wajib dilakukan pada rootfs final.
- DTB sweet meminta firmware pada:
  ```text
  qcom/sm7150/xiaomi/sweet/a615_zap.mbn
  qcom/sm7150/xiaomi/sweet/adsp.mbn
  qcom/sm7150/xiaomi/sweet/cdsp.mbn
  qcom/sm7150/xiaomi/sweet/ipa_fws.mbn
  qcom/sm7150/xiaomi/sweet/modem.mbn
  qcom/sm7150/xiaomi/sweet/venus.mbn
  ```
- `configs/pins.env` masih memakai path lama `qcom/sm7150/sweet`; harus diselaraskan.
- `rootfs-overlay/etc/modules-load.d/sm7150.conf` masih menyebut `aw8695-haptics`, `snd_soc_aw88261`, `snd_soc_sm8250`. Artefak v7.2 hanya memiliki `snd-soc-sm8250.ko`; dua nama pertama tidak ada. Harus diperbaiki sebelum rootfs final.

Referensi kernel lama yang perlu diselaraskan:

```text
configs/pins.env:3  KERNEL_REF="v6.13.4"
configs/pins.env:4  KERNEL_COMMIT="641573a636580b92a2bb293440d5affb2301e8cb"
scripts/env.sh:15   KERNEL_VERSION="${KERNEL_VERSION:-6.13.4}"
scripts/build-rootfs.sh:136  komentar firmware DTS v6.13.4
configs/firmware/sweet-firmware.txt  path qcom/sm7150/sweet
scripts/build-all.sh  jalur boot.img + ubuntu.img
```

---

## 10. Pengujian yang sudah dilakukan dan yang belum dilakukan

### Sudah dilakukan (read-only) — **VERIFIED**

- Pemeriksaan PE/COFF `vmlinuz.efi`: PE32+ ARM64 EFI application, payload gzip = `Image` + padding nol.
- Verifikasi hash `.config`, `Image`, `vmlinuz.efi`, DTB, dan 1323/1323 `SHA256SUMS`.
- Lembar kerja BusyBox: versi 1.36.1, applet, symlink, static ELF.
- Sumber BusyBox 1.36.1 `switch_root.c` dan `mount.c`.
- `readelf -d` pada `sbin/blkid` dan resolver library di CPIO.
- Perilaku `blkid` untuk multiple match dari manual dan string biner (`-c /dev/null means no cache`).
- Uji parser BusyBox 1.36.1 ash terhadap contoh output `blkid`: ext4 dan vfat sama-sama terhitung bila `LABEL=UTROOT`.
- Uji parser `root=` dengan BusyBox ash untuk 9 kasus cmdline (default, `LABEL=UTROOT`, `UUID=`, `/dev/`, label lain, unknown, kosong, UUID kosong, `/dev/` tidak lengkap).
- `sh -n` pada rancangan `/init` final memakai `sh` host dan BusyBox ash asli dari CPIO.
- Konfigurasi kernel untuk virtio-blk, PL011, ext4, devtmpfs, gzip.
- Status git repository: clean pada commit audit sebelumnya `b94eb21`, branch `main`, remote `fianajzah-ui/ut-sweet-device`.

### Belum dilakukan — **NOT TESTED / BLOCKED**

- `sh -n` pada `/init` hasil implementasi nanti.
- `gzip -t`, `cpio -it`, hash CPIO final.
- QEMU uji logika initramfs.
- QEMU/U-Boot uji jalur EFI.
- Boot pada perangkat sweet.
- Verifikasi firmware dimuat oleh kernel di hardware.
- Verifikasi systemd/modules-load di hardware.

---

## 11. Batasan kompatibilitas hardware

**NOT TESTED / BLOCKED**

Hal-hal yang belum terbukti pada sweet:

- UEFI firmware benar-benar memuat `vmlinuz.efi`, initrd, dan DTB dari ESP p1.
- U-Boot `tauchgang` mengirim initrd melalui LoadFile2/`bootefi` dengan benar.
- Kernel v7.2 dapat menemukan partisi ext4 `UTROOT` pada eMMC/UFS/microSD sweet.
- Panel, touch, backlight, audio, haptics, NFC, Wi-Fi, modem, dan GPU berfungsi.
- Path firmware sesuai `firmware-name` di DTB final.
- AVB/Secure Boot tidak memblokir EFI image.
- Console `tty0` tersedia dan dapat dipakai untuk diagnostik.
- Susunan partisi aktual perangkat sesuai p1 ESP / p2 UTROOT.

### Kelayakan QEMU

**VERIFIED (konfigurasi) / BLOCKED (kernel uji)**

- Kernel sweet v7.2 memiliki `CONFIG_VIRTIO_BLK=y`, `CONFIG_SERIAL_AMBA_PL011=y`, `CONFIG_SERIAL_AMBA_PL011_CONSOLE=y`.
- Kernel sweet v7.2 **tidak** memiliki `CONFIG_VIRTIO_MMIO` maupun `CONFIG_VIRTIO_PCI`.
- QEMU `-M virt` memakai virtio-mmio; dengan kernel sweet, `virtio-blk-device` tidak akan terdeteksi.
- Uji logika initramfs harus memakai kernel uji terpisah dengan:
  ```text
  CONFIG_VIRTIO_MMIO=y
  CONFIG_VIRTIO_BLK=y
  CONFIG_EXT4_FS=y
  CONFIG_DEVTMPFS=y
  CONFIG_DEVTMPFS_MOUNT=y
  CONFIG_RD_GZIP=y
  CONFIG_SERIAL_AMBA_PL011=y
  CONFIG_SERIAL_AMBA_PL011_CONSOLE=y
  ```
- Uji QEMU hanya membuktikan logika `blkid → mount ext4 → switch_root`, bukan kompatibilitas hardware sweet.
- Uji jalur EFI dengan `vmlinuz.efi` dilakukan terpisah dari uji logika initramfs.

---

## 12. Status pekerjaan dan tahap berikutnya

**BLOCKED**

Status saat ini:

- Audit TAHAP 4B.2 selesai. **VERIFIED**
- Audit TAHAP 4B.3 selesai: duplikasi label, cache `blkid`, dan semantik `root=` difinalisasi. **VERIFIED**
- Dokumen ini diperbarui sebagai satu-satunya perubahan. **VERIFIED**
- Kernel v7.2 branch/commit tervalidasi: `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`, run `46276478812`. **VERIFIED**
- Rootfs final belum tersedia; integrasi 893 modul dan firmware belum selesai. **BLOCKED**
- Implementasi `/init`, `build-initramfs.sh`, cmdline, pipeline: **DESIGNED**, belum diubah.
- CPIO belum dibangun/direpack. **BLOCKED**
- QEMU belum dijalankan. **BLOCKED**
- Boot sweet belum diuji. **BLOCKED**

Tahap berikutnya, setelah izin tulis diberikan:

1. Kunci artefak v7.2 sebagai satu-satunya sumber kernel; jangan jalankan `build-kernel.sh` lama.
2. Selaraskan `pins.env`, `env.sh`, `fetch-kernel.sh`, `build-kernel.sh`, `build-all.sh` ke v7.2 atau buat jalur baru yang memakai artefak GitHub.
3. Bangun rootfs final: ext4 `UTROOT`, 893 modul, `depmod -a 7.1.0-sm7150+`, firmware path DTB, DTB sweet, perbaiki `modules-load.d`.
4. Terapkan rancangan `/init` dan cmdline EFI.
5. Perbarui `build-initramfs.sh`: tambah symlink `bin/ls`, `bin/find`; hapus `losetup`; pertahankan path loader/libc/libblkid.
6. Repack dan verifikasi statis CPIO.
7. Uji QEMU logika initramfs dengan kernel uji virtio-mmio.
8. Uji jalur EFI terpisah.
9. Baru rencanakan layout partisi p1/p2 dan uji perangkat dengan recovery/fastboot tersedia.

Tidak ada klaim boot berhasil tanpa uji runtime nyata.

---

## Lampiran A — Rancangan final `/init` (tekstual, belum ditulis ke repository)

```sh
#!/bin/sh
# Initramfs direct-ext4 untuk UT 24.04.5 sweet / kernel 7.1.0-sm7150+.
# Root: LABEL=UTROOT pada partisi ext4. Tanpa ubuntu.img, loop, exFAT, fsck.

export PATH=/bin:/sbin:/usr/bin:/usr/sbin

LABEL_WANTED=UTROOT
FSTYPE_WANTED=ext4
MAX_RETRY=30
NEWROOT=/newroot

ROOT_SPEC=""
ROOT_KIND=""
ROOT_VALUE=""
FSTYPE_WANTED=ext4

NEWROOT_MOUNTED=0
NEWROOT_DEV=0
NEWROOT_PROC=0
NEWROOT_SYS=0
UNIQUE_LABEL_DEV=""
CANDIDATES=""
ROOT_DEV=""

log() {
    echo "UT-INITRAMFS: $*"
}

probe_blkid() {
    blkid -c /dev/null "$@" 2>/dev/null
}

mounted_at() {
    mnt_target=$1
    mnt_a=
    mnt_b=
    mnt_c=
    while read -r mnt_a mnt_b mnt_c; do
        [ "$mnt_b" = "$mnt_target" ] && return 0
    done < /proc/mounts 2>/dev/null
    return 1
}

console_openable() {
    con_dev=$1
    [ -c "$con_dev" ] || return 1
    /bin/sh -c 'exec 3<>"$1"' /bin/sh "$con_dev" 2>/dev/null
}

show_diagnostics() {
    log "cmdline = $(cat /proc/cmdline 2>/dev/null)"
    log "blkid:"
    probe_blkid || true
    log "/proc/partitions:"
    cat /proc/partitions 2>/dev/null || true
    log "candidate devices:"
    ls -l /dev/mmcblk* /dev/mmcblk*p2 /dev/mmcblk*p1 2>/dev/null || true
}

recovery_shell() {
    if console_openable /dev/console; then
        log "recovery: /dev/console tersedia; shell interaktif"
        exec /bin/sh < /dev/console > /dev/console 2>&1
    fi
    log "WARNING: /dev/console tidak dapat dibuka; memakai stdio bawaan kernel"
    exec /bin/sh
}

fail() {
    log "GAGAL: $*" >&2
    show_diagnostics >&2
    log "masuk shell recovery" >&2
    recovery_shell
}

cleanup_newroot() {
    cd / 2>/dev/null || true
    [ "$NEWROOT_SYS" -eq 1 ] && umount "$NEWROOT/sys" 2>/dev/null || true
    [ "$NEWROOT_PROC" -eq 1 ] && umount "$NEWROOT/proc" 2>/dev/null || true
    [ "$NEWROOT_DEV" -eq 1 ] && umount "$NEWROOT/dev" 2>/dev/null || true
    [ "$NEWROOT_MOUNTED" -eq 1 ] && umount "$NEWROOT" 2>/dev/null || true
    NEWROOT_SYS=0
    NEWROOT_PROC=0
    NEWROOT_DEV=0
    NEWROOT_MOUNTED=0
}

blkid_value() {
    bv_dev=$1
    bv_key=$2
    bv_pattern="$bv_key=\""
    bv_value=$(probe_blkid -s "$bv_key" -o value "$bv_dev") && {
        [ -n "$bv_value" ] || return 1
        printf '%s\n' "$bv_value"
        return 0
    }
    bv_line=$(probe_blkid "$bv_dev") || return 1
    case "$bv_line" in
        *"$bv_pattern"*)
            bv_rest=${bv_line#*"$bv_pattern"}
            bv_value=${bv_rest%%\"*}
            [ -n "$bv_value" ] || return 1
            printf '%s\n' "$bv_value"
            return 0
            ;;
    esac
    return 1
}

list_label_devices() {
    probe_blkid | {
        while IFS= read -r ll_line; do
            ll_dev=${ll_line%%:*}
            case "$ll_line" in
                *"LABEL=\"$LABEL_WANTED\""*) printf '%s\n' "$ll_dev" ;;
            esac
        done
    }
}

# return: 0 = tepat satu, 1 = tidak ada, 2 = duplikat
unique_label_device() {
    ul_found=""
    ul_count=0
    UNIQUE_LABEL_DEV=""
    for ul_dev in $(list_label_devices); do
        case " $ul_found " in
            *" $ul_dev "*) continue ;;
        esac
        ul_found="$ul_found $ul_dev"
        ul_count=$((ul_count + 1))
        UNIQUE_LABEL_DEV=$ul_dev
    done
    if [ "$ul_count" -gt 1 ]; then
        log "LABEL=$LABEL_WANTED ditemukan pada $ul_count device: $ul_found"
        probe_blkid || true
        return 2
    fi
    if [ "$ul_count" -eq 0 ]; then
        log "LABEL=$LABEL_WANTED belum ditemukan"
        return 1
    fi
    return 0
}

verify_candidate() {
    vc_dev=$1
    [ -b "$vc_dev" ] || {
        log "$vc_dev bukan block device yang tersedia"
        return 1
    }
    vc_type=$(blkid_value "$vc_dev" TYPE 2>/dev/null || true)
    if [ "$vc_type" != "$FSTYPE_WANTED" ]; then
        log "$vc_dev ditolak: TYPE=${vc_type:-unknown}, diharapkan $FSTYPE_WANTED"
        return 1
    fi
    vc_label=$(blkid_value "$vc_dev" LABEL 2>/dev/null || true)
    if [ "$vc_label" != "$LABEL_WANTED" ]; then
        log "$vc_dev ditolak: LABEL=${vc_label:-none}, diharapkan $LABEL_WANTED"
        return 1
    fi
    if [ "$ROOT_KIND" = uuid ]; then
        vc_uuid=$(blkid_value "$vc_dev" UUID 2>/dev/null || true)
        if [ "$vc_uuid" != "$ROOT_VALUE" ]; then
            log "$vc_dev ditolak: UUID=${vc_uuid:-none}, diharapkan $ROOT_VALUE"
            return 1
        fi
    fi
    return 0
}

add_candidate() {
    ac_dev=$1
    [ -n "$ac_dev" ] || return 0
    case " $CANDIDATES " in
        *" $ac_dev "*) return 0 ;;
    esac
    CANDIDATES="$CANDIDATES $ac_dev"
}

# return: 0 = kandidat siap, 1 = belum tersedia (retry)
build_candidates() {
    CANDIDATES=""
    case "$ROOT_KIND" in
        label)
            add_candidate "$UNIQUE_LABEL_DEV"
            # Fallback hanya untuk mode label/default.
            add_candidate /dev/mmcblk0p2
            add_candidate /dev/mmcblk1p2
            ;;
        uuid)
            bc_resolved=$(probe_blkid -U "$ROOT_VALUE") || bc_resolved=""
            [ -n "$bc_resolved" ] || {
                log "UUID=$ROOT_VALUE belum tersedia"
                return 1
            }
            bc_uuid=$(blkid_value "$bc_resolved" UUID 2>/dev/null || true)
            if [ "$bc_uuid" != "$ROOT_VALUE" ]; then
                fail "UUID=$ROOT_VALUE tidak cocok pada $bc_resolved"
            fi
            if [ "$bc_resolved" != "$UNIQUE_LABEL_DEV" ]; then
                fail "root=UUID=$ROOT_VALUE menunjuk $bc_resolved, tetapi LABEL=$LABEL_WANTED unik ada di $UNIQUE_LABEL_DEV"
            fi
            add_candidate "$bc_resolved"
            ;;
        dev)
            [ -b "$ROOT_VALUE" ] || {
                log "root=$ROOT_VALUE belum tersedia sebagai block device"
                return 1
            }
            if [ "$ROOT_VALUE" != "$UNIQUE_LABEL_DEV" ]; then
                fail "root=$ROOT_VALUE bukan device LABEL=$LABEL_WANTED unik ($UNIQUE_LABEL_DEV)"
            fi
            add_candidate "$ROOT_VALUE"
            ;;
        *)
            fail "ROOT_KIND tidak dikenal: $ROOT_KIND"
            ;;
    esac
    return 0
}

parse_cmdline() {
    pc_fs=ext4
    pc_root_seen=0
    for pc_token in $(cat /proc/cmdline 2>/dev/null); do
        case "$pc_token" in
            root=*)       ROOT_SPEC=${pc_token#root=}; pc_root_seen=1 ;;
            rootfstype=*) pc_fs=${pc_token#rootfstype=} ;;
        esac
    done
    if [ "$pc_root_seen" -eq 0 ]; then
        ROOT_SPEC="LABEL=$LABEL_WANTED"
    fi
    [ -n "$ROOT_SPEC" ] || fail "root= kosong tidak diizinkan"
    [ "$pc_fs" = ext4 ] || fail "rootfstype harus ext4, ditemukan: $pc_fs"
    FSTYPE_WANTED=$pc_fs

    case "$ROOT_SPEC" in
        LABEL=*)
            pc_value=${ROOT_SPEC#LABEL=}
            [ "$pc_value" = "$LABEL_WANTED" ] || fail "root=LABEL hanya mendukung $LABEL_WANTED, ditemukan: $ROOT_SPEC"
            ROOT_KIND=label
            ROOT_VALUE=$pc_value
            ;;
        UUID=*)
            pc_value=${ROOT_SPEC#UUID=}
            [ -n "$pc_value" ] || fail "root=UUID kosong"
            ROOT_KIND=uuid
            ROOT_VALUE=$pc_value
            ;;
        /dev/*)
            pc_value=$ROOT_SPEC
            [ "$pc_value" != "/dev/" ] || fail "root=/dev tidak lengkap"
            ROOT_KIND=dev
            ROOT_VALUE=$pc_value
            ;;
        *)
            fail "spesifikasi root= tidak dikenal: $ROOT_SPEC"
            ;;
    esac
}

try_root() {
    tr_dev=$1
    verify_candidate "$tr_dev" || return 1
    if ! mount -o ro -t "$FSTYPE_WANTED" "$tr_dev" "$NEWROOT"; then
        log "mount ro gagal: $tr_dev"
        return 1
    fi
    NEWROOT_MOUNTED=1
    if [ ! -f "$NEWROOT/sbin/init" ] || [ ! -x "$NEWROOT/sbin/init" ]; then
        log "/sbin/init tidak ada atau tidak executable di $tr_dev"
        cleanup_newroot
        return 1
    fi
    log "root terverifikasi: $tr_dev LABEL=$LABEL_WANTED TYPE=$FSTYPE_WANTED"
    ROOT_DEV=$tr_dev
    return 0
}

# --- early boot mounts ---
mkdir -p /dev /proc /sys "$NEWROOT"
mounted_at /dev  || mount -t devtmpfs devtmpfs /dev  || fail "mount devtmpfs /dev gagal"
mounted_at /proc || mount -t proc proc /proc         || fail "mount proc /proc gagal"
mounted_at /sys  || mount -t sysfs sysfs /sys        || fail "mount sysfs /sys gagal"

parse_cmdline

attempt=1
while [ "$attempt" -le "$MAX_RETRY" ]; do
    unique_label_device
    ul_rc=$?
    if [ "$ul_rc" -eq 2 ]; then
        fail "duplikat LABEL=$LABEL_WANTED; pencarian root dihentikan"
    fi
    if [ "$ul_rc" -ne 0 ]; then
        log "root belum ada, retry $attempt/$MAX_RETRY"
        attempt=$((attempt + 1))
        sleep 1
        continue
    fi

    ur_type=$(blkid_value "$UNIQUE_LABEL_DEV" TYPE 2>/dev/null || true)
    if [ "$ur_type" != "$FSTYPE_WANTED" ]; then
        fail "LABEL=$LABEL_WANTED unik di $UNIQUE_LABEL_DEV tetapi TYPE=${ur_type:-unknown}, diharapkan $FSTYPE_WANTED"
    fi

    if ! build_candidates; then
        log "kandidat root belum siap, retry $attempt/$MAX_RETRY"
        attempt=$((attempt + 1))
        sleep 1
        continue
    fi

    for tr_dev in $CANDIDATES; do
        if try_root "$tr_dev"; then
            mkdir -p "$NEWROOT/dev" "$NEWROOT/proc" "$NEWROOT/sys" "$NEWROOT/run"

            if mounted_at "$NEWROOT/dev"; then
                NEWROOT_DEV=1
            elif mount -t devtmpfs devtmpfs "$NEWROOT/dev"; then
                NEWROOT_DEV=1
            else
                cleanup_newroot
                fail "mount /newroot/dev gagal"
            fi

            if mounted_at "$NEWROOT/proc"; then
                NEWROOT_PROC=1
            elif mount -t proc proc "$NEWROOT/proc"; then
                NEWROOT_PROC=1
            else
                cleanup_newroot
                fail "mount /newroot/proc gagal"
            fi

            if mounted_at "$NEWROOT/sys"; then
                NEWROOT_SYS=1
            elif mount -t sysfs sysfs "$NEWROOT/sys"; then
                NEWROOT_SYS=1
            else
                cleanup_newroot
                fail "mount /newroot/sys gagal"
            fi

            SWITCH_CONSOLE=""
            if console_openable "$NEWROOT/dev/console"; then
                SWITCH_CONSOLE="-c /dev/console"
            else
                log "WARNING: /newroot/dev/console tidak dapat dibuka; switch_root tanpa -c"
            fi

            mount -o remount,rw "$NEWROOT" || {
                cleanup_newroot
                fail "remount rw /newroot gagal"
            }

            cd "$NEWROOT" || {
                cleanup_newroot
                fail "chdir /newroot gagal"
            }

            log "handoff ke /sbin/init via switch_root $SWITCH_CONSOLE"
            exec switch_root $SWITCH_CONSOLE "$NEWROOT" /sbin/init

            log "ERROR: switch_root kembali ke shell setelah handoff"
            cleanup_newroot
            fail "handoff ke systemd gagal"
        fi
    done

    log "root belum siap, retry $attempt/$MAX_RETRY"
    attempt=$((attempt + 1))
    sleep 1
done

fail "root LABEL=$LABEL_WANTED TYPE=$FSTYPE_WANTED tidak ditemukan dalam 30 detik"
```

### Cmdline yang direncanakan

```text
console=tty0 ro root=LABEL=UTROOT rootfstype=ext4 rootwait init=/init
```

Batas parsing:

- `for token in $(cat /proc/cmdline)` memakai pemisahan IFS; nilai mengandung spasi/kutip tidak didukung.
- Token duplikat: nilai terakhir yang menang.
- `root=` hanya menerima `LABEL=UTROOT`, `UUID=...`, atau `/dev/...`; semuanya tetap tunduk pada verifikasi `LABEL=UTROOT` + `TYPE=ext4`. `LABEL=` lain, nilai kosong, dan spesifikasi tidak dikenal ditolak.
- Fallback p2 hanya aktif bila `root=` absen atau `LABEL=UTROOT`; `UUID=`/`/dev/` eksplisit tidak memakai fallback.
- `ro` tidak diparse sebagai variabel; kebijakan read-only sudah diimplementasikan di skrip.
- `rootwait` tidak diparse; mekanisme utama adalah retry 30×1 detik di `/init`.

---

## Lampiran B — Urutan boot ringkas

```text
UEFI → vmlinuz.efi (ESP p1) + initramfs + DTB
→ zboot dekompresi → kernel 7.1.0-sm7150+
→ rootfs initramfs (tmpfs), devtmpfs
→ /init PID 1
→ probe blkid -c /dev/null, hitung semua LABEL=UTROOT, toleransi nol duplikat
→ mount ro LABEL=UTROOT TYPE=ext4 di /newroot
→ verifikasi /sbin/init
→ mount /newroot/dev /proc /sys
→ remount rw
→ switch_root -c /dev/console
→ systemd PID 1
```

Tidak ada klaim boot berhasil. **NOT TESTED**
