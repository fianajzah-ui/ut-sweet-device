# Kernel v7.2 Configuration Blueprint — Ubuntu Touch for Redmi Note 10 Pro (sweet)

| Field | Nilai |
|---|---|
| Dokumen | `docs/audits/KERNEL_V7_2_UBUNTU_TOUCH_CONFIG_BLUEPRINT.md` |
| Repository dokumentasi | `fianajzah-ui/ut-sweet-device` |
| Status | READ-ONLY SOURCE AUDIT |
| Tanggal audit | 2026-11-29 |
| Target kernel | `sm7150-mainline/linux` |
| Branch | `v7.2` |
| Commit source | `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| Perangkat | Redmi Note 10 Pro — `sweet` — Qualcomm SM7150 |
| Arsitektur | ARM64 / AArch64 |
| Tujuan | Rancangan konfigurasi kernel sebelum pembuatan `.config` dan build pertama |

---

## 1. Ringkasan eksekutif

Dokumen ini adalah **blueprint konfigurasi**, bukan konfigurasi final. **Tidak ada `.config` final branch `v7.2` yang diperiksa atau dibuat**, sehingga tidak ada klaim bahwa simbol mana pun sudah aktif pada biner akhir.

Temuan utama:

1. Commit `v7.2` benar-benar berada pada branch `v7.2`, tetapi `Makefile` pada commit tersebut menuliskan `VERSION = 7`, `PATCHLEVEL = 1`, `SUBLEVEL = 0`. Label `v7.2` adalah nama branch, bukan string versi `Makefile`.
2. Untuk boot direct-ext4 yang direncanakan, inti yang **wajib built-in** adalah: `ARM64`, `ARCH_QCOM`, `OF`, `OF_FLATTREE`, `BLK_DEV_INITRD`, `DEVTMPFS`, `DEVTMPFS_MOUNT`, `MMC`, `MMC_BLOCK`, `MMC_SDHCI`, `MMC_SDHCI_PLTFM`, `MMC_SDHCI_MSM`, `EXT4_FS`, `EXT4_FS_POSIX_ACL`, dan EFI stub chain.
3. `VFAT_FS` tidak mutlak dibutuhkan agar U-Boot membaca ESP, karena U-Boot memiliki EFI driver sendiri. Namun `=y` disarankan agar kernel/initramfs/userspace dapat membaca ESP untuk diagnostik, `dtb=`, dan akses file boot.
4. `BLK_DEV_LOOP` dan `EXFAT_FS` **bukan kebutuhan jalur rootfs langsung**. `ubuntu.img` hanya artefak historis/fallback.
5. `DEVTMPFS_MOUNT=y` tidak otomatis melakukan mount pada skema initramfs-based boot. Skrip `/init` baru tetap harus melakukan mount manual `/dev`, `/proc`, dan `/sys`.
6. Panel sweet `samsung,ams667yr01` dan touchscreen `goodix,gt9896` memiliki pasangan driver yang benar-benar cocok di source commit ini.
7. `CONFIG_SERIAL_MSM_GENI` **tidak ada** pada commit ini. Simbol yang benar adalah `CONFIG_SERIAL_QCOM_GENI` dan `CONFIG_SERIAL_QCOM_GENI_CONSOLE`.
8. `awinic,aw88263s` **belum didukung oleh source commit ini**. Driver `aw88261.c` mengenali chip ID `0x2032`, tetapi tabel OF/I2C-nya hanya menerima `awinic,aw88261` / `aw88261`. Audio amplifier bukan syarat boot pertama.
9. Konflik konfigurasi lama masih harus diselesaikan: `EFIVAR_FS`, `EXFAT_FS`, `OVERLAY_FS`, `SQUASHFS`, `DRM_MSM`, dan panel lama `DRM_PANEL_K6_38_0C_0A`.
10. Base config yang ada saat ini masih `v6.13.4`, bukan bukti konfigurasi final `v7.2`.

---

## 2. Target perangkat dan commit source

### 2.1 Identitas source

| Item | Bukti |
|---|---|
| Remote branch | `refs/heads/v7.2` → `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` |
| `Makefile` | `VERSION = 7`, `PATCHLEVEL = 1`, `SUBLEVEL = 0` |
| DTB sweet | `arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb` |
| DTS sweet | `arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts` |
| Root compatible | `compatible = "xiaomi,sweet", "qcom,sm7150";` |
| Makefile DTB | `dtb-$(CONFIG_ARCH_QCOM) += sm7150-xiaomi-sweet.dtb` |

Kesimpulan: `CONFIG_ARCH_QCOM=y` harus dipastikan sebelum DTB sweet ikut terbangun.

### 2.2 Alur build lama — bukan final v7.2

File `configs/pins.env` pada repository dokumentasi masih menunjukkan:

```text
KERNEL_REF="v6.13.4"
KERNEL_COMMIT="641573a636580b92a2bb293440d5affb2301e8cb"
KERNEL_DEFCONFIG="sm7150.config"
KERNEL_BASE_CONFIG="configs/kernel/sm7150-pmos-6.13.4.config"
```

File `scripts/build-kernel.sh` melakukan:

```text
cp "$BASE_CONFIG" .config
make ARCH=arm64 ... olddefconfig
scripts/kconfig/merge_config.sh .config configs/kernel/sm7150-ut.fragment
make ARCH=arm64 ... olddefconfig
```

Guard yang ada:

```text
grep -q '^CONFIG_ARCH_QCOM=y$' .config
grep -q 'sm7150-xiaomi-sweet.dtb' arch/arm64/boot/dts/qcom/Makefile
```

Ini adalah bukti **alur lama `v6.13.4`**, bukan bukti `.config` final `v7.2`.

---

## 3. Desain boot dan rootfs

### 3.1 Arsitektur target

```text
U-Boot EFI
  → Kernel EFI + Initramfs
    → microSD / MMC
      → partisi ext4 berlabel UTROOT
        → Ubuntu Touch
