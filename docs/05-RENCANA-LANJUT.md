## Rencana lanjutan (aktif)

Semua langkah di bawah **tidak memerlukan flash ke perangkat**; Validasi hanya melalui artifact CI dan simulasi.

### 1. Validasi artifact (tanpa flash)

- [ ] Unduh artifact CI.
- [ ] `sha256sum --check SHA256SUMS`.
- [ ] Cek payload U-Boot Tauchgang (`u-boot.bin`) ada dan magic U-Boot valid (0x27051956).
- [ ] Cek `u-boot.bin` ada dan hash cocok (payload U-Boot Tauchgang, berisi U-Boot).
- [ ] Cek `rootfs-xiaomi-sweet.img` memiliki label `pmOS_root` dan berkas `/sbin/init`.
- [ ] Cek `esp.img` ada dan berisi file-file EFI system partition.
- [ ] `manifest.json` sama dengan pin di `configs/pins.env`.
- [ ] Catatan obsolete: `rootfs-xiaomi-sweet.img` menggantikan `ubuntu.img`; desain aktif menggunakan partisi ext4 langsung di partisi userdata, bukan `ubuntu.img` dengan loop mount.

### 2. Simulasi rootfs (tanpa flash ke perangkat)

- [ ] Simulasi mount partisi ext4 label `pmOS_root` dari `rootfs-xiaomi-sweet.img` (bukan loop mount).
- [ ] Verifikasi initramfs dapat menemukan `LABEL=pmOS_root` melalui `blkid` (stat -L major/minor matching), bukan parsiran nama file.
- [ ] Catatan obsolete: pendekatan lama menggunakan `ubuntu.img` dengan loop mount; desain aktif membaca partisi ext4 label langsung dari device node.
- [ ] Konfirmasi bahwa cmdline `root=LABEL=pmOS_root rootfstype=ext4 rootwait` bekerja dengan partisi userdata ext4.

### 3. Catatan penting (tanpa flash)

- **Jangan** melakukan flash permanen ke `system`, `vendor`, `product`, `super`, `dtbo`, `vbmeta`.
- **Jangan** menggunakan microSD sebagai root filesystem (keputusan desain No. 1).
- **JANGAN** menggunakan `ubuntu.img` dengan loop mount (keputusan desain No. 2).
- **Jangan** mengintroduksi systemd-boot atau EFI ESP boot path sebagai *requirement* (keputusan desain No. 3) — ESP gambar hanya sebagai referensi tata letak; ABL tidak memakainya.
- **JANGAN** menjalankan perintah fastboot yang menulis partisi (keputusan desain No. 5).

### 4. Bringup backend UT mainline (aktif)

Urutan yang disarankan setelah boot dasar:

1. DRM/FB + panel + touch (Lomiri tampil, input hidup).
2. WiFi ATH10K + `wpa_supplicant`/NetworkManager.
3. Baterai + `repowerd`/`upower` (config sweet sudah disediakan).
4. Audio AW88261 + UCM2 (config sweet adaptasi dari tucana).
5. NFC NXP + `nfcd` — **plugin kernel-NCI sudah aktif**, tetapi plugin userspace mainline belum punya pin/commit terverifikasi untuk sweet. Jangan pakai `nfcd-binder-plugin` karena itu stack Halium/binder.
6. GPS `gpsd` + QRTR/GNSS — `DEVICES` sengaja kosong sampai node NMEA nyata muncul.
7. Modem: remoteproc + QRTR + MHI + `ofono` — jangan salin `enable-modem` PinePhone (AT-command EG25).
8. Kamera CAMSS/V4L2 + Venus — DTS belum punya node sensor, userspace kamera belum didukung.
9. Sensor IIO + `sensorfw-qt5` — `input_match` perlu diisi setelah nama IIO terlihat di sysfs.
10. Haptics + `hfd-service`.

### 5. Yang bukan target (aktif)

- postmarketOS sweet (hanya referensi hardware/kernel/DTS, bukan output project).
- Halium 11 / port lama `fianajzah-ui/ut-sweet-device`.
- UT 20.04 / 16.04.
- Full-conversion sweetin zip.
- Downgrade Android 13.
- Menginstall pmOS rootfs atau pmOS userspace sebagai output akhir.

### 6. Kriteria selesai (aktif)

- UT 24.04 mainline boot dari partisi ext4 userdata (bukan `ubuntu.img` di pembawa terpisah).
- Root filesystem label: `pmOS_root` (terverifikasi via `blkid -s LABEL -o value pmOS_root`).
- Android tetap bisa boot dengan boot stock tanpa perubahan partisi lain.
- Tidak ada modifikasi permanen pada `system/vendor/product/super/dtbo/vbmeta`.
- Tidak ada loop mount atau `ubuntu.img` terlibat dalam boot proses.
- `u-boot.bin` terverifikasi sebagai payload U-Boot Tauchgang (magic U-Boot 0x27051956, berisi U-Boot).
- `esp.img` berisi EFI System Partition dengan systemd-boot configuration.

---

**Arsitektur Boot Verifikasi**:

```
Xiaomi ABL
  → memuat u-boot.bin (U-Boot Tauchgang, berisi U-Boot saja)
  
U-Boot (jika aktif)
  → memindai partisi EFI System Partition (FAT32, esp.img)
  → memuat loader Entry systemd-boot
  → men-launch vmlinuz.efi + initramfs.cpio.gz + dtbs/qcom/sm7150-xiaomi-sweet.dtb
  → root=LABEL=pmOS_root rootfstype=ext4 rootwait (dari entry loader)

Jika U-Boot tidak aktif:
  → ABL langsung memproses u-boot.bin dan berhenti di sini.
  → Boot lanjutkan manually atau melalui mekanisme bootloader lain.

UT kernel v7.2 (dari vmlinuz.efi)
  → EFI stub handoff
  → initrd = initramfs.cpio.gz
  → DTB = dtbs/qcom/sm7150-xiaomi-sweet.dtb
  → root=LABEL=pmOS_root rootfstype=ext4 rootwait (cmdline dari entry)

UT initramfs
  → `blkid -s LABEL -o value pmOS_root` → device node rootfs
  → mount rootfs ke /sysroot
  → switch_root /sysroot /sbin/init

Ubuntu Touch rootfs (ext4, label pmOS_root)
  → tersimpan di partisi internal storage
  → didiscover via label, bukan uuid, bukan loop device, bukan microSD
```
