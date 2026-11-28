# Parameter boot & hardware sweet

## Identitas

| Kunci | Nilai |
|---|---|
| Codename | `sweet` |
| Model | Xiaomi Redmi Note 10 Pro |
| Model pemasaran | `M2101K6G` |
| SoC | Qualcomm SM7150 |
| Android | 13, MIUI `V14.0.2.0.TKFIDXM` |
| Arsitektur | `aarch64` |
| Bootloader | unlocked |
| VNDK | 30 |

## Partisi (dari perangkat)

```
boot  -> /dev/block/sde49   (JANGAN ditulis sekarang)
dtbo  -> /dev/block/sde45   (JANGAN ditulis)
vbmeta -> /dev/block/sde10
super -> /dev/block/sda25   (JANGAN ditulis)
userdata -> /dev/block/sda34  (F2FS + FBE/dm-41 saat Android aktif)
metadata -> /dev/block/sda21
microSD -> /dev/block/mmcblk0p1 (~14.6 GiB)
```

`/data` saat ini terbaca sebagai `/dev/block/dm-41` F2FS dengan `inlinecrypt`,
artinya Android melakukan FBE/metadata encryption. Ini alasan utama kenapa
`ubuntu.img` tidak diletakkan di `/data` untuk mainline awal.

## Header boot

Sumber: `pm-master/device/testing/device-xiaomi-sweet/deviceinfo` dan stock boot.

| Parameter | Nilai |
|---|---|
| header version | `2` |
| page size | `4096` |
| base | `0x00000000` |
| kernel addr | `0x00008000` |
| ramdisk addr | `0x01000000` |
| second addr | `0x00000000` |
| tags addr | `0x00000100` |
| dtb addr | `0x01f00000` |
| boot partition size | `100663296` byte (96 MiB) |
| qcdt | false |
| dtb second | false |

`scripts/make_bootimg.py` menghasilkan header v2 AOSP (1660 byte, dipadatkan ke
4096) dengan DTB sebagai entitas terpisah.

## DTB

```
arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts
model = "Xiaomi Redmi Note 10 Pro"
compatible = "xiaomi,sweet", "qcom,sm7150"
qcom,board-id = <46 0>
```

Path DTB hasil build:
`arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb`.

## Cmdline yang dipakai scaffold

Lihat `configs/boot/cmdline.txt`:

```
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 \
utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img \
utroot_fstype=auto utroot_opts=ro \
androidboot.hardware=qcom androidboot.device=sweet
```

Catatan:

- Tidak ada `systempart=`, karena kita tidak memakai partisi system Android.
- Tidak ada `systempart=/dev/mapper/system`, karena itu jalur Halium/dynamic
  partition dan menyentuh `super`.
- `console=tty0` mengikuti persyaratan dokumentasi UBports untuk UT.
- `utroot=...` adalah parameter khusus initramfs kita; formatnya
  `<dev-spec>:<path>`.
- `utroot_fallback=...` dipakai jika `blkid` belum melihat `LABEL=UTROOT`.
  Initramfs juga mencoba `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`,
  dan `/dev/block/mmcblk0p1` secara otomatis, dengan retry sampai 20 detik.
- `rootwait` tidak efektif untuk device kita karena `root=/dev/ram0`; retry
  di initramfs yang menggantikan peran itu.

## Hardware yang sudah dipetakan di kernel referensi

| Subsystem | Referensi |
|---|---|
| Panel | `CONFIG_DRM_PANEL_K6_38_0C_0A=m`, `mdss,k6-38-0c-0a-dsc` |
| Touch | Goodix `gt9896`, `i2c7@5d`, `CONFIG_TOUCHSCREEN_GOODIX_GTX8=m` |
| GPU | Adreno 615, zap `qcom/sm7150/sweet/a615_zap.mbn`, DRM MSM + Freedreno |
| WiFi | ATH10K SNOC (`CONFIG_ATH10K_SNOC=m`), QRTR SMD/MHI |
| Audio | `CONFIG_SND_SOC_AW88261=m` + kartu `qcom,sm8250-sndcard` |
| Haptics | AW8624 (`aw8624`) |
| NFC | NXP NCI I2C, `CONFIG_NFC_NXP_NCI_I2C=m` |
| Battery | `CONFIG_BATTERY_QCOM_QG=m`, `CONFIG_BATTERY_BQ27XXX=m` |
| Camera | `CONFIG_VIDEO_QCOM_CAMSS=m` |
| Video | `CONFIG_VIDEO_QCOM_VENUS=m`, firmware `venus.mbn` |
| Modem | remoteproc + QRTR + MHI, firmware `modem.mbn` + `modem_pr/` |
| microSD | `CONFIG_MMC_SDHCI_MSM=y`, `CONFIG_MMC_QCOM_DML=y` |

## Firmware

Repo pin:
`sm7150-mainline/firmware-xiaomi-sweet@cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e`
(checksum SHA512 diverifikasi saat build).

DTS v6.13.4 meminta path persis:

```
/lib/firmware/qcom/sm7150/sweet/
  adsp.mbn  adspr.jsn  adsps.jsn  adspua.jsn
  cdsp.mbn  ipa_fws.mbn  modem.mbn  modemr.jsn  modemuw.jsn
  venus.mbn  wlanmdsp.mbn  a615_zap.mbn  modem_pr/
```

`a615_zap.mbn` berasal dari repo terpisah
`sm7150-mainline/firmware-adreno-gpu@bad0fd43728e8e2efd92e4b13f270bb27aa68272`
dan juga disalin ke `/lib/firmware/qcom/a615_zap.mbn` untuk kompatibilitas
legacy seperti referensi postmarketOS.

WiFi ath10k WCN3990 dan microcode GPU `a630_gmu.bin.zst` /
`a630_sqe.fw.zst` berasal dari paket Ubuntu noble `linux-firmware` yang
dipasang di rootfs. Kernel sudah mengaktifkan `FW_LOADER_COMPRESS_ZSTD=y`,
jadi berkas `.zst` bisa dimuat langsung.

Semua berada di dalam `ubuntu.img`, bukan di partisi vendor/system Android.