```

Rencana partisi:

| Partisi | Filesystem | Label | Isi |
|---|---|---|---|
| ESP | FAT32 | `UTESP` | `BOOTAA64.EFI`, kernel, DTB, initramfs, konfigurasi boot |
| Root | ext4 | `UTROOT` | Ubuntu Touch langsung |

### 3.2 Implikasi konfigurasi kernel

| Kebutuhan | Konsekuensi |
|---|---|
| ext4 sebagai root | `CONFIG_EXT4_FS=y` harus tersedia sebelum `switch_root` |
| microSD sebagai media root | `MMC`, `MMC_BLOCK`, `MMC_SDHCI`, `MMC_SDHCI_PLTFM`, `MMC_SDHCI_MSM` wajib built-in |
| Initramfs dari UEFI | `CONFIG_BLK_DEV_INITRD=y` wajib |
| Resolusi partisi | `/dev` harus tersedia; `DEVTMPFS=y` dan mount manual oleh `/init` |
| Root tanpa loop | `CONFIG_BLK_DEV_LOOP` bukan kebutuhan jalur utama |
| ESP FAT32 | `VFAT_FS=y` disarankan bila Linux/initramfs perlu membaca ESP |
| Identitas root | `LABEL=UTROOT` atau UUID; jangan menyalin UUID lama `ubuntu.img` |
| Validasi root | `/init` harus memastikan `/sbin/init` ada sebelum `switch_root` |

Desain ini **belum diuji boot**. Ini hanya target arsitektur.

---

## 4. Minimum boot configuration

Simbol berikut membentuk kebutuhan minimum agar kernel dapat menerima initramfs, mengenali microSD, membaca ext4, dan menemukan rootfs.

### 4.1 Boot dan device node

| Simbol | Rekomendasi | Alasan ringkas |
|---|---|---|
| `CONFIG_BLK_DEV_INITRD` | `=y` | Menerima initramfs/initrd dari UEFI |
| `CONFIG_DEVTMPFS` | `=y` | Menyediakan node device di `/dev` |
| `CONFIG_DEVTMPFS_MOUNT` | `=y` | Mount otomatis `/dev` setelah rootfs, tetapi initramfs tetap wajib mount manual |

### 4.2 Storage dan filesystem

| Simbol | Rekomendasi | Alasan ringkas |
|---|---|---|
| `CONFIG_MMC` | `=y` | Subsystem MMC/SD/SDIO |
| `CONFIG_MMC_BLOCK` | `=y` | Menyediakan `/dev/mmcblk*` |
| `CONFIG_MMC_SDHCI` | `=y` | Core SDHCI |
| `CONFIG_MMC_SDHCI_PLTFM` | `=y` | Helper OF/platform untuk SDHCI |
| `CONFIG_MMC_SDHCI_MSM` | `=y` | Driver host Qualcomm SM7150 |
| `CONFIG_EXT4_FS` | `=y` | Rootfs langsung adalah ext4 |
| `CONFIG_EXT4_FS_POSIX_ACL` | `=y` | Permission/ACL Ubuntu Touch |
| `CONFIG_VFAT_FS` | `=y` | Membaca ESP FAT32 dari Linux bila diperlukan |

### 4.3 Kunci keputusan

- **Jangan** menjadikan `BLK_DEV_LOOP` sebagai prasyarat boot.
- **Jangan** menjadikan `EXFAT_FS` sebagai prasyarat boot.
- **Jangan** mengandalkan `DEVTMPFS_MOUNT` saja untuk initramfs-based boot.

---

## 5. EFI dan U-Boot compatibility

### 5.1 Rantai EFI pada kernel

`CONFIG_EFI` pada `arch/arm64/Kconfig:2469`:

```text
depends on OF && !CPU_BIG_ENDIAN
depends on KERNEL_MODE_NEON
select EFI_STUB
select EFI_GENERIC_STUB
```

`CONFIG_EFI_GENERIC_STUB` dan `CONFIG_EFI_STUB` adalah simbol hidden bool. `efi.config` menambahkan:

```text
CONFIG_EFI_GENERIC_STUB=y
CONFIG_EFI_ZBOOT=y
# Causes issues with u-boot
CONFIG_FB_EFI=n
```

Artinya:

| Komponen | Peran | Status |
|---|---|---|
| `EFI_STUB` | Membuat kernel dapat dieksekusi sebagai EFI application | CONFIRMED source |
| `EFI_GENERIC_STUB` | Stub generik AArch64 yang dipilih oleh `EFI` | CONFIRMED source |
| `EFI_ZBOOT` | Kernel EFI berisi payload terkompresi; header zboot digunakan loader | CONDITIONAL, dukungan U-Boot belum dibuktikan |
| `EFI_ARMSTUB_DTB_LOADER` | Menambahkan dukungan parameter `dtb=` untuk memuat DTB dari ESP | CONDITIONAL, bergantung metode handoff DTB |
| `EFIVAR_FS` | Akses variabel EFI dari userspace | CONDITIONAL, konflik `y`/`m` |
| `FB_EFI` | EFI framebuffer console | Dinonaktifkan sesuai `efi.config` |

### 5.2 Formasi image kernel

Dengan `EFI_ZBOOT=y`, artefak yang dihasilkan adalah EFI application dengan payload kernel terkompresi. Help Kconfig menyatakan payload juga dapat didekompresi dan dieksekusi loader bila loader mengimplementasikan algoritma yang sama.

Ini berarti:

- jika U-Boot memahami zboot header, image dapat dimuat langsung;
- jika tidak, jalur fallback bergantung pada kemampuan loader;
- **bukti biner U-Boot final belum tersedia**, jadi ini tetap `CONDITIONAL`.

### 5.3 LoadFile2 untuk initrd

`LoadFile2` adalah mekanisme **U-Boot EFI**, bukan opsi Kconfig kernel. U-Boot menggunakan `EFI_LOAD_FILE2_INITRD` untuk menyerahkan initrd ke Linux EFI stub. Dari sisi kernel, yang diperlukan adalah `CONFIG_BLK_DEV_INITRD=y`.

Status:

- source kernel: `CONFIRMED`;
- konfigurasi dan biner U-Boot final: `UNVERIFIED`;
- isi ESP dan path initrd: `UNVERIFIED`.

### 5.4 Handoff DTB

Dua jalur yang mungkin:

1. Bootloader melewatkan DTB langsung ke kernel melalui EFI/FDT handoff.
2. Stub generik memuat DTB dari ESP melalui parameter `dtb=`, bergantung pada `CONFIG_EFI_ARMSTUB_DTB_LOADER=y`.

Rekomendasi blueprint: `EFI_ARMSTUB_DTB_LOADER=y` karena murah dan memberi fallback. Jika bootloader sudah melewatkan DTB dengan benar, opsi ini tidak merusak jalur tersebut.

### 5.5 `FB_EFI`

`efi.config` secara eksplisit menulis `CONFIG_FB_EFI=n` dengan alasan:

```text
# Causes issues with u-boot
```

Jangan mengaktifkan kembali `FB_EFI` tanpa alasan dan uji baru. Untuk console awal, gunakan `FB_SIMPLE` plus `DRM_MSM` panel path dan serial GENI console.

---

## 6. Display dan touchscreen

### 6.1 Platform dan clock

DTS sweet/common menunjukkan:

- `compatible = "xiaomi,sweet", "qcom,sm7150";`
- `&dispcc { status = "okay"; }`
- node DPU/DSI SM7150 dalam `sm7150.dtsi`
- `simple-framebuffer` pada `sm7150-xiaomi-common.dtsi:59-65`

Kconfig terkait:

| Simbol | Dependensi penting |
|---|---|
| `CONFIG_ARCH_QCOM` | `select GPIOLIB`, `select PINCTRL` |
| `CONFIG_PINCTRL_SM7150` | driver TLMM sweet, dibutuhkan sejak probe awal |
| `CONFIG_INTERCONNECT_QCOM_SM7150` | `INTERCONNECT_QCOM_RPMH_POSSIBLE`, `ARM64` |
| `CONFIG_SM_GCC_7150` | `ARM64`, `select QCOM_GDSC` |
| `CONFIG_SM_DISPCC_7150` | `ARM64`, `depends on SM_GCC_7150` |

### 6.2 Panel

DTS sweet:

```dts
&panel {
	compatible = "samsung,ams667yr01";
	vsn-supply = <&vreg_ibb>;
	vsp-supply = <&vreg_lab>;
};
```

Driver:

```c
static const struct of_device_id ams667yr01_of_match[] = {
	{ .compatible = "samsung,ams667yr01" },
	{ /* sentinel */ }
};
```

Kconfig:

```text
config DRM_PANEL_SAMSUNG_AMS667YR01
	tristate "Samsung AMS667YR01 panel"
	depends on OF
	depends on DRM_MIPI_DSI
	depends on BACKLIGHT_CLASS_DEVICE
