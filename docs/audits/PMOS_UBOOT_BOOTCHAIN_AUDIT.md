# Audit Boot Chain U-Boot postmarketOS SM7150 untuk Adopsi Ubuntu Touch `sweet`

Tanggal audit: 2026-11-29  
Objek: Xiaomi Redmi Note 10 Pro `sweet` / SM7150  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
Artefak UT rujukan: `boot.img` SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf`

> Audit ini **READ-ONLY**. Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan source, DTS, konfigurasi, boot image, commit, atau push. Artefak pmOS tidak diunduh ulang; pemeriksaan dilakukan terhadap file lokal, metadata GitHub, source yang dibaca dari web, dan header artefak UT yang sudah ada. Satu-satunya berkas yang dibuat adalah laporan ini.

---

## 0. Definisi klasifikasi

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh file, header, source, konfigurasi, metadata artefak, atau DTS/DTB yang benar-benar dibaca. |
| `INDIKASI` | Didukung oleh rangkaian bukti tidak langsung yang konsisten, tetapi bukan bukti eksekusi runtime pada unit ini. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti yang tersedia. |

Aturan disiplin yang dipakai:

1. Keberadaan image bukan bukti image itu berhasil boot.
2. Dukungan statik/config/biner/DTB bukan bukti keberhasilan runtime.
3. Rantai `ABL → U-Boot → systemd-boot → kernel → rootfs` adalah desain postmarketOS, bukan bukti bahwa ABL `sweet` tidak dapat menjalankan kernel Linux langsung.
4. `/dev/ttyHS0` MIUI pada `0x88c000` tidak disamakan dengan jalur debug UT `0xa88000`.
5. Layar hitam tidak dipakai sebagai bukti sebab tertentu.

---

## 1. Kesimpulan singkat

| Pertanyaan utama | Jawaban audit | Klasifikasi |
|---|---|---|
| Apakah `boot-xiaomi-sweet.img` dan `rootfs-xiaomi-sweet.img` tersedia lokal? | Tidak. Keduanya tidak ditemukan di lokasi yang diperiksa. | `TERKONFIRMASI` |
| Apakah isi byte/header/kompresi `boot-xiaomi-sweet.img` dapat dibuktikan? | Tidak, karena file absen. | `BELUM DIKETAHUI` |
| Apakah nama `boot-xiaomi-sweet.img` berasal dari workflow nightly build? | Ya, workflow menyalin `postmarketOS-export/boot.img` ke nama tersebut. | `TERKONFIRMASI` |
| Apakah `boot-xiaomi-sweet.img` itu image U-Boot? | Tidak dapat dipastikan dari file aktual. Bukti konfigurasi lama lebih konsisten dengan `boot.img` kernel pmOS generasi lama, bukan U-Boot. | `INDIKASI` |
| Apakah U-Boot sweet tersedia sebagai artefak terpisah? | Ya, metadata release GitHub menunjukkan `u-boot-sm7150-xiaomi-sweet.img`, tetapi file tidak diunduh dan tidak dibaca byte-nya. | `TERKONFIRMASI` |
| Apakah mekanisme ABL memuat U-Boot melalui Android boot image sesuai desain/source pmOS? | Ya, pada level dokumentasi dan source build. | `TERKONFIRMASI` |
| Apakah ABL unit `sweet` ini benar-benar mengeksekusi U-Boot tersebut? | Tidak ada log bootloader, transkrip Fastboot, atau bukti runtime. | `BELUM DIKETAHUI` |
| Apakah systemd-boot dan ESP dapat dipakai untuk kernel+initramfs UT? | Secara struktural ya, tetapi kernel UT saat ini berupa `Image.gz`; memerlukan EFI executable yang benar dan entry BLS yang sesuai. | `INDIKASI` |
| Apakah U-Boot wajib untuk UT `sweet`? | Tidak terbukti. Jalur direct `ABL → boot.img → kernel` tetap baseline yang sah sampai ada bukti sebaliknya. | `BELUM DIKETAHUI` |

**Putusan audit:** rantai U-Boot postmarketOS dapat diadopsi sebagai opsi arsitektur, tetapi **bukan sebagai keharusan yang sudah terbukti** untuk Ubuntu Touch. Adopsi minimal bukan sekadar menyalin `boot-xiaomi-sweet.img`; yang dibutuhkan adalah U-Boot sweet yang benar, ESP FAT32 berisi systemd-boot, EFI kernel UT, initramfs UT, DTB sweet, dan cmdline UT dalam format Boot Loader Specification.

---

## 2. Inventaris sumber dan artefak

### 2.1 Sumber lokal

| Sumber | Keterangan | Klasifikasi |
|---|---|---|
| `/data/data/com.termux/files/home/ut-mainline-sweet/ci-src/.github/workflows/build.yml` | Workflow nightly build yang menghasilkan nama `boot-xiaomi-sweet.img` dan `rootfs-xiaomi-sweet.img`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/ci-src/xiaomi-sweet.cfg` | Config pmbootstrap lama: `device = xiaomi-sweet`, `boot_size = 256`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pm-src/device-xiaomi-sweet/deviceinfo` | Device package generasi lama, `fastboot`, `generate_bootimg=true`, header v2. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pm-src/device-xiaomi-sweet/APKBUILD` | Dependensi device lama; tidak ada U-Boot/systemd-boot. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src/device/community/device-qcom-sm7150/deviceinfo` | Device package generik baru, `fastboot-bootpart`, `generate_systemd_boot=true`, FAT32. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src/device/community/device-qcom-sm7150/APKBUILD` | Dependensi generik termasuk `systemd-boot` dan kernel SM7150. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src/device/community/linux-postmarketos-qcom-sm7150/APKBUILD` | Package kernel 6.13.4; menginstall `linux.efi` hanya bila `vmlinuz.efi` ada, otherwise `Image.gz` sebagai `vmlinuz`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src/device/community/linux-postmarketos-qcom-sm7150/config-postmarketos-qcom-sm7150.aarch64` | Config kernel pmOS dengan EFI stub, DTB loader, earlycon, GENI. | `TERKONFIRMASI` |
| `/storage/emulated/0/Download/UT-SWEET-WINDOWS/images/boot.img` | Boot image UT rujukan, header v2. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-.../Image.gz` | Kernel UT 6.13.4; hasil dekompresi berawal `4d 5a` = PE/EFI stub. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-sweet-device-push/configs/boot/cmdline.txt` | Cmdline UT untuk `fastboot boot` langsung. | `TERKONFIRMASI` |

