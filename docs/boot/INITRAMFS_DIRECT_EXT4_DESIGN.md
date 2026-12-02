# INITRAMFS_DIRECT_EXT4_DESIGN

Status dokumen: **IMPLEMENTED / READY FOR RE-AUDIT** — perbaikan TAHAP 4B.12 terhadap temuan audit independen M4.10-1. Sumber `/init` sudah diperbarui dan lulus harness statis; CPIO, rootfs final, QEMU, dan boot sweet masih **BLOCKED / NOT TESTED**.

Label status yang dipakai:

- **VERIFIED**: dibuktikan langsung oleh pemeriksaan read-only repository dan artefak.
- **IMPLEMENTED**: perubahan sumber sudah diterapkan di repository.
- **DESIGNED**: keputusan rancangan, belum diuji.
- **NOT TESTED**: belum ada uji runtime.
- **BLOCKED**: ada penghambat sebelum implementasi/boot.

---

## 1. Tujuan dan ruang lingkup

**IMPLEMENTED / BLOCKED (runtime)**

Dokumen ini meresmikan rancangan initramfs direct-ext4 untuk Ubuntu Touch 24.04.5 pada Redmi Note 10 Pro (sweet) dengan kernel branch v7.2 commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`.

Ruang lingkup:

- Menggantikan jalur lama `ubuntu.img` + loop device dengan partisi ext4 langsung berlabel `UTROOT`.
- Menetapkan sumber kebenaran root = `LABEL=UTROOT` + `TYPE=ext4`, bukan nama device; identitas fisik device dibuktikan lewat major/minor (`stat -L`), bukan perbandingan string path.
- Menjaga proses resolusi root bersifat read-only sampai root terverifikasi.
- Menyediakan failure path yang diagnostik dan tidak melakukan `fsck` otomatis.
- Menjadi acuan dokumentasi; `scripts/initramfs/init` diimplementasikan pada TAHAP 4B.5 dan diperbaiki pada TAHAP 4B.7, 4B.9, 4B.10, serta 4B.12 untuk pemisah record mountinfo yang portabel, sementara `build-initramfs.sh`, cmdline, rootfs, dan pipeline masih belum diubah.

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
  preflight executable dan applet BusyBox
  mount /dev /proc /sys
  parse cmdline (UUID dinormalisasi ke huruf kecil)
  blkid -c /dev/null → kumpulkan LABEL=UTROOT, dedup per major/minor (stat -L)
  tepat satu identitas fisik, lalu pastikan TYPE=ext4
  cek ulang keunikan dan identitas kandidat tepat sebelum mount
  mount -o ro device-unik /newroot
  verifikasi mountpoint + dev_t sumber dari mountinfo
  verifikasi /newroot/sbin/init
  mount pseudo-fs di /newroot, cek console dua kali
  mount -o remount,rw /newroot
        │
        ▼
exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init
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

**IMPLEMENTED / VERIFIED (harness statis)**

1. Mount `/dev`, `/proc`, `/sys` di initramfs.
2. Preflight: `/bin/busybox`, shell, `blkid`, dan applet `sh`, `stat`, `ls`, `mount`, `umount`, `mkdir`, `sleep`, `cat`, `switch_root`, `tr` harus tersedia. `switch_root` diverifikasi sebagai applet BusyBox, bukan sebagai executable terpisah wajib.
3. Baca `/proc/cmdline`. Token yang dikenal: `root=`, `rootfstype=`.
4. `rootfstype` selain `ext4` ditolak; default `ext4`.
5. `root=` diparse secara tegas. Tidak ada token `root=` → `LABEL=UTROOT`. `root=` kosong atau tidak dikenal → ditolak. Token `root=` ganda → nilai terakhir yang menang. UUID dinormalisasi ke huruf kecil dan divalidasi sebagai UUID canonical.
6. Probe `blkid` memakai `-c /dev/null` agar cache lama tidak memengaruhi hasil. RC `0` = ada hasil, RC `2` = tidak ada device/tag (retry), RC `4` atau lainnya = kegagalan operasional (gagal dengan diagnostik). stderr `blkid` tidak disembunyikan.
7. Hitung **semua** device yang memiliki `LABEL="UTROOT"`, **tanpa** filter `TYPE`. Jika `device_id()` gagal pada salah satu path berlabel, kondisi itu dianggap ambigu dan pemilihan root gagal—bukan di-`continue`.
8. Dedup hasil berdasarkan **identitas block device** (major/minor hex dari `stat -L -c '%t:%T'`), bukan string path. Output `stat` divalidasi sebagai pasangan hexadecimal.
9. Jika lebih dari satu identitas fisik → pencarian dihentikan, diagnostik, recovery. Tidak ada pemilihan acak.
10. Jika nol → retry 30×1 detik.
11. Jika tepat satu identitas → verifikasi `TYPE=ext4`; bila bukan, gagal.
12. Daftar kandidat dibangun dari `root=` dan dedup berdasarkan identitas yang sama.
13. **Sebelum** verifikasi dan mount, keunikan label dihitung ulang. Duplikat yang muncul belakangan menggagalkan boot; label yang hilang atau identitas kandidat yang berubah membuat kandidat ditolak.
14. Setiap kandidat wajib lolos: `[ -b "$dev" ]`, identitas sama dengan device unik `LABEL=UTROOT`, `LABEL=UTROOT`, `TYPE=ext4`, dan UUID cocok bila `root=UUID=...`.
15. Mount `ro` ke `/newroot`, lalu `mounted_at()` dan `/proc/self/mountinfo` dipakai untuk membuktikan mountpoint dan dev_t sumber (`major:minor` decimal) sesuai `UNIQUE_LABEL_ID`. Seluruh entri mountinfo untuk mountpoint target dikumpulkan; field wajib, optional fields, separator `-`, dan minimal 3 field sesudah separator divalidasi. Escape mountinfo (`\040`, `\011`, `\012`, `\134`) didekode. Root field harus `/`; bind-subroot ditolak. Top mount ditentukan dari hubungan parent ID / mount ID menurut `proc_pid_mountinfo(5)`, bukan dari ID terbesar maupun urutan baris. Entry target yang malformed atau tidak lengkap menggagalkan verifikasi. Jika tidak bisa dibuktikan, cleanup + kandidat ditolak.
16. Verifikasi `/newroot/sbin/init` adalah file reguler dan executable.
17. `mkdir -p` pseudo-fs diperiksa; kegagalan menghasilkan pesan eksplisit, cleanup, dan recovery. Mount `/newroot/dev`, `/newroot/proc`, `/newroot/sys`; `/newroot/run` dibuat sebagai direktori.
18. `/newroot/dev/console` diuji dua kali: sebelum `remount,rw` dan lagi tepat sebelum `cd`/`exec`. Kegagalan → cleanup + `fail()`.
19. `mount -o remount,rw /newroot`.
20. `exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`.

### Seleksi entri mount aktif

**IMPLEMENTED / VERIFIED (harness statis)**

`/proc/self/mountinfo` diparse sebagai format kernel, bukan sebagai lima field pertama saja. Setiap baris yang memuat mountpoint target harus memiliki:

- 6 field awal yang valid: mount ID, parent ID, `major:minor`, root, mountpoint, mount options;
- optional fields yang diikuti separator `-` dan minimal 3 field sesudahnya (filesystem type, mount source, super options);
- root field tepat `/`. Entri bind-subroot seperti `sub` ditolak walaupun mountpoint dan dev_t cocok;
- escape `\040`, `\011`, `\012`, `\134` yang didekode sebelum perbandingan mountpoint.

Semua entri untuk mountpoint target dikumpulkan sebagai rekor `mount ID`, `parent ID`, `major:minor`, `root`, dan `mountpoint`. Mount ID dan parent ID wajib desimal valid; mount ID duplikat ditolak. Struktur entry, separator `-`, jumlah field sesudah separator, root `/`, dan escape tetap divalidasi seperti pada 4B.9.

Pemisah rekor memakai satu karakter newline POSIX yang dibentuk via `printf '\012X'` lalu sentinel `X` dihapus; ini menghindari newline trailing yang dibuang oleh command substitution sekaligus tidak bergantung pada literal `\n` yang dalam shell POSIX bukan newline. Pemisah field tetap TAB. `NL_CHAR` didefinisikan oleh fungsi `mountinfo_chars()` di `/init`, dan harness mengambil fungsi tersebut dari source aktual tanpa menimpa nilainya.

Top mount ditentukan menurut `proc_pid_mountinfo(5)`:

- Jika mount ID suatu entry dipakai sebagai parent ID oleh entry lain pada mountpoint target yang sama, entry itu bukan top mount.
- Entry yang mount ID-nya tidak dipakai sebagai parent ID entry lain merupakan kandidat top mount.
- Harus ditemukan tepat satu kandidat. Nol kandidat (misalnya siklus parent) atau lebih dari satu kandidat (entry tak berelasi) menggagalkan verifikasi secara fail-closed.
- `major:minor` kandidat top mount inilah yang dibandingkan dengan `UNIQUE_LABEL_ID`.
- Mount ID terbesar, urutan baris, dan posisi first/last tidak dipakai sebagai dasar pemilihan.
- Parent ID yang tidak ditemukan dalam subset mountpoint target tidak dianggap malformed; parent dapat berada di luar subset yang sedang diperiksa.

Bila entri target memiliki field malformed, separator hilang, root bukan `/`, `major:minor` tidak valid, mount ID duplikat, atau kandidat top mount ambigu, verifikasi gagal dan kandidat dibatalkan. Pembacaan mountinfo mengalihkan stderr shell ke `/dev/null` dan menggantinya dengan diagnostik `log()` eksplisit, sehingga file tidak dapat dibaca tidak menghasilkan pesan `can't open` yang menyesatkan.

