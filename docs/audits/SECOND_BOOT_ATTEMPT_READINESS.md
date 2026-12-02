# Kesiapan Percobaan Boot Kedua — Ubuntu Touch Sweet (`sweet`, SM7150)

Tanggal audit: 2026-11-29  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
HEAD: `65ba6753b2f0aec6568dcf277734d79a59649230`  
Artifact rebuild: `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051`  
Sifat: **READ-ONLY**. Tidak ada build ulang, boot, reboot, fastboot, flash, `dd`, penulisan partisi/microSD, commit, atau push. Satu-satunya tulisan adalah laporan ini (plus file DTB sementara hasil dekonstruksi di `/data/data/com.termux/files/usr/tmp/opencode/ut-dtb-second-read.dtb`, bukan artifact proyek).

---

## 0. Ringkasan eksekutif

1. Antara artifact generasi pertama dan rebuild kedua, **hanya ramdisk/initramfs yang berubah**. Kernel, DTB, cmdline, alamat header, OS version, dan struktur boot image identik byte-per-byte.
2. Perbaikan `blkid` **benar-benar masuk ke initramfs final**: `/sbin/blkid` adalah ELF ARM64 executable, interpreter dan tiga dependency (`ld-linux`, `libc.so.6`, `libblkid.so.1`) hadir dengan path yang sesuai dan mode executable. Symlink lama `/bin/blkid → busybox` (yang tidak punya applet `blkid`) sudah hilang.
3. Namun jalur utama `utroot=LABEL=UTROOT:/ubuntu.img` **masih tidak akan menemukan pembawa**: label microSD yang teramati adalah `KUNKUN`, bukan `UTROOT`. Keberhasilan sangat bergantung pada fallback `/dev/mmcblk0p1:/ubuntu.img`.
4. Kegagalan “Mi logo → Fastboot” **tidak dapat dijelaskan oleh bug blkid**: skrip `/init` bila gagal melakukan `exec /bin/sh` (drop ke shell), bukan reboot ke Fastboot. Gejala tersebut lebih konsisten dengan kegagalan **sebelum** initramfs berjalan.
5. Kandidat penyebab yang tersisa (AVB, DTBO, handoff kernel) sudah didokumentasikan sebagai **UNKNOWN** di audit sebelumnya dan **tidak berubah** oleh rebuild kedua.
6. Keputusan: rebuild kedua **layak diuji dengan `fastboot boot` sementara** dengan syarat ketat, tetapi **tidak layak di-flash permanen** hanya berdasarkan audit statis ini.

---

## 1. Identifikasi artifact: boot pertama vs rebuild kedua

| Item | Generasi pertama | Rebuild kedua |
|---|---|---|
| Direktori | `ut-artifacts-46167353390/ut-sweet-24.04-mainline-220d33785f4c33a95974a83f804c92214bd5b051` | `ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051` |
| `boot.img` | 15.413.248 byte, `bfd43293e7cb3f3e41515efc2efe8ee69962e14f113fe51f4d541e01a62fbe92` | 16.424.960 byte, `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` |
| `initramfs.cpio.gz` | 1.007.049 byte, `819b7b6f6f39056e010449ecc485d020174e7ba93875d4454fed3c3657af5c92` | 2.018.681 byte, `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` |
| `Image.gz` | 14.309.052 byte, `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | identik |
| DTB | 90.088 byte, `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | identik |
| Log verifikasi | `ut-artifact-verify.log`: 69 PASS / 0 FAIL | `ut-rebuild-verify.log`: 78 PASS / 0 FAIL |
| Git commit sumber | `220d33785f4c33a95974a83f804c92214bd5b051` | `66068517a4d4999e0447a9f005914b6675c0a2de` (“Fix ARM64 blkid dependencies in initramfs”, 07:58) |
| Waktu artifact | 2026-11-29 06:35 | 2026-11-29 07:38 |

**Catatan pembuktian:** tidak ada log perangkat independen yang menyatakan `boot.img` mana yang terpasang saat pengguna melaporkan “Mi logo → Fastboot”. Log flash `ut-sweet-flash*.log` berasal dari era Halium 11 (menulis `/data/ubuntu.img` dan boot ~23 MB), sedangkan `last_log5.txt` OrangeFox mencatat flash `boot_sweet.img` (MIUI). Oleh karena itu perbandingan ini mengikuti penamaan pengguna: generasi pertama = artifact sebelum perbaikan, rebuild kedua = artifact setelah perbaikan. Jika kenyataannya percobaan pertama sudah memakai `a566e055…`, maka perbaikan blkid sudah hadir saat kegagalan dan tidak bisa menjadi penjelasnya.