### 2.2 Sumber web/metadata yang dibaca tanpa mengunduh image

| Sumber | Keterangan | Klasifikasi |
|---|---|---|
| `https://postmarketos.org/edge/2025/03/09/sm7150-generic-migration/` | Migrasi SM7150 ke generic package, U-Boot second stage, partisi `boot` berisi U-Boot disguised as Linux kernel, `cache` berisi ESP. | `TERKONFIRMASI` |
| GitHub API `sm7150-mainline/u-boot` release `2025-12-02` | Release sweet termasuk `u-boot-sm7150-xiaomi-sweet.img`, 626688 byte, SHA-256 `56ee9de8...`. | `TERKONFIRMASI` |
| `sm7150-mainline/u-boot` commit `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | Source pada tag release; Makefile menyatakan U-Boot `2026.01-rc3`. | `TERKONFIRMASI` |
| `.github/workflows/build-images.yml` pada commit tersebut | Cara build dan pembungkusan U-Boot sweet menjadi Android boot image. | `TERKONFIRMASI` |
| `board/qualcomm/qcom-phone.env` | `bootcmd=bootefi bootmgr`, menu, fastboot, console record, USB ACM. | `TERKONFIRMASI` |
| `arch/arm/mach-snapdragon/board.c` | Handler FDT dari previous stage, pembentukan `fdtfile`, pembacaan `bootargs`. | `TERKONFIRMASI` |
| `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | DTS U-Boot sweet; `compatible`, `qcom,board-id`, `stdout-path` dihapus, `bootargs = "console=null"`. | `TERKONFIRMASI` |
| `gitlab.com/postmarketOS/boot-deploy` `boot-deploy-functions.sh` | Generator entry systemd-boot/BLS dan EFI app. | `TERKONFIRMASI` |
| `freedesktop.org` dokumentasi systemd-boot/loader.conf | Format `loader.conf`, `loader/entries/*.conf`, `linux`, `initrd`, `options`, `devicetree`. | `TERKONFIRMASI` |

---

## 3. Hasil pencarian artefak pmOS

Pencarian READ-ONLY dilakukan untuk nama exact:

- `boot-xiaomi-sweet.img`
- `rootfs-xiaomi-sweet.img`

Keduanya **tidak ditemukan** sebagai file lokal di `/`, `/data/data/com.termux/files/home`, dan `/storage/emulated/0`. Nama-nama tersebut muncul di teks workflow CI, bukan sebagai artefak yang bisa dibaca.

Workflow `build.yml` baris 104–119 melakukan:

```sh
cp xiaomi-sweet.cfg ~/.config/pmbootstrap.cfg
pmbootstrap install --password 147147
pmbootstrap export
cp /tmp/postmarketOS-export/boot.img out/boot-xiaomi-sweet.img
cp /tmp/postmarketOS-export/xiaomi-sweet.img out/rootfs-xiaomi-sweet.img
xz -T0 -9e -v out/rootfs-xiaomi-sweet.img
```

Implikasi:

| Fakta | Klasifikasi |
|---|---|
| `boot-xiaomi-sweet.img` adalah nama rename dari `postmarketOS-export/boot.img`. | `TERKONFIRMASI` |
| `rootfs-xiaomi-sweet.img` adalah rootfs pmOS yang dikompresi `xz` pada workflow. | `TERKONFIRMASI` |
| File aktualnya absen, sehingga format byte, header, kompresi kernel, dan payload tidak dapat dibuktikan. | `BELUM DIKETAHUI` |
| Ketiadaan file lokal tidak boleh dipakai sebagai bukti boot pmOS gagal. | `TERKONFIRMASI` |

---

## 4. Dua generasi konfigurasi pmOS yang tidak boleh digabungkan

### 4.1 Generasi lama: `device-xiaomi-sweet`

Bukti lokal: `/data/data/com.termux/files/home/ut-mainline-sweet/pm-src/device-xiaomi-sweet/deviceinfo`.

| Field | Nilai | Klasifikasi |
|---|---|---|
| `deviceinfo_flash_method` | `fastboot` | `TERKONFIRMASI` |
| `deviceinfo_generate_bootimg` | `true` | `TERKONFIRMASI` |
| `deviceinfo_header_version` | `2` | `TERKONFIRMASI` |
| `deviceinfo_bootimg_qcdt` | `false` | `TERKONFIRMASI` |
| `deviceinfo_flash_offset_kernel` | `0x00008000` | `TERKONFIRMASI` |
| `deviceinfo_flash_offset_ramdisk` | `0x01000000` | `TERKONFIRMASI` |
| `deviceinfo_flash_offset_dtb` | `0x01f00000` | `TERKONFIRMASI` |
| `deviceinfo_kernel_cmdline` | `PMOS_NO_OUTPUT_REDIRECT PMOS_NOSPLASH console=tty0` | `TERKONFIRMASI` |

APKBUILD device lama hanya bergantung pada kernel, Mesa, `mkbootimg`, dan `postmarketos-base`. Tidak ada `systemd-boot`, tidak ada paket U-Boot, tidak ada `fastboot-bootpart`.

