# FINAL BOOT READINESS AUDIT — Ubuntu Touch 24.04 sweet

Tanggal: 2026-11-29  
Perangkat: Xiaomi Redmi Note 10 Pro (`sweet`)  
Target: Ubuntu Touch 24.04 mainline, kernel Linux 6.13.4  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
HEAD / GitHub: `65ba6753b2f0aec6568dcf277734d79a59649230`  
Status akhir: **CONDITIONAL GO** — tidak ada blocker struktural yang terkonfirmasi, tetapi dua ketidakpastian utama (AVB enforcement dan perlakuan DTBO oleh bootloader) tetap **UNKNOWN**.

> Catatan repo: `~/ut-sweet-device` tidak tersedia sebagai git repo. Clone aktif yang sinkron dengan `origin/main` dan commit GitHub di atas adalah `~/ut-sweet-device-push`. Clone `/sdcard/Download/ut-sweet-device` tertinggal di `79f58a1e01f5d8948da79e99f1bbc24f9099dcc4` dan tidak dipakai.

Audit ini **read-only**. Tidak ada reboot, flash, format, relabel, mount/unmount, perubahan partisi, perubahan artefak, commit, atau push. Satu-satunya tulisan adalah pembuatan laporan ini.

---

## 1. Ringkasan PASS / WARNING / FAIL / UNKNOWN

| Komponen | Status | Catatan singkat |
|---|---|---|
| Rootfs internal filesystem | **PASS** | ext4, label `UTROOT`, UUID `178b0c54-1c78-40b7-a84f-6481082e32b7`, state `clean`, magic `0xEF53` |
| Rootfs ukuran + SHA-256 | **PASS** | `6.442.450.944` byte; hash sumber = tujuan = wajib |
| Rootfs keterbacaan | **PASS** | `sha256sum` penuh berhasil; `/sbin/init` terbaca melalui `debugfs -n` |
| Initramfs artefak aktual | **PASS** | Skrip `init` diekstrak dari `initramfs.cpio.gz` hasil build; identik dengan source |
| Urutan pencarian rootfs | **PASS** | `LABEL=UTROOT`, lalu fallback `/dev/mmcblk0p1`, lalu device umum |
| Dukungan exFAT di initramfs | **PASS** | `CONFIG_EXFAT_FS=y` di kernel hasil build; initramfs tidak perlu modul |
| Loop + mount root | **PASS** | `losetup -f`, `losetup`, `mount -o rw ... /newroot` |
| `switch_root` | **PASS** | `cd /newroot`, `umount /run/utroot`, `exec switch_root /newroot /sbin/init` |
| Retry / failure handling | **PASS** | 20 percobaan, `sleep 1`, cleanup loop/carrier, drop ke shell |
| Kernel aktual hasil build | **PASS** | Config embedded `IKCFG` diverifikasi; driver boot-path built-in |
| Boot image | **PASS** | Header v2, komponen cocok dengan `manifest.json`/`SHA256SUMS`, cmdline cocok |
| Recovery backup | **PASS** | `boot_sweet.img` terbaca, md5 sesuai dokumen, hash = boot partition saat ini |
| Metode OrangeFox | **PASS** (bukti historis) | Log menunjukkan flash image sukses ke `/dev/block/sde49` |
| Recovery saat ini dapat boot | **UNKNOWN** | Tidak diverifikasi tanpa reboot |
| AVB enforcement bootloader | **UNKNOWN / WARNING** | Tidak ada log bootloader/getvar yang menentukan kebijakan |
| DTBO application oleh bootloader | **UNKNOWN / WARNING** | `fdtoverlay` offline gagal; perilaku bootloader nyata belum terbukti |
| Hardware init / USB / framebuffer | **WARNING / UNKNOWN** | Cmdline UT menghilangkan parameter Qualcomm/MIUI; belum diuji boot |
| **FAIL** | **Tidak ada** | — |

---

## 2. Rootfs image

### 2.1 Lokasi dan identitas

```text
/storage/7F0B-7809/ubuntu.img
```

| Item | Hasil |
|---|---:|
| Ukuran | `6442450944` byte |
| SHA-256 sumber | `1aa832018b49d109be412f8135e4f915e5c7cd7af2c9f4996996e9da15f38dd9` |
| SHA-256 tujuan | `1aa832018b49d109be412f8135e4f915e5c7cd7af2c9f4996996e9da15f38dd9` |
| Manifest | Cocok |
| Status | **PASS** |