---

## 2. Perubahan byte-level antar kedua `boot.img`

Dekonstruksi dilakukan di memori memakai format `boot_img_hdr_v2` (`<8s10I16s512s32s1024sIQIIQ`, 1660 byte) sesuai `scripts/make_bootimg.py`.

| Komponen | Ukuran (1 / 2) | SHA-256 (1 / 2) | Sama? | Keterangan |
|---|---:|---|---|---|
| Header mentah 1660 B | 1660 / 1660 | `d92238ef…` / `962ada5a…` | **TIDAK** | Selisih **3 byte** pada offset **16–18** (field `ramdisk_size`: `0x0F5FBD` → `0x1ECD79`) |
| Header + padding ke 4096 | 4096 / 4096 | `78a23b58…` / `61c60518…` | TIDAK | Konsekuensi dari field yang sama; sisa padding tetap NUL |
| Kernel (gzip) | 14.309.052 / 14.309.052 | `0c27c2b2…` / `0c27c2b2…` | **YA** | Identik byte-per-byte; hash sesuai manifest |
| Kernel hasil dekompresi | 39.799.296 / 39.799.296 | `b9e5ec14…` / `b9e5ec14…` | **YA** | 4 byte pertama `4d 5a 40 fa` = PE/EFI stub, normal untuk `CONFIG_EFI_STUB=y` |
| Ramdisk (gzip) | 1.007.049 / 2.018.681 | `819b7b6f…` / `75a4631e…` | **TIDAK** | Ini satu-satunya komponen fungsional yang berubah |
| Ramdisk hasil dekompresi | 1.922.048 / 4.182.528 | `5b6c11dd…` / `2903856c…` | TIDAK | Bertambah ~2,26 MB (library + blkid) |
| DTB | 90.088 / 90.088 | `d7a8c4be…` / `d7a8c4be…` | **YA** | Identik; `model = Xiaomi Redmi Note 10 Pro`, `xiaomi,sweet / qcom,sm7150` |
| Padding ekor 24 B | 24 / 24 | `9d908ecf…` / `9d908ecf…` | YA | Seluruhnya NUL |

Field header lain **tidak berubah**: magic `ANDROID!`, header version 2, page 4096, `kernel_addr 0x8000`, `ramdisk_addr 0x1000000`, `tags_addr 0x100`, `dtb_addr 0x1f00000`, `os_version 0x1A000172`, name `sweet`, `second=0`, `recovery_dtbo=0`, `id` all-zero, `extra_cmdline` all-zero.

Kesimpulan: rebuild kedua **bukan perubahan boot chain, kernel, DTB, atau cmdline**. Ia murni mengganti isi ramdisk.

---

## 3. Verifikasi perbaikan `blkid` di initramfs final

Jumlah entri cpio: 22 → 28. Entri `/init` identik di kedua generasi (`sha256 = 66fcb5f20773bddf16e0d9d8b41f0a5ac3c07a71850804503bd87bd62376e724`, sama dengan `scripts/initramfs/init` di repo) dan `bin/busybox` juga identik (`20c14959…`).

### 3.1 Yang dihapus

| Path | Mode | Isi |
|---|---|---|
| `bin/blkid` | `0120777` | symlink → `busybox` |

Pemeriksaan string pada ELF `busybox`: applet `losetup` dan `switch_root` **ada**, applet `blkid` **tidak ada**. Ini mengonfirmasi akar bug generasi pertama: `resolve_dev LABEL=…` memanggil applet yang tidak pernah terdaftar.

### 3.2 Yang ditambahkan

| Path | Mode | Ukuran (byte) | SHA-256 (12 char) | Peran |
|---|---|---:|---|---|
| `sbin/blkid` | `0100755` | 67.784 | `125e440068f9` | util-linux `blkid` ARM64, **executable** |
| `lib/ld-linux-aarch64.so.1` | `0100755` | 203.968 | `124e3f166bdc` | dynamic loader ARM64 |
| `lib/aarch64-linux-gnu/libc.so.6` | `0100755` | 1.722.920 | `f25efb2b4ed3` | glibc |
| `lib/aarch64-linux-gnu/libblkid.so.1.1.0` | `0100644` | 265.064 | `5222df2f941c` | implementasi `libblkid` |
| `lib/aarch64-linux-gnu/libblkid.so.1` | `0120777` | 17 | `1fd2df1ab2bf` | symlink → `libblkid.so.1.1.0` |
| `lib/` | `040700` | 0 | — | direktori loader |
| `lib/aarch64-linux-gnu/` | `040700` | 0 | — | direktori multiarch |