Kesimpulan: device package lama menghasilkan Android `boot.img` berisi kernel Linux, bukan rantai U-Boot/systemd-boot. Karena workflow CI memakai `xiaomi-sweet.cfg` dan menyalin `boot.img`, nama `boot-xiaomi-sweet.img` paling konsisten digolongkan sebagai artefak generasi lama — `INDIKASI`. Byte aktualnya tidak diverifikasi.

### 4.2 Generik baru: `device-qcom-sm7150`

Bukti lokal: `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src/device/community/device-qcom-sm7150/`.

| Field | Nilai | Klasifikasi |
|---|---|---|
| `deviceinfo_flash_method` | `fastboot-bootpart` | `TERKONFIRMASI` |
| `deviceinfo_flash_fastboot_partition_kernel` | `cache` | `TERKONFIRMASI` |
| `deviceinfo_flash_fastboot_partition_system` | `userdata` | `TERKONFIRMASI` |
| `deviceinfo_generate_systemd_boot` | `true` | `TERKONFIRMASI` |
| `deviceinfo_boot_filesystem` | `fat32` | `TERKONFIRMASI` |
| `deviceinfo_getty` | `ttyMSM0;115200` | `TERKONFIRMASI` |
| Dependensi APKBUILD | `systemd-boot`, kernel `linux-postmarketos-qcom-sm7150`, `msm-firmware-loader`, dll. | `TERKONFIRMASI` |

Posting migrasi postmarketOS 2025-03-09 menjelaskan skema baru:

- `boot`: Android boot image dengan U-Boot sebagai payload kernel.
- `cache` atau partisi lain >256 MB tanpa firmware: berisi boot partition/ESP FAT32 dengan kernel, DTB, dan komponen boot EFI.
- `userdata`: rootfs.

Penting: `deviceinfo_gettty = ttyMSM0` pada device generik adalah konfigurasi generik. DTS U-Boot sweet justru menghapus `stdout-path` dan menetapkan `bootargs = "console=null"`. Keduanya tidak boleh dianggap sebagai bukti output serial aktif.

---

## 5. Isi `boot-xiaomi-sweet.img`: apa yang bisa dan tidak bisa dibuktikan

Karena file tidak ada, analisis dibagi menjadi bukti tidak langsung dan batasnya.

| Aspek | Temuan | Klasifikasi |
|---|---|---|
| Nama file | Dibuat oleh workflow CI dari `postmarketOS-export/boot.img`. | `TERKONFIRMASI` |
| Magic/header aktual | Tidak dibaca. | `BELUM DIKETAHUI` |
| Android boot image header v0/v2 aktual | Tidak dibaca. | `BELUM DIKETAHUI` |
| Apakah berisi kernel Linux | Konsisten dengan deviceinfo generasi lama; tidak ada byte aktual. | `INDIKASI` |
| Apakah berisi U-Boot | Tidak konsisten dengan device package lama; namun release U-Boot terpisah memakai nama lain. | `INDIKASI` |
| Arsitektur payload | Tidak dibaca dari file; konfigurasi pmOS sweet lama adalah `aarch64`. | `INDIKASI` |
| Ukuran file | Tidak diketahui. | `BELUM DIKETAHUI` |
| Kompresi kernel | Tidak diketahui. | `BELUM DIKETAHUI` |
| Keberhasilan boot pmOS | Tidak ada log runtime. | `BELUM DIKETAHUI` |

Perbandingan dengan image U-Boot rilis:

| Sumber | Nama | Hubungan dengan `boot-xiaomi-sweet.img` | Klasifikasi |
|---|---|---|---|
| CI nightly | `boot-xiaomi-sweet.img` | Rename dari `boot.img` hasil `pmbootstrap export`. | `TERKONFIRMASI` |
| U-Boot release | `u-boot-sm7150-xiaomi-sweet.img` | Image U-Boot terpisah, dipakai untuk `fastboot flash boot` menurut dokumentasi pmOS. | `TERKONFIRMASI` |
| Keduanya | Tidak dapat dianggap sama hanya karena sama-sama dipakai di partisi `boot`. | `BELUM DIKETAHUI` |

---

## 6. Binary U-Boot sweet: identitas dari source dan metadata

### 6.1 Identitas release

GitHub API release `2025-12-02` untuk `sm7150-mainline/u-boot`:

| Field | Nilai | Klasifikasi |
|---|---|---|
| Tag release | `2025-12-02` | `TERKONFIRMASI` |
| `target_commitish` | `tauchgang` | `TERKONFIRMASI` |
| Commit tag | `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | `TERKONFIRMASI` |
| Aset sweet | `u-boot-sm7150-xiaomi-sweet.img` | `TERKONFIRMASI` |
| Ukuran aset | 626688 byte | `TERKONFIRMASI` |
| SHA-256 aset | `56ee9de8d92a187e5dc283689ae122dee1792af310fe8ae3796a0e6caa7714f1` | `TERKONFIRMASI` |
| Versi source pada commit | Makefile: `VERSION=2026`, `PATCHLEVEL=01`, `EXTRAVERSION=-rc3` → `2026.01-rc3` | `TERKONFIRMASI` |
| Isi byte biner lokal | Tidak diunduh/tidak dibaca. | `BELUM DIKETAHUI` |

Release notes menyebutkan sweet termasuk dalam rilis kelima U-Boot SM7150, dengan perubahan “Rebased on Tauchgang”, “Dropped USB mode selection”, dan “Split up davinci panel variants”.

### 6.2 Format dan proses pembungkusan

Workflow `.github/workflows/build-images.yml` pada commit tag melakukan:

```sh
make CROSS_COMPILE=aarch64-linux-gnu- O=.output \
  qcom_defconfig qcom-phone.config tauchgang.config
make CROSS_COMPILE=aarch64-linux-gnu- O=.output -j$(nproc) \
  CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet

gzip .output/u-boot-nodtb.bin -c > .output/u-boot-nodtb.bin.gz
cat .output/u-boot-nodtb.bin.gz \
    .output/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dtb \
    > .output/uboot-dtb