### Identitas perangkat block

**VERIFIED / DESIGNED**

- BusyBox 1.36.1 di CPIO memiliki applet `stat`, `readlink`, `ls`, `test`, `mount`, dan `ash`/`sh`. Ia **tidak** memiliki applet `blkid`; `blkid` adalah biner util-linux dinamis di `sbin/blkid`.
- Sumber `coreutils/stat.c` BusyBox 1.36.1 menunjukkan opsi `-L` (*Follow links*) dan format `%t` = major device hex, `%T` = minor device hex. Kode memakai `stat()` bila `-L`, sedangkan `lstat()` bila tanpa `-L`. Tanpa `-L`, symlink tidak diikuti; karena itu rancangan wajib memakai `stat -L`.
- Metode yang dipilih: **`stat -L -c '%t:%T' <path>`**, dibandingkan sebagai string. Ini langsung membaca major/minor device node, sehingga dua path berbeda yang menunjuk ke partisi fisik yang sama menghasilkan identitas sama. Implementasi memanggil `/bin/busybox stat` lewat variabel `BB_BIN` dan memvalidasi hasil sebagai pasangan hex; output kosong/malformed ditolak. Untuk perbandingan dengan `/proc/self/mountinfo`, hex diubah ke desimal secara internal tanpa bergantung pada ekspansi `16#` khusus ash.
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
- **Koreksi 4B.7:** path berlabel `UTROOT` yang gagal di-`stat` tidak dibuang; ia menghasilkan `RC=2` (ambiguitas). Keunikan juga dihitung ulang di `try_root()` tepat sebelum verifikasi/mount, sehingga duplikat yang muncul setelah pemeriksaan awal tetap menggagalkan boot.
- Aturan akhir `unique_label_device()`:
  - `RC=0` → tepat satu identitas fisik.
  - `RC=1` → tidak ada, retry sampai 30 detik.
  - `RC=2` → duplikat atau identitas tidak terbaca; gagal segera + diagnostik + recovery.
  - `RC=4` → `blkid` error operasional; gagal dengan pesan yang membedakannya dari "belum ditemukan".

### Semantik `root=`

**DESIGNED / VERIFIED (parser ash + stat)**

| Cmdline | Perilaku |
|---|---|
| tidak ada `root=` | Default `LABEL=UTROOT`; kandidat = device unik `UTROOT` + fallback p2 |
| `root=LABEL=UTROOT` | Diterima; tetap wajib lolos keunikan label, identitas, dan `TYPE=ext4` |
| `root=UUID=...` | Diterima; UUID canonical dinormalisasi ke huruf kecil sebelum `blkid -U`, lalu diverifikasi ulang pada device. Identitas `stat -L` device hasil `blkid -U` harus sama dengan device unik `LABEL=UTROOT`. Alias path diterima; device berbeda ditolak |
| `root=/dev/...` | Diterima; path harus ada, berupa block device, dan identitasnya sama dengan device unik `LABEL=UTROOT`. Symlink/alias diterima; device berbeda ditolak |
| `root=LABEL=<lain>`, `root=` kosong, atau spesifikasi tidak dikenal | Ditolak dengan pesan jelas; tidak diubah diam-diam menjadi `UTROOT` |
| `root=` muncul lebih dari sekali | Nilai terakhir yang menang |

Kandidat `UUID=` dan `/dev/...` digabungkan dengan keunikan label sebagai berikut:

1. Keunikan `LABEL=UTROOT` ditetapkan lebih dulu sebagai device acuan (identitas `major:minor`).
2. `root=UUID=...` dinormalisasi ke huruf kecil, di-resolve via `blkid -U`; UUID diverifikasi ulang pada device itu; identitasnya dibandingkan dengan acuan memakai `stat -L`. RC `2` dari `blkid` berarti "belum tersedia" dan masuk retry; RC lain (kecuali `0`) menghasilkan `fail()` dengan diagnostik.
3. `root=/dev/...` dicek keberadaannya (`-e`), lalu tipenya (`-b`), lalu identitasnya dibandingkan dengan acuan. Path yang belum ada → retry; path yang ada tetapi bukan block device → gagal.
4. Fallback `/dev/mmcblk0p2` dan `/dev/mmcblk1p2` hanya dipakai pada mode label/default, dan ikut didedup berdasarkan identitas. Untuk `UUID=`/`/dev/` eksplisit, fallback dinonaktifkan agar `root=` tidak diabaikan.

Uji parser ash 14 kasus: default, `LABEL=UTROOT`, UUID canonical huruf kecil dan huruf kapital, UUID tidak valid (`u1`), `/dev/mmcblk1p2`, `/dev/disk/by-label/UTROOT`, token ganda, `root=` kosong, `root=UUID=` kosong, `/dev/`, `bogus`, dan `rootfstype=btrfs`. Semua sesuai kebijakan. **PASS**

Uji lanjutan `build_candidates` dengan harness ash: path tidak ada → retry; path ada tetapi bukan block device → gagal; `blkid -U` menghasilkan device dengan UUID cocok dan identitas sama → diterima, termasuk lewat symlink alias; uppercase UUID dinormalisasi → diterima; UUID cocok tetapi identitas berbeda → gagal; UUID tidak cocok → gagal. Lingkungan audit tidak memiliki block device yang dapat diakses (`/dev/block` ditolak, `/proc/partitions` kosong), sehingga kasus "path block device langsung" dinilai secara konseptual: `[ -b ]` lalu `stat -L` mengikuti aturan yang sama seperti pada device stand-in. **PASS (simulasi, bukan hardware)**

### Pemilihan device fallback

**DESIGNED**

```text
/dev/mmcblk0p2
/dev/mmcblk1p2
```

Keduanya hanya diprobes pada mode label/default, tetap wajib lolos identitas unik, `LABEL=UTROOT`, dan `TYPE=ext4`. Tidak ada `mmcblk*p1` dalam daftar root. Dedup identitas mencegah fallback yang merupakan alias device yang sama diuji dua kali. Untuk `root=UUID=...` atau `root=/dev/...` eksplisit, fallback tidak dipakai.

### Batas jaminan TOCTOU

**DESIGN REVIEW**

Perbaikan 4B.7 menutup celah yang dapat dideteksi dari Userspace initramfs:

- keunikan label dicek ulang tepat sebelum mount;
- identitas kandidat dicocokkan lagi dengan acuan;
- setelah mount, kernel `/proc/self/mountinfo` harus membuktikan dev_t sumber yang sama.

Batas yang masih ada:

- antara pemeriksaan terakhir dan `mount(2)`, path masih dapat berganti; jika perangkat dilepas dan muncul kembali dengan **dev_t, label, UUID, dan TYPE yang sama**, initramfs minimal ini tidak memiliki cara andal untuk membedakan perangkat lama dan baru;
- `blkid` membaca superblock sebelum mount, jadi perubahan metadata antara pembacaan dan mount hanya terdeteksi bila mengubah dev_t atau hasil verifikasi pasca-mount;
- jaminan ini bukan pengganti penguncian hotplug/udev yang tidak tersedia di CPIO.

Dengan demikian TOCTOU **dibatasi**, tidak dinyatakan terselesaikan sepenuhnya. **NOT TESTED** pada block device nyata.

---

## 5. Kebijakan read-only lalu remount rw

**IMPLEMENTED / DESIGNED**

- Selama pencarian dan verifikasi, `blkid` hanya membaca superblock dan mount root memakai `-o ro`.
- Tidak ada `fsck`, `e2fsck`, atau perbaikan otomatis.
- `rw` hanya diterapkan setelah:
  1. device unik ditemukan dan dicek ulang tepat sebelum mount,
  2. tipe, label, dan identitas terverifikasi,
  3. mount `ro` berhasil,
  4. mountpoint dan dev_t sumber terbukti dari `/proc/self/mountinfo`,
  5. `/sbin/init` ada dan executable,
  6. pseudo-filesystem root baru berhasil dipasang,
  7. `/newroot/dev/console` dapat dibuka (dua kali, sebelum `remount` dan sebelum `exec`).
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
| `blkid` tidak tersedia / error operasional (RC ≠ 0,2) | `fail()` dengan pesan spesifik + diagnostik; tidak disamakan dengan "belum ditemukan" |
| Identitas device tidak terbaca atau output `stat` malformed | kandidat ditolak; pada device berlabel `UTROOT` → ambiguitas, `RC=2`, recovery |
| Label duplikat pada device fisik berbeda, termasuk yang muncul setelah pemeriksaan awal | gagal segera, diagnostik, recovery |
| Bukan block device | kandidat ditolak / `fail()` pada mode eksplisit |
| `TYPE` bukan `ext4` | `fail()`, diagnostik |
| `LABEL` bukan `UTROOT` | kandidat ditolak, diagnostik |
| UUID tidak valid / tidak cocok / device berbeda | `fail()`, diagnostik; huruf kapital dinormalisasi sebelum pencarian |
| mount `ro` gagal | kandidat ditolak, kandidat lain/retry |
| mountpoint tidak terdaftar atau dev_t sumber tidak cocok di mountinfo | cleanup, kandidat ditolak |
| `/sbin/init` tidak ada/tidak executable | cleanup mount, kandidat ditolak |
| `mkdir` pseudo-fs `/newroot` gagal | pesan eksplisit + cleanup berurutan + `fail()` |
| mount pseudo-fs `/newroot` gagal | cleanup berurutan, `fail()` |
| `/newroot/dev/console` tidak dapat dibuka atau hilang sebelum handoff | cleanup, `fail()`; handoff dibatalkan |
| remount `rw` gagal | cleanup, `fail()` |
| `chdir /newroot` gagal | cleanup, `fail()` |
| `exec switch_root` gagal | TIDAK dapat dipulihkan oleh skrip; PID 1 berhenti di BusyBox |

Aturan cleanup:

- Urutan pembongkaran: `/newroot/sys`, `/newroot/proc`, `/newroot/dev`, lalu `/newroot`.
- `cd /` dilakukan sebelum umount agar mountpoint tidak dipakai sebagai cwd.
- Setelah handoff dimulai, skrip **tidak** kembali ke loop retry. Tidak ada mount tertinggal yang dipakai ulang.
- Sengaja tidak memakai `set -e` maupun `trap`. Kegagalan perintah ditangani eksplisit, sehingga recovery shell tidak dimatikan oleh `set -e`; `exec switch_root` juga tidak dibungkus mekanisme yang dapat menimpa PID 1. **DESIGN REVIEW**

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
- **Klarifikasi 4B.7:** `stat("/init")` di `switch_root.c` BusyBox 1.36.1 dieksekusi **sebelum** `chroot`, jadi yang diperiksa adalah `/init` di rootfs initramfs lama, bukan `/newroot/sbin/init`. Validasi `/newroot/sbin/init` dilakukan sendiri oleh skrip kita dengan `-f` dan `-x` sebelum handoff.
- Implementasi tidak menambahkan `trap` sinyal agar tidak mengganggu recovery shell maupun `exec switch_root`. PID 1 dapat menerima sinyal_default kernel; perilaku sinyal saat boot belum diuji pada hardware. **NOT TESTED**

### Batas switch_root

**VERIFIED / BLOCKED**

- BusyBox `switch_root` mensyaratkan PID 1, newroot sebagai mountpoint, old root ramfs/tmpfs, dan `/init` reguler. **VERIFIED**
- Jika `execv` gagal setelah `mount --move` dan `chroot`, BusyBox memanggil `bb_perror_msg_and_die`; PID 1 berhenti dan tidak ada recovery dari skrip. **BLOCKED** untuk penanganan runtime; mitigasi adalah verifikasi `/sbin/init` sebelum handoff dan uji statis/QEMU.

---

## 7. Dependensi BusyBox dan blkid

**VERIFIED**

Dari CPIO canonical initramfs:

- BusyBox: `ELF64 AArch64`, `EXEC`/static, versi `1.36.1 (Ubuntu 1:1.36.1-6ubuntu3.1)`.
- Applet yang dibutuhkan dan terbukti ada di biner: `stat`, `ls`, `find`, `mount`, `umount`, `switch_root`, `sh`, `sleep`, `cat`, `mkdir`, `tr`. `preflight()` memverifikasi applet yang dipakai `/init` lewat `/bin/busybox --list`; `switch_root` diverifikasi sebagai applet, bukan sebagai file executable terpisah.
- Semua applet yang dipakai setelah early boot dipanggil sebagai `"$BB_BIN" <applet ...>` (`BB_BIN=/bin/busybox`), sehingga tidak bergantung pada keberadaan symlink `bin/mount`, `bin/switch_root`, dan sejenisnya bila CPIO direbuild. Symlink yang ada saat ini tetap tercatat sebagai informasi audit.
- Symlink yang sudah ada: `bin/cat`, `bin/echo`, `bin/losetup`, `bin/mkdir`, `bin/mount`, `bin/sh`, `bin/sleep`, `bin/switch_root`, `bin/umount`.
- Tidak ada koreksi wajib `bin/ls` atau `bin/find`: implementasi `/init` memanggil semua applet melalui `$BB_BIN` (`/bin/busybox`), termasuk `stat`, `ls`, `mount`, dan `switch_root`. Symlink `bin/ls`/`bin/find` tidak dibutuhkan untuk jalur `/init` ini. Catatan ini menggantikan instruksi lama yang menyatakan keduanya wajib ditambahkan saat CPIO dibangun.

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
- Exit status yang dipakai: `0` = ada hasil, `2` = token/device tidak ditemukan, `4` = usage/error operasional (selain itu dianggap error eksekusi). Implementasi membedakan RC `2` dari kegagalan nyata dan tidak membuang stderr `blkid`. **IMPLEMENTED**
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
scripts/build-all.sh  jalur u-boot.bin + esp.img + vmlinuz.efi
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
- Implementasi `scripts/initramfs/init` (TAHAP 4B.5, diperbaiki 4B.7/4B.9) lolos `sh -n` pada `sh` host dan BusyBox ash 1.36.1 dari CPIO. **PASS**
- Audit independen TAHAP 4B.6 menemukan C1 (uniqueness tidak dicek ulang sebelum mount), M1 (`stat` gagal dibuang), M2 (TOCTOU pasca-verifikasi), M3 (preflight/error `blkid` senyap), M4/M5 minor. **VERIFIED**
- Audit independen TAHAP 4B.8 menyimpulkan **NOT READY FOR CPIO REVIEW** dengan Major M4: `mount_source_matches()` berhenti pada entri mountinfo pertama yang cocok dan tidak menolak bind-subroot. Minor: separator tidak divalidasi, stderr shell bocor saat mountinfo tidak dapat dibaca, celah harness, dan instruksi symlink usang. **VERIFIED**
- Harness identitas: alias `/dev/stdout` ↔ `/proc/self/fd/1` → `0:0` sama; `/dev/null` `1:3` vs `/dev/zero` `1:5` berbeda; output `stat` malformed ditolak. **PASS**
- Harness dedup label: dua alias → `RC=0`; alias + device fisik lain → `RC=2`; tanpa label → `RC=1`; device berlabel yang gagal di-`stat` → `RC=2`; `blkid` RC `4` → `RC=4`. **PASS**
- Harness parsing 14 kasus `root=` termasuk UUID canonical uppercase/lowercase, UUID invalid, token ganda, `root=` kosong, `/dev/` tidak lengkap, dan `rootfstype=btrfs`. **PASS**
- Harness retry: 30 retry + 30 `sleep` saat label tidak ada maupun kandidat belum siap; duplikat → 0 retry, gagal segera. **PASS**
- Harness P1: duplikat muncul setelah pemeriksaan awal → `fail()` sebelum verify/mount; label hilang atau identitas kandidat berubah → kandidat ditolak. **PASS**
- Harness P3: `mountinfo` hex/desimal cocok (`fd:1` ↔ `253:1`), mismatch → cleanup, mountpoint escaped `\040` didekode. **PASS**
- Harness 4B.9 mountinfo: single match `PASS`, single mismatch `FAIL`, duplikat target dengan entri pertama cocok dan entri terakhir mismatch `FAIL`, duplikat target dengan entri pertama mismatch dan entri terakhir cocok `PASS`, optional fields `PASS`, separator `-` hilang `FAIL`, root `/` diterima, bind-subroot `FAIL`, semua escape `\040`/`\011`/`\012`/`\134` didekode, mountinfo tidak dapat dibaca `FAIL` tanpa kebocoran pesan shell, `major:minor` malformed `FAIL` (`zz:1`, `1:zz`), field sesudah separator kurang dari 3 `FAIL`, entry target aktif malformed/subroot/tanpa separator `FAIL` meskipun ada entry valid lain. **PASS (81 assertion harness, simulasi)**
- Harness 4B.9 alur root: `mount -o ro` gagal → retry habis → `fail()` → cleanup → recovery shell; tidak ada handoff `switch_root`. **PASS**
- Harness 4B.9 parser dijalankan langsung pada fungsi implementasi `scripts/initramfs/init`; mock hanya menggantikan perintah eksternal (`busybox`, `blkid`, `/proc/self/mountinfo`, device stand-in). **VERIFIED**
- Harness 4B.10 deteksi top mount: A single mount diterima/mismatch ditolak; B normal stacking memilih child sebagai top; C reverse ID tetap memilih child walaupun ID-nya lebih kecil; D three-level stacking memilih C; E duplicate target hanya top mount yang menentukan hasil; F dua kandidat top tak berelasi ditolak; G mount ID duplikat ditolak; H parent ID invalid ditolak; I parent di luar subset diterima; tambahan siklus parent dan dua top dengan satu child ditolak. **PASS**
- Harness 4B.10 mempertahankan optional fields, separator wajib, escape decoding, root `/`, bind-subroot rejection, mountinfo unreadable fail-closed tanpa kebocoran stderr, serta diagnostik `log()`. **PASS**
- Total harness final 4B.10: **95 assertion PASS**, tidak ada kegagalan. **VERIFIED (simulasi)**
- Harness 4B.12: `NL_CHAR` dibuktikan sebagai satu karakter newline `0a` pada BusyBox ash; harness memuat `scripts/initramfs/init` aktual dan memanggil `mountinfo_chars()` dari source tersebut tanpa menimpa `NL_CHAR`. **PASS**
- Assertion jumlah rekor: 1 entry → `RECORDS=1`; A→B → `RECORDS=2`; top mismatch pada dua entry → `RECORDS=2`; A→B→C → `RECORDS=3`; reverse ID dua entry → `RECORDS=2`. **PASS**
- Seluruh test 4B.10 (A–I), optional fields, separator, escape decoding, root `/`, bind-subroot, unreadable mountinfo, parent cycle, dua top dengan satu child, dan regresi 4B.7–4B.11 tetap **PASS**.
- Total harness final 4B.12: **103 assertion PASS**, tidak ada kegagalan. **VERIFIED (simulasi)**
- Harness P4: `blkid` tidak ada → gagal di preflight; `blkid` RC `4` → dibedakan dari "belum ditemukan"; stderr tidak disembunyikan. **PASS**
- Harness P6: UUID uppercase dinormalisasi ke lowercase dan diterima; device hasil resolver berbeda identitas ditolak. **PASS**
- Harness P7: `mkdir` gagal → pesan eksplisit + cleanup; mount pseudo-fs gagal → cleanup; console dicek dua kali; recovery shell tetap dapat dipanggil setelah `fail()`. **PASS**
- Harness urutan mount/verifikasi: early mounts → preflight → parse → unique → build → `try_root` (recheck unique → verify → `mount ro` → mountinfo identity → cek `/sbin/init`) → pseudo-fs `/newroot` → console → `remount,rw` → console → `cd` → `switch_root -c /dev/console`. **PASS**
- Konfigurasi kernel untuk virtio-blk, PL011, ext4, devtmpfs, sysfs, gzip.
- Status git repository sebelum perbaikan 4B.7: clean pada commit `6376670`, branch `main`, remote `fianajzah-ui/ut-sweet-device`. **VERIFIED**
- Status git repository sebelum perbaikan 4B.9: clean pada commit `1f40afa52e6aa80890ae233465553ec280692e1a`, branch `main`, remote `refs/heads/main` pada commit yang sama. **VERIFIED**
- Status git repository sebelum perbaikan 4B.10: clean pada commit `9f6cbf1f8b6e7a696e18eb9f52e8d24c8426a494`, branch `main`, remote `refs/heads/main` pada commit yang sama. **VERIFIED**
- Status git repository sebelum perbaikan 4B.12: clean pada commit `9218f2d2f6814989777ffc251eb3ca8531b266e9`, branch `main`, remote `refs/heads/main` pada commit yang sama. **VERIFIED**

Seluruh hasil di atas adalah pengujian statis/simulasi dengan harness sementara. Tidak ada block device nyata, CPIO, QEMU, atau perangkat sweet yang dipakai.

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

**READY FOR RE-AUDIT / BLOCKED (build & runtime)**

Status saat ini:

- Audit TAHAP 4B.2 selesai. **VERIFIED**
- Audit TAHAP 4B.3 selesai: duplikasi label, cache `blkid`, dan semantik `root=` difinalisasi. **VERIFIED**
- Audit TAHAP 4B.4 selesai: identitas block device dipilih berdasarkan `stat -L` major/minor; alias path dianalisis. **VERIFIED**
- Implementasi TAHAP 4B.5: `scripts/initramfs/init` dibuat dan lulus uji statis/harness. **VERIFIED**
- Audit independen TAHAP 4B.6 selesai dengan keputusan **NOT READY FOR CPIO**. **VERIFIED**
- Perbaikan TAHAP 4B.7: P1–P7 diterapkan pada `scripts/initramfs/init`; dokumentasi diselaraskan. **IMPLEMENTED**
- Audit independen TAHAP 4B.8: **NOT READY FOR CPIO REVIEW** karena Major M4 pada pemilihan entri mountinfo. **VERIFIED**
- Perbaikan TAHAP 4B.9: parser mountinfo format kernel, penolakan bind-subroot, validasi separator dan field, fail-closed pada entri target malformed, diagnostik baca tanpa kebocoran stderr shell, serta cleanup/recovery saat `mount -o ro` gagal. **IMPLEMENTED / VERIFIED (harness statis)**
- Perbaikan TAHAP 4B.10: top mount dipilih dari hubungan parent ID / mount ID sesuai `proc_pid_mountinfo(5)`; mount ID terbesar dan urutan baris tidak dipakai; mount ID duplikat, parent ID invalid, nol/lebih dari satu kandidat top ditolak. **IMPLEMENTED / VERIFIED (harness statis)**
- Perbaikan TAHAP 4B.12: `NL_CHAR` diproduksi sebagai newline POSIX nyata melalui `printf '\012X'` + penghapusan sentinel; rekor mountinfo dipisah per newline dan tetap memakai TAB sebagai pemisah field; algoritma parent ID / mount ID tidak diubah. **IMPLEMENTED / VERIFIED (harness statis)**
- Identitas pada block device sweet nyata belum diuji; hanya mekanisme `stat -L` yang terverifikasi pada device stand-in. **NOT TESTED**
- Kernel v7.2 branch/commit tervalidasi: `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`, run `46276478812`. **VERIFIED**
- Rootfs final belum tersedia; integrasi 893 modul dan firmware belum selesai. **BLOCKED**
- `build-initramfs.sh`, cmdline, pipeline, workflow: **DESIGNED**, belum diubah.
- CPIO belum dibangun/direpack. **BLOCKED**
- QEMU belum dijalankan. **BLOCKED**
- Boot sweet belum diuji. **BLOCKED**
- Keputusan tahap ini: **READY FOR RE-AUDIT**, bukan `READY FOR CPIO`.

