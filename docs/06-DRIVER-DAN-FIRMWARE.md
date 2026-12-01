# Sumber driver & firmware sweet

Semua yang ditambahkan di sini berasal dari referensi device yang sama
(`sweet` / SM7150), bukan dari tarball `android9plus` atau partisi Android.

## Kernel

**Jalur aktif tunggal: kernel v7.2 sweet.** Jangan memakai `sm7150-pmos-6.13.4.config`
atau source `v6.13.4` sebagai basis; konfigurasi lama hanya referensi historis
yang tetap disimpan tanpa dihapus.

| Item | Sumber | Pin |
|---|---|---|
| Kode kernel | `sm7150-mainline/linux` | `v7.2` / `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| Kernel release | `7.1.0-sm7150+` | `KERNEL_RELEASE` di `configs/pins.env`; source `VERSION=7`, `PATCHLEVEL=1`, `SUBLEVEL=0`, `CONFIG_LOCALVERSION="-sm7150"`, localversion `+` |
| Base config | repo ini | `configs/kernel/sm7150-ut-v7.2.config`, SHA256 `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`, dipakai apa adanya tanpa merge fragment |
| Pipeline | `.github/workflows/build-kernel-v7.2.yml` | `scripts/fetch-kernel.sh`, `scripts/build-kernel.sh`, `scripts/build-rootfs.sh`, `scripts/build-initramfs.sh`, `scripts/make_bootimg.py` |

Base config v7.2 `configs/kernel/sm7150-ut-v7.2.config` dipakai apa adanya,
tanpa merge `sm7150-ut.fragment`, `sm7150.config`, atau
`sm7150-pmos-6.13.4.config`. Config upstream `sm7150.config` hanyalah fragment;
config pmOS 6.13.4 tidak dipakai sebagai basis v7.2.

## Firmware

| Item | Sumber | Pin / jalur |
|---|---|---|
| DSP/modem/video/WiFi sweet | `sm7150-mainline/firmware-xiaomi-sweet` | `cdd8f9cc...`, SHA512 diverifikasi |
| ZAP GPU | `sm7150-mainline/firmware-adreno-gpu` | `bad0fd43...`, SHA512 diverifikasi |
| ath10k WCN3990 + a630 microcode | Ubuntu noble `linux-firmware` | dari apt, `.zst` dimuat kernel |

Path instal mengikuti `firmware-name` di DTS:
`qcom/sm7150/sweet/<nama>.mbn`. Salinan legacy `qcom/a615_zap.mbn` juga
dipasang sesuai referensi postmarketOS.

## Userspace device-specific

Diambil dari pola UBports rootfs-builder 24.04 dan deviceinfo resmi, lalu
dityesuaikan untuk sweet:

- `configs/deviceinfo/sweet.yaml`: `SensorfwConfig`, `VibrateDurationExtraMs`.
- `rootfs-overlay/etc/deviceinfo/sensorfw/sweet.conf`: plugin IIO, tanpa
  `input_match` palsu.
- `usr/share/repowerd/device-configs/config-sweet.xml`: adaptasi PinePhone,
  auto brightness dimatikan karena belum ada node ALS terverifikasi.
- `etc/default/gpsd`: `DEVICES=""` (GNSS lewat QRTR/MHI, bukan USB AT).
- `usr/lib/systemd/system/lomiri-location-service.service.d/sweet.conf`: provider
  `gpsd` + `mls`.
- `usr/share/alsa/ucm2/Xiaomi/sweet/HiFi.conf` + `conf.d/sm8250/...`: adaptasi
  UCM sweet dari `ucm2/Xiaomi/tucana/HiFi.conf` di
  `sm7150-mainline/alsa-ucm-conf@32cb17af...`.
- `etc/modules-load.d/sm7150.conf`: memuat haptics, audio SM8250, dan NFC NXP
  NCI setelah rootfs aktif. Panel, touch `gtx8`, dan backlight sengaja
  dibuilt-in (`=y`) di fragment kernel karena initramfs tidak membawa
  `/lib/modules`.

## Yang sengaja belum ditambahkan

- `nfcd-pn54x-plugin`: kernel NXP NCI sudah aktif, tetapi plugin userspace
  mainline belum punya pin/commit terverifikasi untuk sweet. Jangan pakai
  `nfcd-binder-plugin` karena itu stack Halium/binder.
- Node sensor IMU/ALS/proximity dan sensor kamera: belum ada di DTS v6.13.4.
- `enable-modem` PinePhone: tidak relevan dengan modem QRTR/MHI sweet.
- `cameraplugin-aal`: bergantung libhybris/AAL, bukan mainline.

## Referensi

- `https://github.com/sm7150-mainline/linux` @ `v6.13.4`
- `https://github.com/sm7150-mainline/firmware-xiaomi-sweet` @ `cdd8f9cc...`
- `https://github.com/sm7150-mainline/firmware-adreno-gpu` @ `bad0fd43...`
- `https://github.com/sm7150-mainline/alsa-ucm-conf` @ `32cb17af...`
- `https://gitlab.com/ubports/development/core/deviceinfo`
- `https://gitlab.com/ubports/development/core/rootfs-builder-debos`
- `https://repo.ubports.com/ 24.04-2.x`
