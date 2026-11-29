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
- Menetapkan sumber kebenaran root = `LABEL=UTROOT` + `TYPE=ext4`, bukan nama device; identitas fisik device dibuktikan lewat major/minor (`stat -L`), bukan perbandingan string path.
- Menjaga proses resolusi root bersifat read-only sampai root terverifikasi.
- Menyediakan failure path yang diagnostik dan tidak melakukan `fsck` otomatis.
- Menjadi acuan dokumentasi; `scripts/initramfs/init` telah diimplementasikan pada TAHAP 4B.5, sementara `build-initramfs.sh`, cmdline, rootfs, dan pipeline masih belum diubah.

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
  blkid -c /dev/null → kumpulkan LABEL=UTROOT, dedup per major/minor (stat -L)
  tepat satu identitas fisik, lalu pastikan TYPE=ext4
  mount -o ro device-unik /newroot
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

**VERIFIED (perilaku `blkid`, ash, dan `stat`) / DESIGNED (rancangan `/init`)**

1. Mount `/dev`, `/proc`, `/sys` di initramfs.
2. Baca `/proc/cmdline`. Token yang dikenal: `root=`, `rootfstype=`.
3. `rootfstype` selain `ext4` ditolak; default `ext4`.
4. `root=` diparse secara tegas. Tidak ada token `root=` → `LABEL=UTROOT`. `root=` kosong atau tidak dikenal → ditolak. Token `root=` ganda → nilai terakhir yang menang.
5. Probe `blkid` memakai `-c /dev/null` agar cache lama tidak memengaruhi hasil.
6. Hitung **semua** device yang memiliki `LABEL="UTROOT"`, **tanpa** filter `TYPE`.
7. Dedup hasil berdasarkan **identitas block device** (major/minor), bukan string path. Alias path yang menunjuk ke device fisik yang sama dihitung sekali.
8. Jika lebih dari satu identitas fisik → pencarian dihentikan, diagnostik, recovery. Tidak ada pemilihan acak.
9. Jika nol → retry 30×1 detik.
10. Jika tepat satu identitas → verifikasi `TYPE=ext4`; bila bukan, gagal.
11. Daftar kandidat dibangun dari `root=` dan dedup berdasarkan identitas yang sama.
12. Setiap kandidat wajib lolos: `[ -b "$dev" ]`, identitas sama dengan device unik `LABEL=UTROOT`, `LABEL=UTROOT`, `TYPE=ext4`, dan UUID cocok bila `root=UUID=...`.
13. Mount `ro` ke `/newroot`.
14. Verifikasi `/newroot/sbin/init` adalah file reguler dan executable.
15. Mount `/newroot/dev`, `/newroot/proc`, `/newroot/sys`, `/newroot/run`.
16. `mount -o remount,rw /newroot`.
17. `exec switch_root ...`.

### Identitas perangkat block

**VERIFIED / DESIGNED**

- BusyBox 1.36.1 di CPIO memiliki applet `stat`, `readlink`, `ls`, `test`, `mount`, dan `ash`/`sh`. Ia **tidak** memiliki applet `blkid`; `blkid` adalah biner util-linux dinamis di `sbin/blkid`.
- Sumber `coreutils/stat.c` BusyBox 1.36.1 menunjukkan opsi `-L` (*Follow links*) dan format `%t` = major device hex, `%T` = minor device hex. Kode memakai `stat()` bila `-L`, sedangkan `lstat()` bila tanpa `-L`. Tanpa `-L`, symlink tidak diikuti; karena itu rancangan wajib memakai `stat -L`.
- Metode yang dipilih: **`stat -L -c '%t:%T' <path>`**, dibandingkan sebagai string. Ini langsung membaca major/minor device node, sehingga dua path berbeda yang menunjuk ke partisi fisik yang sama menghasilkan identitas sama.
- Uji host read-only: `/dev/stdout` dan `/proc/self/fd/1` (dua alias target sama) keduanya menghasilkan `0:0`; `/dev/null` = `1:3` dan `/dev/zero` = `1:5`. Uji ini memakai device node stand-in karena block device pada lingkungan audit tidak dapat diakses; mekanisme `stat -L` identik untuk block device. **VERIFIED untuk mekanisme, NOT TESTED untuk block device sweet.**
- `readlink -f` tersedia, tetapi tidak dijadikan penentu utama: initramfs memakai devtmpfs tanpa udev, sehingga `/dev/disk/by-label/...` dan `/dev/disk/by-uuid/...` tidak dijamin ada. Bila alias tersebut memang ada, `stat -L` tetap mengikuti symlink sampai ke device node.
- `/sys/dev/block` tersedia secara struktural (`CONFIG_SYSFS=y`) dan dapat dipakai sebagai validasi sekunder, tetapi tidak diperlukan karena `stat -L` langsung memberikan major/minor. Tidak ada utilitas tambahan yang dibutuhkan.
- `blkid` memberi path dan tag (`LABEL`, `UUID`, `TYPE`), bukan identitas perangkat yang independen dari path. Karena itu hasil `blkid` selalu diverifikasi ulang dengan `stat -L`.

