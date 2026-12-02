# Rencana lanjutan (belum dieksekusi)

Semua langkah di bawah **menunggu izin flash eksplisit**. Tidak ada perintah
flash yang boleh dijalankan sekarang.

## 1. Validasi artifact (tanpa flash)

- [ ] Unduh artifact CI.
- [ ] `sha256sum --check SHA256SUMS`.
- [ ] Cek header boot v2, page 4096, ukuran < 96 MiB.
- [ ] Cek `ubuntu.img` memiliki label `UTROOT` dan berkas `/sbin/init`.
- [ ] Cek `manifest.json` sama dengan pin di `configs/pins.env`.

## 2. Siapkan pembawa rootfs (belum boleh sekarang)

- [ ] Pastikan microSD/partisi pembawa terdeteksi sebagai `/dev/mmcblk0p1`
      atau tentukan `utroot=/dev/...` yang benar.
- [ ] Salin `ubuntu.img` ke root filesystem pembawa.
- [ ] Pastikan label pembawa adalah `UTROOT`.
- [ ] Jangan menyentuh `system`, `vendor`, `product`, `super`, `dtbo`, `vbmeta`.

## 3. Uji boot sementara (setelah izin)

- [ ] Verifikasi boot stock masih `dbfee80cbd3cb1edb060c21020482262`.
- [ ] Pastikan OrangeFox + `boot_sweet.img` siap dipakai rollback.
- [ ] Boot sementara dengan `boot.img` hasil build (bukan flash permanen dulu).
- [ ] Kumpulkan log:
  - `dmesg` awal,
  - apakah `/proc/device-tree/model` terbaca,
  - apakah initramfs menemukan `LABEL=UTROOT`,
  - apakah `ubuntu.img` terbaca loop,
  - apakah systemd/Lomiri mulai.
- [ ] Jika gagal, kembali ke boot stock; **jangan** mengubah partisi lain.

## 4. Bringup backend UT mainline

Urutan yang disarankan setelah boot dasar:

1. DRM/FB + panel + touch (Lomiri tampil, input hidup).
2. WiFi ATH10K + `wpa_supplicant`/NetworkManager.
3. Baterai + `repowerd`/`upower` (config sweet sudah disediakan).
4. Audio AW88261 + UCM2 (config sweet adaptasi dari tucana).
5. NFC NXP + `nfcd` — **plugin kernel-NCI belum tersedia**; jangan pakai
   `nfcd-binder-plugin` (itu jalur Halium/binder).
6. GPS `gpsd` + QRTR/GNSS — `DEVICES` sengaja kosong sampai node NMEA nyata
   muncul.
7. Modem: remoteproc + QRTR + MHI + `ofono` — jangan salin `enable-modem`
   PinePhone (AT-command EG25).
8. Kamera CAMSS/V4L2 + Venus — DTS belum punya node sensor, userspace kamera
   belum didukung.
9. Sensor IIO + `sensorfw-qt5` — `input_match` perlu diisi setelah nama IIO
   terlihat di sysfs.
10. Haptics + `hfd-service`.

## 5. Yang bukan target

- postmarketOS sweet (hanya referensi hardware/kernel/DTS).
- Halium 11 / port lama `fianajzah-ui/ut-sweet-device`.
- UT 20.04 / 16.04.
- Full-conversion sweetin zip.
- Downgrade Android 13.

## 6. Kriteria selesai

- UT 24.04 mainline boot dari `ubuntu.img` di pembawa terpisah.
- Android tetap bisa boot dengan boot stock tanpa perubahan partisi lain.
- Tidak ada modifikasi permanen pada `system/vendor/product/super/dtbo/vbmeta`.
- Rollback OrangeFox masih berfungsi.