Tidak ada `bin/blkid`, tidak ada `lib64/`, tidak ada `usr/sbin/blkid`.

### 3.3 Dependensi ELF (dibaca langsung dari blob initramfs)

| File | `PT_INTERP` | `DT_NEEDED` | `SONAME` |
|---|---|---|---|
| `sbin/blkid` | `/lib/ld-linux-aarch64.so.1` | `libblkid.so.1`, `libc.so.6`, `ld-linux-aarch64.so.1` | — |
| `libblkid.so.1.1.0` | — | `libc.so.6`, `ld-linux-aarch64.so.1` | `libblkid.so.1` |
| `libc.so.6` | `/lib/ld-linux-aarch64.so.1` | `ld-linux-aarch64.so.1` | `libc.so.6` |
| `ld-linux-aarch64.so.1` | — | — | `ld-linux-aarch64.so.1` |
| `bin/busybox` | — (static) | — | — |

Semua `DT_NEEDED` memiliki file pendamping di initramfs. Loader juga memuat string default path `/lib/aarch64-linux-gnu/`, `/usr/lib/aarch64-linux-gnu/`, `/lib/`, `/usr/lib/`, sehingga resolusi tidak bergantung pada `/etc/ld.so.cache` (yang memang tidak disertakan). Kelas ELF = 64-bit, `e_machine = 0xB7` (AArch64) untuk semua file di atas.

**Batas pembuktian:** ini adalah verifikasi statis. Binary glibc AArch64 tidak dijalankan di audit ini (userspace perangkat adalah Android/Bionic), jadi “blkid berhasil membaca label” hanya didukung oleh catatan `RELEASE_NOTES.md`, bukan oleh eksekusi langsung di sini.

---

## 4. Audit skrip `/init` dari awal sampai `switch_root`

Isi `/init` di artifact identik dengan `scripts/initramfs/init` di repo. Alur:

1. `export PATH=/bin:/sbin:/usr/bin:/usr/sbin` — `sbin/blkid` dan applet busybox keduanya terjangkau.
2. `fail()` mencetak `UT-INITRAMFS: …` ke stderr lalu `exec /bin/sh`. **Tidak reboot, tidak masuk Fastboot.** Ini fakta penting untuk korelasi gejala.
3. `resolve_dev()`:
   - `LABEL=*|UUID=*` → pipeline `blkid` + pencocokan `KEY="value"` pada keluaran teks. Sekarang memakai util-linux `blkid` yang benar.
   - `PARTUUID=*` → sengaja `return 1`.
   - selain itu → dikembalikan apa adanya (path device).
4. `mkdir -p /dev /proc /sys /newroot /run/utroot`, lalu mount `devtmpfs`, `proc`, `sysfs`. Kegagalan mount → `fail()`.
5. Parsing `/proc/cmdline` untuk `utroot=`, `utroot_fallback=`, `utroot_opts=`, `utroot_fstype=`. Tanpa `utroot=` → `fail()`.
6. Kandidat = `utroot` + `utroot_fallback` + `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1`.
7. `try_root()`:
   - memisah `<dev-spec>:<path>`, resolve device, harus `[ -b "$dev" ]`;
   - `mount -t "$UTFSTYPE" -o "$UTOPTS" "$dev" /run/utroot` → dari cmdline: `-t auto -o rw`;
   - cek `/run/utroot/ubuntu.img` ada;
   - `losetup -f` lalu `losetup "$LOOP_DEV" "$IMGPATH"`;
   - `mount -o rw "$LOOP_DEV" /newroot`;
   - sukses → `cd /newroot` → `umount /run/utroot` → `exec switch_root /newroot /sbin/init`.
8. Retry 20× dengan `sleep 1`, lalu `fail()`.

### Temuan audit