```

Kesimpulan: `CONFIG_DRM_PANEL_SAMSUNG_AMS667YR01=y` benar-benar cocok dengan DTS sweet. Status `CONFIRMED`.

Panel lama `CONFIG_DRM_PANEL_K6_38_0C_0A=y` pada fragment UT **bukan** bukti panel sweet dan tidak boleh dijadikan acuan untuk `v7.2`.

### 6.3 DRM MSM

`CONFIG_DRM_MSM` bergantung pada:

```text
DRM
ARCH_QCOM
COMMON_CLK
IOMMU_SUPPORT
OF
QCOM_AOSS_QMP || QCOM_AOSS_QMP=n
QCOM_OCMEM || QCOM_OCMEM=n
QCOM_LLCC || QCOM_LLCC=n
QCOM_COMMAND_DB || QCOM_COMMAND_DB=n
```

Sub-fitur yang relevan:

- `CONFIG_DRM_MSM_DPU` — default `y`, mendukung DPU SM7150;
- `CONFIG_DRM_MSM_DSI` — default `y`, memilih `DRM_PANEL` dan `DRM_MIPI_DSI`;
- `CONFIG_DRM_FBDEV_EMULATION` — membantu console `tty0` sebelum userspace.

### 6.4 Touchscreen

DTS sweet:

```dts
touchscreen: goodix@5d {
	compatible = "goodix,gt9896";
	reg = <0x5d>;
	interrupts-extended = <&tlmm 9 IRQ_TYPE_LEVEL_LOW>;
	reset-gpios = <&tlmm 8 GPIO_ACTIVE_LOW>;
	avdd-supply = <&vreg_l11c_3p3>;
	vddio-supply = <&vreg_ts_vddio>;
};
```

Driver yang benar bukan `TOUCHSCREEN_GOODIX`, melainkan `TOUCHSCREEN_GOODIX_GTX8`:

```c
static const struct of_device_id goodix_gtx8_of_match[] = {
	{ .compatible = "goodix,gt9886", .data = &gt9886_data },
	{ .compatible = "goodix,gt9896", .data = &gt9896_data },
	{},
};
```

Kconfig:

```text
config TOUCHSCREEN_GOODIX_GTX8
	tristate "Goodix GTX8 touchscreen"
	depends on I2C
	select REGMAP_I2C
```

Rekomendasi: `CONFIG_TOUCHSCREEN_GOODIX_GTX8=y`. `CONFIG_TOUCHSCREEN_GOODIX=n`.

### 6.5 Console

Pada commit ini tidak ada `CONFIG_SERIAL_MSM_GENI`. Simbol yang benar:

```text
config SERIAL_QCOM_GENI
	tristate "Qualcomm on-chip GENI based serial port support"
	depends on ARCH_QCOM || COMPILE_TEST
	depends on QCOM_GENI_SE

config SERIAL_QCOM_GENI_CONSOLE
	bool "Qualcomm GENI Serial Console support"
	depends on SERIAL_QCOM_GENI
	select SERIAL_CORE_CONSOLE
	select SERIAL_EARLYCON
```

Common DTS juga memiliki:

```text
bootargs = "earlycon console=ttyMSM0,115200";
```

---

## 7. Fitur hardware setelah rootfs boot

Semua fitur dalam bagian ini **tidak dibutuhkan agar rootfs ext4 pertama kali terpasang**. Modul hanya berguna setelah rootfs dan `/lib/modules` tersedia.

### 7.1 Wi-Fi

DTS SM7150 memiliki:

```dts
wifi: wifi@18800000 {
	compatible = "qcom,wcn3990-wifi";
};
```

Rantai Kconfig:

```text
CFG80211 → MAC80211 → ATH10K → ATH10K_SNOC
```

`ATH10K_SNOC` secara eksplisit mendukung WCN3990 over SNOC dan bergantung pada `ARCH_QCOM`, `QCOM_SMEM`, serta `QCOM_RPROC_COMMON`.

Rekomendasi: modul semua. Pastikan firmware/regulatory DB tersedia di rootfs.

### 7.2 Bluetooth

Common DTS memiliki:

```dts
bluetooth: bluetooth {
	compatible = "qcom,wcn3998-bt";
};
```

Rantai:

```text
BT → BT_QCOMSMD
BT_QCOMSMD depends on RPMSG && QCOM_WCNSS_CTRL
```

Rekomendasi: `=m`.

### 7.3 Remote processor, RPMSG, QRTR, IPA

DTS sweet mengisi firmware:

```text
qcom/sm7150/xiaomi/sweet/adsp.mbn
qcom/sm7150/xiaomi/sweet/cdsp.mbn
qcom/sm7150/xiaomi/sweet/modem.mbn
qcom/sm7150/xiaomi/sweet/ipa_fws.mbn
```

Source `qcom_q6v5_pas.c` memiliki of_match untuk:

```text
qcom,sm7150-adsp-pas
qcom,sm7150-cdsp-pas
qcom,sm7150-mpss-pas
```

Kconfig penting:

- `REMOTEPROC` → `FW_LOADER`;
- `QCOM_Q6V5_COMMON` → hidden/tristate, bergantung `ARCH_QCOM` dan `QCOM_SMEM`;
- `QCOM_Q6V5_PAS` → TrustZone PIL untuk ADSP/CDSP/MPSS;
- `RPMSG_QCOM_SMD` → SMD transport;
- `QRTR` / `QRTR_SMD` → IPC router;
- `QCOM_IPA` → tipe built-in/modul **harus sama** dengan `QCOM_Q6V5_COMMON`.

Karena `QCOM_Q6V5_PAS` direkomendasikan `=y`, `QCOM_IPA` juga direkomendasikan `=y`.

### 7.4 Audio Qualcomm ASoC

DTS sweet:

```dts
sound {
	compatible = "qcom,sm8250-sndcard";
	model = "Redmi Note 10 Pro";

	speaker_playback_dai {
		link-name = "Primary Spkr Playback";
		cpu {
			sound-dai = <&q6afedai PRIMARY_MI2S_RX>;
		};
		platform {
			sound-dai = <&q6routing>;
		};
		codec {
			sound-dai = <&speaker_amp>;
		};
	};
};
```

`sm8250.c` memiliki:

```c
{ .compatible = "qcom,sm8250-sndcard", .data = "sm8250" },
```

Machine driver men-set format I2S untuk `PRIMARY_MI2S_RX`. `aw88261.c` mendukung I2S/TDM, tetapi masalahnya ada pada binding amplifier.

#### Pengecualian AW88263S

DTS sweet:

```dts
compatible = "awinic,aw88263s";
```

Driver `aw88261.c`:

```c
static const struct i2c_device_id aw88261_i2c_id[] = {
	{ .name = "aw88261" },
	{ }
};

static const struct of_device_id aw88261_of_table[] = {
	{ .compatible = "awinic,aw88261" },
	{ }
};
```

Header driver:

```c
enum aw88261_id {
	AW88263S_CHIP_ID = 0x2032,
	AW88261_CHIP_ID = 0x2113,
};
```

Driver menerima chip ID `0x2032`, tetapi tidak memiliki compatible `awinic,aw88263s`. Selain itu, `of_alias_from_compatible()` mengubah `awinic,aw88263s` menjadi `client->name = "aw88263s"`, sehingga fallback I2C ID `aw88261` juga tidak cocok.

Status: **UNSUPPORTED** untuk compatible DT. Chip ID dikenali, tetapi driver tidak dapat bind dengan DTS saat ini. Rekomendasi: `TBD`, bukan `=m` sebagai klaim dukungan.

Node mic juga belum memiliki DAI link capture pada `sound` node. Audio amplifier bukan syarat boot pertama.

### 7.5 USB

DTS SM7150 memiliki `qcom,sm7150-dwc3` dan `snps,dwc3`. Kconfig:

```text
USB_DWC3 depends on (USB || USB_GADGET) && HAS_DMA
USB_DWC3_QCOM depends on ARCH_QCOM && OF, default USB_DWC3
USB_XHCI_HCD for host mode
```

Rekomendasi minimal: `USB`, `USB_DWC3`, `USB_DWC3_QCOM`, `USB_XHCI_HCD` built-in. Gadget/configfs dapat modular.

### 7.6 Kamera dan Venus

Kamera:

```text
VIDEO_QCOM_CAMSS depends on V4L_PLATFORM_DRIVERS, VIDEO_DEV,
                          (ARCH_QCOM && IOMMU_DMA) || COMPILE_TEST
SM_CAMCC_7150 depends on ARM64, select SM_GCC_7150
```

Common DTS memiliki `&camss status = "okay";`.

Venus:

```text
VIDEO_QCOM_VENUS depends on V4L_MEM2MEM_DRIVERS, VIDEO_DEV && QCOM_SMEM,
                            (ARCH_QCOM && ARM64 && IOMMU_API) || COMPILE_TEST