Hash dihitung ulang dari file di microSD tanpa menyalin ulang. Tidak ada `fsck` yang memperbaiki filesystem.

### 2.2 Filesystem internal

Hasil `blkid`, `dumpe2fs -h`, `e2label`, dan pembacaan superblock read-only:

```text
LABEL="UTROOT"
UUID="178b0c54-1c78-40b7-a84f-6481082e32b7"
TYPE="ext4"
Filesystem magic number: 0xEF53
Filesystem state: clean
Errors behavior: Continue
Block size: 4096
Block count: 1572864
Free blocks: 663952
Inode count: 393216
Free inodes: 325705
Mount count: 0
Journal inode: 8
```

Pemeriksaan tambahan:

```text
GPT header di LBA1      : absent
Magic ext4 @ byte 1080  : 53 ef
/sbin/init              : symlink -> ../lib/systemd/systemd
```

Karena cmdline memakai `loop.max_part=0`, image tidak boleh berupa disk dengan partition table; hasil ini menunjukkan image adalah filesystem ext4 langsung, sehingga sesuai.

`debugfs -n -R 'stat /sbin/init'` berhasil membaca inode tanpa menulis. Status: **PASS**.

---

## 3. Initramfs

Skrip yang dibaca adalah **isi sebenarnya dari artefak build**, diekstrak langsung dari `initramfs.cpio.gz` dengan `cpio -i --to-stdout init` (tanpa file sementara). Hash:

```text
66fcb5f20773bddf16e0d9d8b41f0a5ac3c07a71850804503bd87bd62376e724  init (dari cpio)
66fcb5f20773bddf16e0d9d8b41f0a5ac3c07a71850804503bd87bd62376e724  scripts/initramfs/init (source)
```

Status: **PASS** — artefak dan source identik.

### 3.1 Isi initramfs

Entri penting yang terlihat di CPIO:

```text
init
bin/busybox
bin/sh
bin/mount
bin/umount
bin/losetup
bin/switch_root
bin/sleep
bin/cat
bin/echo
bin/mkdir
sbin/blkid
lib/ld-linux-aarch64.so.1
lib/aarch64-linux-gnu/libc.so.6
lib/aarch64-linux-gnu/libblkid.so.1
lib/aarch64-linux-gnu/libblkid.so.1.1.0
```

Tidak ada `/lib/modules`; karena itu driver jalur boot harus built-in di kernel. Pemeriksaan kernel pada bagian 4 menunjukkan demikian.

### 3.2 Urutan pencarian rootfs

Dari cmdline artefak:

```text
utroot=LABEL=UTROOT:/ubuntu.img
utroot_fallback=/dev/mmcblk0p1:/ubuntu.img
utroot_fstype=auto
utroot_opts=rw
```

Skrip membangun daftar kandidat berikut, secara berurutan:

```text
1. LABEL=UTROOT:/ubuntu.img
2. /dev/mmcblk0p1:/ubuntu.img
3. /dev/mmcblk0p1:/ubuntu.img      (device umum)
4. /dev/mmcblk1p1:/ubuntu.img
5. /dev/sda1:/ubuntu.img
6. /dev/block/mmcblk0p1:/ubuntu.img
```

Analisis terhadap kondisi saat ini:

- Pembawa microSD berlabel `KUNKUN`, bukan `UTROOT`, sehingga kandidat `LABEL=UTROOT` akan gagal pada resolusi `blkid`.
- Kandidat fallback `/dev/mmcblk0p1:/ubuntu.img` langsung menunjuk partisi yang benar.
- `/dev/mmcblk0p1` sudah terdeteksi sebagai `179:1` dan berisi `/ubuntu.img` di root.
- Duplikasi kandidat `/dev/mmcblk0p1` tidak berbahaya; hanya retry tambahan.

Status: **PASS dengan catatan** — fallback device-path menutup ketidaksesuaian label. Relabel tidak diperlukan untuk percobaan pertama dan tidak dilakukan.

### 3.3 Mount exFAT, loop, root, dan switch_root

Potongan alur dari skrip aktual:

```sh
mount -t "$UTFSTYPE" -o "$UTOPTS" "$dev" /run/utroot
LOOP_DEV=$(losetup -f)
losetup "$LOOP_DEV" "$IMGPATH"
mount -o rw "$LOOP_DEV" /newroot
cd /newroot
umount /run/utroot 2>/dev/null || true
exec switch_root /newroot /sbin/init
```

- `UTFSTYPE=auto` akan memakai driver exFAT kernel karena `CONFIG_EXFAT_FS=y`.
- `UTOPTS=rw` sesuai cmdline.
- `losetup -f` meminta loop device bebas; `CONFIG_BLK_DEV_LOOP=y` tersedia.
- Root filesystem dipasang dari loop ke `/newroot`, lalu `switch_root` ke `/sbin/init`.

Status: **PASS**.

### 3.4 Timeout, retry, dan kegagalan

```text
attempt = 1..20
sleep 1 antar putaran
```

Artinya total jendela retry sekitar 20 detik plus waktu mount/blkid tiap kandidat. Jika semua gagal:

- `cleanup_failed_try` melepas loop device dan/atau `/run/utroot`,
- skrip mencetak `UT-INITRAMFS: tidak menemukan rootfs...`,
- `fail()` masuk ke shell.

Tidak ada `mount` dengan timeout eksplisit, tidak ada perbaikan otomatis, dan tidak ada fallback ke mekanisme `systempart`. Status: **PASS** untuk mekanisme; **WARNING** ringan karena kegagalan mount yang menggantung bisa menghabiskan jendela retry, bukan crash otomatis.

---

## 4. Kernel hasil build

Konfigurasi diambil dari data `IKCONFIG` yang tertanam di `Image.gz` hasil build, bukan dari `.config` source saja.

```text
Linux version 6.13.4-sm7150+
CONFIG_LOCALVERSION="-sm7150"
CONFIG_IKCONFIG=y
CONFIG_IKCONFIG_PROC=y
CONFIG_MODULES=y
```

Status: **PASS** — bukti berasal dari biner kernel aktual.

| Symbol | Nilai | Relevansi |
|---|---:|---|
| `CONFIG_MMC` | `y` | microSD |
| `CONFIG_MMC_BLOCK` | `y` | blok `/dev/mmcblk0p1` |
| `CONFIG_MMC_SDHCI` | `y` | controller SDHCI |
| `CONFIG_MMC_SDHCI_PLTFM` | `y` | platform driver |
| `CONFIG_MMC_SDHCI_MSM` | `y` | Qualcomm SDHCI |
| `CONFIG_MMC_QCOM_DML` | `y` | Qualcomm DML |
| `CONFIG_EXFAT_FS` | `y` | filesystem pembawa microSD |
| `CONFIG_FAT_FS` | `y` | dependensi exFAT |
| `CONFIG_VFAT_FS` | `y` | dependensi exFAT |
| `CONFIG_BLK_DEV_LOOP` | `y` | `losetup ubuntu.img` |
| `CONFIG_EXT4_FS` | `y` | rootfs internal |
| `CONFIG_F2FS_FS` | `y` | alternatif rootfs |
| `CONFIG_DEVTMPFS` | `y` | `/dev` di initramfs |
| `CONFIG_DEVTMPFS_MOUNT` | `y` | `/dev` otomatis |
| `CONFIG_OF` | `y` | device tree |
| `CONFIG_OF_FLATTREE` | `y` | FDT/DTB |
| `CONFIG_BINFMT_MISC` | `y` | userspace ELF |
| `CONFIG_SERIAL_EARLYCON` | `y` | console early boot |
| `CONFIG_SCSI` | `y` | UFS/internal storage |
| `CONFIG_SCSI_UFSHCD` | `y` | UFS host |
| `CONFIG_SCSI_UFSHCD_PLATFORM` | `y` | UFS platform |
| `CONFIG_SCSI_UFS_QCOM` | `y` | UFS Qualcomm |
| `CONFIG_DRM_MSM` | `y` | DRM/framebuffer |
| `CONFIG_DRM_PANEL_K6_38_0C_0A` | `y` | panel sweet |
| `CONFIG_TOUCHSCREEN_GOODIX_GTX8` | `y` | touch sweet |
| `CONFIG_FUSE_FS` | `m` | tidak dipakai jalur boot UT; Android FUSE tidak relevan |

