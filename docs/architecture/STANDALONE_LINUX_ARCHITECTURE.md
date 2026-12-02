# Arsitektur Linux Mandiri untuk Redmi Note 10 Pro (`sweet`)

Tanggal audit: 2026-11-29  
Objek: Xiaomi Redmi Note 10 Pro / `sweet` / SM7150  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
HEAD: `65ba6753b2f0aec6568dcf277734d79a59649230`  
Sifat: **audit READ-ONLY**. Tidak ada flash, `dd` ke block device, wipe, format, reboot, perubahan `vbmeta`/`dtbo`/partisi lain, perubahan source/config, commit, atau push. Satu-satunya tulisan adalah dokumen ini.

Arah proyek mulai sekarang: **sistem Linux mandiri**, bukan sekadar “Ubuntu Touch yang berhasil boot”. Android hanya referensi untuk bootloader, firmware, DTB, dan perilaku hardware. Keberhasilan diukur dari kernel Linux yang benar-benar berjalan, rootfs Linux yang ter-mount, dan hardware yang berfungsi — bukan dari keberhasilan membuat `boot.img`.

---

## 1. Kondisi aktual proyek

### 1.1 Identitas dan kebijakan

| Item | Nilai / status |
|---|---|
| Perangkat | `sweet`, `M2101K6G`, SM7150, aarch64 |
| Android saat ini | MIUI 13 `V14.0.2.0.TKFIDXM`, tetap utuh |
| Bootloader | unlocked, `verifiedbootstate=orange`, `veritymode=enforcing` |
| Partisi boot | `/dev/block/by-name/boot` → `/dev/block/sde49`, 134.217.728 byte |
| Partisi lain | `dtbo` → `sde45`, `vbmeta` → `sde10`, `super` → `sda25`, `/data` → F2FS + FBE/dm-41 |
| Pembawa rootfs | microSD `/dev/mmcblk0p1`, exFAT, label `KUNKUN`, UUID `7F0B-7809` |
| Kebijakan | `docs/00-KEBIJAKAN-TIDAK-FLASH.md`: tanpa izin eksplisit, dilarang menulis partisi apa pun |

Sumber: `docs/02-PARAMETER-SWEET.md`, `docs/00-KEBIJAKAN-TIDAK-FLASH.md`.

### 1.2 Kernel dan artifact