| Aspek | Hasil | Catatan |
|---|---|---|
| `blkid` untuk `LABEL=UTROOT` | **Tidak akan menemukan pembawa** | `blkid /dev/block/mmcblk0p1` → `LABEL="KUNKUN" TYPE="exfat"`. Label `UTROOT` ada di dalam `ubuntu.img` (ext4), tetapi loop belum dipasang saat `resolve_dev` dipanggil. |
| Fallback device-path | **Jalur yang benar-benar dipakai** | `/dev/mmcblk0p1:/ubuntu.img` ada di cmdline dan juga di daftar kandidat hardcoded. |
| exFAT tanpa modul | **Tidak masalah** | Config tersemat kernel: `CONFIG_EXFAT_FS=y` (base `=m` sudah di-override fragment). Tidak perlu `/lib/modules` di initramfs. |
| Loop mount tanpa modul | **Tidak masalah** | `CONFIG_BLK_DEV_LOOP=y`; `loop.max_part=0` konsisten karena `ubuntu.img` adalah ext4 mentah, bukan image GPT. |
| ext4 rootfs | **Tidak masalah** | `CONFIG_EXT4_FS=y`. |
| Partisi microSD | **Tidak masalah** | `CONFIG_MSDOS_PARTITION=y`, `CONFIG_EFI_PARTITION=y`; node `/dev/block/mmcblk0p1` teramati di Android. |
| `switch_root` | **Tersedia** | Applet `switch_root` ada di busybox; `/sbin/init` di rootfs adalah symlink ke systemd (telah diverifikasi di audit sebelumnya). |
| Observability | **Lemah** | Semua pesan hanya ke console. Bila `console=tty0` tidak hidup, `UT-INITRAMFS: …` tidak terlihat dan `fail()` hanya meninggalkan shell diam. |
| Pemeriksaan `/sbin/init` sebelum `switch_root` | **Tidak ada** | Rootfs salah akan gagal di `exec`, bukan di cek awal. Bukan penyebab “logo Mi → Fastboot”, tetapi mengurangi diagnosa. |

---

## 5. Audit `boot.img` rebuild kedua

| Item | Nilai | Status |
|---|---|---|
| Magic / header version / header size | `ANDROID!` / 2 / 1660 (pad → 4096) | PASS |
| Page size | 4096 | PASS |
| `kernel_addr` / `ramdisk_addr` / `tags_addr` / `dtb_addr` | `0x8000` / `0x1000000` / `0x100` / `0x1f00000` | PASS, identik generasi 1 |
| OS version / board name | `0x1A000172` / `sweet` | PASS |
| `second`, `recovery_dtbo`, `extra_cmdline`, `id` | 0 / 0 / all-zero / all-zero | PASS |
| `kernel_size` | 14.309.052 = `Image.gz` | PASS |
| `ramdisk_size` | 2.018.681 = `initramfs.cpio.gz` | PASS |
| `dtb_size` | 90.088 = file DTB | PASS |
| Offset kernel | 4096 = page | PASS |
| Offset ramdisk | 14.315.520 = 4096 + align(kernel) | PASS |
| Offset DTB | 16.334.848 = ramdisk + align(ramdisk) | PASS |
| Padding header/kernel/ramdisk/ekor | seluruhnya NUL | PASS |
| Ukuran image | 16.424.960 < batas `max_size` 100.663.296 < partisi 134.217.728 | PASS |
| Magic gzip kernel & ramdisk, magic DTB | benar | PASS |
| Cmdline | identik persis dengan `configs/boot/cmdline.txt` di kedua generasi | PASS |
| `CONFIG_CMDLINE` kernel | `""`, `CONFIG_CMDLINE_FORCE` tidak ada | Cmdline berasal dari header/bootloader, bukanから kernel |
| DTB `/chosen` | `stdout-path = "serial0:115200n8"`, `bootargs = "earlycon console=ttyMSM0,115200"` | Berbeda dengan DTS v7.2 (`console=null`); `console=tty0` dari header tetap jadi sumber console saat boot |
| DTB framebuffer | `framebuffer@9c000000`, `simple-framebuffer`, 1080×2400, `a8r8g8b8` | Mendukung console framebuffer awal |
| Identitas DTB | `msm-id <0x16d 0>`, `board-id <0x2e 0>` | Sesuai sweet |
| Footer AVB | tidak ada di `boot.img` | Sudah dibahas di `AVB_FOOTER_TERMUX_WRITE.md`; tidak diubah |

Tidak ada masalah struktural pada `boot.img` rebuild kedua.

---

## 6. Kompatibilitas bootloader sweet dengan metode temporary boot