./mkbootimg/mkbootimg --base '0x0' --kernel_offset '0x00008000' \
  --pagesize '4096' --kernel .output/uboot-dtb -o .output/u-boot.img
```

| Aspek | Temuan | Klasifikasi |
|---|---|---|
| Format payload mentah | `u-boot-nodtb.bin`, raw binary hasil build U-Boot, bukan ELF final dan bukan FIT. | `TERKONFIRMASI` |
| Kompresi payload | gzip, dengan DTB sweet digabung setelahnya. | `TERKONFIRMASI` |
| Pembungkus akhir | Android boot image通过 `mkbootimg` osm0sis. | `TERKONFIRMASI` |
| Header version | Workflow tidak memberi `--header_version`; source `mkbootimg` yang dibaca memakai default `0`. | `INDIKASI` |
| Base/alamat kernel | `base=0x0`, `kernel_offset=0x00008000`, `pagesize=4096`. | `TERKONFIRMASI` |
| Arsitektur | `CONFIG_ARM=y`, `CONFIG_ARCH_SNAPDRAGON=y`, toolchain `aarch64-linux-gnu-`, DTB `arm64/qcom`. | `TERKONFIRMASI` |
| Position independence | `CONFIG_POSITION_INDEPENDENT=y`; Kconfig menetapkan `TEXT_BASE` default `0x0`. | `TERKONFIRMASI` |
| Entry point biner aktual | Tidak dibaca dari ELF/biner final. Alamat muat Android yang dimaksud adalah `0x00008000`; link base default `0x0`. | `BELUM DIKETAHUI` |
| FIT image | Tidak dipakai oleh workflow ini. | `TERKONFIRMASI` |

Catatan penting: image U-Boot release **bukan** FIT image. FIT muncul di konfigurasi Umum (`CONFIG_FIT=y`), tetapi jalur build sweet memakai `u-boot-nodtb.bin.gz + dtb`, lalu dibungkus Android boot image.

### 6.3 Konfigurasi U-Boot yang relevan

Dari `configs/qcom_defconfig` dan `board/qualcomm/qcom-phone.config`:

| Konfigurasi | Nilai | Arti | Klasifikasi |
|---|---|---|---|
| `CONFIG_ARM=y` | ya | ARM/AArch64 | `TERKONFIRMASI` |
| `CONFIG_ARCH_SNAPDRAGON=y` | ya | Keluarga Snapdragon | `TERKONFIRMASI` |
| `CONFIG_POSITION_INDEPENDENT=y` | ya | U-Boot dapat direlokasi | `TERKONFIRMASI` |
| `CONFIG_SYS_LOAD_ADDR=0xA0000000` | ya | Alamat muat umum | `TERKONFIRMASI` |
| `CONFIG_FIT=y` | ya | Dukungan FIT di tree, bukan format image release | `TERKONFIRMASI` |
| `CONFIG_CMD_BOOTMENU=y` | ya | Menu boot | `TERKONFIRMASI` |
| `CONFIG_CMD_NVEDIT_EFI=y` | ya | Variabel EFI dapat diubah | `TERKONFIRMASI` |
| `CONFIG_USB_FUNCTION_FASTBOOT=y` | ya | Fastboot peripheral | `TERKONFIRMASI` |
| `CONFIG_FASTBOOT_CMD_OEM_CONSOLE=y` | ya | Console dump via Fastboot OEM | `TERKONFIRMASI` |
| `CONFIG_CONSOLE_RECORD=y` | ya | Rekam output console U-Boot | `TERKONFIRMASI` |
| `CONFIG_CONSOLE_RECORD_INIT_F=y` | ya | Rekam sejak awal | `TERKONFIRMASI` |
| `CONFIG_CONSOLE_RECORD_OUT_SIZE=0x6000` | 24 KiB | Kapasitas buffer console | `TERKONFIRMASI` |
| `# CONFIG_REQUIRE_SERIAL_CONSOLE is not set` | ya | Tidak mengharuskan serial console | `TERKONFIRMASI` |

Karena `EFI_LOADER` default aktif untuk `SYS_CPU=armv8` dan `CMD_BOOTEFI`/`CMD_BOOTEFI_BOOTMGR` default aktif, perintah `bootefi bootmgr` tersedia secara konfigurasi. Eksekusi aktual pada unit belum terbukti — `BELUM DIKETAHUI`.

### 6.4 Environment U-Boot sweet/generic phone

`board/qualcomm/qcom-phone.env` memuat:

```sh
stdin=serial,button-kbd
stdout=serial,vidconsole
stderr=serial,vidconsole
preboot=scsi scan; part start scsi 0 userdata userdata_start; ... blkmap create root ...
bootcmd=bootefi bootmgr; pause; run menucmd
bootmenu_0=Boot=bootefi bootmgr; pause
bootmenu_1=Enable serial console gadget=run serial_gadget
bootmenu_3=Enable fastboot mode=run fastboot
bootmenu_9=Dump bootargs=fdt print /chosen bootargs; pause
```

Implikasi:

| Fakta | Klasifikasi |
|---|---|
| Boot default U-Boot adalah `bootefi bootmgr`, bukan `bootm` Android. | `TERKONFIRMASI` |
| U-Boot menyediakan menu untuk serial gadget USB ACM, Fastboot, dan dump bootargs. | `TERKONFIRMASI` |
| Console record dapat dipakai sebagai jalur diagnostik tanpa bergantung pada UART fisik. | `TERKONFIRMASI` |
| Menu ini benar-benar muncul pada unit `sweet`. | `BELUM DIKETAHUI` |

### 6.5 DTS U-Boot sweet

`dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts`:

```dts
model = "Xiaomi Redmi Note 10 Pro";
compatible = "xiaomi,sweet", "qcom,sm7150";
qcom,board-id = <46 0>;

chosen {
    /*
     * Serial engine with the debug UART operates in SPI mode on sweet
     * So disable console and remove stdout-path
     */
    /delete-property/ stdout-path;
    bootargs = "console=null";
};
```