| Komponen | Fakta |
|---|---|
| Repo kernel | `https://github.com/sm7150-mainline/linux` |
| Pin | `v6.13.4`, commit `641573a636580b92a2bb293440d5affb2301e8cb` |
| Base config | `configs/kernel/sm7150-pmos-6.13.4.config` (config lengkap referensi sweet postmarketOS, SHA256 dipin) |
| Fragment UT | `configs/kernel/sm7150-ut.fragment` |
| String kernel artifact | `Linux version 6.13.4-sm7150+ ... #1 SMP PREEMPT Sat Nov 28 17:09:49 UTC 2026` |
| Boot image | `163.../boot.img`, 16.424.960 byte, SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` |
| Rootfs | `/storage/7F0B-7809/ubuntu.img`, ext4 `UTROOT`, 6.442.450.944 byte, SHA-256 `1aa832018b49d109be412f8135e4f915e5c7cd7af2c9f4996996e9da15f38dd9` |
| Initramfs | busybox-static + `blkid` util-linux + `/init`; tanpa `/lib/modules` |

Source-of-truth artifact:
`/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051/`  
(Verifikasi `manifest.json` + `SHA256SUMS` sudah lolos menurut audit sebelumnya.)

Setelah reboot yang diizinkan, artefak `.gitignore` dan tiga laporan audit (`FINAL_BOOT_READINESS.md`, `TERMUX_BOOT_WRITE_READINESS.md`, `AVB_FOOTER_TERMUX_WRITE.md`) masih **untracked**; tidak ada commit/push baru.

### 1.3 Hasil percobaan boot pertama

Fakta yang sudah terjadi:

1. `boot.img` UT ditulis ke `by-name/boot` dan diverifikasi read-back: 16.424.960 byte pertama sama dengan SHA-256 `a566e055…`.
2. Sebelum reboot: `vbmeta = caabeb05…`, `dtbo = f46c9e6b…`, backup MIUI = `11c19be5…`, semuanya masih sesuai baseline.
3. Satu reboot normal dikirim.
4. Pengguna melaporkan: logo Mi muncul, lalu perangkat masuk Fastboot. Pengguna kemudian memulihkan boot memakai backup MIUI.
5. Pengamatan read-only setelah perangkat kembali menunjukkan:
   - kernel aktif `4.14.357-SUperRyzeNS` (MIUI),
   - `/proc/cmdline` = cmdline MIUI, bukan cmdline UT,
   - partisi boot sekarang **identik persis** dengan `/sdcard/Download/boot_sweet.img` (`11c19be5…`),
   - `vbmeta` dan `dtbo` tidak berubah,
   - microSD dan `/ubuntu.img` masih ada,
   - `/sys/fs/pstore/pmsg-ramoops-0` hanya berisi log kernel lama `4.14.348-openela-SML`, **bukan** log kernel 6.13.4 UT.

Artinya: **tidak ada bukti bahwa kernel 6.13.4 UT pernah sampai ke tahap mencetak log**. Penyebab kegagalan masih **UNKNOWN**. Jangan menyimpulkan AVB, DTBO, panel, atau initramfs sebagai penyebab sebelum ada bukti.

Catatan metodologis: klaim “logo Mi → Fastboot” berasal dari laporan pengguna; audit lokal tidak menemukan file log perangkat yang merekam kejadian itu secara independen.

### 1.4 Kesimpulan status

Seluruh audit sebelumnya (`AVB_BOOT_AUDIT.md`, `AVB_DTBO_FOLLOWUP.md`, `DTBO_COMPATIBILITY_COMPLETION.md`, `DTBO_FDTOOLVERLAY_CLARIFICATION.md`, `FINAL_BOOT_READINESS.md`, `TERMUX_BOOT_WRITE_READINESS.md`, `AVB_FOOTER_TERMUX_WRITE.md`) sepakat: **CONDITIONAL GO**, bukan `GO` tanpa syarat.

---

## 2. Arsitektur boot saat ini

### 2.1 Rantai aktual

```
Xiaomi Boot ROM
  -> XBL / SBL / TZ / ABL (Android bootloader, tidak diubah)
  -> partisi boot: Android Boot Image v2
       kernel   Image.gz 6.13.4 @ 0x00008000
       ramdisk  initramfs.cpio.gz @ 0x01000000
       DTB      sm7150-xiaomi-sweet.dtb @ 0x01f00000 (disematkan di boot.img)
       cmdline  console=tty0 rw init=/init root=/dev/ram0 rootwait
                loop.max_part=0
                utroot=LABEL=UTROOT:/ubuntu.img
                utroot_fallback=/dev/mmcblk0p1:/ubuntu.img
                utroot_fstype=auto utroot_opts=rw
                androidboot.hardware=qcom androidboot.device=sweet
  -> /init (busybox)
       devtmpfs/proc/sysfs
       resolusi LABEL=UTROOT -> fallback /dev/mmcblk0p1
       mount exFAT -> losetup /ubuntu.img -> mount loop -> /newroot
       switch_root /newroot /sbin/init
  -> systemd + Lomiri (UT 24.04 mainline)