### Duplikasi label

**VERIFIED (ash + stat) / DESIGNED (mitigasi)**

- `blkid` dalam CPIO adalah util-linux dinamis. Help string biner memuat `-c /dev/null means no cache`; manual `blkid(8)` menyatakan `/dev/null` memberi cache bersih.
- Manual `blkid(8)` menyatakan `blkid -L` mengembalikan satu device prioritas tertinggi/pertama bila beberapa device cocok; karenanya `blkid -L UTROOT` **tidak** dipakai sebagai satu-satunya keputusan.
- Output default `full` berbentuk `/dev/<dev>: LABEL="..." UUID="..." TYPE="..." ...`. Parser ash memotong device dengan `${line%%:*}` dan mencocokkan `LABEL=\"UTROOT\"` memakai `case`. Uji ash berhasil memparse contoh ext4 dan vfat.
- Penghitungan memakai tag `LABEL` saja; `TYPE` bukan filter saat menghitung.
- **Koreksi 4B.4:** dedup dilakukan per `stat -L -c '%t:%T'`, bukan per string path. Dua baris yang merupakan alias device fisik sama dihitung **1**; dua device fisik berbeda dengan label sama dihitung **2**.
- Uji harness ash: dua alias → `RC=0` (unik); alias + device berbeda → `RC=2` (duplikat); tanpa label → `RC=1`; label unik tetapi `vfat` → `RC=0` lalu gugur pada pemeriksaan `TYPE`.
- Aturan akhir:
  - `> 1` identitas fisik → gagal segera + diagnostik + recovery.
  - `= 0` → retry sampai 30 detik.
  - `= 1` → `TYPE` harus `ext4`; jika bukan, gagal.

### Semantik `root=`

**DESIGNED / VERIFIED (parser ash + stat)**

| Cmdline | Perilaku |
|---|---|
| tidak ada `root=` | Default `LABEL=UTROOT`; kandidat = device unik `UTROOT` + fallback p2 |
| `root=LABEL=UTROOT` | Diterima; tetap wajib lolos keunikan label, identitas, dan `TYPE=ext4` |
| `root=UUID=...` | Diterima; UUID harus cocok `blkid`, dan identitas `stat -L` device hasil `blkid -U` harus sama dengan device unik `LABEL=UTROOT`. Alias path diterima; device berbeda ditolak |
| `root=/dev/...` | Diterima; path harus ada, berupa block device, dan identitasnya sama dengan device unik `LABEL=UTROOT`. Symlink/alias diterima; device berbeda ditolak |
| `root=LABEL=<lain>`, `root=` kosong, atau spesifikasi tidak dikenal | Ditolak dengan pesan jelas; tidak diubah diam-diam menjadi `UTROOT` |
| `root=` muncul lebih dari sekali | Nilai terakhir yang menang |

Kandidat `UUID=` dan `/dev/...` digabungkan dengan keunikan label sebagai berikut:

1. Keunikan `LABEL=UTROOT` ditetapkan lebih dulu sebagai device acuan (identitas `major:minor`).
2. `root=UUID=...` di-resolve via `blkid -U`; UUID diverifikasi ulang pada device itu; identitasnya dibandingkan dengan acuan memakai `stat -L`.
3. `root=/dev/...` dicek keberadaannya (`-e`), lalu tipenya (`-b`), lalu identitasnya dibandingkan dengan acuan. Path yang belum ada → retry; path yang ada tetapi bukan block device → gagal.
4. Fallback `/dev/mmcblk0p2` dan `/dev/mmcblk1p2` hanya dipakai pada mode label/default, dan ikut didedup berdasarkan identitas. Untuk `UUID=`/`/dev/` eksplisit, fallback dinonaktifkan agar `root=` tidak diabaikan.

Uji parser ash 10 kasus: default, `LABEL=UTROOT`, `UUID=u1`, `UUID=u2`, `/dev/mmcblk1p2`, `/dev/disk/by-label/UTROOT`, serta `LABEL=OTHER root=LABEL=UTROOT` diterima/diproses sesuai aturan; `LABEL=OTHER`, `root=`, dan `root=LABEL=UTROOT root=LABEL=OTHER` ditolak.

Uji lanjutan `build_candidates` dengan harness ash: path tidak ada → retry; path ada tetapi bukan block device → gagal; `blkid -U` menghasilkan device dengan UUID cocok dan identitas sama → diterima, termasuk lewat symlink alias; UUID cocok tetapi identitas berbeda → gagal; UUID tidak cocok → gagal. Lingkungan audit tidak memiliki block device yang dapat diakses (`/dev/block` ditolak, `/proc/partitions` kosong), sehingga kasus "path block device langsung" dinilai secara konseptual: `[ -b ]` lalu `stat -L` mengikuti aturan yang sama seperti pada device stand-in.

### Pemilihan device fallback

**DESIGNED**

```text
/dev/mmcblk0p2
/dev/mmcblk1p2
```

Keduanya hanya diprobes pada mode label/default, tetap wajib lolos identitas unik, `LABEL=UTROOT`, dan `TYPE=ext4`. Tidak ada `mmcblk*p1` dalam daftar root. Dedup identitas mencegah fallback yang merupakan alias device yang sama diuji dua kali. Untuk `root=UUID=...` atau `root=/dev/...` eksplisit, fallback tidak dipakai.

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

**IMPLEMENTED / VERIFIED (harness statis)**

Kegagalan yang ditangani di dalam skrip:

| Kegagalan | Penanganan |
|---|---|
| parameter `root=` tidak valid | `fail()` + diagnostik + recovery shell |
| `/dev`, `/proc`, atau `/sys` gagal dipasang | `fail()` + diagnostik + recovery shell |
| Device belum muncul | retry 30×1 detik |
| Identitas device tidak terbaca | kandidat ditolak, diagnostik |
| Label duplikat pada device fisik berbeda | gagal segera, diagnostik, recovery |
| Bukan block device | kandidat ditolak / `fail()` pada mode eksplisit |
| `TYPE` bukan `ext4` | `fail()`, diagnostik |
| `LABEL` bukan `UTROOT` | kandidat ditolak, diagnostik |
| UUID tidak cocok / device berbeda | `fail()`, diagnostik |
| mount `ro` gagal | kandidat ditolak, kandidat lain/retry |
| `/sbin/init` tidak ada/tidak executable | cleanup mount, kandidat ditolak |
| mount pseudo-fs `/newroot` gagal | cleanup berurutan, `fail()` |
| `/newroot/dev/console` tidak dapat dibuka | cleanup, `fail()`; handoff dibatalkan |
| remount `rw` gagal | cleanup, `fail()` |
| `chdir /newroot` gagal | cleanup, `fail()` |
| `exec switch_root` gagal | TIDAK dapat dipulihkan oleh skrip; PID 1 berhenti di BusyBox |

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
- Implementasi memeriksa `/newroot/dev/console` dengan `stat`-karakter plus uji buka baca/tulis. Bila gagal, skrip melakukan cleanup dan `fail()`; `switch_root` **tidak** dieksekusi. Handoff selalu memakai `switch_root -c /dev/console`.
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
- **Koreksi wajib:** `bin/ls` dan `bin/find` belum punya symlink; harus ditambahkan saat CPIO dibangun nanti. Implementasi `/init` memanggil `/bin/busybox stat` dan `/bin/busybox ls` langsung, sehingga tidak bergantung pada symlink `bin/stat` maupun `bin/ls`.