Tahap berikutnya, setelah izin tulis diberikan:

1. Kunci artefak v7.2 sebagai satu-satunya sumber kernel; jangan jalankan `build-kernel.sh` lama.
2. Selaraskan `pins.env`, `env.sh`, `fetch-kernel.sh`, `build-kernel.sh`, `build-all.sh` ke v7.2 atau buat jalur baru yang memakai artefak GitHub.
3. Bangun rootfs final: ext4 `UTROOT`, 893 modul, `depmod -a 7.1.0-sm7150+`, firmware path DTB, DTB sweet, perbaiki `modules-load.d`.
4. Terapkan cmdline EFI `console=tty0 ro root=LABEL=UTROOT rootfstype=ext4 rootwait init=/init` (`/init` sudah diterapkan).
5. Perbarui `build-initramfs.sh`: hapus `losetup`; pertahankan path loader/libc/libblkid. Symlink `bin/ls` dan `bin/find` tidak diperlukan oleh `/init` karena semua applet dipanggil lewat `/bin/busybox`.
6. Repack dan verifikasi statis CPIO.
7. Uji QEMU logika initramfs dengan kernel uji virtio-mmio.
8. Uji jalur EFI terpisah.
9. Baru rencanakan layout partisi p1/p2 dan uji perangkat dengan recovery/fastboot tersedia.

Tidak ada klaim boot berhasil tanpa uji runtime nyata.

---

## Lampiran A — Implementasi `/init` (sumber: `scripts/initramfs/init`, TAHAP 4B.12)