Catatan penting: `CONFIG_MODULES=y`, tetapi initramfs tidak membawa `/lib/modules`. Semua driver yang dibutuhkan sebelum `switch_root` harus built-in, dan sesuai daftar di atas memang built-in. Status: **PASS**.

Risiko yang masih **UNKNOWN**: init hardware nyata (panel, touch, USB, baterai, WiFi) baru bisa dipastikan dari boot log. Konfigurasi built-in saja tidak membuktikan probe perangkat berhasil.

---

## 5. Boot image

### 5.1 Header dan komponen

`unpack_bootimg --boot_img boot.img --format info` menghasilkan:

```text
boot magic: ANDROID!
kernel_size: 14309052        kernel load address: 0x00008000
ramdisk size: 2018681        ramdisk load address: 0x01000000
second bootloader size: 0
page size: 4096
os version: 13.0.0
os patch level: 2023-02
boot image header version: 2
product name: sweet
recovery dtbo size: 0
boot header size: 1660
dtb size: 90088              dtb address: 0x01f00000
```

Parsing header v2 independent dengan format AOSP memberi hasil yang sama. Hash komponen di dalam `boot.img` dihitung langsung dari offset region tanpa menulis file:

| Komponen di `boot.img` | SHA-256 | Cocok dengan |
|---|---|---|
| kernel | `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | `Image.gz`, manifest |
| ramdisk | `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | `initramfs.cpio.gz`, manifest |
| dtb | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | `dtbs/qcom/sm7150-xiaomi-sweet.dtb`, manifest |
| `boot.img` | `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | `SHA256SUMS`, manifest |

Ukuran `boot.img` = `16.424.960` byte, jauh di bawah batas build `100.663.296` byte dan kapasitas partisi boot `134.217.728` byte.

### 5.2 Command line

Cmdline di dalam `boot.img` sama persis dengan `configs/boot/cmdline.txt`:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet
```

Status: **PASS**.

### 5.3 Manifest dan pin

`manifest.json` cocok dengan `configs/pins.env` untuk kernel repo/ref/commit dan firmware repo/ref. Hash seluruh artefak juga cocok dengan `SHA256SUMS`. Status: **PASS**.

`avbtool info_image --image boot.img` mengembalikan pesan bahwa file bukan vbmeta; ini sesuai dengan audit sebelumnya bahwa `boot.img` UT tidak memiliki footer AVB. Status struktural: **PASS**; implikasi AVB: lihat bagian 7.

---

## 6. Recovery dan rollback

### 6.1 Backup boot MIUI

