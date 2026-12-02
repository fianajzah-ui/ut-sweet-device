# Arsitektur UT mainline sweet

## Halium vs mainline

Port Halium mem-boot kernel Android, lalu UT berjalan di container/LXC dengan
`libhybris`, `gbinder`, dan HAL vendor. Rootfs `24.04-2.x/android9plus` memuat
tumpukan itu. Itu bukan target kita.

UT mainline memakai kernel Linux upstream dan backend mainline:

- `ofono` / `ofono-scripts` / `telepathy-ofono` untuk telepon/SMS,
- `gpsd` untuk lokasi,
- `nfcd` + kernel NFC NXP untuk NFC,
- `sensorfw-qt5` + IIO untuk sensor,
- DRM/KMS + Freedreno/Mesa untuk grafis,
- V4L2/CAMSS untuk kamera,
- `repowerd` + `upower`/baterai QCOM untuk daya.

Karena itu rootfs dibangun dari paket `ubuntu-touch-mainline` dan
`ubuntu-touch-core-mainline`, bukan dari tarball `android9plus`.

## Rantai boot yang direncanakan

```
bootloader
  -> boot.img (header v2)
       kernel Image.gz  @ 0x00008000
       initramfs.cpio.gz @ 0x01000000
       DTB sweet        @ 0x01f00000
  -> /init (busybox)
       mount dev/proc/sys
       baca utroot=LABEL=UTROOT:/ubuntu.img
       mount filesystem pembawa (microSD/partisi khusus)
       losetup ubuntu.img
       mount loop -> /newroot
       switch_root /newroot /sbin/init
  -> systemd + Lomiri (UT 24.04)
```

Tidak ada Android `system/vendor/product` yang dipakai sebagai root. Firmware
disalin dari repo mainline ke `/lib/firmware`, bukan diambil dari partisi vendor.

## Kenapa initramfs sengaja minimal

Modul yang dibutuhkan untuk menemukan dan mounting root dibuat `=y`:

- `EXT4_FS`, `F2FS_FS`, `BLK_DEV_LOOP`, `DEVTMPFS`,
- `SCSI_UFSHCD` + `SCSI_UFS_QCOM` untuk UFS internal,
- `MMC_SDHCI_MSM` + `MMC_QCOM_DML` untuk microSD.

Jadi initramfs hanya butuh busybox dan tidak perlu `modprobe`/`udev`.

Untuk driver di luar jalur boot, base kernel config disalin dari konfigurasi
lengkap referensi sweet postmarketOS pada versi kernel yang sama persis
(`configs/kernel/sm7150-pmos-6.13.4.config`, SHA256 dipin di `configs/pins.env`).
Fragment UT hanya menimpa opsi yang berkaitan dengan `ubuntu.img`/initramfs dan
menegaskan opsi yang mudah terlewat (ATH10K_SNOC, QRTR_MHI, audio sm8250,
haptics, RMTFS). Ini memastikan WiFi, modem, audio, NFC, GPS, sensor, kamera,
dan video memakai driver yang sudah teruji di device yang sama—tanpa memakai
rootfs postmarketOS.

## Dua deviceinfo

1. **Build-time deviceinfo** (shell) milik `ut-build-tools`: berisi
   `deviceinfo_kernel_cmdline`, `deviceinfo_halium_version`, offset boot, dll.
   Dipakai pipeline Halium/GSI. Kita tidak memakainya.
2. **Runtime deviceinfo** (YAML) milik `libdeviceinfo`: dipasang ke
   `/etc/deviceinfo/devices/sweet.yaml`. Dipakai Lomiri/system settings untuk
   nama perangkat, orientasi, grid unit, dll. Ini yang kita sediakan.

Deteksi nama runtime untuk mainline berasal dari
`/proc/device-tree/model`, yaitu `Xiaomi Redmi Note 10 Pro`. Karena itu key
teratas di `configs/deviceinfo/sweet.yaml` persis sama.

## Referensi

- UBports architecture: https://ubports.com/architecture
- Standalone kernel install (rootfs.img vs ubuntu.img / systempart):
  https://docs.ubports.com/en/latest/porting/build_and_boot/standalone_kernel_install.html
- Device info docs:
  https://docs.ubports.com/en/latest/porting/configure_test_fix/device_info/
- Kernel sweet: https://github.com/sm7150-mainline/linux
- Firmware sweet: https://github.com/sm7150-mainline/firmware-xiaomi-sweet