```

DTS sweet mengisi:

```text
qcom/sm7150/xiaomi/sweet/venus.mbn
```

tetapi common DTS menulis:

```dts
&venus {
	//status = "okay";
};
```

Status Venus: `UNVERIFIED`. Jangan aktifkan sebagai kebutuhan boot pertama.

### 7.7 Thermal dan sensor

Thermal yang memiliki bukti DTS/Kconfig:

- `QCOM_TSENS` — `qcom,sm7150-tsens`;
- `QCOM_SPMI_ADC_TM5` — PM6150 ADC thermal monitor;
- `QCOM_SPMI_TEMP_ALARM` — PMIC temperature alarm.

Sensor IMU/light/proximity/fingerprint tidak ditemukan sebagai node aktif pada sweet/common DTS yang diperiksa. Status `UNVERIFIED` / sementara `n`.

Haptics juga belum bersih: Kconfig menyediakan `INPUT_AW8695_HAPTICS`, tetapi DTS sweet hanya memiliki komentar:

```text
/* awinic,aw8624 (haptics) @ 5a */
```

Jangan menyamakan AW8695 dan AW8624 tanpa bukti driver/DTS.

### 7.8 NFC

Common DTS memiliki:

```dts
nxp: nfc@28 {
	compatible = "nxp,nxp-nci-i2c";
};
```

Rantai Kconfig:

```text
NFC_NCI → NFC_NXP_NCI → NFC_NXP_NCI_I2C
```

Rekomendasi: modul setelah rootfs.

---

## 8. Fitur yang ditunda atau belum didukung

| Fitur | Status | Alasan |
|---|---|---|
| `awinic,aw88263s` amplifier | UNSUPPORTED | Tidak ada OF/I2C match di `sound/soc/codecs/` commit ini |
| Venus video | UNVERIFIED | Firmware ada, tetapi status node tampak dikomentangi |
| Sensor IMU/light/proximity/fingerprint | UNVERIFIED | Tidak ditemukan node aktif di DTS sweet/common |
| Haptics | UNVERIFIED | DTS menyebut `awinic,aw8624`, Kconfig menyediakan AW8695 |
| `ubuntu.img` loop root | NOT REQUIRED | Desain baru memakai ext4 langsung |
| exFAT root/ESP | NOT REQUIRED | Root ext4, ESP FAT32 |
| EFI framebuffer | NOT REQUIRED | `efi.config` men-set `FB_EFI=n` |
| Panel lama `K6_38_0C_0A` | UNSUPPORTED untuk sweet | DTS sweet memakai `samsung,ams667yr01` |

---

## 9. Tabel seluruh opsi dan rekomendasi

Legenda status:

| Status | Arti |
|---|---|
| CONFIRMED | Kecocokan source dan dependensi sudah diperiksa |
| CONDITIONAL | Tersedia, tetapi bergantung pada konfigurasi/komponen lain |
| UNVERIFIED | Bukti belum cukup |
| NOT REQUIRED | Tidak dibutuhkan untuk desain boot sekarang |
| UNSUPPORTED | Tidak ada driver/binding yang cocok pada commit target |

| Opsi | Rekomendasi | Mode | Alasan | Bukti source | Status |
|---|---|---|---|---|---|
| `CONFIG_ARM64` | `=y` | built-in | Arsitektur target sweet adalah AArch64 | `arch/arm64/Kconfig:2` | CONFIRMED |
| `CONFIG_ARCH_QCOM` | `=y` | built-in | DTB sweet hanya dibangun di bawah `ARCH_QCOM`; memilih `GPIOLIB` dan `PINCTRL` | `arch/arm64/Kconfig.platforms:326`; `arch/arm64/boot/dts/qcom/Makefile:354` | CONFIRMED |
| `CONFIG_OF` | `=y` | built-in | Infrastruktur device tree untuk seluruh driver platform | `drivers/of/Kconfig:11` | CONFIRMED |
| `CONFIG_OF_FLATTREE` | `=y` | built-in / select | Kernel harus membaca FDT/DTB | `drivers/of/Kconfig:64-73` | CONFIRMED |
| `CONFIG_BLK_DEV_INITRD` | `=y` | built-in | Menerima initramfs dari UEFI | `init/Kconfig:1504` | CONFIRMED |
| `CONFIG_DEVTMPFS` | `=y` | built-in | Menyediakan `/dev` sejak early boot | `drivers/base/Kconfig:31` | CONFIRMED |
| `CONFIG_DEVTMPFS_MOUNT` | `=y` | built-in | Mount `/dev` setelah rootfs; initramfs-based boot tetap perlu mount manual | `drivers/base/Kconfig:50-60` | CONFIRMED |
| `CONFIG_MMC` | `=y` | built-in | Subsystem MMC/SD/SDIO untuk microSD | `drivers/mmc/Kconfig:6` | CONFIRMED |
| `CONFIG_MMC_BLOCK` | `=y` | built-in | Menyediakan block device `mmcblk*` | `drivers/mmc/Kconfig`, opsi di dalam `if MMC` | CONFIRMED |
| `CONFIG_MMC_SDHCI` | `=y` | built-in | Core SDHCI; bergantung `HAS_DMA` | `drivers/mmc/host/Kconfig:67-69` | CONFIRMED |
| `CONFIG_MMC_SDHCI_PLTFM` | `=y` | built-in | Helper OF/platform; prasyarat `MMC_SDHCI_MSM` | `drivers/mmc/host/Kconfig:152-154` | CONFIRMED |
| `CONFIG_MMC_SDHCI_MSM` | `=y` | built-in | Driver Qualcomm SDHCI; DTS `qcom,sm7150-sdhci` dan `&sdhc_2 status = okay` | `drivers/mmc/host/Kconfig:608-614`; `sm7150.dtsi:3100`; sweet DTS:258 | CONFIRMED |
| `CONFIG_EXT4_FS` | `=y` | built-in | Rootfs UT langsung adalah ext4 | `fs/ext4/Kconfig:2-8` | CONFIRMED |
| `CONFIG_EXT4_FS_POSIX_ACL` | `=y` | built-in | ACL/POSIX permission untuk Ubuntu Touch | `fs/ext4/Kconfig:46-49` | CONFIRMED |
| `CONFIG_EXT4_FS_SECURITY` | `n` | nonaktif | Hanya bila memakai LSM/security label | `fs/ext4/Kconfig:56-66` | NOT REQUIRED |
| `CONFIG_VFAT_FS` | `=y` | built-in | ESP FAT32 dapat dibaca kernel/initramfs; U-Boot tetap membaca ESP sendiri | `fs/fat/Kconfig:63-65`; `efi.config` | CONDITIONAL |
| `CONFIG_BLK_DEV_LOOP` | `n` | nonaktif | `ubuntu.img` bukan jalur utama; opsional `=m` bila fallback dipertahankan | `drivers/block/Kconfig:144`; desain rootfs langsung | NOT REQUIRED |
| `CONFIG_EXFAT_FS` | `n` | nonaktif | Bukan filesystem root/ESP; opsional `=m` untuk kartu removable | `fs/exfat/Kconfig:3-7` | NOT REQUIRED |
| `CONFIG_EFI` | `=y` | built-in | UEFI runtime support; memilih stub | `arch/arm64/Kconfig:2469-2479` | CONFIRMED |
| `CONFIG_EFI_STUB` | `=y` | built-in / select | EFI application stub, dipilih oleh `EFI` | `arch/arm64/Kconfig:2466-2478` | CONFIRMED |
| `CONFIG_EFI_GENERIC_STUB` | `=y` | built-in / select | Stub generik AArch64; juga ditulis di `efi.config` | `drivers/firmware/efi/Kconfig:72`; `efi.config:2` | CONFIRMED |
| `CONFIG_EFI_ZBOOT` | `=y` | built-in | Kernel EFI terkompresi; butuh dukungan loader/U-Boot | `drivers/firmware/efi/Kconfig:75-86`; `efi.config:3` | CONDITIONAL |
| `CONFIG_EFI_ARMSTUB_DTB_LOADER` | `=y` | built-in | Fallback `dtb=` dari ESP bila bootloader tidak pass DTB | `drivers/firmware/efi/Kconfig:88-100` | CONDITIONAL |
| `CONFIG_EFIVAR_FS` | `=y` | built-in | Menghindari ketergantungan modul; ada konflik `y`/`m` | `fs/efivarfs/Kconfig:2-5`; `defconfig:1915`; `sm7150.config:232` | CONDITIONAL |
| `CONFIG_FB_EFI` | `n` | nonaktif | `efi.config` mematikan karena masalah dengan U-Boot | `efi.config:5`; `drivers/video/fbdev/Kconfig:436-442` | CONFIRMED |
| `CONFIG_PINCTRL_SM7150` | `=y` | built-in | TLMM SM7150 dipakai oleh GPIO/pinmux sweet sejak awal | `drivers/pinctrl/qcom/Makefile:71`; `sm7150.config:53` | CONFIRMED |
| `CONFIG_PINCTRL_SM7150_LPASS_LPI` | `=m` | modul | Pinctrl audio LPASS, dibutuhkan saat audio modular aktif | `drivers/pinctrl/qcom/Kconfig:132-139`; `sm7150.config:55` | CONDITIONAL |
| `CONFIG_INTERCONNECT_QCOM_SM7150` | `=y` | built-in | NoC SM7150 untuk clock, display, GPU | `drivers/interconnect/qcom/Kconfig:361-368` | CONFIRMED |
| `CONFIG_SM_GCC_7150` | `=y` | built-in | Global clock controller untuk UART, I2C, USB, SD/UFS | `drivers/clk/qcom/Kconfig:1410-1417` | CONFIRMED |
| `CONFIG_SM_DISPCC_7150` | `=y` | built-in | Display clock; bergantung `SM_GCC_7150` | `drivers/clk/qcom/Kconfig:1284-1292`; sweet DTS:133 | CONFIRMED |
| `CONFIG_SERIAL_MSM_GENI` | `n` | nama tidak ada | Commit ini memakai `SERIAL_QCOM_GENI`; nama MSM tidak ditemukan | `drivers/tty/serial/Kconfig:915` | UNSUPPORTED |
| `CONFIG_SERIAL_QCOM_GENI` | `=y` | built-in | Driver UART GENI Qualcomm; bergantung `QCOM_GENI_SE` | `drivers/tty/serial/Kconfig:915-919` | CONFIRMED |
| `CONFIG_SERIAL_QCOM_GENI_CONSOLE` | `=y` | built-in | Console UART GENI; memilih `SERIAL_EARLYCON` | `drivers/tty/serial/Kconfig:921-925` | CONFIRMED |
| `CONFIG_SERIAL_EARLYCON` | `=y` | built-in | Log sebelum driver serial penuh | `drivers/tty/serial/Kconfig:9-15` | CONFIRMED |
| `CONFIG_FB_SIMPLE` | `=y` | built-in | `simple-framebuffer` ada di common DTS sebelum DRM aktif | `drivers/video/fbdev/Kconfig:1763-1774`; common DTS:59-65 | CONDITIONAL |
| `CONFIG_DRM` | `=y` | built-in | Core DRM untuk `DRM_MSM` | `drivers/gpu/drm/Kconfig:8-15` | CONFIRMED |
| `CONFIG_DRM_MSM` | `=y` | built-in | Driver DRM/KMS MSM; DTS sweet memakai DPU/DSI | `drivers/gpu/drm/msm/Kconfig:3-13`; `sm7150.config:101` | CONFIRMED |
| `CONFIG_DRM_MSM_DPU` | `=y` | built-in / select | DPU SM7150; default `y` | `drivers/gpu/drm/msm/Kconfig:103-109` | CONFIRMED |
| `CONFIG_DRM_MSM_DSI` | `=y` | built-in / select | Jalur DSI panel; memilih `DRM_PANEL` dan `DRM_MIPI_DSI` | `drivers/gpu/drm/msm/Kconfig:129-136` | CONFIRMED |
| `CONFIG_DRM_PANEL` | `=y` | built-in / select | Framework panel, dipilih oleh `DRM_MSM_DSI` | `drivers/gpu/drm/panel/Kconfig:2-6` | CONFIRMED |
| `CONFIG_DRM_PANEL_SAMSUNG_AMS667YR01` | `=y` | built-in | DTS `samsung,ams667yr01` cocok dengan OF match driver | `drivers/gpu/drm/panel/Kconfig:850-857`; `panel-samsung-ams667yr01.c:368-379`; sweet DTS:226 | CONFIRMED |
| `CONFIG_DRM_PANEL_K6_38_0C_0A` | `n` | nonaktif | Panel lama; bukan compatible sweet pada commit ini | fragment UT lama; sweet DTS:226 | UNSUPPORTED |
| `CONFIG_DRM_FBDEV_EMULATION` | `=y` | built-in | Membantu console `tty0` sebelum userspace | Kconfig DRM FBDEV; cmdline UT lama `console=tty0` | CONDITIONAL |
| `CONFIG_BACKLIGHT_CLASS_DEVICE` | `=y` | built-in | Dependensi panel dan WLED | `drivers/video/backlight/Kconfig:136-143` | CONFIRMED |
| `CONFIG_BACKLIGHT_QCOM_WLED` | `=y` | built-in | Backlight PMIC Qualcomm; ada di `sm7150.config` dan DTS | `drivers/video/backlight/Kconfig:331-336`; `sm7150.config:103` | CONFIRMED |
| `CONFIG_I2C` | `=y` | built-in | Bus touchscreen dan amplifier/audio | `drivers/i2c/Kconfig:8` | CONFIRMED |
| `CONFIG_I2C_QCOM_GENI` | `=y` | built-in | Kontroler I2C GENI; bergantung `ARCH_QCOM` dan `QCOM_GENI_SE` | `drivers/i2c/busses/Kconfig:1060-1064` | CONFIRMED |
| `CONFIG_INPUT` | `=y` | built-in | Generic input layer | `drivers/input/Kconfig:8-10` | CONFIRMED |
| `CONFIG_INPUT_TOUCHSCREEN` | `=y` | built-in | Mengaktifkan menu driver touchscreen | `drivers/input/touchscreen/Kconfig:5-13` | CONFIRMED |
| `CONFIG_TOUCHSCREEN_GOODIX` | `n` | nonaktif | Driver Goodix lama, bukan `gt9896` | `drivers/input/touchscreen/Kconfig:386-399`; `sm7150.config:717` | NOT REQUIRED |
| `CONFIG_TOUCHSCREEN_GOODIX_GTX8` | `=y` | built-in | DTS `goodix,gt9896` cocok dengan OF/I2C table driver | `drivers/input/touchscreen/Kconfig:432-440`; `goodix_gtx8.c:526-547`; sweet DTS:188 | CONFIRMED |
| `CONFIG_HID_MULTITOUCH` | `=m` | modul | HID multitouch umum; bukan pengganti GTX8 | `defconfig:1185`; fragment UT lama | CONDITIONAL |
| `CONFIG_CFG80211` | `=m` | modul | API Wi-Fi; harus tersedia sebelum `ATH10K` | `net/wireless/Kconfig:17` | CONDITIONAL |
| `CONFIG_MAC80211` | `=m` | modul | Stack 802.11; bergantung `CFG80211` | `net/mac80211/Kconfig:2-4` | CONDITIONAL |
| `CONFIG_ATH10K` | `=m` | modul | Driver Atheros 802.11ac; bergantung `MAC80211` dan `HAS_DMA` | `drivers/net/wireless/ath/ath10k/Kconfig:2-4` | CONDITIONAL |
| `CONFIG_ATH10K_SNOC` | `=m` | modul | Dukungan WCN3990 over SNOC | `drivers/net/wireless/ath/ath10k/Kconfig:43-52`; `sm7150.dtsi:4642` | CONDITIONAL |
| `CONFIG_BT` | `=m` | modul | Subsistem Bluetooth | `net/bluetooth/Kconfig:6-10` | CONDITIONAL |
| `CONFIG_BT_QCOMSMD` | `=m` | modul | HCI Qualcomm SMD untuk WCN3998 | `drivers/bluetooth/Kconfig:416-420`; common DTS:903-904 | CONDITIONAL |
| `CONFIG_QCOM_WCNSS_CTRL` | `=m` | modul | Dependensi `BT_QCOMSMD` | `drivers/soc/qcom/Kconfig:250-253` | CONDITIONAL |
| `CONFIG_REMOTEPROC` | `=y` | built-in | Framework firmware ADSP/CDSP/modem | `drivers/remoteproc/Kconfig:4-10`; sweet DTS:246-254 | CONFIRMED |
| `CONFIG_QCOM_Q6V5_COMMON` | `=y` | built-in / select | Basis PAS dan IPA; tipe harus sama dengan `QCOM_IPA` | `drivers/remoteproc/Kconfig:173-176` | CONFIRMED |
| `CONFIG_QCOM_Q6V5_PAS` | `=y` | built-in | Source memiliki of_match `qcom,sm7150-adsp-pas`, `cdsp-pas`, `mpss-pas` | `drivers/remoteproc/Kconfig:218-237`; `qcom_q6v5_pas.c:1628-1630` | CONFIRMED |
| `CONFIG_RPMSG` | `=y` | built-in / select | Transport IPC untuk BT/audio/modem | `drivers/rpmsg/Kconfig:6-7` | CONFIRMED |
| `CONFIG_RPMSG_QCOM_SMD` | `=m` | modul | SMD transport; bergantung `MAILBOX` dan `QCOM_SMEM` | `drivers/rpmsg/Kconfig:67-71` | CONDITIONAL |
| `CONFIG_QRTR` | `=m` | modul | IPC router Qualcomm | `net/qrtr/Kconfig:5-10` | CONDITIONAL |
| `CONFIG_QRTR_SMD` | `=m` | modul | Channel SMD untuk QRTR; bergantung `RPMSG` | `net/qrtr/Kconfig:17-22` | CONDITIONAL |
| `CONFIG_QCOM_IPA` | `=y` | built-in | DTS IPA aktif; tipe harus sama dengan `QCOM_Q6V5_COMMON` | `drivers/net/ipa/Kconfig:1-10`; sweet DTS:209-210 | CONDITIONAL |
| `CONFIG_SND_SOC_QCOM` | `=m` | modul | Induk driver audio Qualcomm | `sound/soc/qcom/Kconfig:2-4` | CONDITIONAL |
| `CONFIG_SND_SOC_SM8250` | `=m` | modul | DTS `qcom,sm8250-sndcard` cocok dengan OF match | `sound/soc/qcom/Kconfig:185-192`; `sm8250.c:191-199`; sweet DTS:78 | CONFIRMED |
| `CONFIG_QCOM_APR` | `=m` | modul | IPC audio ke QDSP6 | `drivers/soc/qcom/Kconfig:258-263` | CONDITIONAL |
| `CONFIG_SND_SOC_QDSP6` | `=m` | modul | DSP audio; dipilih oleh `SND_SOC_SM8250` | `sound/soc/qcom/Kconfig:137-149` | CONFIRMED |
| `CONFIG_SND_SOC_AW88261` | `TBD` | belum diputuskan | Chip ID `0x2032` dikenali, tetapi OF/I2C hanya `aw88261`; DTS `awinic,aw88263s` tidak bind | `aw88261.c:1353-1363`; `aw88261.h:560-563` | UNSUPPORTED |
| `CONFIG_USB` | `=y` | built-in | Core USB | `defconfig:1189` | CONFIRMED |
| `CONFIG_USB_DWC3` | `=y` | built-in | DWC3 core untuk `snps,dwc3` | `drivers/usb/dwc3/Kconfig:3-7`; `sm7150.dtsi` | CONFIRMED |
| `CONFIG_USB_DWC3_QCOM` | `=y` | built-in | Glue Qualcomm DWC3; default mengikuti `USB_DWC3` | `drivers/usb/dwc3/Kconfig:130-135` | CONFIRMED |
| `CONFIG_USB_XHCI_HCD` | `=y` | built-in | Host mode USB 3.0 | `drivers/usb/host/Kconfig:20-22` | CONFIRMED |
| `CONFIG_USB_CONFIGFS` | `=m` | modul | Gadget/ADB/MTP setelah rootfs | Kconfig USB gadget | CONDITIONAL |
| `CONFIG_SM_CAMCC_7150` | `=m` | modul | Clock kamera; bergantung `SM_GCC_7150` | `drivers/clk/qcom/Kconfig:1186-1189` | CONDITIONAL |
| `CONFIG_VIDEO_QCOM_CAMSS` | `=m` | modul | Kamera sweet; DTS `&camss status = okay` | `drivers/media/platform/qcom/camss/Kconfig:1-5`; common DTS | CONDITIONAL |
| `CONFIG_SM_VIDEOCC_7150` | `TBD` | belum diputuskan | Bergantung keputusan Venus | `drivers/clk/qcom/Kconfig:1664-1668` | UNVERIFIED |
| `CONFIG_VIDEO_QCOM_VENUS` | `TBD` | belum diputuskan | Firmware ada, tetapi status node tampak dikomentangi | `drivers/media/platform/qcom/venus/Kconfig:1-5`; sweet DTS:284; common DTS:960-962 | UNVERIFIED |
| `CONFIG_QCOM_TSENS` | `=y` | built-in | Thermal SM7150 | `drivers/thermal/qcom/Kconfig:2-5`; `sm7150.dtsi` | CONFIRMED |
| `CONFIG_QCOM_SPMI_ADC_TM5` | `=y` | built-in | Thermal monitor PMIC via ADC5 | `drivers/thermal/qcom/Kconfig:13-17`; `pm6150.dtsi` | CONFIRMED |
| `CONFIG_QCOM_SPMI_TEMP_ALARM` | `=y` | built-in | Temperature alarm PMIC | `drivers/thermal/qcom/Kconfig:24-28`; `pm6150.dtsi` | CONFIRMED |
| `CONFIG_INPUT_AW8695_HAPTICS` | `TBD` | belum diputuskan | Kconfig AW8695, tetapi DTS hanya komentar `awinic,aw8624` | `drivers/input/misc/Kconfig:140-144`; sweet DTS:205 | UNVERIFIED |
| `CONFIG_NFC` | `=m` | modul | NFC setelah rootfs | `drivers/nfc/Kconfig` | CONDITIONAL |
| `CONFIG_NFC_NCI` | `=m` | modul | Core NCI | `drivers/nfc/Kconfig`; `net/nfc/Kconfig` | CONDITIONAL |
| `CONFIG_NFC_NXP_NCI` | `=m` | modul | Bergantung `NFC_NCI` | `drivers/nfc/nxp-nci/Kconfig:2-4` | CONFIRMED |
| `CONFIG_NFC_NXP_NCI_I2C` | `=m` | modul | DTS `nxp,nxp-nci-i2c` | `drivers/nfc/nxp-nci/Kconfig:15-17`; common DTS:513-514 | CONFIRMED |
| Sensor IMU/light/proximity/fingerprint | `n` | nonaktif | Tidak ditemukan node aktif di DTS sweet/common yang diperiksa | grep DTS sweet/common | UNVERIFIED |

---

## 10. Dependensi wajib

### 10.1 Platform dan device tree

```text
ARCH_QCOM
  → GPIOLIB
  → PINCTRL