Audit applet 4B.4 (`busybox --list` pada biner CPIO):

| Applet | Status | Catatan |
|---|---|---|
| `stat` | ADA | Mendukung `-L` dan `-c '%t:%T'`; major/minor hex |
| `readlink` | ADA | `readlink -f` tersedia; tidak dijadikan penentu utama |
| `ls` | ADA | Symlink belum ada; harus ditambahkan |
| `blkid` | TIDAK ADA sebagai applet BusyBox | Yang ada adalah biner util-linux `sbin/blkid` |
| `test` / `[` | ADA | Juga builtin ash |
| `mount` | ADA | Symlink `bin/mount` sudah ada; mendukung `remount` |
| `ash` / `sh` | ADA | `sh` adalah symlink; `ash` dapat dieksekusi langsung |

- `sbin/blkid`: ELF64 AArch64 dinamis, `PT_INTERP /lib/ld-linux-aarch64.so.1`.
- `NEEDED`: `libblkid.so.1`, `libc.so.6`, `ld-linux-aarch64.so.1`.
- Path library di CPIO:
  - `lib/ld-linux-aarch64.so.1`
  - `lib/aarch64-linux-gnu/libc.so.6`
  - `lib/aarch64-linux-gnu/libblkid.so.1 -> libblkid.so.1.1.0`
  - `lib/aarch64-linux-gnu/libblkid.so.1.1.0`
- `blkid` mendukung `-c`, `-L`, `-U`, `-s`, `-o`. **VERIFIED** dari strings biner dan manual.
- Help string biner menyatakan `-c /dev/null means no cache`; manual `blkid(8)` menyatakan `/dev/null` memberi cache bersih. **VERIFIED**
- BusyBox `ash` dan `sh` dari CPIO dapat dieksekusi pada lingkungan audit (`aarch64`, static ELF) dan menerima skrip final dengan `sh -n`. Skrip tidak memakai `local`, `function`, `[[ ]]`, atau ekspansi bash lain. **VERIFIED**
- Parser `case`/parameter expansion pada output `blkid` diuji dengan baris contoh ext4 dan vfat; keduanya terdeteksi sebagai `LABEL=UTROOT`. **VERIFIED**
- Tidak ada entri `/dev/disk/by-label` atau `/dev/disk/by-uuid` di CPIO; devtmpfs tidak membuat symlink tersebut. Alias hanya mungkin bila dibuat oleh userspace lain dan harus diverifikasi lewat `stat -L`. **VERIFIED**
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
- Audit applet 4B.4: `stat`, `readlink`, `ls`, `test`, `mount`, `ash`/`sh` ada; `blkid` bukan applet BusyBox melainkan biner util-linux.
- Sumber BusyBox 1.36.1 `switch_root.c`, `mount.c`, `stat.c`, dan `readlink.c`.
- `stat -L -c '%t:%T'` terbukti pada biner CPIO: `-L` mengikuti symlink, `%t`/`%T` = major/minor hex.
- Uji host alias identitas: `/dev/stdout` dan `/proc/self/fd/1` → `0:0`; `/dev/null` → `1:3`; `/dev/zero` → `1:5` (device stand-in; mekanisme identik untuk block device).
- Uji harness ash: dua alias device fisik sama → 1 label unik; alias + device berbeda → duplikat; tanpa label → retry.
- Uji harness `build_candidates`: path tidak ada → retry; bukan block device → gagal; UUID cocok + identitas sama → diterima (termasuk symlink alias); UUID cocok + identitas beda → gagal; UUID beda → gagal.
- Keterbatasan host: tidak ada block device yang dapat dibaca (`/dev/block` ditolak, `/proc/partitions` kosong); stand-in memakai character device, mekanisme `stat -L` identik.
- `readelf -d` pada `sbin/blkid` dan resolver library di CPIO.
- Perilaku `blkid` untuk multiple match dari manual dan string biner (`-c /dev/null means no cache`).
- Uji parser BusyBox 1.36.1 ash terhadap contoh output `blkid`: ext4 dan vfat sama-sama terhitung bila `LABEL=UTROOT`.
- Uji parser `root=` dengan BusyBox ash untuk 10 kasus cmdline, termasuk `root=/dev/disk/by-label/UTROOT` dan token `root=` ganda (nilai terakhir menang).
- Implementasi `scripts/initramfs/init` (TAHAP 4B.5) lolos `sh -n` pada `sh` host dan BusyBox ash 1.36.1 dari CPIO. **PASS**
- Harness identitas: alias `/dev/stdout` ↔ `/proc/self/fd/1` → `0:0` sama; `/dev/null` `1:3` vs `/dev/zero` `1:5` berbeda. **PASS**
- Harness dedup label: dua alias → `RC=0`; alias + device fisik lain → `RC=2`; tanpa label → `RC=1`; label unik ber-`vfat` lolos dedup lalu gugur di `TYPE`. **PASS**
- Harness parsing 15 kasus `root=` termasuk token ganda, `root=` kosong, `UUID=` kosong, `/dev/` tidak lengkap, dan `rootfstype=btrfs`. **PASS**
- Harness retry: 30 retry + 30 `sleep` saat label tidak ada maupun kandidat belum siap; duplikat → 0 retry, gagal segera. **PASS**
- Harness urutan mount/verifikasi: early mounts → parse → unique → build → `try_root` (verify → `mount ro` → cek `/sbin/init`) → pseudo-fs `/newroot` → console → `remount,rw` → `cd` → `switch_root -c /dev/console`. **PASS**
- Harness kegagalan: console gagal → cleanup + `fail()` tanpa handoff; `remount` gagal → cleanup + `fail()`; `mount ro` gagal → kandidat ditolak; `/sbin/init` tidak ada → cleanup + kandidat ditolak. **PASS**
- Konfigurasi kernel untuk virtio-blk, PL011, ext4, devtmpfs, sysfs, gzip.
- Status git repository: clean pada commit audit sebelumnya `9901fdf`, branch `main`, remote `fianajzah-ui/ut-sweet-device`.