```

Tidak ada `systempart=`, tidak ada `super`, tidak ada Halium/LXC/libhybris. Ini sesuai `docs/01-ARSITEKTUR.md` dan `scripts/initramfs/init`.

### 2.2 Header boot image

| Field | Nilai UT | Sumber |
|---|---:|---|
| Magic | `ANDROID!` | `scripts/make_bootimg.py` |
| Header version | 2 | `configs/pins.env` |
| Page size | 4096 | `configs/pins.env` |
| Header size | 1660 → pad 4096 | `scripts/make_bootimg.py` |
| Kernel | 14.309.052 byte @ `0x00008000` | `AVB_BOOT_AUDIT.md` §3 |
| Ramdisk | 2.018.681 byte @ `0x01000000` | `AVB_BOOT_AUDIT.md` §3 |
| DTB | 90.088 byte @ `0x01f00000` | `AVB_BOOT_AUDIT.md` §3 |
| `recovery_dtbo_size` | 0 | `AVB_BOOT_AUDIT.md` §3 |
| OS version/patch | 13.0.0 / 2023-02 | `configs/pins.env` |
| Partisi boot | 134.217.728 byte (image 16.424.960 byte) | preflight |

Detail ini **sudah terbukti secara struktural**. Efeknya terhadap bootloader nyata belum terbukti.

### 2.3 AVB dan DTBO saat ini

- `boot.img` UT **tidak punya** footer AVB/signature. Footer MIUI lama tetap berada di offset `134217664` dan menunjuk ke `vbmeta_offset=15572992`, yang setelah penulisan UT berisi data UT. Ini metadata usang, bukan footer UT.
- `vbmeta` utama valid secara struktural; digest gabungan `c44f0d04…` cocok dengan cmdline MIUI. Descriptor `boot` sudah tidak konsisten sejak sebelum perubahan apa pun.
- `dtbo` partisi masih MIUI. DTB UT disematkan di `boot.img`, tetapi perilaku bootloader: apakah overlay `dtbo` diterapkan, diabaikan, atau gagal — **UNKNOWN**.
- `fdtoverlay` offline gagal, namun klarifikasi `DTBO_FDTOOLVERLAY_CLARIFICATION.md` menunjukkan kegagalan pertama ada pada `/__local_fixups__` (`qcom,dsi-display-list`), **bukan** terbukti karena hilangnya `/__symbols__` di DTB UT. Kontrol dengan DTB stok juga gagal di titik yang sama.

Tidak ada alasan untuk mengubah `vbmeta` atau `dtbo` dalam audit ini.

---

## 3. Arsitektur target

Arsitektur yang dituju:

```
Xiaomi Boot ROM                 (vendor, tetap)
  |
Xiaomi Bootloader / ABL         (vendor, tetap; belum diganti)
  |
[Linux bootloader stage]        (U-Boot HANYA jika terbukti diperlukan)
  |
Mainline Linux kernel           (fork sm7150-mainline; idealnya upstream + DTS)
  |
Linux initramfs                 (deteksi storage, mount rootfs)
  |
Linux root filesystem           (ext4 ubuntu.img / image distro lain)
  |