OF
  → OF_EARLY_FLATTREE
    → OF_FLATTREE
      → LIBFDT, DTC, CRC32

ARCH_QCOM
  → QCOM_GENI_SE
    → SERIAL_QCOM_GENI
    → I2C_QCOM_GENI
```

### 10.2 Boot, storage, dan filesystem

```text
BLK_DEV_INITRD

DEVTMPFS
  → DEVTMPFS_MOUNT

MMC
  → MMC_BLOCK

MMC_SDHCI (HAS_DMA)
  → MMC_SDHCI_PLTFM
    → MMC_SDHCI_MSM (ARCH_QCOM, select MMC_CQHCI)

EXT4_FS
  → BUFFER_HEAD
  → JBD2
  → CRC16
  → CRC32
  → FS_IOMAP

EXT4_FS_POSIX_ACL
  → EXT4_FS
  → FS_POSIX_ACL

VFAT_FS
  → FAT_FS
```

### 10.3 EFI

```text
EFI
  depends on OF && !CPU_BIG_ENDIAN
  depends on KERNEL_MODE_NEON
  select EFI_STUB
  select EFI_GENERIC_STUB

EFI_ZBOOT
  depends on EFI_GENERIC_STUB && !ARM

EFI_ARMSTUB_DTB_LOADER
  depends on EFI_GENERIC_STUB && !RISCV && !LOONGARCH
  default y