```sh
#!/bin/sh
# Initramfs direct-ext4 untuk UT 24.04.5 sweet / kernel 7.1.0-sm7150+.
# Implementasi TAHAP 4B.12 sesuai docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md.
# Root: LABEL=UTROOT pada partisi ext4. Tanpa ubuntu.img, loop, exFAT, fsck.

export PATH=/bin:/sbin:/usr/bin:/usr/sbin

LABEL_WANTED=UTROOT
FSTYPE_WANTED=ext4
MAX_RETRY=30
NEWROOT=/newroot

# CPIO memuat /bin/busybox, tetapi tidak punya symlink bin/stat maupun bin/ls.
# Semua applet dipanggil lewat variabel agar dapat diverifikasi saat preflight.
BB_BIN=/bin/busybox
SH_BIN=/bin/sh
SH_MODE=direct
BLKID_BIN=""
BLKID_PATHS="/sbin/blkid /usr/sbin/blkid"
MOUNTINFO=/proc/self/mountinfo
MOUNTS=/proc/mounts
MS_RECORD_COUNT=0

# Karakter escape mountinfo (field mount point). NL_CHAR dibentuk memakai
# sentinel karena command substitution membuang newline di akhir output.
mountinfo_chars() {
    TAB_CHAR=$(printf '\011')
    BS_CHAR=$(printf '\134')
    NL_CHAR=$(printf '\012X')
    NL_CHAR=${NL_CHAR%X}
}
mountinfo_chars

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
BLKID_RC=0

log() {
    echo "UT-INITRAMFS: $*"
}

# Jalankan blkid dengan cache kosong. Status:
#   0 = ada hasil, 2 = tidak ada device/tag yang cocok, 4 = error operasional,
#   lainnya = error eksekusi/library.
# stderr sengaja tidak dibungkam supaya kegagalan nyata terlihat di console.
probe_blkid() {
    BLKID_RC=0
    if [ -n "$BLKID_BIN" ]; then
        "$BLKID_BIN" -c /dev/null "$@"
    else
        blkid -c /dev/null "$@"
    fi
    BLKID_RC=$?
    return "$BLKID_RC"
}

bb_has_applet() {
    bh_wanted=$1
    "$BB_BIN" --list 2>/dev/null | {
        while IFS= read -r bh_line; do
            [ "$bh_line" = "$bh_wanted" ] && exit 0
        done
        exit 1
    }
}

preflight() {
    [ -x "$BB_BIN" ] || fail "executable wajib tidak tersedia: $BB_BIN"

    if [ -x /bin/sh ]; then
        SH_BIN=/bin/sh
        SH_MODE=direct
    else
        # Shebang /bin/sh normalnya sudah menggagalkan kasus ini lebih awal.
        # Tetap disiapkan agar recovery memakai BusyBox sh bila memungkinkan.
        SH_BIN=$BB_BIN
        SH_MODE=busybox
        log "WARNING: /bin/sh tidak tersedia; recovery memakai BusyBox sh"
    fi

    for pf_applet in sh stat ls mount umount mkdir sleep cat switch_root tr; do
        bb_has_applet "$pf_applet" || fail "applet BusyBox wajib tidak tersedia: $pf_applet"
    done

    BLKID_BIN=""
    for pf_candidate in $BLKID_PATHS; do
        if [ -x "$pf_candidate" ]; then
            BLKID_BIN=$pf_candidate
            break
        fi
    done
    [ -n "$BLKID_BIN" ] || fail "blkid tidak ditemukan di /sbin maupun /usr/sbin"

    # Probe awal membedakan "tidak ada device" (rc 2) dari error (rc 4/lainnya).
    "$BLKID_BIN" -c /dev/null >/dev/null 2>&1
    pf_rc=$?
    case "$pf_rc" in
        0|2) ;;
        *) fail "blkid preflight gagal dengan rc=$pf_rc" ;;
    esac

    log "preflight executable dan applet OK"
}

# Identitas fisik block device: major:minor dari stat -L (hex), tervalidasi.
# -L mengikuti symlink /dev/disk/by-* ke device node tujuan.
device_id() {
    di_dev=$1
    di_id=$("$BB_BIN" stat -L -c '%t:%T' "$di_dev" 2>/dev/null) || return 1
    case "$di_id" in
        *:*) di_major=${di_id%%:*}; di_minor=${di_id#*:} ;;
        *) return 1 ;;
    esac
    case "$di_major" in
        ''|*[!0-9a-fA-F]*) return 1 ;;
    esac
    case "$di_minor" in
        ''|*[!0-9a-fA-F]*) return 1 ;;
    esac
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
    done < "$MOUNTS" 2>/dev/null
    return 1
}

# Decode escape mountinfo: \040, \011, \012, \134.
mountinfo_unescape() {
    mu_in=$1
    mu_out=
    while [ -n "$mu_in" ]; do
        case "$mu_in" in
            \\040*) mu_out="$mu_out "; mu_in=${mu_in#????} ;;
            \\011*) mu_out="$mu_out$TAB_CHAR"; mu_in=${mu_in#????} ;;
            \\012*) mu_out="$mu_out$NL_CHAR"; mu_in=${mu_in#????} ;;
            \\134*) mu_out="$mu_out$BS_CHAR"; mu_in=${mu_in#????} ;;
            *) mu_out="$mu_out${mu_in%"${mu_in#?}"}"; mu_in=${mu_in#?} ;;
        esac
    done
    printf '%s\n' "$mu_out"
}

hex_to_dec() {
    hd_in=$1
    case "$hd_in" in ''|*[!0-9a-fA-F]*) return 1 ;; esac
    hd_out=0
    while [ -n "$hd_in" ]; do
        hd_c=${hd_in%"${hd_in#?}"}
        case "$hd_c" in
            0) hd_v=0 ;; 1) hd_v=1 ;; 2) hd_v=2 ;; 3) hd_v=3 ;;
            4) hd_v=4 ;; 5) hd_v=5 ;; 6) hd_v=6 ;; 7) hd_v=7 ;;
            8) hd_v=8 ;; 9) hd_v=9 ;;
            a|A) hd_v=10 ;; b|B) hd_v=11 ;; c|C) hd_v=12 ;;
            d|D) hd_v=13 ;; e|E) hd_v=14 ;; f|F) hd_v=15 ;;
        esac
        hd_out=$((hd_out * 16 + hd_v))
        hd_in=${hd_in#?}
    done
    printf '%s\n' "$hd_out"
}

dec_normalize() {
    dn_in=$1
    case "$dn_in" in ''|*[!0-9]*) return 1 ;; esac
    dn_out=$dn_in
    while [ "${dn_out#0}" != "$dn_out" ] && [ ${#dn_out} -gt 1 ]; do
        dn_out=${dn_out#0}
    done
    printf '%s\n' "$dn_out"
}

# stat memakai hex, mountinfo memakai decimal. Keduanya dinormalisasi ke desimal.
normalize_hex_id() {
    nh_id=$1
    case "$nh_id" in
        *:*) nh_major=${nh_id%%:*}; nh_minor=${nh_id#*:} ;;
        *) return 1 ;;
    esac
    nh_major=$(hex_to_dec "$nh_major") || return 1
    nh_minor=$(hex_to_dec "$nh_minor") || return 1
    printf '%s:%s\n' "$nh_major" "$nh_minor"
}

normalize_dec_id() {
    nd_id=$1
    case "$nd_id" in
        *:*) nd_major=${nd_id%%:*}; nd_minor=${nd_id#*:} ;;
        *) return 1 ;;
    esac
    nd_major=$(dec_normalize "$nd_major") || return 1
    nd_minor=$(dec_normalize "$nd_minor") || return 1
    printf '%s:%s\n' "$nd_major" "$nd_minor"
}

# Ambil satu token mountinfo tanpa globbing. Dipakai karena optional fields
# sebelum separator "-" jumlahnya variabel.
mountinfo_token() {
    case "$1" in
        *' '*)
            mit_token=${1%% *}
            mit_rest=${1#* }
            ;;
        *)
            mit_token=$1
            mit_rest=
            ;;
    esac
}

# Buktikan dari kernel bahwa mountpoint berasal dari dev_t yang diharapkan.
# Format kernel diparse lengkap: 6 field wajib, optional fields, separator "-",
# lalu minimal 3 field sesudah separator. Top mount ditentukan dari hubungan
# parent ID / mount ID menurut proc_pid_mountinfo(5), bukan dari ID terbesar
# maupun urutan baris. Entry target yang tidak lengkap/malformed menggagalkan
# verifikasi secara fail-closed.
mount_source_matches() {
    ms_target=$1
    ms_expected_hex=$2
    ms_expect=$(normalize_hex_id "$ms_expected_hex") || return 1
    MS_RECORD_COUNT=0

    if [ ! -r "$MOUNTINFO" ]; then
        log "mountinfo $MOUNTINFO tidak dapat dibaca"
        return 1
    fi

    # Rekor disimpan sebagai: newline + id + tab + parent + tab + dev + tab +
    # root + tab + mountpoint-mentah. Tab/newline tidak muncul pada token
    # mountinfo karena keduanya diescape kernel menjadi \011 / \012.
    ms_records=
    ms_count=0

    while IFS= read -r ms_line; do
        [ -n "$ms_line" ] || continue

        ms_rest=$ms_line
        mountinfo_token "$ms_rest"; ms_id=$mit_token; ms_rest=$mit_rest
        mountinfo_token "$ms_rest"; ms_parent=$mit_token; ms_rest=$mit_rest
        mountinfo_token "$ms_rest"; ms_dev=$mit_token; ms_rest=$mit_rest
        mountinfo_token "$ms_rest"; ms_root=$mit_token; ms_rest=$mit_rest
        mountinfo_token "$ms_rest"; ms_mp=$mit_token; ms_rest=$mit_rest
        mountinfo_token "$ms_rest"; ms_opts=$mit_token; ms_rest=$mit_rest

        # Entries yang jelas bukan target diabaikan. Untuk entry target,
        # ketidakpastian format harus menggagalkan handoff.
        [ -n "$ms_mp" ] || continue
        ms_decoded=$(mountinfo_unescape "$ms_mp") 2>/dev/null || ms_decoded=""
        [ "$ms_decoded" = "$ms_target" ] || continue

        ms_id=$(dec_normalize "$ms_id") || return 1
        ms_parent=$(dec_normalize "$ms_parent") || return 1
        [ -n "$ms_dev" ] || return 1
        [ "$ms_root" = "/" ] || return 1
        [ -n "$ms_opts" ] || return 1

        # Lewati optional fields; separator wajib ada, lalu field sesudahnya.
        ms_sep=0
        ms_post=0
        while [ -n "$ms_rest" ]; do
            mountinfo_token "$ms_rest"
            ms_tok=$mit_token
            ms_rest=$mit_rest
            if [ "$ms_sep" -eq 0 ]; then
                [ "$ms_tok" = "-" ] && ms_sep=1
                continue
            fi
            ms_post=$((ms_post + 1))
        done
        [ "$ms_sep" -eq 1 ] || return 1
        [ "$ms_post" -ge 3 ] || return 1

        ms_actual=$(normalize_dec_id "$ms_dev") || return 1

        # Mount ID duplikat tidak mungkin pada mountinfo kernel yang valid.
        case "$ms_records" in
            *"$NL_CHAR$ms_id$TAB_CHAR"*) return 1 ;;
        esac

        ms_records="$ms_records$NL_CHAR$ms_id$TAB_CHAR$ms_parent$TAB_CHAR$ms_actual$TAB_CHAR$ms_root$TAB_CHAR$ms_mp"
        ms_count=$((ms_count + 1))
    done 2>/dev/null < "$MOUNTINFO"

    MS_RECORD_COUNT=$ms_count
    [ "$ms_count" -ge 1 ] || return 1

    # Top mount = mount ID yang tidak dipakai sebagai parent ID entry lain
    # pada mountpoint target yang sama. Parent di luar subset tidak masalah.
    ms_top_count=0
    ms_top_dev=

    while IFS= read -r ms_rec; do
        [ -n "$ms_rec" ] || continue
        ms_r_id=${ms_rec%%"$TAB_CHAR"*}
        ms_rest=${ms_rec#*"$TAB_CHAR"}
        ms_r_parent=${ms_rest%%"$TAB_CHAR"*}
        ms_rest=${ms_rest#*"$TAB_CHAR"}
        ms_r_dev=${ms_rest%%"$TAB_CHAR"*}
        ms_rest=${ms_rest#*"$TAB_CHAR"}
        ms_r_root=${ms_rest%%"$TAB_CHAR"*}
        ms_r_mp=${ms_rest#*"$TAB_CHAR"}

        case "$ms_records" in
            *"$TAB_CHAR$ms_r_id$TAB_CHAR"*) continue ;;
        esac

        ms_top_count=$((ms_top_count + 1))
        ms_top_dev=$ms_r_dev
    done <<EOF
$ms_records
EOF

    # Nol atau lebih dari satu kandidat = ambigu; jangan menebak.
    [ "$ms_top_count" -eq 1 ] || return 1
    [ "$ms_top_dev" = "$ms_expect" ] || return 1
    return 0
}

console_openable() {
    con_dev=$1
    [ -c "$con_dev" ] || return 1
    "$BB_BIN" sh -c 'exec 3<>"$1"' /bin/sh "$con_dev" 2>/dev/null
}

show_diagnostics() {
    log "cmdline = $("$BB_BIN" cat /proc/cmdline 2>/dev/null)"
    log "blkid (sebelum diagnostik, rc=$BLKID_RC):"
    probe_blkid || true
    log "blkid rc setelah diagnostik = $BLKID_RC"
    log "/proc/partitions:"
    "$BB_BIN" cat /proc/partitions 2>/dev/null || true
    log "candidate devices:"
    "$BB_BIN" ls -l /dev/mmcblk* /dev/mmcblk*p2 /dev/mmcblk*p1 2>/dev/null || true
}

recovery_shell() {
    if console_openable /dev/console; then
        log "recovery: /dev/console tersedia; shell interaktif"
        if [ "$SH_MODE" = busybox ]; then
            exec "$SH_BIN" sh < /dev/console > /dev/console 2>&1
        fi
        exec "$SH_BIN" < /dev/console > /dev/console 2>&1
    fi
    log "WARNING: /dev/console tidak dapat dibuka; memakai stdio bawaan kernel"
    if [ "$SH_MODE" = busybox ]; then
        exec "$SH_BIN" sh
    fi
    exec "$SH_BIN"
}

fail() {
    log "GAGAL: $*" >&2
    show_diagnostics >&2
    cleanup_newroot
    log "masuk shell recovery" >&2
    recovery_shell
}

cleanup_newroot() {
    cd / 2>/dev/null || true
    [ "$NEWROOT_SYS" -eq 1 ] && "$BB_BIN" umount "$NEWROOT/sys" 2>/dev/null || true
    [ "$NEWROOT_PROC" -eq 1 ] && "$BB_BIN" umount "$NEWROOT/proc" 2>/dev/null || true
    [ "$NEWROOT_DEV" -eq 1 ] && "$BB_BIN" umount "$NEWROOT/dev" 2>/dev/null || true
    [ "$NEWROOT_MOUNTED" -eq 1 ] && "$BB_BIN" umount "$NEWROOT" 2>/dev/null || true
    NEWROOT_SYS=0
    NEWROOT_PROC=0
    NEWROOT_DEV=0
    NEWROOT_MOUNTED=0
}

# return: 0 = nilai ada, 1 = tidak ada/kosong, 4 = blkid error operasional
blkid_value() {
    bv_dev=$1
    bv_key=$2
    bv_value=$(probe_blkid -s "$bv_key" -o value "$bv_dev")
    bv_rc=$?
    case "$bv_rc" in
        0)
            [ -n "$bv_value" ] || return 1
            printf '%s\n' "$bv_value"
            return 0
            ;;
        2) ;;
        *)
            log "blkid -s $bv_key -o value $bv_dev gagal dengan rc=$bv_rc"
            return 4
            ;;
    esac

    # Fallback bila format -s/-o value tidak memberi nilai pada blkid lama.
    bv_pattern="$bv_key=\""
    bv_line=$(probe_blkid "$bv_dev")
    bv_rc=$?
    case "$bv_rc" in
        0) ;;
        2) return 1 ;;
        *)
            log "blkid $bv_dev gagal dengan rc=$bv_rc"
            return 4
            ;;
    esac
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

# Cetak semua path yang dilaporkan blkid dengan LABEL=UTROOT.
# return: 0 = ada, 1 = tidak ada, 4 = blkid error operasional
list_label_devices() {
    ll_raw=$(probe_blkid)
    ll_rc=$?
    case "$ll_rc" in
        0) ;;
        2) return 1 ;;
        *)
            log "blkid probing gagal dengan rc=$ll_rc"
            return 4
            ;;
    esac
    [ -n "$ll_raw" ] || return 1
    printf '%s\n' "$ll_raw" | {
        while IFS= read -r ll_line; do
            [ -n "$ll_line" ] || continue
            ll_dev=${ll_line%%:*}
            case "$ll_line" in
                *"LABEL=\"$LABEL_WANTED\""*) [ -n "$ll_dev" ] && printf '%s\n' "$ll_dev" ;;
            esac
        done
    }
    return 0
}

# Hitung filesystem unik berdasarkan major/minor, bukan string path.
# return: 0 = tepat satu, 1 = tidak ada, 2 = duplikat/ambiguitas, 4 = blkid error
unique_label_device() {
    ul_ids=""
    ul_count=0
    UNIQUE_LABEL_DEV=""
    UNIQUE_LABEL_ID=""

    ul_list=$(list_label_devices)
    ul_rc=$?
    case "$ul_rc" in
        0) ;;
        1)
            log "LABEL=$LABEL_WANTED belum ditemukan"
            return 1
            ;;
        4)
            log "LABEL=$LABEL_WANTED tidak dapat dicari karena blkid gagal"
            return 4
            ;;
        *)
            log "LABEL=$LABEL_WANTED tidak dapat dicari (rc=$ul_rc)"
            return 4
            ;;
    esac

    for ul_dev in $ul_list; do
        # P2: jangan buang device berlabel yang identitasnya gagal dibaca.
        ul_id=$(device_id "$ul_dev") || {
            log "LABEL=$LABEL_WANTED pada $ul_dev gagal diverifikasi identitasnya"
            return 2
        }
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

# UUID canonical case-insensitive dinormalisasi ke huruf kecil.
uuid_normalize() {
    un_in=$1
    un_out=$(printf '%s' "$un_in" | "$BB_BIN" tr 'ABCDEF' 'abcdef')
    case "$un_out" in
        *[!0-9a-f-]*) return 1 ;;
    esac
    case "$un_out" in
        ????????-????-????-????-????????????) ;;
        *) return 1 ;;
    esac
    printf '%s\n' "$un_out"
}

# return: 0 = lolos, 1 = kandidat ditolak, 4 = blkid error operasional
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

    vc_type=$(blkid_value "$vc_dev" TYPE)
    vc_rc=$?
    case "$vc_rc" in
        0) ;;
        1) log "$vc_dev ditolak: TYPE tidak terbaca, diharapkan $FSTYPE_WANTED"; return 1 ;;
        *) return 4 ;;
    esac
    if [ "$vc_type" != "$FSTYPE_WANTED" ]; then
        log "$vc_dev ditolak: TYPE=${vc_type:-unknown}, diharapkan $FSTYPE_WANTED"
        return 1
    fi

    vc_label=$(blkid_value "$vc_dev" LABEL)
    vc_rc=$?
    case "$vc_rc" in
        0) ;;
        1) log "$vc_dev ditolak: LABEL tidak terbaca"; return 1 ;;
        *) return 4 ;;
    esac
    if [ "$vc_label" != "$LABEL_WANTED" ]; then
        log "$vc_dev ditolak: LABEL=${vc_label:-none}, diharapkan $LABEL_WANTED"
        return 1
    fi

    if [ "$ROOT_KIND" = uuid ]; then
        vc_uuid=$(blkid_value "$vc_dev" UUID)
        vc_rc=$?
        case "$vc_rc" in
            0) ;;
            1) log "$vc_dev ditolak: UUID tidak terbaca"; return 1 ;;
            *) return 4 ;;
        esac
        vc_uuid_norm=$(uuid_normalize "$vc_uuid") || vc_uuid_norm=$vc_uuid
        if [ "$vc_uuid_norm" != "$ROOT_VALUE" ]; then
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
            bc_resolved=$(probe_blkid -U "$ROOT_VALUE")
            bc_rc=$?
            case "$bc_rc" in
                0) ;;
                2)
                    log "UUID=$ROOT_VALUE belum tersedia"
                    return 1
                    ;;
                *)
                    fail "blkid -U gagal dengan rc=$bc_rc untuk UUID=$ROOT_VALUE"
                    ;;
            esac
            [ -n "$bc_resolved" ] || {
                log "UUID=$ROOT_VALUE belum tersedia"
                return 1
            }
            bc_uuid=$(blkid_value "$bc_resolved" UUID)
            bc_bv_rc=$?
            case "$bc_bv_rc" in
                0) ;;
                1) fail "UUID=$ROOT_VALUE tidak cocok pada $bc_resolved" ;;
                *) fail "blkid UUID gagal pada $bc_resolved" ;;
            esac
            bc_uuid_norm=$(uuid_normalize "$bc_uuid") || bc_uuid_norm=$bc_uuid
            if [ "$bc_uuid_norm" != "$ROOT_VALUE" ]; then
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
    for pc_token in $("$BB_BIN" cat /proc/cmdline 2>/dev/null); do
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
            pc_value=$(uuid_normalize "${ROOT_SPEC#UUID=}") || fail "UUID tidak valid: $ROOT_SPEC"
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

    # P1: keunikan label harus dibuktikan ulang tepat sebelum verifikasi/mount.
    unique_label_device
    tr_ul_rc=$?
    case "$tr_ul_rc" in
        0) ;;
        1)
            log "LABEL=$LABEL_WANTED hilang sebelum mount: $tr_dev"
            return 1
            ;;
        2)
            fail "duplikat LABEL=$LABEL_WANTED muncul sebelum mount; handoff dibatalkan"
            ;;
        *)
            fail "blkid gagal saat pemeriksaan ulang LABEL=$LABEL_WANTED (rc=$tr_ul_rc)"
            ;;
    esac

    tr_id=$(device_id "$tr_dev") || {
        log "identitas $tr_dev tidak terbaca sebelum mount"
        return 1
    }
    if [ "$tr_id" != "$UNIQUE_LABEL_ID" ]; then
        log "$tr_dev bukan lagi device LABEL=$LABEL_WANTED unik: id=$tr_id"
        return 1
    fi

    verify_candidate "$tr_dev"
    tr_vc_rc=$?
    case "$tr_vc_rc" in
        0) ;;
        1) return 1 ;;
        *) fail "blkid gagal saat verifikasi kandidat $tr_dev (rc=$tr_vc_rc)" ;;
    esac

    if ! "$BB_BIN" mount -o ro -t "$FSTYPE_WANTED" "$tr_dev" "$NEWROOT"; then
        log "mount ro gagal: $tr_dev"
        return 1
    fi
    NEWROOT_MOUNTED=1

    # P3: mounted_at saja tidak cukup. Buktikan dev_t sumber dari kernel.
    if ! mounted_at "$NEWROOT"; then
        log "mountpoint $NEWROOT tidak terdaftar setelah mount"
        cleanup_newroot
        return 1
    fi
    if ! mount_source_matches "$NEWROOT" "$UNIQUE_LABEL_ID"; then
        log "sumber mount $NEWROOT bukan device id=$UNIQUE_LABEL_ID"
        cleanup_newroot
        return 1
    fi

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
"$BB_BIN" mkdir -p /dev /proc /sys "$NEWROOT"
mounted_at /dev  || "$BB_BIN" mount -t devtmpfs devtmpfs /dev  || fail "mount devtmpfs /dev gagal"
mounted_at /proc || "$BB_BIN" mount -t proc proc /proc         || fail "mount proc /proc gagal"
mounted_at /sys  || "$BB_BIN" mount -t sysfs sysfs /sys        || fail "mount sysfs /sys gagal"

preflight
parse_cmdline

attempt=1
while [ "$attempt" -le "$MAX_RETRY" ]; do
    unique_label_device
    ul_rc=$?
    if [ "$ul_rc" -eq 2 ]; then
        fail "duplikat LABEL=$LABEL_WANTED pada device fisik berbeda; pencarian dihentikan"
    fi
    if [ "$ul_rc" -eq 4 ]; then
        fail "blkid gagal saat mencari LABEL=$LABEL_WANTED"
    fi
    if [ "$ul_rc" -ne 0 ]; then
        log "root belum ada, retry $attempt/$MAX_RETRY"
        attempt=$((attempt + 1))
        "$BB_BIN" sleep 1
        continue
    fi

    ur_type=$(blkid_value "$UNIQUE_LABEL_DEV" TYPE)
    ur_rc=$?
    case "$ur_rc" in
        0) ;;
        1) ur_type="" ;;
        *) fail "blkid TYPE gagal pada $UNIQUE_LABEL_DEV (rc=$ur_rc)" ;;
    esac
    if [ "$ur_type" != "$FSTYPE_WANTED" ]; then
        fail "LABEL=$LABEL_WANTED unik di $UNIQUE_LABEL_DEV tetapi TYPE=${ur_type:-unknown}, diharapkan $FSTYPE_WANTED"
    fi

    if ! build_candidates; then
        log "kandidat root belum siap, retry $attempt/$MAX_RETRY"
        attempt=$((attempt + 1))
        "$BB_BIN" sleep 1
        continue
    fi

    for tr_dev in $CANDIDATES; do
        if try_root "$tr_dev"; then
            if ! "$BB_BIN" mkdir -p "$NEWROOT/dev" "$NEWROOT/proc" "$NEWROOT/sys" "$NEWROOT/run"; then
                cleanup_newroot
                fail "mkdir pseudo-fs /newroot gagal"
            fi

            if mounted_at "$NEWROOT/dev"; then
                NEWROOT_DEV=1
            elif "$BB_BIN" mount -t devtmpfs devtmpfs "$NEWROOT/dev"; then
                NEWROOT_DEV=1
            else
                cleanup_newroot
                fail "mount /newroot/dev gagal"
            fi

            if mounted_at "$NEWROOT/proc"; then
                NEWROOT_PROC=1
            elif "$BB_BIN" mount -t proc proc "$NEWROOT/proc"; then
                NEWROOT_PROC=1
            else
                cleanup_newroot
                fail "mount /newroot/proc gagal"
            fi

            if mounted_at "$NEWROOT/sys"; then
                NEWROOT_SYS=1
            elif "$BB_BIN" mount -t sysfs sysfs "$NEWROOT/sys"; then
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

            "$BB_BIN" mount -o remount,rw "$NEWROOT" || {
                cleanup_newroot
                fail "remount rw /newroot gagal"
            }

            # Pemeriksaan ulang terakhir sebelum chdir/exec.
            if ! console_openable "$NEWROOT/dev/console"; then
                cleanup_newroot
                fail "/newroot/dev/console hilang sebelum handoff"
            fi

            cd "$NEWROOT" || {
                cleanup_newroot
                fail "chdir /newroot gagal"
            }

            # exec menggantikan PID 1. Tidak ada jalur recovery setelah
            # switch_root berhasil dieksekusi.
            log "handoff ke /sbin/init via switch_root -c /dev/console"
            exec "$BB_BIN" switch_root -c /dev/console "$NEWROOT" /sbin/init
        fi
    done

    log "root belum siap, retry $attempt/$MAX_RETRY"
    attempt=$((attempt + 1))
    "$BB_BIN" sleep 1
done

fail "root LABEL=$LABEL_WANTED TYPE=$FSTYPE_WANTED tidak ditemukan dalam 30 detik"
```