Bukti yang **tersedia** (tidak ditambah atau direkayasa):

- `docs/audits/FINAL_BOOT_READINESS.md` §9 merekomendasikan `fastboot boot boot.img` sebagai metode paling aman karena tidak menulis partisi, dengan OrangeFox + `boot_sweet.img` sebagai rollback.
- `docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md` §4–5 merangkum arsip wiki postmarketOS: panduan mainlining SM7150 memakai `fastboot boot` langsung saat bring-up (tanpa flash), dan U-Boot sendiri di-boot dengan mekanisme yang sama melalui ABL. Port final pmOS memilih U-Boot sebagai *hard dependency*, tetapi itu keputusan desain, bukan bukti bahwa ABL tidak bisa menjalankan kernel Linux.
- Dokumen yang sama mencatat sweet adalah perangkat **A-only**, AVB aktif, dan `dtbo` stok berisiko mengkorupsi DTB mainline bila diterapkan ABL.
- Binary `fastboot` memang ada di PATH Termux (`/data/data/com.termux/files/usr/bin/fastboot`), tetapi **tidak dijalankan** dalam audit ini.

Bukti yang **tidak ada**:

- `fastboot getvar all`;
- log bootloader/serial dari percobaan pertama;
- source atau binary bootloader `sweet`;
- konfirmasi bahwa ABL perangkat ini menerima `boot.img` unsigned maupun bahwa ia menerapkan `dtbo` ke DTB yang disematkan.

Kesimpulan disiplin: “ABL SM7150 dapat menjalankan kernel lewat `fastboot boot`" adalah **bukti dokumenter untuk kelas perangkat**, bukan fakta terverifikasi untuk unit ini. Jangan menyatakan kemampuan bootloader sweet sebagai fakta sebelum `getvar`/log tersedia. `fastboot boot` juga **tidak menghapus** risiko DTBO: partisi `dtbo` tetap ada dan berisi overlay MIUI, dan rebuild kedua tidak menyentuhnya.

---

## 7. Korelasi dengan kegagalan pertama

| Penyebab yang diusulkan | Apakah diubah rebuild kedua? | Cocok dengan gejala “Mi logo → Fastboot”? | Status |
|---|---|---|---|
| `bin/blkid` symlink ke busybox tanpa applet | **Ya, diperbaiki** | **Tidak.** Skrip akan `exec /bin/sh`, bukan reboot/Fastboot | Terselesaikan, tapi bukan penjelas gejala |
| Dependency `blkid` (loader/libc/libblkid) hilang | **Ya, diperbaiki** | Tidak | Terselesaikan secara statis |
| `LABEL=UTROOT` tidak cocok dengan label `KUNKUN` | Tidak | Tidak (fallback akan dipakai) | Masih ada, tetapi teratasi oleh fallback yang sudah ada |
| AVB menolak `boot.img` tanpa footer/digest cocok | Tidak | **Ya, sangat cocok** (kembali ke bootloader/fastboot sebelum kernel) | UNKNOWN |
| ABL menerapkan DTBO MIUI ke DTB mainline | Tidak | **Ya** (early hang / reboot sebelum console) | UNKNOWN |
| Handoff kernel/EFI stub/alamat DTB | Tidak | Ya | Tidak ada bukti salah; struktur PASS |
| Cmdline UT kehilangan parameter MIUI (USB/panel) | Tidak | Sebagian (bisa membuat console/USB mati) | UNKNOWN |
| Ukuran boot image / partisi | Tidak | Tidak | PASS |
| Watchdog reset karena initramfs hang | Tidak dimodifikasi | Mungkin, tapi tidak ada log | Spekulatif, tanpa bukti |

---

## 8. Output yang diminta

### 8.1 Perubahan yang sudah benar-benar dilakukan

- `ramdisk_size` di header boot image: `1.007.049` → `2.018.681` (3 byte berubah di offset 16–18).
- Isi ramdisk: `bin/blkid` symlink dihapus; `sbin/blkid` + loader + libc + libblkid (symlink dan file nyata) + dua direktori ditambahkan.
- Ukuran `boot.img`: `15.413.248` → `16.424.960`; offset DTB bergeser `15.323.136` → `16.334.848`.
- Commit sumber: `220d337…` → `6606851…`; log verifikasi 69 PASS → 78 PASS.
- Kernel, DTB, cmdline, alamat, OS version, padding: **tidak berubah**.