EFIVAR_FS
  depends on EFI
  default m
```

### 10.4 Display dan touch

```text
DRM_MSM
  depends on DRM, ARCH_QCOM, COMMON_CLK, IOMMU_SUPPORT, OF
  depends on QCOM_AOSS_QMP / QCOM_OCMEM / QCOM_LLCC / QCOM_COMMAND_DB

DRM_MSM_DSI
  → DRM_PANEL
  → DRM_MIPI_DSI

DRM_PANEL_SAMSUNG_AMS667YR01
  depends on OF, DRM_MIPI_DSI, BACKLIGHT_CLASS_DEVICE

INPUT
  → INPUT_TOUCHSCREEN

TOUCHSCREEN_GOODIX_GTX8
  depends on I2C
  select REGMAP_I2C
```

### 10.5 Post-boot hardware

```text
CFG80211 → MAC80211 → ATH10K → ATH10K_SNOC
ATH10K_SNOC depends on ARCH_QCOM, QCOM_SMEM, QCOM_RPROC_COMMON

BT + RPMSG + QCOM_WCNSS_CTRL → BT_QCOMSMD

REMOTEPROC → FW_LOADER
QCOM_Q6V5_COMMON + QCOM_SMEM → QCOM_Q6V5_PAS
QCOM_Q6V5_PAS type == QCOM_IPA type