Linux userspace                 (Ubuntu Touch, postmarketOS, atau distribusi lain)
```

Prinsip:

1. **Jangan menganggap U-Boot wajib.** Buktikan dulu apakah ABL Xiaomi dapat mengeksekusi kernel mainline secara langsung lewat `fastboot boot` / Android boot image v2.
2. U-Boot dipakai hanya jika ada bukti bahwa jalur langsung tidak stabil atau tidak memenuhi kebutuhan (misalnya update kernel tanpa menyentuh `boot`, console record, EFI/systemd-boot).
3. Android bukan root filesystem. Firmware vendor dibolehkan hanya sebagai blob yang dimuat kernel Linux.
4. Kriteria keberhasilan:
   - `/proc/version` atau log menunjukkan kernel 6.13.x/sm7150 benar-benar berjalan;
   - `/proc/device-tree/model` = `Xiaomi Redmi Note 10 Pro`;
   - rootfs Linux ter-mount (`findmnt /` bukan Android root);
   - userspace systemd/Lomiri hidup;
   - hardware bertahap berfungsi;
   - Android dapat kembali boot dengan boot stock tanpa partisi lain berubah.

---

## 4. Perbandingan Android boot chain dan U-Boot

| Aspek | Boot image langsung (Android v2) | Chain U-Boot | Implikasi untuk `sweet` |
|---|---|---|---|
| Apa yang dieksekusi ABL | `Image.gz` + ramdisk + DTB | `Image.gz(u-boot)` + DTB, lalu U-Boot memuat kernel | U-Boot sengaja “meniru” Linux agar diterima ABL |
| Sumber cmdline | Header boot image (`cmdline`/`extra_cmdline`) | EFI/systemd-boot atau `chosen/bootargs` di DTB | DTS fork sweet v7.2 memakai `console=null`; UT memakai `console=tty0` |
| Update kernel | Harus menulis ulang `boot` | Kernel bisa disimpan di `cache`/`userdata` | Lebih fleksibel, tetapi butuh partisi tambahan |
| Recovery | Fastboot + OrangeFox | U-Boot fastboot, console, EUD | U-Boot menambah jalur recovery, tapi menambah kompleksitas |
| AVB | Boot image unsigned harus diterima ABL | U-Boot juga harus diterima ABL | Kebijakan enforcement tetap UNKNOWN untuk keduanya |
| DTBO | Berisiko di-overlay ke DTB UT | Sama; pmOS menyarankan dtbo dinetralisir | Sweet A-only, tidak ada slot mati; constraint kita melarang menulis dtbo |
| Bukti dukungan | `fastboot boot` langsung dipakai saat bring-up SM7150 | Port generik pmOS menyatakan U-Boot *hard dependency* | Artinya U-Boot **bukan syarat universal Linux**, tapi adalah keputusan desain pmOS |
| Cocok untuk proyek ini | Uji pertama: ya | Jika direct boot gagal / butuh fleksibilitas | Putuskan setelah ada log, bukan sebelum |

Sumber: AOSP boot image header, `sm7150-mainline/u-boot` `doc/board/qualcomm/board.rst`, arsip wiki `Generic_SM7150_(qcom-sm7150)` dan `SM7150_Mainlining`.

---

## 5. Analisis postmarketOS sweet

### 5.1 Infrastruktur yang ditemukan

Tidak ditemukan repo publik dengan nama persis **`xiaomi-sweet-pmos-builds`** (pencarian GitHub/GitLab API = 0 hasil). Kemungkinan besar yang dimaksud adalah kumpulan repo berikut (**DUGAAN**, perlu konfirmasi):

| Komponen | Lokasi |
|---|---|
| Kernel fork | `https://github.com/sm7150-mainline/linux` (default `v7.2`) |
| pmaports generik | `https://github.com/sm7150-mainline/pmaports` branch `generic` |
| Deviceinfo sweet lama | `https://github.com/sm7150-mainline/postmarketos/tree/master/device-xiaomi-sweet` |
| U-Boot | `https://github.com/sm7150-mainline/u-boot` branch `tauchgang` |
| Nightly build | `https://github.com/sm7150-mainline/nightly-builds` (`xiaomi-sweet.cfg`) |
| Firmware | `sm7150-mainline/firmware-xiaomi-sweet`, `firmware-qcom-sm7150-ath10k`, `firmware-adreno-gpu` |

Kernel upstream `torvalds/linux` **tidak memiliki** `arch/arm64/boot/dts/qcom/sm7150*.dts*`; jadi “mainline” di sini adalah **mainline-ish**: banyak driver SoC sudah upstream, tetapi DTS/board support dan beberapa driver tetap di fork.

### 5.2 Boot chain postmarketOS

Berdasarkan deviceinfo generik dan halaman wiki arsip:

```
ABL Xiaomi
  -> boot partition: Android boot.img v2 yang kernel-nya = U-Boot
  -> U-Boot (fastboot / EFI / bootmenu)
  -> systemd-boot dari partisi "cache" (FAT32 ESP)
  -> kernel mainline fork + initramfs
  -> rootfs pmOS di "userdata"
```

Fakta penting:

- `deviceinfo_flash_method="fastboot-bootpart"`; `kernel` partisi = `cache`, `system` = `userdata`.
- `deviceinfo_boot_filesystem="fat32"`, `deviceinfo_generate_systemd_boot="true"`.
- `deviceinfo_rootfs_image_sector_size="4096"` (UFS).
- Halaman generic menyatakan **“Flashing U-Boot is required, as it is a hard dependency.”**
- Halaman sweet menandai U-Boot secondary bootloader, chainload dari stock bootloader, internal storage, fastboot peripheral, dan display sebagai *Works* (snapshot Des 2025).
- Panduan mainlining SM7150 menyatakan kernel bisa di-`fastboot boot` langsung tanpa flash saat bring-up. Jadi ABL mampu menjalankan kernel Linux; U-Boot adalah pilihan arsitektur final pmOS, bukan bukti ketidakmampuan ABL.
- Panduan yang sama memperingatkan dtbo bawaan harus dinetralisir karena ABL dapat menggabungkannya ke DTB mainline dan mengkorupsinya. Ini konflik dengan batasan kita: **dilarang menulis dtbo**.