Ini adalah bukti kuat bahwa rantai U-Boot pmOS sweet **tidak** mengandalkan `0xa88000` sebagai console U-Boot. Hal ini selaras dengan audit GENI sebelumnya: jalur `0xa88000` layak sebagai kandidat observasi kernel UT, tetapi tidak boleh disamakan dengan `ttyHS0` MIUI dan tidak otomatis aktif pada U-Boot pmOS.

---

## 7. Handoff ABL → U-Boot: bukti dan batasnya

### 7.1 Apa yang mendukung mekanisme

| Bukti | Penjelasan | Klasifikasi |
|---|---|---|
| Posting migrasi postmarketOS | Menyatakan “boot contains an Android boot image with U-Boot disguised as a Linux kernel”. | `TERKONFIRMASI` |
| Workflow U-Boot | U-Boot dikemas persis sebagai kernel payload Android boot image. | `TERKONFIRMASI` |
| Halaman wiki SM7150 | Menyatakan U-Boot adalah hard dependency dan dip-flash ke partisi `boot` sebelum rootfs. | `INDIKASI` |
| `arch/arm/mach-snapdragon/board.c` | U-Boot membaca FDT external dari previous bootloader dan mengenali boot source Android bila FDT external valid. | `TERKONFIRMASI` |
| `board_fdt_blob_setup()` | U-Boot memprioritaskan FDT internal bila valid, tetapi memakai informasi memory dari FDT external bila perlu. | `TERKONFIRMASI` |
| `configure_env()` | Dari `compatible = "xiaomi,sweet", "qcom,sm7150"`, U-Boot membentuk `fdtfile=qcom/sm7150-xiaomi-sweet.dtb`. | `TERKONFIRMASI` |
| `get_cmdline()` | U-Boot membaca `/chosen/bootargs` dari FDT yang disiapkan previous stage. | `TERKONFIRMASI` |

Mekanisme yang didukung source/docs:

```text
ABL vendor
  -> memuat Android boot image dari partisi boot
  -> payload "kernel" = gzip(raw U-Boot raw binary) + DTB sweet
  -> U-Boot start, memilih/menyiapkan FDT
  -> U-Boot env: bootefi bootmgr
  -> systemd-boot dari ESP
  -> kernel EFI + initramfs + DTB
  -> rootfs
```

### 7.2 Apa yang tidak terbukti

| Pertanyaan | Status |
|---|---|
| Apakah ABL unit `sweet` ini menerima image U-Boot unsigned? | `BELUM DIKETAHUI` |
| Apakah AVB/vbmeta pada unit ini memblokir payload U-Boot? | `BELUM DIKETAHUI` |
| Apakah ABL menerapkan DTBO MIUI ke DTB internal U-Boot? | `BELUM DIKETAHUI` |
| Apakah `0xa88000` mengeluarkan log U-Boot pada unit ini? | `BELUM DIKETAHUI` |
| Apakah U-Boot pernah mencapai `bootefi bootmgr` pada unit ini? | `BELUM DIKETAHUI` |
| Apakah `kernel=uefi` pada getvar membuktikan kernel Linux UT berjalan? | `BELUM DIKETAHUI`; nilai tersebut konsisten dengan lapisan ABL/UEFI, bukan kernel Linux. |

Jadi, mekanisme **desain** ABL→U-Boot `TERKONFIRMASI` pada level source/docs. Keberhasilan runtime pada unit ini tidak terbukti.

---

## 8. Audit systemd-boot

### 8.1 Komponen EFI

Bukti dari `device-qcom-sm7150/APKBUILD` dan `boot-deploy-functions.sh`:

| Komponen | Lokasi yang diharapkan pada ESP | Fungsi | Klasifikasi |
|---|---|---|---|
| systemd-boot EFI app | `efi/boot/BOOTAA64.EFI` atau fallback path serupa | UEFI boot manager | `TERKONFIRMASI` |
| Loader config | `loader/loader.conf` | Default entry, timeout, perilaku menu | `TERKONFIRMASI` |
| Boot entry | `loader/entries/<distro>.conf` | Berisi `linux`, `initrd`, `options`, opsional `devicetree` | `TERKONFIRMASI` |
| Kernel EFI | path yang dirujuk entry `linux` | Kernel dengan EFI stub | `TERKONFIRMASI` |
| Initramfs | path yang dirujuk entry `initrd` | Ramdisk UT | `INDIKASI` |
| DTB | path yang dirujuk `devicetree` atau via `fdtfile` U-Boot | Device tree untuk kernel | `INDIKASI` |

Generator `boot-deploy` menghasilkan entry lebih kurang:

```text
title   <distro>
sort-key <distro>
linux   <kernel filename>
initrd  <initramfs filename>
options <cmdline>
devicetree <dtb filename>   # hanya bila deviceinfo_dtb ada
```

Pada `device-qcom-sm7150`, `deviceinfo_dtb` tidak ditetapkan. Oleh karena itu, entry generik kemungkinan besar tidak memuat baris `devicetree`; pemilihan DTB diserahkan ke mekanisme U-Boot/EFI, misalnya `fdtfile` yang dibentuk `configure_env()`. Ini adalah `INDIKASI`, bukan bukti ESP aktual.

### 8.2 Sumber cmdline pada rantai systemd-boot