QCOM_APR + SOUNDWIRE + COMMON_CLK → SND_SOC_SM8250
SND_SOC_SM8250 → SND_SOC_QDSP6, SND_SOC_QCOM_COMMON, SND_SOC_QCOM_SDW

USB_DWC3_QCOM depends on ARCH_QCOM, OF
default USB_DWC3

VIDEO_QCOM_CAMSS depends on V4L_PLATFORM_DRIVERS, VIDEO_DEV, IOMMU_DMA
VIDEO_QCOM_VENUS depends on V4L_MEM2MEM_DRIVERS, VIDEO_DEV, QCOM_SMEM, IOMMU_API

QCOM_TSENS depends on NVMEM_QCOM_QFPROM, ARCH_QCOM
QCOM_SPMI_ADC_TM5 depends on OF, SPMI, IIO
QCOM_SPMI_TEMP_ALARM depends on OF, SPMI, IIO

NFC_NCI → NFC_NXP_NCI → NFC_NXP_NCI_I2C
```

---

## 11. Konflik dan risiko konfigurasi

| No | Konflik / risiko | Penjelasan | Tindakan blueprint |
|---|---|---|---|
| 1 | `CONFIG_EFIVAR_FS` | `defconfig=y`, `sm7150.config=m`, Kconfig `default m` | Tetapkan eksplisit `=y` setelah urutan merge final |
| 2 | `CONFIG_EXFAT_FS` | `sm7150.config=m`, fragment lama `=y` | `n` untuk boot; opsional `=m` bila diputuskan |
| 3 | `CONFIG_OVERLAY_FS` | `defconfig=m`, fragment lama `=y` | Tidak dibutuhkan root ext4 langsung; evaluasi terpisah |
| 4 | `CONFIG_SQUASHFS` | `defconfig=y`, `sm7150.config=m`, fragment lama `=y` | Bukan filesystem root; jangan jadi asumsi boot |
| 5 | `CONFIG_DRM_MSM` | `defconfig=m`, `sm7150.config=y`, fragment lama `=y` | Blueprint `=y` untuk first hardware bring-up |
| 6 | Panel lama | Fragment lama memakai `DRM_PANEL_K6_38_0C_0A=y`, sweet DTS memakai `samsung,ams667yr01` | Pakai `DRM_PANEL_SAMSUNG_AMS667YR01=y` |
| 7 | Touchscreen lama | `TOUCHSCREEN_GOODIX` bukan driver `gt9896` | Pakai `TOUCHSCREEN_GOODIX_GTX8=y` |
| 8 | `CONFIG_FB_EFI` | `efi.config` men-set `n` karena U-Boot | Jangan aktifkan kembali tanpa uji baru |
| 9 | `CONFIG_EFI_ZBOOT` | Bergantung kemampuan U-Boot membaca zboot | Tandai CONDITIONAL sampai biner U-Boot diverifikasi |
| 10 | `CONFIG_DEVTMPFS_MOUNT` | Tidak otomatis mount pada boot berbasis initramfs | `/init` harus mount `/dev`, `/proc`, `/sys` manual |
| 11 | `CONFIG_QCOM_IPA` | Tipe harus sama dengan `QCOM_Q6V5_COMMON` | Jika PAS `=y`, IPA `=y` |
| 12 | `awinic,aw88263s` | Tidak ada OF/I2C match | `TBD`; audio bukan syarat boot pertama |
| 13 | Base config lama | `pins.env` masih `v6.13.4` | Jangan disebut sebagai konfigurasi final `v7.2` |
| 14 | Urutan merge | Konflik ditentukan oleh urutan `merge_config.sh` dan `olddefconfig` | Urutan final harus disetujui sebelum `.config` dibuat |
| 15 | Modul | Modul tidak membantu sebelum rootfs | Driver early boot wajib `=y` |

---

## 12. Hal yang belum terverifikasi

1. `.config` final branch `v7.2` belum ada.
2. Konfigurasi dan biner U-Boot final belum dibuktikan.
3. Isi ESP belum diverifikasi: `BootOrder`, `Boot####`, `/ubootefi.var`, `BOOTAA64.EFI`, kernel, initramfs, DTB, dan path `dtb=`.
4. Dukungan U-Boot terhadap `EFI_ZBOOT` belum dibuktikan.
5. Mekanisme `LoadFile2` initrd belum dibuktikan pada biner U-Boot final.
6. Initramfs baru belum dibuat; belum ada bukti resolusi `LABEL=UTROOT`/UUID dan validasi `/sbin/init`.
7. Nomor dan ukuran partisi `UTROOT`/`UTESP` belum ditentukan.
8. Modul rootfs untuk kernel `v7.2` belum tersedia; modul `6.13.4-sm7150+` tidak otomatis cocok.
9. Firmware ADSP/CDSP/modem/IPA/Venus dan ACF audio belum diverifikasi keberadaannya di rootfs.
10. Status aktual node Venus belum final karena `//status = "okay";` tampak dikomentangi.
11. Hardware sensor IMU/light/proximity/fingerprint belum dibuktikan dari DTS sweet/common.
12. Haptics belum jelas: DTS menyebut `awinic,aw8624`, Kconfig menyediakan `INPUT_AW8695_HAPTICS`.
13. Boot runtime sweet belum dilakukan; tidak ada `dmesg`, `blkid`, `lsblk`, `mount`, `ip link`, atau `aplay -l` sebagai bukti.