### 5.3 Perbedaan dengan jalur UT kita

| Aspek | UT lokal | postmarketOS sweet/generic |
|---|---|---|
| Kernel | `v6.13.4`, commit `641573a6…` | Nightly memakai fork default `v7.2`; pmaports pin `6.13.4` |
| bootloader stage | langsung dari ABL ke kernel | ABL → U-Boot → systemd-boot → kernel |
| Letak kernel | di dalam `boot.img` | `cache` (ESPFAT)/dikelola U-Boot |
| Rootfs | `ubuntu.img` di microSD | `userdata` |
| Cmdline | `init=/init`, `utroot=…`, `console=tty0` | `PMOS_NO_OUTPUT_REDIRECT PMOS_NOSPLASH console=tty0`; DTS v7.2 `console=null` |
| Panel | `CONFIG_DRM_PANEL_K6_38_0C_0A` di config lokal | DTS v7.2 `samsung,ams667yr01` |
| Firmware path | `/lib/firmware/qcom/sm7150/sweet/…` | DTS v7.2 memakai `qcom/sm7150/xiaomi/sweet/…` |
| AVB/DTBO | tidak diubah; status policy UNKNOWN | prosedur pmOS menyarankan netralisasi dtbo |

Kesimpulan: **jangan menyalin prosedur flash pmOS**. Kita hanya meminjam arsitektur, config, dan fakta hardware. Perbedaan path firmware, panel, versi DTS, dan penggunaan `userdata` vs microSD harus diselesaikan secara eksplisit.

### 5.4 Risiko khusus sweet

- A-only, bukan A/B: tidak ada slot mati untuk rollback otomatis.
- `super` berisi dynamic partitions `odm/product/system/system_ext/vendor`.
- AVB aktif; boot image custom unsigned berada di luar jaminan bootloader.
- UFS sector size 4096 byte, bukan 512.
- Hanya satu panel sweet; image U-Boot untuk surya (Tianma/Huaxing) salah device.
- MIUI `dtbo` dapat mengkorupsi DTB mainline bila diterapkan ABL.

---

## 6. Ketergantungan Android yang masih tersisa

Yang **tidak bisa dihilangkan** pada tahap ini:

| Ketergantungan | Alasan | Status |
|---|---|---|
| Boot ROM / XBL / SBL / TZ / ABL | Vendor boot chain; belum diganti dan tidak direncanakan diganti | tetap |
| Firmware ADSP/CDSP/MPSS/IPA/Venus | Blob proprietary untuk modem, audio, video; dimuat oleh kernel Linux dari `/lib/firmware` | butuh vendor |
| WiFi BDF / `board-2.bin` / `wlanmdsp.mbn` | Kalibrasi WCN3990/xiaomi_sweet | butuh vendor |
| GPU ZAP `a615_zap.mbn` | Diperlukan Adreno 618/615 | butuh vendor |
| `msm-id`/`board-id` di DTB | ABL memilih DTB/DTBO berdasarkan ID; sweet `<0x16d 0>`, board `<46 0>` | harus sesuai |
| Metadata AVB / `vbmeta` / `dtbo` | Masih memengaruhi keputusan bootloader (tidak diketahui) | UNKNOWN |
| Panel/DTS fork | Board support sweet hidup di `sm7150-mainline/linux`, bukan vanilla upstream | dipakai |

Yang **sudah dihilangkan** dari rootfs UT:

- `libhybris`, `libgbinder`, `lxc`, `ofono-binder-plugin`, `nfcd-binder-plugin`;
- `pulseaudio-modules-droid-*`, `cameraplugin-aal`;
- Android `system/vendor/product`, `systempart=`, jalur Halium/GSI;
- `/data` Android (F2FS + FBE) sebagai lokasi rootfs.

Jadi Android tersisa sebagai **referensi boot/firmware**，bukan sebagai userspace.

---

## 7. Dukungan hardware mainline

Status di bawah menggabungkan config lokal (belum diuji saat boot) dan matrix wiki postmarketOS SM7150 (snapshot 1 Jan 2026). Bedakan “driver hadir” dari “berfungsi di perangkat kita”.

| Subsystem | Status | Bukti / sumber | Catatan |
|---|---|---|---|
| CPU SMP, cpufreq, idle | Works (pmOS) | wiki SM7150 | `qcom,kryo470` |
| UFS 2.1 | Works / upstream ~6.4 | wiki SM7150 | `SCSI_UFS_QCOM=y` di fragment UT |
| SD/microSD | Works | wiki + preflight | `MMC_SDHCI_MSM=y`, `MMC_QCOM_DML=y`; dipakai sebagai pembawa |
| UART / console | SoC works, **sweet terbatas** | DTS v7.2 `stdout-path` dihapus, `console=null` | Serial engine debug dalam mode SPI; jangan mengandalkan UART tanpa patch |
| Display DPU | Works (DPU 5_2 upstream ~6.11) | wiki + kernel | Panel sweet tetap di fork; config lokal `K6_38_0C_0A`, v7.2 `ams667yr01` |
| Touch | Tersedia, belum diuji | `TOUCHSCREEN_GOODIX_GTX8=y`, Goodix `gt9896` | Perlu probe nyata |
| GPU Adreno 618/615 | Works dengan blob | `a615_zap.mbn`, DRM MSM + Freedreno | Path firmware lokal vs v7.2 berbeda |
| Wi-Fi / Bluetooth | Works dengan blob | ath10k WCN3990, `btqcomsmd` | Butuh `board-2.bin`/BDF + `wlanmdsp.mbn` |
| Audio | Partial | `SND_SOC_SM8250`, AW88261/AW88263S, UCM2 overlay | Perbaikan stereo 2026 belum tentu masuk fork resmi |
| Modem (calls/SMS/data) | Works dengan blob | QRTR/MHI + `modem.mbn`, `adsp.mbn`, `cdsp.mbn`, `ipa_fws.mbn` | Belum diuji di UT |
| Kamera | WIP / partial | `VIDEO_QCOM_CAMSS=m` | Node sensor belum ada di DTS v6.13.4 |
| Video Venus | Broken (wiki) | error `-110` | Jangan dianggap siap |
| Baterai / charger | Partial | `BATTERY_QCOM_QG`, `BQ27XXX` | `repowerd` config sweet sudah ada, belum diuji |
| NFC / GPS / sensor / haptics | Partial / WIP | overlay rootfs + config | Plugin `nfcd-pn54x` belum tersedia; sensor IMU/ALS/proximity belum ada |
| RAM/battery optimization | Belum dimulai | — | Butuh pengukuran setelah boot stabil |

### Tabel status komponen

| Kategori | Komponen |
|---|---|
| **Sudah terbukti bekerja** | Identitas perangkat `sweet`; partisi/baseline hash; format header boot v2; integritas komponen `boot.img`; rootfs ext4 `UTROOT` (`/sbin/init` terbaca); isi/initramfs source == artefak; backup MIUI + jalur OrangeFox historis; struktur vbmeta/dtbo; dukungan driver di config (sebagai konfigurasi, bukan probe) |
| **Sudah tersedia tetapi belum diuji** | Kernel 6.13.4 + DTB sweet; `ubuntu.img` di microSD; cmdline `utroot`; fallback `/dev/mmcblk0p1`; firmware sweet / GPU; overlay UCM/deviceinfo/repowerd/sensorfw; panel/touch/WiFi/audio/modem/GPU; AVB policy; perilaku DTBO saat boot nyata |
| **Belum tersedia** | Log kernel UT 6.13.4; `fastboot getvar all`; log bootloader/serial sweet; source/binary bootloader sweet; node sensor IMU/ALS/proximity dan sensor kamera di DTS; plugin `nfcd-pn54x` terverifikasi; pengukuran RAM/bateri; bukti mandiri kejadian “logo Mi → Fastboot” |
| **Masih membutuhkan firmware/vendor component** | Boot ROM/XBL/SBL/TZ/ABL; `modem.mbn`, `adsp.mbn`, `cdsp.mbn`, `ipa_fws.mbn`, `venus.mbn`, `wlanmdsp.mbn`; `a615_zap.mbn`; ath10k BDF/`board-2.bin`; panel/DTB fork sweet; `msm-id`/`board-id` untuk ABL |

