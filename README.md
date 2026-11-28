# UT 24.04 mainline untuk Xiaomi sweet — scaffold tanpa flash

Repositori kerja ini menyiapkan **artefak** Ubuntu Touch 24.04 mainline untuk
Xiaomi Redmi Note 10 Pro / `sweet` tanpa menyentuh partisi perangkat.

## Status saat ini

- Target: **Ubuntu Touch 24.04 (`24.04-2.x`) mainline saja**.
- Bootloader: unlocked. Android 13 / MIUI `V14.0.2.0.TKFIDXM` tetap utuh.
- Boot partisi masih stock: `boot_sweet.img`, md5 `dbfee80cbd3cb1edb060c21020482262`.
- **Dilarang flash** sampai ada izin eksplisit. Tidak ada perintah `fastboot flash`
  maupun `dd of=/dev/block/...` di scaffold ini.
- Rootfs lama Halium dan image eksperimen sudah dihapus.
- OrangeFox rollback tetap dipertahankan.

## Keputusan desain

| Aspek | Keputusan |
|---|---|
| Kernel | `sm7150-mainline/linux` pin `v6.13.4` / commit `641573a6...`; base config lengkap referensi sweet dari postmarketOS |
| DTS | `qcom/sm7150-xiaomi-sweet`, model `Xiaomi Redmi Note 10 Pro` |
| Firmware | sweet `cdd8f9cc...` + GPU ZAP `bad0fd43...` + `linux-firmware` noble untuk ath10k/a630 |
| Rootfs | Ubuntu Base 24.04.3 + `ubuntu-touch-mainline` / `ubuntu-touch-core-mainline` |
| Paket UT | kanal apt UBports `24.04-2.x`, **bukan** artifact `android9plus` |
| Image root | `ubuntu.img` (ext4, label `UTROOT`) — **bukan** `systempart` |
| Lokasi image | filesystem terpisah (microSD seluruhnya atau partisi khusus), bukan `/system` Android |
| Initramfs | minimal, busybox-static, modul storage/filesystem dibuat `=y` |
| Build | GitHub Actions (manual), artifact-only |

Alasan tidak memakai `systempart`: itu mengarah pada system image/partisi system dan
berisiko mengubah `system/vendor/product`. Alasan tidak memakai `/data` Android:
`/data` saat ini F2FS + FBE/dm-41, sehingga mainline initramfs perlu dukungan
dekripsi Android yang belum ada.

## Isi direktori

```
configs/
  pins.env                       pin kernel/firmware/rootfs + header boot
  boot/cmdline.txt               cmdline boot mainline
  deviceinfo/sweet.yaml          runtime libdeviceinfo YAML
  firmware/sweet-firmware.txt    daftar firmware sweet
  kernel/sm7150-pmos-6.13.4.config  base driver sweet (referensi postmarketOS)
  kernel/sm7150-ut.fragment      override UT / initramfs
rootfs-overlay/                  sensorfw, repowerd, gpsd, location, UCM audio
scripts/                         build, initramfs, bootimg, preflight
.github/workflows/                GitHub Actions (manual, artifact-only)
docs/                             keputusan, parameter, dan rencana lanjutan
```

## Cara build

1. Push repositori ini ke GitHub (atau fork).
2. Buka tab **Actions → build UT 24.04 mainline sweet (no flash) → Run workflow**.
3. Unduh artifact `ut-sweet-24.04-mainline-<sha>`.
4. Verifikasi:
   ```sh
   sha256sum --check SHA256SUMS
   ```
5. Di perangkat, jalankan preflight baca-saja:
   ```sh
   bash scripts/device-preflight.sh
   ```

**Belum boleh:** mem-flash `boot.img`, Menyalin image ke partisi, mengubah
`dtbo`, `vbmeta`, `super`, `system`, `vendor`, `product`, atau `data`.

## hubungan dengan `deviceinfo` lama

Ada dua hal berbeda bernama deviceinfo:

- `deviceinfo` shell dari `ut-build-tools` dipakai untuk mem-build image Halium.
- `/etc/deviceinfo/devices/<nama>.yaml` dipakai runtime libdeviceinfo/Lomiri.

Scaffold ini memakai yang kedua (`configs/deviceinfo/sweet.yaml`). Yang pertama
tidak dipakai karena kita tidak memakai jalur Halium/GSI.

Baca detail di [`docs/`](docs/).
