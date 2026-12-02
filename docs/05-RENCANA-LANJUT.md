## Rencana lanjutan (aktif)

Semua langkah di bawah **tidak memerlukan flash ke perangkat**; Validasi hanya melalui artifact CI dan simulasi.

## 1. Validasi artifact (tanpa flash)

- [ ] Unduh artifact CI.
- [ ] `sha256sum --check SHA256SUMS`.
- [ ] Cek header boot v2, page 4096, ukuran < 96 MiB.
- [ ] Cek `rootfs-xiaomi-sweet.img` memiliki label `UTROOT` dan berkas `/sbin/init`.
- [ ] Cek `manifest.json` sama dengan pin di `configs/pins.env`.
- [ ] Catatan obsolete: `rootfs-xiaomi-sweet.img` menggantikan `ubuntu.img`; desain aktif menggunakan partisi ext4 langsung di partisi userdata, bukan `ubuntu.img` dengan loop mount.

## 2. Simulasi rootfs (tanpa flash ke perangkat)

- [ ] Simulasi mount partisi ext4 label `UTROOT` dari `rootfs-xiaomi-sweet.img` (bukan loop mount).
- [ ] Verifikasi initramfs dapat menemukan `LABEL=UTROOT` melalui `blkid` (stat -L major/minor matching), bukan parsiran nama file.
- [ ] Catatan obsolete: pendekatan lama menggunakan `ubuntu.img` dengan loop mount; desain aktif membaca partisi ext4 label langsung dari device node.
- [ ] Konfirmasi bahwa cmdline `root=LABEL=UTROOT rootfstype=ext4` bekerja dengan partisi userdata ext4.

## 3. Catatan penting (tanpa flash)

- **Jangan** melakukan flash permanen ke `system`, `vendor`, `product`, `super`, `dtbo`, `vbmeta`.
- **Jangan** menggunakan microSD sebagai root filesystem (keputusan desain No. 1).
- **Jangan** menggunakan `ubuntu.img` dengan loop mount (keputusan desain No. 2).
- **Jangan** mengintroduksi systemd-boot atau EFI ESP boot path (keputusan desain No. 3).
- **Jangan** menjalankan perintah fastboot yang menulis partisi (keputusan desain No. 5).

## 4. Bringup backend UT mainline (aktif)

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

## 5. Yang bukan target (aktif)

- postmarketOS sweet (hanya referensi hardware/kernel/DTS).
- Halium 11 / port lama `fianajzah-ui/ut-sweet-device`.
- UT 20.04 / 16.04.
- Full-conversion sweetin zip.
- Downgrade Android 13.

## 6. Kriteria selesai (aktif)

- UT 24.04 mainline boot dari partisi ext4 userdata (bukan `ubuntu.img` di pembawa terpisah).
- Android tetap bisa boot dengan boot stock tanpa perubahan partisi lain.
- Tidak ada modifikasi permanen pada `system/vendor/product/super/dtbo/vbmeta`.
- Tidak ada loop mount atau `ubuntu.img` terlibat dalam boot proses.