---

## 8. Hambatan teknis

1. **Observability.** Tidak ada log kernel UT. `pstore` hanya berisi kernel lama `4.14.348-openela-SML`. DTS sweet v7.2 sengaja mematikan `stdout-path`/UART. Tanpa log, penyebab kegagalan tidak bisa dibedakan antara AVB, DTBO, kernel handoff, panel, atau initramfs.
2. **AVB policy UNKNOWN.** Bootloader unlocked/orange, tetapi tidak ada `getvar`/log bootloader yang menyatakan apakah boot image unsigned diterima, diabaikan, atau menyebabkan fallback. `veritymode=enforcing` bukan bukti verifikasi boot aktif.
3. **DTBO conflict.** DTB UT disematkan, partisi `dtbo` masih MIUI. Audit offline gagal pada `/__local_fixups__`, bukan terbukti pada `/__symbols__`. Perilaku ABL tetap UNKNOWN. Panduan pmOS menyarankan dtbo dinetralisir, tetapi audit ini dilarang menulis `dtbo`.
4. **Divergensi Versi.** UT memakai `v6.13.4` dengan panel `K6_38_0C_0A` dan path firmware `qcom/sm7150/sweet`; pmOS nightly `v7.2` memakai panel `samsung,ams667yr01` dan path `qcom/sm7150/xiaomi/sweet`. Ini bukan sekadar beda nomor versi.
5. **Bukan vanilla upstream.** Tidak ada DTS SM7150 di `torvalds/linux`; board support tetap out-of-tree.
6. **Root discovery belum terbukti.** Initramfs bergantung pada fallback `/dev/mmcblk0p1`, karena label pembawa `KUNKUN`, bukan `UTROOT`. Penamaan device saat mainline boot belum teramati.
7. **Hardware belum dividifikasi.** Kamera, Venus, sensor, audio penuh masih partial/WIP.
8. **Keputusan U-Boot belum berbasis bukti.** pmOS menjadikan U-Boot hard dependency untuk port final; kita belum membuktikan direct boot tidak mungkin. Jangan memilih U-Boot hanya karena pmOS memakainya, dan jangan menolaknya hanya karena ingin sesederhana mungkin.
9. **Optimusasi belum ada.** Tidak ada data RAM/boot time/battery drain dari kernel UT.

---

## 9. Roadmap pengembangan

### Tahap A — Boot chain & bootloader
- Kumpulkan `fastboot getvar all`, identitas slot/AVB/dtbo, dan log bootloader bila memungkinkan.
- Putuskan: direct ABL → kernel, atau ABL → U-Boot → kernel, berdasarkan bukti.
- Jangan menulis `vbmeta`, `dtbo`, `super`, atau partisi lain.
- Keluar: kebijakan AVB diketahui; jalur boot dipilih; metode log tersedia.

### Tahap B — Mainline kernel dapat dijalankan
- Uji sementara (`fastboot boot`, tanpa flash) kernel + initramfs minimal.
- Target: kernel banner muncul, `/proc/device-tree/model` terbaca, DT model sesuai.
- Belum perlu rootfs lengkap.
- Keluar: bukti kernel 6.13.x benar-benar berjalan di sweet.