```text
/sdcard/Download/boot_sweet.img
size   : 134217728 byte
magic  : ANDROID!
md5    : dbfee80cbd3cb1edb060c21020482262
sha256 : 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

MD5 sesuai dengan inventory di `docs/00-KEBIJAKAN-TIDAK-FLASH.md`. Hash boot partition aktual (`/dev/block/by-name/boot` → `/dev/block/sde49`) juga:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

Jadi backup terbaca, valid secara struktural, dan identik dengan boot yang sedang terpasang. Status: **PASS**.

### 6.2 OrangeFox

Bukti historis dari `~/ut-sweet-build/last_log5.txt`:

```text
Image to flash: '/sdcard/Download/boot_sweet.img'
Reading '/sdcard/Download/boot_sweet.img', writing '/dev/block/sde49'
[IMAGE FLASH COMPLETED]
operation_end - status=0
```

Ini menunjukkan metode OrangeFox yang pernah berhasil: **File Manager → pilih `boot_sweet.img` → Flash Image → partisi boot (`/dev/block/sde49`) → reboot**.

File `/sdcard/Download/recovery_dump.img` juga terbaca:

```text
size   : 134217728 byte
magic  : ANDROID!
sha256 : 4efe904506a021f2853d756d19b97f113f991b64f5531bd4228b3293131f7e54
```

Identifikasi sebagai dump recovery/OrangeFox berdasarkan nama dan konteks log, bukan verifikasi tanda tangan. Status: **PASS untuk file**; status **UNKNOWN** untuk “OrangeFox saat ini pasti bisa di-boot” karena audit tidak melakukan reboot.

Tidak ditemukan folder backup `Fox` pada microSD/internal, tetapi metode rollback memakai file image langsung, bukan folder backup tersebut. Ini bukan blocker.

---

## 7. Risiko AVB dan DTBO — ringkasan dari audit existing

Tidak ada audit ulang dari awal. Ringkasan ini hanya mengambil kesimpulan yang masih relevan dari:

- `docs/audits/AVB_DTBO_FOLLOWUP.md`
- `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md`
- `docs/audits/DTBO_FDTOOLVERLAY_CLARIFICATION.md`

### 7.1 AVB

| Temuan | Status |
|---|---|
| `vbmeta` utama berisi descriptor hash untuk `boot` dan `dtbo` | PASS struktural |
| `boot.img` UT tidak punya footer/signature AVB dan tidak cocok dengan descriptor stok | PASS struktural / WARNING implikasi |
| `verifiedbootstate=orange`, `flash.locked=0`, `veritymode=enforcing`, `Flags=0` berada pada lapisan berbeda; tidak membuktikan AVB disabled | WARNING |
| Digest vbmeta gabungan cocok dengan cmdline Android | PASS |
| Tanda tangan vbmeta terhadap public key OEM | UNKNOWN |
| Kebijakan bootloader saat verifikasi `boot` gagal | UNKNOWN |

Risiko utama: bootloader dapat menolak `boot.img` UT jika enforcement benar-benar aktif. Ini **belum terbukti** dari data read-only. Tidak ada alasan untuk menulis `vbmeta` atau mematikan AVB.

### 7.2 DTBO

| Temuan | Status |
|---|---|
| Entry DTBO yang ada adalah indeks 0; `ro.boot.dtbo_idx=0` konsisten di Android saat ini | PASS konsistensi |
| Perilaku bootloader memilih/menerapkan DTBO saat boot UT | UNKNOWN |
| `fdtoverlay` offline gagal `FDT_ERR_BADOVERLAY` terhadap DTB UT | WARNING |
| DTB UT tidak memiliki `/__symbols__`; namun klarifikasi Tahap 5B menunjukkan kegagalan pertama terjadi di `/__local_fixups__`, sebelum lookup simbol eksternal | WARNING / UNKNOWN |
| Penyebab struktural persis ketidaksesuaian local fixup | UNKNOWN |
| Aplikasi DTBO oleh bootloader bisa diabaikan atau gagal; belum ada log pembeda | UNKNOWN |

Tidak ada bukti bahwa menimpa `dtbo` diperlukan. Menulisnya berisiko merusak keadaan Android/OrangeFox yang saat ini masih berfungsi.

### 7.3 Cmdline/hardware

Cmdline UT mengganti parameter Qualcomm/MIUI dengan opsi mainline. Ini dapat menyebabkan ADB, console, framebuffer, atau input tidak hidup saat boot pertama. Status: **WARNING / UNKNOWN**, belum teruji.

---

## 8. Hambatan yang benar-benar dapat mencegah boot

### Terkonfirmasi

**Tidak ada blocker struktural yang terkonfirmasi.** Semua artefak yang diperiksa konsisten: rootfs, initramfs, kernel, boot image, command line, manifest, dan backup recovery.

### Bukan blocker saat ini, tetapi dapat menjadi blocker jika faktanya berubah

| Kondisi | Status saat ini | Dampak jika benar |
|---|---|---|
| Bootloader AVB benar-benar menolak `boot.img` tanpa footer/signature | UNKNOWN | Boot tidak masuk kernel, kembali ke fastboot |
| Bootloader menerapkan DTBO ke DTB UT dan gagal | UNKNOWN | Early hang, panel mati, driver gagal probe |
| Cmdline UT membuat USB/framebuffer/input tidak aktif | WARNING / UNKNOWN | Tidak ada ADB/console untuk diagnosis |
| `LABEL=UTROOT` dianggap wajib dan fallback device-path tidak dipakai | Tidak sesuai skrip aktual | Rootfs tidak ditemukan; tetapi skrip aktual memiliki fallback |

Kesimpulan tetap **CONDITIONAL GO**, bukan `GO` tanpa syarat, sesuai audit AVB/DTBO sebelumnya.

---

## 9. Rekomendasi metode percobaan boot paling aman

Belum dijalankan; memerlukan izin eksplisit terpisah.

1. **Gunakan boot sementara, bukan flash permanen:**
   ```text
   fastboot boot boot.img
   ```
   Ini menguji kernel + ramdisk + DTB dari file tanpa menulis partisi `boot`.

2. **Jangan** menjalankan:
   - `fastboot flash boot ...`
   - `fastboot flash vbmeta ...`
   - `fastboot flash dtbo ...`
   - `fastboot --disable-verification flash vbmeta ...`
   - format/relabel microSD
   - reboot ke sistem UT secara permanen

3. Pastikan tetap tersedia:
   - `/sdcard/Download/boot_sweet.img`
   - OrangeFox recovery
   - akses fastboot

4. Jika `fastboot boot` gagal karena kebijakan bootloader/AVB, **berhenti**. Jangan mencoba “perbaikan” dengan menulis `vbmeta`.

5. Kumpulkan log segera:
   - output serial/UART bootloader + kernel bila tersedia
   - `fastboot getvar all` bila diizinkan
   - `dmesg` bila ADB hidup
   - `/proc/cmdline`, `/proc/device-tree/model`
   - apakah muncul pesan `UT-INITRAMFS: coba ...`

6. Karena label pembawa `KUNKUN`, perkirakan log akan menunjukkan kegagalan pada `LABEL=UTROOT`, lalu keberhasilan pada fallback `/dev/mmcblk0p1`. Jika fallback juga gagal, periksa nama/path `/ubuntu.img` dan urutan device, bukan langsung mengubah partisi.

---

## 10. Langkah pemulihan jika gagal boot

1. Jika percobaan memakai `fastboot boot` dan gagal, partisi boot tidak berubah. cukup reboot normal/MIUI atau masuk fastboot kembali.

2. Jika boot permanen pernah dilakukan dan UT tidak boot, masuk OrangeFox recovery. Metode yang terbukti dari log:
   - OrangeFox → **File Manager**
   - buka `/sdcard/Download/`
   - pilih `boot_sweet.img`
   - pilih **Flash Image**
   - target: partisi `boot` (`/dev/block/sde49`)
   - reboot ke MIUI

3. Jika OrangeFox tidak bisa masuk, gunakan fastboot hanya dengan izin eksplisit untuk mengembalikan `boot_sweet.img` ke partisi `boot`.

4. Jangan menyentuh `vbmeta`, `dtbo`, `super`, `system`, `vendor`, atau partisi lain saat recovery.

5. Setelah recovery, verifikasi ulang:
   ```text
   sha256 /dev/block/by-name/boot == 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
   ```
   dan MIUI dapat boot normal sebelum mencoba lagi.

---

## 11. Bukti yang kurang / UNKNOWN

- Tidak ada serial log bootloader atau `fastboot getvar all`, sehingga kebijakan AVB dan perlakuan DTBO tidak dapat diputuskan.
- Tidak ada public key OEM yang dipercaya untuk verifikasi tanda tangan `vbmeta` secara offline.
- Tidak ada boot UT pertama, sehingga status USB/ADB/framebuffer/input/baterai/WiFi masih UNKNOWN.
- OrangeFox tidak diuji dengan reboot pada audit ini; hanya file backup dan log historis yang diverifikasi.
- Penyebab struktural persis kegagalan `fdtoverlay` tetap UNKNOWN menurut klarifikasi Tahap 5B.

---

## 12. Kesimpulan akhir

```text
Rootfs image:          PASS
Initramfs artefak:     PASS
Initramfs logika:      PASS (WARNING minor: fallback label)
Kernel hasil build:    PASS
Boot image:            PASS
Recovery backup:       PASS
OrangeFox bukti:       PASS (current bootability UNKNOWN)
AVB policy:            UNKNOWN / WARNING
DTBO behavior:         UNKNOWN / WARNING
FAIL:                  tidak ada
Overall first boot:    CONDITIONAL GO
```

Tidak ada alasan dari data read-only untuk mengubah `boot.img`, `vbmeta`, `dtbo`, kernel, initramfs, DTB, partisi, atau label microSD sebelum percobaan pertama. Metode paling aman adalah `fastboot boot boot.img`, dengan OrangeFox dan `boot_sweet.img` tetap siap sebagai rollback.

Audit selesai. Tidak ada reboot, flash, commit, atau push.