---

## 13. Rekomendasi tahapan implementasi

### A. Minimum Boot

Wajib built-in:

```text
CONFIG_ARM64=y
CONFIG_ARCH_QCOM=y
CONFIG_OF=y
CONFIG_OF_FLATTREE=y
CONFIG_BLK_DEV_INITRD=y
CONFIG_DEVTMPFS=y
CONFIG_DEVTMPFS_MOUNT=y
CONFIG_MMC=y
CONFIG_MMC_BLOCK=y
CONFIG_MMC_SDHCI=y
CONFIG_MMC_SDHCI_PLTFM=y
CONFIG_MMC_SDHCI_MSM=y
CONFIG_EXT4_FS=y
CONFIG_EXT4_FS_POSIX_ACL=y
CONFIG_VFAT_FS=y
CONFIG_EFI=y
CONFIG_EFI_STUB=y
CONFIG_EFI_GENERIC_STUB=y
CONFIG_EFI_ZBOOT=y
CONFIG_EFI_ARMSTUB_DTB_LOADER=y
CONFIG_EFIVAR_FS=y
CONFIG_FB_EFI=n
```

Kunci dependensi: `QCOM_GENI_SE`, `HWSPINLOCK`, `REGULATOR`, `FW_LOADER`, `JBD2`, `FS_IOMAP`, `FAT_FS`, `MMC_CQHCI`.

### B. First Hardware Bring-up

Wajib built-in / early:

```text
CONFIG_SERIAL_EARLYCON=y
CONFIG_SERIAL_QCOM_GENI=y
CONFIG_SERIAL_QCOM_GENI_CONSOLE=y
CONFIG_FB_SIMPLE=y
CONFIG_DRM=y
CONFIG_DRM_MSM=y
CONFIG_DRM_MSM_DPU=y
CONFIG_DRM_MSM_DSI=y
CONFIG_DRM_PANEL=y
CONFIG_DRM_PANEL_SAMSUNG_AMS667YR01=y
CONFIG_DRM_FBDEV_EMULATION=y
CONFIG_BACKLIGHT_CLASS_DEVICE=y
CONFIG_BACKLIGHT_QCOM_WLED=y
CONFIG_I2C=y
CONFIG_I2C_QCOM_GENI=y
CONFIG_INPUT=y
CONFIG_INPUT_TOUCHSCREEN=y
CONFIG_TOUCHSCREEN_GOODIX_GTX8=y
CONFIG_PINCTRL_SM7150=y
CONFIG_INTERCONNECT_QCOM_SM7150=y
CONFIG_SM_GCC_7150=y
CONFIG_SM_DISPCC_7150=y
CONFIG_QCOM_TSENS=y
```

### C. Post-Boot Hardware

Boleh modular, dengan syarat modul v7.2 tersedia di rootfs:

```text
CONFIG_CFG80211=m
CONFIG_MAC80211=m
CONFIG_ATH10K=m
CONFIG_ATH10K_SNOC=m
CONFIG_BT=m
CONFIG_BT_QCOMSMD=m
CONFIG_QCOM_WCNSS_CTRL=m
CONFIG_RPMSG_QCOM_SMD=m
CONFIG_QRTR=m
CONFIG_QRTR_SMD=m
CONFIG_SND_SOC_QCOM=m
CONFIG_SND_SOC_SM8250=m
CONFIG_QCOM_APR=m
CONFIG_SND_SOC_QDSP6=m
CONFIG_PINCTRL_SM7150_LPASS_LPI=m
CONFIG_USB_CONFIGFS=m
CONFIG_SM_CAMCC_7150=m
CONFIG_VIDEO_QCOM_CAMSS=m
CONFIG_NFC=m
CONFIG_NFC_NCI=m
CONFIG_NFC_NXP_NCI=m
CONFIG_NFC_NXP_NCI_I2C=m
CONFIG_HID_MULTITOUCH=m
```

Built-in karena tipe framework:

```text
CONFIG_REMOTEPROC=y
CONFIG_QCOM_Q6V5_COMMON=y
CONFIG_QCOM_Q6V5_PAS=y
CONFIG_RPMSG=y
CONFIG_QCOM_IPA=y
CONFIG_USB=y
CONFIG_USB_DWC3=y
CONFIG_USB_DWC3_QCOM=y
CONFIG_USB_XHCI_HCD=y
CONFIG_QCOM_SPMI_ADC_TM5=y
CONFIG_QCOM_SPMI_TEMP_ALARM=y
```

### D. Deferred / Unsupported

```text
CONFIG_SND_SOC_AW88261=TBD
CONFIG_VIDEO_QCOM_VENUS=TBD
CONFIG_SM_VIDEOCC_7150=TBD
CONFIG_INPUT_AW8695_HAPTICS=TBD
CONFIG_BLK_DEV_LOOP=n
CONFIG_EXFAT_FS=n
CONFIG_EXT4_FS_SECURITY=n
CONFIG_TOUCHSCREEN_GOODIX=n
CONFIG_DRM_PANEL_K6_38_0C_0A=n
CONFIG_SERIAL_MSM_GENI=n
CONFIG_FB_EFI=n
```

### Urutan implementasi setelah blueprint disetujui

1. Kunci identitas commit `fd78d179…` dan konfirmasi bahwa target memang branch `v7.2`.
2. Tentukan base config v7.2 yang sah; jangan menyalin base `v6.13.4` tanpa evaluasi.
3. Tetapkan urutan merge fragment secara eksplisit dan catat hasil konflik `EFIVAR_FS`, `EXFAT_FS`, `OVERLAY_FS`, `SQUASHFS`, dan `DRM_MSM`.
4. Hasilkan `.config` hanya pada tahap implementasi, lalu verifikasi simbol Minimum Boot dan First Hardware Bring-up.
5. Bangun kernel, DTB `sm7150-xiaomi-sweet.dtb`, dan modul dengan toolchain yang sama.
6. Adaptasi initramfs: resolusi `LABEL=UTROOT`/UUID, mount `/dev`, `/proc`, `/sys`, mount ext4 langsung, validasi `/sbin/init`, tanpa `losetup /ubuntu.img`.
7. Siapkan ESP FAT32 `UTESP` dan root ext4 `UTROOT` setelah backup terverifikasi.
8. Validasi runtime: `dmesg`, `blkid`, `lsblk`, `mount`, console/tty0, touch, MMC, Wi-Fi, audio, thermal, dan firmware DSP.
9. Dokumentasikan SHA-256 `.config`, kernel, DTB, initramfs, daftar modul, dan bukti runtime sebelum menyatakan siap pakai.

---

## 14. Kesimpulan dan batasan audit

Blueprint ini menyatakan **rancangan konfigurasi**, bukan konfigurasi aktif. Tidak ada bukti bahwa kernel sudah dibangun, ESP sudah disiapkan, initramfs sudah diadaptasi, atau perangkat sudah berhasil boot.

Batasan audit:

- READ-ONLY source audit.
- Tidak ada perubahan source kernel, DTS, Kconfig, Makefile, defconfig, fragment, initramfs, atau rootfs.
- Tidak ada `.config` yang dibuat atau diubah.
- Tidak ada `make`, `olddefconfig`, `menuconfig`, `savedefconfig`, atau build.
- Tidak ada flashing, reboot, fastboot, atau tindakan perangkat.
- Dokumen ini menunggu tinjauan dan persetujuan sebelum di-commit atau di-push.