### 8.2 Masalah yang sudah terselesaikan

- Bug applet `blkid` busybox (generasi pertama).
- Ketidaklengkapan dependency dinamis ARM64 untuk `blkid`.
- Inkonsistensi dokumen lama yang mengira exFAT hanya sebagai modul: config tersemat membuktikan `CONFIG_EXFAT_FS=y`, sehingga initramfs tidak memerlukan `/lib/modules` untuk pembawa microSD.

### 8.3 Masalah yang masih mungkin menyebabkan “Mi logo → Fastboot”

1. **AVB / unsigned boot image** — descriptor `boot` di `vbmeta` tidak cocok dan image tidak punya footer; kebijakan enforcement bootloader belum diukur. Paling cocok dengan gejala.
2. **DTBO MIUI diterapkan ke DTB UT** — panduan pmOS menyarankan netralisasi; kita dilarang menulis `dtbo`, sehingga risiko tidak bisa dihilangkan oleh rebuild mana pun.
3. **Cmdline/USB/framebuffer** — `console=tty0` tanpa parameter Qualcomm/MIUI bisa menyembunyikan log; tetapi tidak menjelaskan kembali ke Fastboot.
4. **Handoff ABL → kernel** — struktur `boot.img` benar, tetapi tidak ada log yang membuktikan ABL unit ini menerima image tersebut.
5. **Ketidakpastian artifact yang terpasang saat kejadian pertama** — tanpa log, tidak bisa dipastikan apakah gejala berasal dari generasi pertama atau dari image lain.

### 8.4 Pemeriksaan yang masih kurang

- `fastboot getvar all` (AVB/slot/dtbo variables) — belum pernah dijalankan.
- Log bootloader/serial saat percobaan pertama — tidak ada.
- Log kernel 6.13.4 atau pesan `UT-INITRAMFS:` — tidak ada; `pstore` hanya memuat kernel lama `4.14.348-openela-SML`.
- Eksekusi nyata `blkid` ARM64 di dalam initramfs — hanya verifikasi statis yang dilakukan di sini.
- Perilaku ABL sweet terhadap `dtbo` dan boot image unsigned — UNKNOWN.
- Nama device pembawa saat kernel mainline (apakah benar-benar `/dev/mmcblk0p1`) — belum teramati.

### 8.5 Keputusan: apakah rebuild kedua layak diuji lewat `fastboot boot`?

**CONDITIONAL YES — layak sebagai percobaan sementara, bukan flash permanen.**

Alasan:

- Rebuild kedua memperbaiki satu cacat nyata dan tidak merusak komponen lain; kernel, DTB, cmdline, dan alignment tetap identik dengan artifact terverifikasi.
- `fastboot boot` tidak menulis partisi; rollback alami adalah reboot/MIUI, dengan `boot_sweet.img` dan OrangeFox tetap siap.
- Percobaan ini akan mengubah status AVB/DTBO dari UNKNOWN menjadi bukti, dan akan menunjukkan apakah kernel 6.13.4 benar-benar start.

Syarat sebelum izin dijalankan:

1. Rekam `fastboot getvar all` terlebih dahulu.
2. Gunakan **`fastboot boot` saja**; jangan `flash`, jangan `dd`, jangan menyentuh `vbmeta`, `dtbo`, `super`, atau microSD.
3. Rekam seluruh output Fastboot dan layar/framebuffer; if kernel hidup, kumpulkan `/proc/cmdline`, `/proc/device-tree/model`, dan pesan `UT-INITRAMFS:`.
4. Jika masih kembali ke Fastboot tanpa banner kernel, hentikan analisis rootfs dan alihkan ke bootloader/AVB/DTB — perbaikan initramfs berikutnya tidak akan menolong.
5. Jika gagal karena AVB, **jangan** menulis `vbmeta` atau memakai `--disable-verification`.

Audit ini tidak menjalankan perintah tersebut.

---

## 9. Penutup

Tidak ada build ulang, reboot, fastboot, flash, penulisan partisi/microSD, commit, atau push. Tidak ada konfigurasi proyek yang diubah. Git tetap pada HEAD `65ba675…` dengan file audit sebelumnya masih untracked seperti semula.

Status akhir: **rebuild kedua benar secara struktural, tetapi belum terbukti boot; penyebab kegagalan pertama tetap UNKNOWN dan sebagian besar tidak tersentuh oleh rebuild ini.**
