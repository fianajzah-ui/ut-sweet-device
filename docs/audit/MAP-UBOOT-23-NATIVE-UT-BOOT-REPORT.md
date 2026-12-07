# MAP-UBOOT-23 — Native Ubuntu Touch Mainline Boot & Display Bring-up Report

**Status:** PARTIALLY INTEGRATED — Kernel, Initramfs, UTROOT PASS; Display/Touch UNPROVEN; SSH Debug BLOCKED
**Date:** 2026-12-07
**Device:** Xiaomi Redmi Note 10 Pro (`sweet`, SM7150-AC), UBL (unlocked)
**Kernel:** `sm7150-mainline/linux` v6.18 (pmOS-style config, LLVM/Clang)
**U-Boot:** `u-boot-sweet-v2-fatfix.img` (header v2 + patch FAT sector size mismatch)
**ESP:** FAT16 (sektor 4096) di partisi `cache`
**Rootfs:** ext4 `LABEL=UTROOT` di partisi `userdata`

## 1. Tujuan
Mendokumentasikan hasil *bring-up* runtime native Ubuntu Touch (tanpa Halium) menggunakan rantai boot: ABL → U-Boot → EFI Stub (`vmlinuz.efi`) → Initramfs → UTROOT → systemd → Lomiri.

## 2. Metodologi
- Flash U-Boot v2 (fatfix) ke partisi `boot`.
- Memuat `vmlinuz.efi`, `sm7150-xiaomi-sweet.dtb`, dan `initramfs.cpio.gz` dari ESP via U-Boot (`load` + `bootefi`).
- Memasang file konfigurasi `systemd-boot` (`loader/entries/ubuntu.conf`) di ESP.
- Mencoba boot dengan dan tanpa initramfs, serta dengan parameter `console=tty0` dan `debug`.

## 3. Hasil Pengujian

### 3.1 Kernel & Initramfs — **PASS**
- Kernel v6.18 dari `sm7150-mainline` berhasil dieksekusi oleh EFI Stub (`bootefi`).
- Layar menampilkan logo Tux (kernel Linux berjalan).
- Initramfs berhasil dimuat (terlihat indikator loading strip).
- Kernel berhasil mendeteksi perangkat UFS dan partisi `userdata` (`sda34` atau sejenisnya).

### 3.2 Mount Rootfs (UTROOT) — **PASS**
- Initramfs berhasil menemukan `LABEL=UTROOT` dan melakukan `switch_root` ke sistem file ext4 di partisi `userdata`.
- Boot berlanjut ke userspace.

### 3.3 Userspace systemd — **PASS**
- Log `systemd` berhasil tampil di layar (via `console=tty0`).
- Layanan inti seperti `NetworkManager`, `udev`, `journald`, dan `getty` berjalan normal.
- Sistem mencapai `getty.target` dan `multi-user.target`.

### 3.4 Lomiri (Display Manager) — **PARTIALLY INTEGRATED**
- Layanan `lightdm` dan Lomiri (UI) mencoba start.
- Layar sempat menampilkan *splash screen* "Ubuntu Touch" dengan indikator loading (detikan).
- **Blocker:** Layar berkedip-kedip (flicker) dan macet, tidak sampai ke layar utama (homescreen).

### 3.5 Touchscreen (Goodix GT9896) — **FAIL / UNSTABLE**
- Driver `goodix-gt8x` terdeteksi dan memuat perangkat keras.
- Namun, log `dmesg` dibanjiri pesan berulang: `goodix-gt8x 7-005d: touch data checksum error ...`
- **Analisis:** Terjadi kegagalan validasi data (I2C/timing) dari chip sentuh ke kernel. Interaksi USB (colok kabel) memperparah kedipan layar, mengindikasikan masalah regulasi daya (regulator) atau interferensi saat *charging*.

### 3.6 Jaringan USB (Debug Rescue Mode) — **FAIL / UNPROVEN**
- File `.force-ssh` berhasil dibuat di `/data/` (UTROOT) untuk mengaktifkan *rescue mode*.
- **Blocker:** Saat HP dicolok ke PC (antiX Linux), tidak ada antarmuka jaringan USB (`usb0`/RNDIS) yang muncul (`ip link show`).
- **Analisis:** Driver USB Gadget (`CONFIG_USB_CONFIGFS_RNDIS`) di kernel kemungkinan belum diaktifkan atau gagal dimuat. Akses SSH ke dalam sistem untuk debugging terblokir.

## 4. Blocker Utama (Current State)
1. **Touchscreen Checksum Error**: Komunikasi I2C `goodix` gagal, menyebabkan UI tidak bisa dioperasikan dan memicu log spam.
2. **Display Flicker**: Driver panel/GPU (DRM/MSM) belum stabil saat transisi dari boot splash ke Lomiri, diperparah saat kabel USB terhubung.
3. **USB Networking Absen**: Tidak ada antarmuka RNDIS/NCM untuk akses SSH, mempersulit debugging tingkat lanjut tanpa UART.
4. **Tanpa UART**: Debugging kernel/display setelah *userspace* berjalan sangat terbatas karena serial USB gadget (`ttyACM0`) mati.

## 5. Kesimpulan
Rantai boot native (ABL → U-Boot → EFI Stub → Kernel → Initramfs → UTROOT → systemd) **telah terbukti berhasil** di perangkat fisik. Ubuntu Touch berhasil masuk ke tahap *userspace*. Namun, integrasi perangkat keras (grafis/touchscreen) masih memerlukan perbaikan pada level Device Tree (DTB) dan driver kernel agar Lomiri dapat berjalan stabil.

## 6. Rencana Tindak Lanjut
1. **Rebuild Kernel**: Tambahkan konfigurasi USB Gadget (`CONFIG_USB_CONFIGFS_RNDIS=y`, `CONFIG_USB_F_RNDIS=y`) agar SSH debugging via USB bisa berfungsi.
2. **Perbaikan DTB**: Bandingkan node `goodix` dan `panel` di DTS `sweet` dengan versi terbaru dari repo `sm7150-mainline` atau pmOS untuk memperbaiki timing dan IRQ.
3. **Siapkan UART**: Mendapatkan akses serial hardware untuk melihat log kernel secara *real-time* saat layar macet.

## 7. Referensi
- Kernel: `sm7150-mainline/linux` (v6.18, build via GitHub Actions).
- U-Boot: `u-boot-sweet-v2-fatfix.img` (MAP-UBOOT-22).
- Config: `pmos_sm7150_defconfig` (LLVM=1).
- Log Touch: `goodix-gt8x 7-005d: touch data checksum error`.