---

### Cmdline yang direncanakan

```text
console=tty0 ro root=LABEL=UTROOT rootfstype=ext4 rootwait init=/init
```

Batas parsing:

- `for token in $(cat /proc/cmdline)` memakai pemisahan IFS; nilai mengandung spasi/kutip tidak didukung.
- Token duplikat: nilai terakhir yang menang.
- `root=` hanya menerima `LABEL=UTROOT`, `UUID=<canonical>`, atau `/dev/...`; semuanya tetap tunduk pada verifikasi identitas `stat -L`, `LABEL=UTROOT`, dan `TYPE=ext4`. UUID huruf kapital dinormalisasi ke huruf kecil; `LABEL=` lain, nilai kosong, UUID non-canonical, dan spesifikasi tidak dikenal ditolak.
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
→ preflight executable/applet + mount /dev /proc /sys + parse cmdline
→ probe blkid -c /dev/null, hitung semua LABEL=UTROOT, dedup major/minor via stat -L
→ toleransi nol duplikat identitas fisik; stat gagal pada device berlabel = ambiguitas
→ cek ulang keunikan dan identitas kandidat sebelum mount
→ mount ro device unik LABEL=UTROOT TYPE=ext4 di /newroot
→ buktikan mountpoint + dev_t sumber dari mountinfo
→ verifikasi /sbin/init
→ mkdir + mount /newroot/dev /proc /sys; cek console
→ remount rw; cek console lagi
→ switch_root -c /dev/console
→ systemd PID 1
```

Tidak ada klaim boot berhasil. **NOT TESTED**