| Sumber | Nilai/perilaku | Klasifikasi |
|---|---|---|
| `boot-deploy get_cmdline()` | `deviceinfo_kernel_cmdline` + `deviceinfo_kernel_cmdline_append` + UUID/root opts dari fstab. | `TERKONFIRMASI` |
| `device-qcom-sm7150` | `deviceinfo_kernel_cmdline=""` | `TERKONFIRMASI` |
| Entry systemd-boot | `options ...` merupakan cmdline yang diberikan ke kernel. | `TERKONFIRMASI` |
| U-Boot `get_cmdline()` | Membaca `/chosen/bootargs` dari FDT. | `TERKONFIRMASI` |
| DTS U-Boot sweet | `bootargs = "console=null"` | `TERKONFIRMASI` |
| Hasil akhir cmdline pada kernel UT jika memakai U-Boot | Harus ditentukan oleh entry systemd-boot/DTB; belum ada bukti runtime. | `BELUM DIKETAHUI` |

Untuk UT, cmdline yang harus sampai ke kernel adalah:

```text
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0
utroot=LABEL=UTROOT:/ubuntu.img
utroot_fallback=/dev/mmcblk0p1:/ubuntu.img
utroot_fstype=auto utroot_opts=rw
androidboot.hardware=qcom androidboot.device=sweet
```

Cmdline ini saat ini berada di header `boot.img` UT. Pada rantai U-Boot/systemd-boot, ia harus dipindahkan ke `options` di `loader/entries/*.conf` atau mekanisme EFI setara. Menyalin kernel+initramfs saja tidak cukup.

### 8.3 Masalah EFI kernel UT yang harus diperhatikan

Config kernel UT/pmOS:

| Opsi | Nilai | Klasifikasi |
|---|---|---|
| `CONFIG_EFI_STUB=y` | ya | `TERKONFIRMASI` |
| `CONFIG_EFI_GENERIC_STUB=y` | ya | `TERKONFIRMASI` |
| `CONFIG_EFI_ARMSTUB_DTB_LOADER=y` | ya | `TERKONFIRMASI` |
| `CONFIG_EFI_EARLYCON=y` | ya | `TERKONFIRMASI` |
| `CONFIG_EFI_PARAMS_FROM_FDT=y` | ya | `TERKONFIRMASI` |
| `# CONFIG_EFI_ZBOOT is not set` | ya | `TERKONFIRMASI` |

Artefak UT `Image.gz` setelah dekompresi berawal `4d 5a 40 fa` (`MZ`), jadi Image hasil dekompresi adalah PE/EFI stub — `TERKONFIRMASI`. Namun file yang dikirim systemd-boot harus dapat dimuat langsung sebagai EFI executable. UT saat ini menyimpan kernel sebagai gzip di dalam `boot.img`, bukan file EFI terpisah. Package kernel pmOS juga hanya menginstall `/boot/linux.efi` bila `vmlinuz.efi` tersedia; dengan config pin yang menonaktifkan `EFI_ZBOOT`, jalur fallback menginstall `Image.gz` sebagai `vmlinuz`.

| Pernyataan | Klasifikasi |
|---|---|
| Kernel UT dikompilasi dengan EFI stub. | `TERKONFIRMASI` |
| Image hasil dekompresi memiliki header PE/EFI. | `TERKONFIRMASI` |
| `Image.gz` UT saat ini dapat dimuat langsung oleh systemd-boot sebagai EFI executable. | `BELUM DIKETAHUI` |
| Dibutuhkan `Image` PE tanpa gzip atau `linux.efi`/ZBOOT untuk rantai systemd-boot. | `INDIKASI` |

---

## 9. Perbandingan boot chain pmOS vs UT

### 9.1 Header `boot.img` UT yang dibaca langsung

Dari `/storage/emulated/0/Download/UT-SWEET-WINDOWS/images/boot.img`:

| Field | Nilai | Klasifikasi |
|---|---|---|
| Magic | `ANDROID!` | `TERKONFIRMASI` |
| Page size | 4096 | `TERKONFIRMASI` |
| Header version | 2 | `TERKONFIRMASI` |
| Header size | 1660 byte | `TERKONFIRMASI` |
| Board name | `sweet` | `TERKONFIRMASI` |
| Kernel size | 14309052 byte | `TERKONFIRMASI` |
| Kernel address | `0x00008000` | `TERKONFIRMASI` |
| Ramdisk size | 2018681 byte | `TERKONFIRMASI` |
| Ramdisk address | `0x01000000` | `TERKONFIRMASI` |
| DTB size | 90088 byte | `TERKONFIRMASI` |
| DTB address | `0x01f00000` | `TERKONFIRMASI` |
| Cmdline | sesuai `configs/boot/cmdline.txt` | `TERKONFIRMASI` |

Header ini adalah struktur Android boot image v2. Tidak ada U-Boot di dalamnya; payload kernel adalah kernel UT.

### 9.2 Perbandingan

| Aspek | UT saat ini | pmOS generik | Klasifikasi |
|---|---|---|---|
| Tahap setelah ABL | Kernel Linux 6.13.4 | U-Boot SM7150 | `TERKONFIRMASI` |
| Format yang diterima ABL | Android boot image header v2 | Android boot image berisi U-Boot disguised as kernel | `TERKONFIRMASI` |
| Sumber cmdline | Header boot image | Entry systemd-boot `options` / FDT | `TERKONFIRMASI` |
| Kernel | `Image.gz` + initramfs + DTB di boot.img | Kernel EFI dari ESP | `TERKONFIRMASI` |
| Initramfs | UT initramfs dengan `/init` dan `utroot` | pmOS initramfs | `TERKONFIRMASI` |
| Rootfs | `ubuntu.img` label `UTROOT` | `userdata` pmOS | `TERKONFIRMASI` |
| DTB | `sm7150-xiaomi-sweet.dtb` disematkan | DTB di ESP, dipilih U-Boot | `TERKONFIRMASI` |
| Console UT | `console=tty0`; DTB memiliki `stdout-path` ke `0xa88000` | DTS U-Boot sweet: `console=null`, `stdout-path` dihapus | `TERKONFIRMASI` |
| Keberhasilan runtime | Tidak ada log kernel UT | Tidak ada bukti runtime pmOS pada unit ini | `BELUM DIKETAHUI` |