### Belum dilakukan — **NOT TESTED / BLOCKED**

- Uji identitas major/minor pada block device sweet yang sebenarnya (lingkungan audit hanya dapat memakai device stand-in karena `/dev/block` tidak dapat diakses). **NOT TESTED**
- Uji `blkid` nyata terhadap partisi ext4 berlabel `UTROOT` di perangkat. **NOT TESTED**
- Uji `mount ro` → `remount,rw` → `switch_root -c /dev/console` pada kernel yang sebenarnya. **NOT TESTED**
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
- Audit TAHAP 4B.4 selesai: identitas block device dipilih berdasarkan `stat -L` major/minor; alias path dianalisis. **VERIFIED**
- Identitas pada block device sweet nyata belum diuji; hanya mekanisme `stat -L` yang terverifikasi pada device stand-in. **NOT TESTED**
- Implementasi TAHAP 4B.5: `scripts/initramfs/init` dibuat sesuai Lampiran A dan lulus uji statis/harness. **VERIFIED**
- Dokumen ini diperbarui agar Lampiran A identik dengan implementasi. **VERIFIED**
- Kernel v7.2 branch/commit tervalidasi: `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`, run `46276478812`. **VERIFIED**
- Rootfs final belum tersedia; integrasi 893 modul dan firmware belum selesai. **BLOCKED**
- `build-initramfs.sh`, cmdline, pipeline, workflow: **DESIGNED**, belum diubah.
- CPIO belum dibangun/direpack. **BLOCKED**
- QEMU belum dijalankan. **BLOCKED**
- Boot sweet belum diuji. **BLOCKED**

Tahap berikutnya, setelah izin tulis diberikan:

1. Kunci artefak v7.2 sebagai satu-satunya sumber kernel; jangan jalankan `build-kernel.sh` lama.
2. Selaraskan `pins.env`, `env.sh`, `fetch-kernel.sh`, `build-kernel.sh`, `build-all.sh` ke v7.2 atau buat jalur baru yang memakai artefak GitHub.
3. Bangun rootfs final: ext4 `UTROOT`, 893 modul, `depmod -a 7.1.0-sm7150+`, firmware path DTB, DTB sweet, perbaiki `modules-load.d`.
4. Terapkan cmdline EFI `console=tty0 ro root=LABEL=UTROOT rootfstype=ext4 rootwait init=/init` (`/init` sudah diterapkan).
5. Perbarui `build-initramfs.sh`: tambah symlink `bin/ls`, `bin/find`; hapus `losetup`; pertahankan path loader/libc/libblkid.
6. Repack dan verifikasi statis CPIO.
7. Uji QEMU logika initramfs dengan kernel uji virtio-mmio.
8. Uji jalur EFI terpisah.
9. Baru rencanakan layout partisi p1/p2 dan uji perangkat dengan recovery/fastboot tersedia.

