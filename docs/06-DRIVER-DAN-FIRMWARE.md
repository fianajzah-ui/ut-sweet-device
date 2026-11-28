# Sumber driver & firmware sweet

Semua yang ditambahkan di sini berasal dari referensi device yang sama
(`sweet` / SM7150), bukan dari tarball `android9plus` atau partisi Android.

## Kernel

| Item | Sumber | Pin |
|---|---|---|
| Kode kernel | `sm7150-mainline/linux` | `v6.13.4` / `641573a636580b92a2bb293440d5affb2301e8cb` |
| Base config | `postmarketOS/pmaports` `linux-postmarketos-qcom-sm7150` | `config-postmarketos-qcom-sm7150.aarch64` (kernel 6.13.4), SHA256 `b2a39895...` |
| Fragment UT | `configs/kernel/sm7150-ut.fragment` | repo ini |

Kenapa base config referensi dipakai: `sm7150.config` upstream hanyalah
fragment dan tidak mengaktifkan banyak driver yang dibutuhkan device
(`ATH10K_SNOC`, `QRTR_MHI`, audio `sm8250`, haptics, RMTFS, dll). Config
postmarketOS sudah tergenerate lengkap untuk kernel versi yang sama persis.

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