Catatan: rantai direct UT dan rantai U-Boot pmOS keduanya memakai ABL vendor. Fakta bahwa pmOS memilih U-Boot tidak membuktikan direct boot mustahil. Panduan mainlining SM7150 menggunakan `fastboot boot` langsung saat bring-up; itu mendukung jalur direct sebagai baseline — `INDIKASI`.

---

## 10. Komponen minimum untuk memakai U-Boot pmOS dengan kernel+initramfs UT

Ini adalah daftar **minimum statis**, bukan rencana eksekusi. Tidak ada yang diubah dalam audit ini.

| No | Komponen minimum | Kebutuhan untuk UT | Klasifikasi |
|---|---|---|---|
| 1 | `u-boot-sm7150-xiaomi-sweet.img` yang sesuai |Payload bootloader setelah ABL; harus image sweet, bukan surya/davinci/toco. | `TERKONFIRMASI` |
| 2 | Partisi `boot` berisi Android boot image U-Boot |Tempat ABL memuat U-Boot. | `TERKONFIRMASI` |
| 3 | ESP FAT32 pada `cache` atau partisi >256 MB tanpa firmware |Tempat systemd-boot, kernel, initramfs, DTB, loader config. | `TERKONFIRMASI` |
| 4 | `BOOTAA64.EFI` / systemd-boot aarch64 | UEFI boot manager yang dijalankan `bootefi bootmgr`. | `TERKONFIRMASI` |
| 5 | `loader/loader.conf` dan `loader/entries/*.conf` |Entry boot; memuat kernel, initramfs, DTB, dan cmdline. | `TERKONFIRMASI` |
| 6 | Kernel UT sebagai EFI executable |Pakai `Image` PE atau `linux.efi`/ZBOOT; jangan mengasumsikan `Image.gz` bisa dimuat systemd-boot. | `INDIKASI` |
| 7 | Initramfs UT (`initramfs.cpio.gz`) |Harus berisi `/init`, logic `utroot`, firmware, dan mount `ubuntu.img`. | `INDIKASI` |
| 8 | DTB `qcom/sm7150-xiaomi-sweet.dtb` | Harus cocok dengan kernel UT; bisa lewat `devicetree` entry atau `fdtfile` U-Boot. | `TERKONFIRMASI` |
| 9 | Cmdline UT di `options` entry | Memastikan `init=/init`, `root=/dev/ram0`, `utroot=...` tidak hilang. | `TERKONFIRMASI` |
| 10 | `ubuntu.img` label `UTROOT` pada media/root carrier |Rootfs UT, bukan rootfs pmOS. | `TERKONFIRMASI` |
| 11 | Penanganan DTBO/AVB |Risiko handoff tetap ada; pmOS menyarankan netralisasi dtbo, tetapi audit ini dilarang menulisnya. | `BELUM DIKETAHUI` |
| 12 | Jalur diagnostik U-Boot | Gunakan console record / `fastboot oem console` / USB ACM menu, bukan asumsi UART `0xa88000`. | `TERKONFIRMASI` |

Hubungan minimum:

```text
ABL
  -> U-Boot sweet (Android boot image)
  -> ESP FAT32
       -> BOOTAA64.EFI (systemd-boot)
       -> loader/loader.conf
       -> loader/entries/ut.conf
            linux   /Image atau /linux.efi
            initrd  /initramfs.cpio.gz
            options <cmdline UT>
            devicetree /dtb/qcom/sm7150-xiaomi-sweet.dtb   (opsional)
  -> kernel UT 6.13.4
  -> initramfs UT
  -> ubuntu.img (UTROOT)
```

---

## 11. Tabel inventaris komponen (wajib)