### Tahap C — Initramfs & rootfs Linux
- Verifikasi deteksi pembawa, `losetup`, mount `ubuntu.img`, `switch_root`.
- Tambahkan marker log `UT-INITRAMFS` yang dapat diambil tanpa UART bila perlu.
- Keluar: `findmnt /` menunjukkan loop ext4 `UTROOT`, systemd mulai.

### Tahap D — UART, storage, display, touchscreen
- Storage dulu, lalu framebuffer console, lalu input.
- Panel dan firmware path diselaraskan dengan DTS yang dipakai.
- Keluar: console tampil, touch merespons, UFS/microSD stabil.

### Tahap E — Wi-Fi, Bluetooth, audio, GPU, modem
- Aktifkan satu per satu; uji firmware loading.
- GPU ZAP, ath10k BDF, modem blob, UCM audio.
- Keluar: konektivitas, suara, dan modem dasar berfungsi.

### Tahap F — Kamera, sensor, fitur tambahan
- Lengkapi node sensor di DTS.
- CAMSS/V4L2, Venus bila diperbaiki hulu.
- NFC plugin mainline bila tersedia.

### Tahap G — RAM, baterai, performa
- Ukur boot time, idle drain, RSS, cpuidle/cpufreq.
- Sesuaikan config hanya setelah hardware stabil.

Prioritas: boot stabil dan hardware dasar sebelum fitur tambahan. Setiap tahap harus bisa dibatalkan tanpa mengubah partisi Android.

---

## 10. Rekomendasi satu langkah berikutnya

**Lakukan satu sesi diagnostik boot-sementara tanpa menulis partisi:** masuk Fastboot, jalankan `fastboot getvar all`, lalu `fastboot boot <boot.img UT yang sudah terverifikasi>` dengan merekam keluaran Fastboot dan layar/framebuffer selama percobaan. Tidak ada `flash`, `dd`, `vbmeta`, `dtbo`, reboot permanen, atau perubahan partisi; reboot kembali ke MIUI setelah sesi bila perlu.

Mengapa ini yang paling aman dan paling bernilai:

- `fastboot boot` bersifat sementara dan tidak mengubah `boot`, sehingga rollback alami adalah reboot ke MIUI.
- `getvar all` dapat mengubah status AVB/DTBO dari **UNKNOWN** menjadi fakta.
- Jika kernel banner atau framebuffer console muncul, kita mendapat bukti pertama bahwa kernel 6.13.4 benar-benar berjalan — kriteria utama arsitektur mandiri.
- Jika tetap kembali ke Fastboot tanpa log, kita tahu kegagalan terjadi sebelum console tersedia dan langkah berikutnya harus difokuskan pada bootloader/AVB/DTB/U-Boot console record, bukan pada rootfs.

Langkah ini **membutuhkan izin eksplisit** karena melibatkan reboot ke bootloader; sesuai aturan audit ini, saya tidak menjalankannya sekarang.

---

## Referensi ringkas

- Kernel fork: https://github.com/sm7150-mainline/linux
- Upstream DTS: https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/arch/arm64/boot/dts/qcom
- pmaports generik: https://github.com/sm7150-mainline/pmaports/tree/generic
- Deviceinfo sweet lama: https://github.com/sm7150-mainline/postmarketos/tree/master/device-xiaomi-sweet
- U-Boot sweet: https://github.com/sm7150-mainline/u-boot/tree/tauchgang
- Nightly builds: https://github.com/sm7150-mainline/nightly-builds
- Wiki arsip sweet: https://web.archive.org/web/2025id_/https://wiki.postmarketos.org/wiki/Xiaomi_Redmi_Note_10_Pro_(xiaomi-sweet)
- Wiki arsip SM7150: https://web.archive.org/web/2025id_/https://wiki.postmarketos.org/wiki/Qualcomm_Snapdragon_730/730G/732G_(SM7150)
- Panduan mainlining: https://web.archive.org/web/2025id_/https://wiki.postmarketos.org/wiki/SM7150_Mainlining
- AOSP boot header: https://source.android.com/docs/core/architecture/bootloader/boot-image-header
- AOSP AVB: https://source.android.com/docs/security/features/verifiedboot/avb

Dokumen ini dibuat tanpa commit atau push.