Tidak ada klaim boot berhasil tanpa uji runtime nyata.

---

## Lampiran A — Implementasi `/init` (sumber: `scripts/initramfs/init`)

```sh
#!/bin/sh
# Initramfs direct-ext4 untuk UT 24.04.5 sweet / kernel 7.1.0-sm7150+.
# Implementasi TAHAP 4B.5 sesuai docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md.
# Root: LABEL=UTROOT pada partisi ext4. Tanpa ubuntu.img, loop, exFAT, fsck.

export PATH=/bin:/sbin:/usr/bin:/usr/sbin

LABEL_WANTED=UTROOT
FSTYPE_WANTED=ext4
MAX_RETRY=30
NEWROOT=/newroot

# CPIO memuat /bin/busybox, tetapi tidak punya symlink bin/stat maupun bin/ls.
# Karena itu applet stat dan ls dipanggil langsung dari /bin/busybox.

ROOT_SPEC=""
ROOT_KIND=""
ROOT_VALUE=""

NEWROOT_MOUNTED=0
NEWROOT_DEV=0
NEWROOT_PROC=0
NEWROOT_SYS=0
UNIQUE_LABEL_DEV=""
UNIQUE_LABEL_ID=""
CANDIDATES=""
CANDIDATE_IDS=""
ROOT_DEV=""

log() {
    echo "UT-INITRAMFS: $*"
}

probe_blkid() {
    blkid -c /dev/null "$@" 2>/dev/null
}

# Identitas fisik block device: major:minor dari stat -L (hex).
# -L mengikuti symlink /dev/disk/by-* ke device node tujuan.
# Memakai /bin/busybox langsung karena symlink bin/stat tidak dijamin ada.
device_id() {
    di_dev=$1
    di_id=$(/bin/busybox stat -L -c '%t:%T' "$di_dev" 2>/dev/null) || return 1
    [ -n "$di_id" ] || return 1
    printf '%s\n' "$di_id"
}

same_device() {
    sd_a=$(device_id "$1") || return 1
    sd_b=$(device_id "$2") || return 1
    [ "$sd_a" = "$sd_b" ]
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
    /bin/busybox ls -l /dev/mmcblk* /dev/mmcblk*p2 /dev/mmcblk*p1 2>/dev/null || true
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

# Hitung filesystem unik berdasarkan major/minor, bukan string path.
# return: 0 = tepat satu, 1 = tidak ada, 2 = duplikat
unique_label_device() {
    ul_ids=""
    ul_count=0
    UNIQUE_LABEL_DEV=""
    UNIQUE_LABEL_ID=""
    for ul_dev in $(list_label_devices); do
        ul_id=$(device_id "$ul_dev") || continue
        [ -n "$ul_id" ] || continue
        case " $ul_ids " in
            *" $ul_id "*) continue ;;
        esac
        ul_ids="$ul_ids $ul_id"
        ul_count=$((ul_count + 1))
        UNIQUE_LABEL_DEV=$ul_dev
        UNIQUE_LABEL_ID=$ul_id
    done
    if [ "$ul_count" -gt 1 ]; then
        log "LABEL=$LABEL_WANTED ditemukan pada $ul_count device fisik berbeda: $ul_ids"
        probe_blkid || true
        return 2
    fi
    if [ "$ul_count" -eq 0 ]; then
        log "LABEL=$LABEL_WANTED belum ditemukan"
        return 1
    fi
    log "LABEL=$LABEL_WANTED unik: $UNIQUE_LABEL_DEV id=$UNIQUE_LABEL_ID"
    return 0
}

verify_candidate() {
    vc_dev=$1
    [ -b "$vc_dev" ] || {
        log "$vc_dev bukan block device yang tersedia"
        return 1
    }
    vc_id=$(device_id "$vc_dev") || {
        log "identitas $vc_dev tidak terbaca"
        return 1
    }
    if [ "$vc_id" != "$UNIQUE_LABEL_ID" ]; then
        log "$vc_dev ditolak: id=$vc_id, LABEL=$LABEL_WANTED ada di id=$UNIQUE_LABEL_ID"
        return 1
    fi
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
    ac_id=$(device_id "$ac_dev" 2>/dev/null) || ac_id=""
    if [ -n "$ac_id" ]; then
        case " $CANDIDATE_IDS " in
            *" $ac_id "*) return 0 ;;
        esac
        CANDIDATE_IDS="$CANDIDATE_IDS $ac_id"
    else
        case " $CANDIDATES " in
            *" $ac_dev "*) return 0 ;;
        esac
    fi
    CANDIDATES="$CANDIDATES $ac_dev"
}

# return: 0 = kandidat siap, 1 = belum tersedia (retry)
build_candidates() {
    CANDIDATES=""
    CANDIDATE_IDS=""
    case "$ROOT_KIND" in
        label)
            add_candidate "$UNIQUE_LABEL_DEV"
            # Fallback hanya untuk mode label/default; dedupe by identity.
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
            if ! same_device "$bc_resolved" "$UNIQUE_LABEL_DEV"; then
                fail "root=UUID=$ROOT_VALUE menunjuk device berbeda dari LABEL=$LABEL_WANTED"
            fi
            add_candidate "$bc_resolved"
            ;;
        dev)
            if [ ! -e "$ROOT_VALUE" ]; then
                log "root=$ROOT_VALUE belum tersedia"
                return 1
            fi
            [ -b "$ROOT_VALUE" ] || fail "root=$ROOT_VALUE bukan block device"
            if ! same_device "$ROOT_VALUE" "$UNIQUE_LABEL_DEV"; then
                fail "root=$ROOT_VALUE menunjuk device berbeda dari LABEL=$LABEL_WANTED"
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
    log "root terverifikasi: $tr_dev LABEL=$LABEL_WANTED TYPE=$FSTYPE_WANTED id=$UNIQUE_LABEL_ID"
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
        fail "duplikat LABEL=$LABEL_WANTED pada device fisik berbeda; pencarian dihentikan"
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

            # BusyBox switch_root membuka -c /dev/console SETELAH chroot.
            # Tanpa console yang dapat dibuka di root baru, handoff ditolak.
            if ! console_openable "$NEWROOT/dev/console"; then
                cleanup_newroot
                fail "/newroot/dev/console tidak tersedia; switch_root -c /dev/console dibatalkan"
            fi

            mount -o remount,rw "$NEWROOT" || {
                cleanup_newroot
                fail "remount rw /newroot gagal"
            }

            cd "$NEWROOT" || {
                cleanup_newroot
                fail "chdir /newroot gagal"
            }

            # exec menggantikan PID 1. Tidak ada jalur recovery setelah
            # switch_root berhasil dieksekusi.
            log "handoff ke /sbin/init via switch_root -c /dev/console"
            exec switch_root -c /dev/console "$NEWROOT" /sbin/init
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
- `root=` hanya menerima `LABEL=UTROOT`, `UUID=...`, atau `/dev/...`; semuanya tetap tunduk pada verifikasi identitas `stat -L`, `LABEL=UTROOT`, dan `TYPE=ext4`. `LABEL=` lain, nilai kosong, dan spesifikasi tidak dikenal ditolak.
- Alias path seperti `/dev/disk/by-label/UTROOT` diterima bila `stat -L` menghasilkan major/minor yang sama dengan device unik `LABEL=UTROOT`.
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
→ probe blkid -c /dev/null, hitung semua LABEL=UTROOT, dedup major/minor via stat -L
→ toleransi nol duplikat identitas fisik; alias path dihitung sekali
→ mount ro device unik LABEL=UTROOT TYPE=ext4 di /newroot
→ verifikasi /sbin/init
→ mount /newroot/dev /proc /sys
→ remount rw
→ switch_root -c /dev/console
→ systemd PID 1
```

Tidak ada klaim boot berhasil. **NOT TESTED**