| Komponen | Lokasi file | Format | Fungsi | Status verifikasi | Dapat digunakan untuk UT atau tidak |
|---|---|---|---|---|---|
| `boot-xiaomi-sweet.img` | Tidak ditemukan lokal; nama muncul di `ci-src/.github/workflows/build.yml` | Isi aktual `BELUM DIKETAHUI`; kemungkinan Android boot image hasil `pmbootstrap export` | Artefak nightly pmOS generasi lama | `BELUM DIKETAHUI` | Tidak langsung; bukan artefak UT dan isinya tidak terbukti |
| `rootfs-xiaomi-sweet.img` | Tidak ditemukan lokal; nama muncul di workflow CI | `xz`-compressed rootfs image pada workflow | Rootfs pmOS untuk flash `userdata` | `TERKONFIRMASI` | Tidak; UT memakai `ubuntu.img` |
| `u-boot-sm7150-xiaomi-sweet.img` | GitHub release `sm7150-mainline/u-boot` tag `2025-12-02` | Android boot image dari workflow: gzip raw U-Boot + DTB sweet | Bootloader second stage setelah ABL | `TERKONFIRMASI` | Ya sebagai bootloader stage, bila diverifikasi dan dipakai secara sah |
| U-Boot raw payload | Source `.output/u-boot-nodtb.bin` pada workflow | Raw ARM64 binary, bukan ELF final/FIT | Mesin U-Boot sebelum dibungkus | `TERKONFIRMASI` | Ya, sebagai bagian dari image U-Boot sweet |
| U-Boot version/config | Commit `f8c04469...`; `Makefile`, `configs/qcom_defconfig`, `board/qualcomm/qcom-phone.config` | Source/config | Identitas dan kapabilitas U-Boot `2026.01-rc3` | `TERKONFIRMASI` | Ya, sebagai referensi build |
| U-Boot DTB sweet | `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | DTS/DTB | Identitas board `xiaomi,sweet`, board-id 46, `console=null` | `TERKONFIRMASI` | Ya dengan catatan console serial tidak aktif di U-Boot |
| U-Boot env | `board/qualcomm/qcom-phone.env` | Teks environment | `bootcmd=bootefi bootmgr`, menu, fastboot, console record | `TERKONFIRMASI` | Ya, sebagai mekanisme boot/diagnostik |
| Device package lama | `pm-src/device-xiaomi-sweet/deviceinfo` | Shell-style deviceinfo | `fastboot`, `generate_bootimg`, header v2 | `TERKONFIRMASI` | Tidak; ini jalur kernel langsung, bukan U-Boot |
| Device package generik | `pmaports-src/device/community/device-qcom-sm7150/deviceinfo` | Shell-style deviceinfo | `fastboot-bootpart`, ESP FAT32, `systemd-boot` | `TERKONFIRMASI` | Ya sebagai referensi arsitektur |
| systemd-boot EFI app | `loader/entries` dan `efi/boot` pada ESP; generator `boot-deploy-functions.sh` | PE EFI executable | Memilih dan memuat kernel EFI | `TERKONFIRMASI` | Ya, bila kernel UT dibuat sebagai EFI executable |
| `loader.conf` / boot entry | ESP `loader/loader.conf`, `loader/entries/*.conf` | Boot Loader Specification text | Menentukan `linux`, `initrd`, `options`, `devicetree` | `TERKONFIRMASI` | Ya, setelah cmdline UT dipindahkan ke `options` |
| Kernel UT `Image.gz` | `ut-artifacts-rebuild-.../Image.gz` | gzip dari PE/EFI stub ARM64 | Kernel UT 6.13.4 untuk jalur direct | `TERKONFIRMASI` | Ya untuk direct boot; untuk systemd-boot perlu bentuk EFI yang dapat dimuat langsung — `INDIKASI` |
| Kernel UT EFI executable | Belum dibuat/dibuktikan sebagai file ESP terpisah | PE/EFI `Image` atau `linux.efi` | Dibutuhkan systemd-boot | `BELUM DIKETAHUI` | Ya bila tersedia dan terverifikasi |
| Initramfs UT | `initramfs.cpio.gz` / ramdisk di `boot.img` | gzip CPIO | `/init`, `utroot`, firmware, mount rootfs UT | `TERKONFIRMASI` | Ya |
| DTB UT | `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | Device Tree Blob | Hardware description sweet | `TERKONFIRMASI` | Ya |
| Cmdline UT | `configs/boot/cmdline.txt` | Teks cmdline | `init=/init`, `root=/dev/ram0`, `utroot=...` | `TERKONFIRMASI` | Ya, harus dipindahkan ke entry systemd-boot bila memakai U-Boot |
| `ubuntu.img` | artefak UT | ext4 berlabel `UTROOT` | Rootfs UT | `TERKONFIRMASI` | Ya |
| Boot image UT langsung | `UT-SWEET-WINDOWS/images/boot.img` | Android header v2 | Baseline `ABL → kernel UT` | `TERKONFIRMASI` | Ya, baseline yang tetap dievaluasi |
| ABL → U-Boot handoff | Dokumentasi migrasi + source U-Boot | Mekanisme Android boot image + FDT handoff | Menjelaskan bagaimana U-Boot dimuat | `TERKONFIRMASI` | Ya sebagai opsi |
| UART debug `0xa88000` | DTB UT dan audit GENI | Node DT GENI | Kandidat observasi kernel UT | `TERKONFIRMASI` | Tidak sama dengan `ttyHS0`; tidak otomatis aktif di U-Boot pmOS |

---

## 12. Risiko dan bukti yang masih dibutuhkan

| Bukti yang dibutuhkan | Pertanyaan yang dijawab | Klasifikasi saat ini |
|---|---|---|
| File aktual `boot-xiaomi-sweet.img` | Format, header, kernel vs U-Boot, ukuran, kompresi | `BELUM DIKETAHUI` |
| File aktual `u-boot-sm7150-xiaomi-sweet.img` | Payload, DTB, header version, entry point | `BELUM DIKETAHUI` pada level byte lokal |
| Log ABL/Fastboot host | Apakah payload diterima atau ditolak | `BELUM DIKETAHUI` |
| `fastboot oem console` / console record U-Boot | Apakah U-Boot sampai ke `bootefi bootmgr` | `BELUM DIKETAHUI` |
| Dump ESP `cache` | Isi `BOOTAA64.EFI`, `loader.conf`, entry, kernel, initramfs, DTB | `BELUM DIKETAHUI` |
| `/proc/cmdline` dari kernel UT | Apakah cmdline UT sampai tanpa modifikasi | `BELUM DIKETAHUI` |
| `dmesg` UT 6.13.4 | Apakah kernel benar-benar start | `BELUM DIKETAHUI` |
| Bukti AVB/DTBO pada unit | Apakah stock DTBO diterapkan ke DTB U-Boot/kernel UT | `BELUM DIKETAHUI` |
| Skema/test point `GPIO44/45` | Akses fisik ke `0xa88000` | `BELUM DIKETAHUI` |
| Tangkapan serial nyata | Output earlycon/console | `BELUM DIKETAHUI` |

Ketiadaan bukti di atas tidak boleh diubah menjadi kesimpulan “boot gagal karena X”. Audit layar hitam sebelumnya tetap berlaku: penyebabnya masih `BELUM DIKETAHUI`.

---

## 13. Penutup

Tidak ada perintah `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan konfigurasi, source, DTS, image, commit, atau push yang dijalankan. Satu-satunya berkas baru adalah laporan ini.

Ringkasan akhir: **postmarketOS sweet hari ini memakai rantai ABL → U-Boot → systemd-boot → kernel → rootfs, dan mekanisme itu didukung oleh dokumentasi serta source build; namun `boot-xiaomi-sweet.img` yang tidak ada lokal tidak boleh dianggap sebagai image U-Boot, keberhasilan runtime pmOS tidak terbukti, dan U-Boot tidak menjadi keharusan bagi Ubuntu Touch sampai jalur direct ABL dibuktikan gagal oleh log yang nyata.**
