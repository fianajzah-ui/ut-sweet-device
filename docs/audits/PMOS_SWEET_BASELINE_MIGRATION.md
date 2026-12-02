# Audit Baseline Migrasi Ubuntu Linux `sweet` Tahap 1 — postmarketOS SM7150

Tanggal audit: 2026-11-29  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
Objek: Xiaomi Redmi Note 10 Pro `sweet` / SM7150  
Artefak UT rujukan: `boot.img` SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf`

> Audit ini **READ-ONLY**. Tidak ada `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, perubahan source, DTS, konfigurasi, image, commit, atau push. Tidak ada build dan tidak ada artefak pmOS yang diunduh. Di repo aktif, satu-satunya berkas yang dibuat adalah laporan ini. Laporan pendukung read-only dari riset web tersimpan di luar repo: `/storage/emulated/0/Download/docs/audits/UBOOT_EFI_UBUNTU_COMPATIBILITY.md`.

---

## 0. Definisi klasifikasi

| Klasifikasi | Arti |
|---|---|
| `TERKONFIRMASI` | Didukung langsung oleh file lokal, header, hash, commit, source/config, atau metadata yang benar-benar dibaca. |
| `INDIKASI` | Didukung oleh rangkaian bukti tidak langsung yang konsisten, tetapi bukan bukti eksekusi runtime atau bukan bukti akhir identitas biner. |
| `BELUM DIKETAHUI` | Tidak dapat ditentukan dari bukti yang tersedia. |

Aturan disiplin:

1. Konfigurasi nightly Kanishka dan arsitektur U-Boot generik pmOS adalah **dua generasi berbeda**, tidak digabungkan.
2. Source/commit yang cocok tidak membuktikan image yang sama persis; hash artefak tetap harus diverifikasi.
3. DTB kernel `v6.13.4` dan DTB U-Boot `tauchgang` adalah dua DTB dengan tujuan berbeda, tidak saling menggantikan.
4. Firmware repo `main` terbaru, pin lama `576efde…`, dan pin UT `cdd8f9c…` tidak dicampur dalam satu rootfs.
5. Tidak ada klaim keberhasilan boot runtime pmOS maupun UT dari audit ini.

---

## 1. Kesimpulan singkat

| Pertanyaan | Jawaban audit | Klasifikasi |
|---|---|---|
| Apakah nightly `Kanishka-Developer/xiaomi-sweet-pmos-builds` memakai U-Boot terbaru? | Tidak. Ia memakai `device=xiaomi-sweet`, kernel `v6.10`, `pmbootstrap export`, dan `boot.img` Android lama. | `TERKONFIRMASI` |
| Apakah itu berarti U-Boot tidak relevan untuk pmOS sweet? | Tidak. Jalur generik `pmaports@generic` (2025-03) beralih ke `device-qcom-sm7150`, systemd-boot, dan U-Boot second stage. | `TERKONFIRMASI` |
| Apakah UT sudah memakai kernel/source yang sama dengan baseline pmOS generik? | Ya. UT memakai `sm7150-mainline/linux@v6.13.4` commit `641573a6…`, sama dengan aport kernel pmOS generik. | `TERKONFIRMASI` |
| Apakah kernel config UT sudah berbasis config pmOS? | Ya. `configs/kernel/sm7150-pmos-6.13.4.config` adalah salinan persis config pmOS generik; SHA-256 `b2a39895…`. | `TERKONFIRMASI` |
| Apakah DTB UT berasal dari commit kernel yang sama? | Ya menurut manifest artefak dan properti DTB; hash DTB `d7a8c4be…`. | `TERKONFIRMASI` |
| Apakah firmware UT sama persis dengan pin firmware aport pmOS lama? | Tidak. UT memakai `cdd8f9c…` + GPU `bad0fd4…`; aport pmOS `v6.10`/`v6.13` memakai `576efde…`. | `TERKONFIRMASI` |
| Apakah image pmOS sweet tersedia lokal? | Tidak ditemukan. Hanya ada backup boot MIUI dan artefak UT. | `TERKONFIRMASI` |
| Apakah U-Boot sweet bisa dijadikan baseline? | Ya sebagai opsi: branch `tauchgang` commit `f8c04469…`, release `2025-12-02`, artefak `u-boot-sm7150-xiaomi-sweet.img`. | `TERKONFIRMASI` |
| Apakah U-Boot sudah terbukti bekerja pada unit ini? | Tidak ada log bootloader atau bukti runtime. | `BELUM DIKETAHUI` |

**Keputusan Tahap 1:** samakan UT dengan **baseline pmOS generik yang konsisten**, bukan dengan nightly Kanishka v6.10. Baseline itu adalah:

```text
kernel   sm7150-mainline/linux @ v6.13.4 / 641573a636580b92a2bb293440d5affb2301e8cb
config   pmaports@generic / config-postmarketos-qcom-sm7150.aarch64
DTB      arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb dari commit kernel yang sama
U-Boot   sm7150-mainline/u-boot@tauchgang / f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd
firmware pin UT yang sudah terverifikasi, jangan dicampur dengan pin lain
rootfs   ubuntu.img UTROOT, bukan rootfs pmOS
```

---

## 2. Sumber yang diperiksa

### 2.1 Sumber web/resmi

| Sumber | Keterangan | Klasifikasi |
|---|---|---|
| `https://github.com/Kanishka-Developer/xiaomi-sweet-pmos-builds` | Nightly build sweet generasi lama. | `TERKONFIRMASI` |
| `https://github.com/sm7150-mainline/linux` | Source kernel mainline SM7150; tag `v6.13.4`. | `TERKONFIRMASI` |
| `https://github.com/sm7150-mainline/u-boot/tree/tauchgang` | U-Boot SM7150 branch `tauchgang`, release `2025-12-02`. | `TERKONFIRMASI` |
| `https://github.com/sm7150-mainline/pmaports` | Device package, kernel aport, config, firmware aport, systemd-boot. | `TERKONFIRMASI` |
| `https://github.com/sm7150-mainline/firmware-xiaomi-sweet` | Blob firmware sweet. | `TERKONFIRMASI` |
| `https://gitlab.com/postmarketOS/boot-deploy/-/raw/master/boot-deploy-functions.sh` | Generator entry systemd-boot / Boot Loader Specification. | `TERKONFIRMASI` |

### 2.2 Sumber lokal

| Lokasi | Keterangan | Klasifikasi |
|---|---|---|
| `configs/pins.env` | Pin kernel, firmware, GPU, rootfs, dan header boot UT. | `TERKONFIRMASI` |
| `configs/kernel/sm7150-pmos-6.13.4.config` | Salinan config pmOS generik. | `TERKONFIRMASI` |
| `configs/kernel/sm7150-ut.fragment` | Override UT terhadap config pmOS. | `TERKONFIRMASI` |
| `configs/boot/cmdline.txt` | Cmdline UT. | `TERKONFIRMASI` |
| `scripts/build-kernel.sh` | Base config + fragment + build `Image.gz` dan DTB. | `TERKONFIRMASI` |
| `scripts/make_bootimg.py` | Pembuat Android boot image header v2. | `TERKONFIRMASI` |
| `scripts/fetch-firmware.sh` | Pengambilan firmware dengan pin + SHA512. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/ci-src` | Fork `sm7150-mainline/nightly-builds`, commit `6168d61b…`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pm-src` | `sm7150-mainline/postmarketos` lama, commit `9d76bf23…`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/home/ut-mainline-sweet/pmaports-src` | `sm7150-mainline/pmaports@generic`, commit `7aaf86b4…`. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/usr/tmp/opencode/linux-mainline-audit` | Clone git `sm7150-mainline/linux` pada `641573a6…`; objek git dibaca via `git show`, working tree sudah kosong. | `TERKONFIRMASI` |
| `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d337…` | Artefak UT final: `boot.img`, `Image.gz`, `initramfs.cpio.gz`, DTB, `ubuntu.img`, `manifest.json`. | `TERKONFIRMASI` |

---

## 3. A. Baseline pmOS

### 3.1 Nightly Kanishka: commit dan konfigurasi

Repo `Kanishka-Developer/xiaomi-sweet-pmos-builds`:

| Field | Nilai | Klasifikasi |
|---|---|---|
| Default branch | `main` | `TERKONFIRMASI` |
| HEAD | `af4ff8115b9c8ae8597608cf42ab431ca0a91ae9` | `TERKONFIRMASI` |
| Tanggal commit HEAD | 2025-01-14 | `TERKONFIRMASI` |
| Pesan HEAD | `Another attempt to resolve conflicts` | `TERKONFIRMASI` |
| Schedule | Jumat 00:00 UTC | `TERKONFIRMASI` |
| `KERNEL_BRANCH` | `v6.10` | `TERKONFIRMASI` |
| pmbootstrap | tag `3.0.0` | `TERKONFIRMASI` |
| Device | `xiaomi-sweet` | `TERKONFIRMASI` |
| Kernel build | envkernel `make defconfig sm7150.config`, lalu `make -j` | `TERKONFIRMASI` |
| Artifact | `boot-xiaomi-sweet.img`, `rootfs-xiaomi-sweet.img.xz` | `TERKONFIRMASI` |
| Retensi artifact | 7 hari | `TERKONFIRMASI` |
| Status workflow saat dibaca | `disabled_inactivity` pada halaman Actions | `TERKONFIRMASI` |

Cuplikan workflow yang menentukan:

```yaml
env:
  KERNEL_BRANCH: v6.10
```

```sh
git clone https://gitlab.postmarketos.org/postmarketOS/pmbootstrap.git --branch 3.0.0 --depth 1
git remote add sm7150 https://github.com/sm7150-mainline/pmaports.git
DEFAULT_BRANCH=${{ env.KERNEL_BRANCH }}
git fetch sm7150 $DEFAULT_BRANCH
git merge -X theirs sm7150/$DEFAULT_BRANCH
git clone https://github.com/sm7150-mainline/linux.git --single-branch --branch ${{ env.KERNEL_BRANCH }} --depth 1
```

Riwayat commit terkait menunjukkan penguncian sengaja ke v6.10:

| Commit | Pesan | Klasifikasi |
|---|---|---|
| `9258ffed…` | `Migrate to config v3, build only xiaomi-sweet and lock to kernel v6.10.` | `TERKONFIRMASI` |
| `47e04df3…` | `Go back to 6.10 to avoid UFS issues and build more UI artifacts` | `TERKONFIRMASI` |

Artifact dihasilkan untuk empat UI: `xiaomi-sweet-console-v6.10`, `xiaomi-sweet-phosh-v6.10`, `xiaomi-sweet-gnome-mobile-v6.10`, `xiaomi-sweet-plasma-mobile-v6.10`.

**Kesimpulan:** nightly Kanishka adalah **kernel generasi lama / direct `boot.img`**, bukan arsitektur U-Boot terbaru. Tidak ada referensi `device-qcom-sm7150`, `systemd-boot`, atau U-Boot dalam file yang dibaca — `TERKONFIRMASI`.

### 3.2 Fork nightly lokal di proyek

`/data/data/com.termux/files/home/ut-mainline-sweet/ci-src` adalah clone `sm7150-mainline/nightly-builds`, commit `6168d61b6d9ccd9a5f33641b71034a0dcebdab3b` (2024-04-16). Workflow-nya:

- mengambil default branch remote `sm7150-mainline/pmaports`;
- mengambil default branch kernel `sm7150-mainline/linux`;
- memakai `xiaomi-sweet.cfg` dengan `device = xiaomi-sweet`, `kernel = stable`, `boot_size = 256`;
- menyalin `postmarketOS-export/boot.img` menjadi `boot-xiaomi-sweet.img`;
- menyalin `postmarketOS-export/xiaomi-sweet.img` menjadi `rootfs-xiaomi-sweet.img`, lalu `xz -T0 -9e`.

Karena default branch pmaports sekarang `generic` sementara config masih memakai `device = xiaomi-sweet`, ketersediaan/keberhasilan artifact exact dari workflow lama ini **tidak dapat dipastikan** — `BELUM DIKETAHUI`.

### 3.3 Deviceinfo dan aport: dua generasi

| Aspek | Generasi lama | Generik baru | Klasifikasi |
|---|---|---|---|
| Device package | `device-xiaomi-sweet` | `device-qcom-sm7150` | `TERKONFIRMASI` |
| Lokasi pmaports | `v6.10/device/testing/...`, `pm-src/...` | `generic/device/community/...` | `TERKONFIRMASI` |
| `deviceinfo_flash_method` | `fastboot` | `fastboot-bootpart` | `TERKONFIRMASI` |
| `deviceinfo_generate_bootimg` | `true` | tidak dipakai | `TERKONFIRMASI` |
| `deviceinfo_append_dtb` | `false` | tidak dipakai | `TERKONFIRMASI` |
| `deviceinfo_generate_systemd_boot` | tidak ada | `true` | `TERKONFIRMASI` |
| Partisi kernel | partisi `boot` langsung | `cache` sebagai boot partition/ESP | `TERKONFIRMASI` |
| Partisi system/rootfs | image postmarketOS | `userdata` | `TERKONFIRMASI` |
| `deviceinfo_boot_filesystem` | tidak ada | `fat32` | `TERKONFIRMASI` |
| Header boot | v2, offset kernel `0x00008000`, ramdisk `0x01000000`, DTB `0x01f00000` | boot image berisi U-Boot; kernel/DTB ada di ESP | `TERKONFIRMASI` |
| Cmdline deviceinfo | Kanishka v6.10: `console=null`; pm-src lama: `PMOS_NO_OUTPUT_REDIRECT PMOS_NOSPLASH console=tty0` | `""`, cmdline berasal dari entry systemd-boot | `TERKONFIRMASI` |
| Dependensi | `firmware-xiaomi-sweet-*`, `linux-postmarketos-qcom-sm7150`, `mkbootimg`, `soc-qcom-sm7150*` | `systemd-boot`, `bootmac`, `msm-firmware-loader`, `msm-modem`, `linux-firmware-*`, kernel | `TERKONFIRMASI` |

Catatan penting: branch pmaports bernama `v6.13` ** masih** memakai `device-xiaomi-sweet` dan aport kernel dengan `pkgver=6.7.4`, meskipun nama branchnya `v6.13`. Nama branch bukan jaminan versi kernel — `TERKONFIRMASI` untuk isi file, `INDIKASI` untuk kesimpulan agar tidak memakai branch ini sebagai baseline v6.13.4.

### 3.4 Versi kernel, source commit, DTS, DTB, firmware, dan config

| Komponen | Baseline pmOS yang dipilih | Bukti | Klasifikasi |
|---|---|---|---|
| Kernel source | `sm7150-mainline/linux` tag `v6.13.4` | Aport `linux-postmarketos-qcom-sm7150` `pkgver=6.13.4`; `git ls-remote` tag → `641573a6…` | `TERKONFIRMASI` |
| Kernel commit | `641573a636580b92a2bb293440d5affb2301e8cb` (author 2025-02-13, committer 2025-02-23) | Clone lokal `linux-mainline-audit` HEAD dan manifest UT | `TERKONFIRMASI` |
| DTS | `arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts` | `git show HEAD:path` pada commit di atas | `TERKONFIRMASI` |
| Identitas DTS | `model = "Xiaomi Redmi Note 10 Pro"`, `compatible = "xiaomi,sweet", "qcom,sm7150"`, `qcom,board-id = <46 0>` | Sumber DTS dan DTB UT | `TERKONFIRMASI` |
| DTB UT | `dtbs/qcom/sm7150-xiaomi-sweet.dtb`, 90088 byte, SHA-256 `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | Manifest + SHA256SUMS artefak rebuild | `TERKONFIRMASI` |
| Kernel config pmOS | `config-postmarketos-qcom-sm7150.aarch64`, SHA-256 `b2a398951f7d546d96a15b0d2c35602faea4d8d9203c5b4ea9eb195014d60eca`, SHA-512 `3ebb29fd…` | File lokal dan remote `pmaports@generic` identik | `TERKONFIRMASI` |
| Firmware repo pmOS lama | `sm7150-mainline/firmware-xiaomi-sweet@576efdece91dc8f7a869509e55a6229b3d5f797b` | Aport `firmware-xiaomi-sweet` di `v6.10`/`v6.13` | `TERKONFIRMASI` |
| Firmware repo UT | `sm7150-mainline/firmware-xiaomi-sweet@cdd8f9cc9fb0d7dab478a2469dc6bf0dbc65155e` | `configs/pins.env` + tar lokal, SHA512 cocok | `TERKONFIRMASI` |
| Firmware repo saat ini | `main` HEAD `5a42e6546fc748a12a59d3f9e72be4a53e8dd931` (2026-05-17), path sudah `usr/lib/firmware/.../xiaomi/sweet/...` | Metadata + tree GitHub | `TERKONFIRMASI` |
| GPU ZAP UT | `sm7150-mainline/firmware-adreno-gpu@bad0fd43728e8e2efd92e4b13f270bb27aa68272`, `a615_zap.mbn` | `configs/pins.env`, tar lokal SHA512 cocok | `TERKONFIRMASI` |

Jangan mencampur generasi kernel. Default branch `sm7150-mainline/linux` saat ini adalah `v7.2` (HEAD `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`), sedangkan pin UT adalah tag `v6.13.4`. Source `v7.2` menambah `arch/arm64/configs/efi.config` dengan `CONFIG_EFI_GENERIC_STUB=y`, `CONFIG_EFI_ZBOOT=y`, `CONFIG_FB_EFI=n`, dan mengubah panel sweet ke `CONFIG_DRM_PANEL_SAMSUNG_AMS667YR01=y`. Baseline v6.13.4/pmOS memakai `CONFIG_EFI_STUB=y`, `# CONFIG_EFI_ZBOOT is not set`, dan `CONFIG_DRM_PANEL_K6_38_0C_0A=m` — `TERKONFIRMASI` untuk isi source/config. Karena itu fragmen EFI, panel, dan DTB `v7.2` **tidak** boleh disisipkan ke build `v6.13.4` — `INDIKASI` sebagai keputusan migrasi.

Perilaku console juga berubah antar generasi: DTS bersama `v6.13.4` menetapkan `stdout-path = "serial0:115200n8"` dan `bootargs = "earlycon console=ttyMSM0,115200"`, sedangkan DTS sweet `v7.2` dan DTS U-Boot sweet menghapus `stdout-path` serta menetapkan `bootargs = "console=null"` — `TERKONFIRMASI` pada level source.

DTS kernel v6.13.4 meminta firmware berikut dari DTB yang dibaca:

```text
qcom/sm7150/sweet/ipa_fws.mbn
qcom/sm7150/sweet/adsp.mbn
qcom/sm7150/sweet/cdsp.mbn
qcom/sm7150/sweet/modem.mbn
qcom/sm7150/sweet/a615_zap.mbn
qcom/sm7150/sweet/venus.mbn
```

Selain itu DTS board memuat Goodix GT9896, AW88261, panel `mdss,k6-38-0c-0a-dsc`, dan kartu audio `qcom,sm8250-sndcard` — `TERKONFIRMASI`.

---

## 4. B. Identifikasi U-Boot

### 4.1 Branch `tauchgang` dan release

| Field | Nilai | Klasifikasi |
|---|---|---|
| Branch | `tauchgang` | `TERKONFIRMASI` |
| HEAD branch | `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` | `TERKONFIRMASI` |
| Tag release | `2025-12-02` pointing ke commit yang sama | `TERKONFIRMASI` |
| Pesan commit head | `HACK: Hardcode text offset for sunfish to boot` (author 2025-03-02, committer 2025-12-02) | `TERKONFIRMASI` |
| Versi source | `Makefile`: `VERSION=2026`, `PATCHLEVEL=01`, `EXTRAVERSION=-rc3` → `2026.01-rc3` | `TERKONFIRMASI` |
| Aset sweet | `u-boot-sm7150-xiaomi-sweet.img` | `TERKONFIRMASI` |
| Ukuran aset | 626688 byte | `TERKONFIRMASI` |
| SHA-256 aset | `56ee9de8d92a187e5dc283689ae122dee1792af310fe8ae3796a0e6caa7714f1` | `TERKONFIRMASI` |
| Isi byte biner lokal | Tidak diunduh/tidak dibaca | `BELUM DIKETAHUI` |

Aset U-Boot **bukan** `boot-xiaomi-sweet.img` dari nightly Kanishka. Menyamakan keduanya hanya karena sama-sama dipakai di partisi `boot` adalah kesimpulan yang tidak sah.

### 4.2 Konfigurasi Qualcomm SM7150

Dari `configs/qcom_defconfig`, `board/qualcomm/qcom-phone.config`, dan `configs/tauchgang.config`:

| Opsi | Nilai | Fungsi | Klasifikasi |
|---|---|---|---|
| `CONFIG_ARM=y` | ya | ARM/AArch64 | `TERKONFIRMASI` |
| `CONFIG_POSITION_INDEPENDENT=y` | ya | U-Boot dapat direlokasi | `TERKONFIRMASI` |
| `CONFIG_ARCH_SNAPDRAGON=y` | ya | Keluarga Snapdragon | `TERKONFIRMASI` |
| `CONFIG_SYS_LOAD_ADDR=0xA0000000` | ya | Alamat muat umum | `TERKONFIRMASI` |
| `CONFIG_CLK_QCOM_SM7150=y` | ya | Clock SM7150 | `TERKONFIRMASI` |
| `CONFIG_PINCTRL_QCOM_SM7150=y` | ya | Pinctrl SM7150 | `TERKONFIRMASI` |
| `CONFIG_FIT=y` | ya | Dukungan FIT di source tree | `TERKONFIRMASI` |
| `CONFIG_EFI_RUNTIME_UPDATE_CAPSULE=y` | ya | UEFI capsule | `TERKONFIRMASI` |
| `CONFIG_EFI_CAPSULE_ON_DISK=y` | ya | Capsule dari disk | `TERKONFIRMASI` |
| `CONFIG_CMD_NVEDIT_EFI=y` | ya | Variabel EFI | `TERKONFIRMASI` |
| `CONFIG_BOOTSTD_FULL=y` | ya | Boot standard lengkap | `TERKONFIRMASI` |
| `CONFIG_CMD_BMP=y` | ya | Perintah BMP untuk framebuffer | `TERKONFIRMASI` |
| `CONFIG_SCSI=y` | ya | Block device SCSI/UFS | `TERKONFIRMASI` |
| `CONFIG_ENV_DEFAULT_ENV_TEXT_FILE="board/qualcomm/qcom-phone.env"` | ya | Environment default telepon | `TERKONFIRMASI` |
| `CONFIG_USB_FUNCTION_ACM=y` | ya | Konsol USB ACM | `TERKONFIRMASI` |
| `CONFIG_CMD_UFS=y`, `CONFIG_UFS=y`, `CONFIG_QCOM_UFS=y` | ya | UFS + command UFS | `TERKONFIRMASI` |
| `CONFIG_MSM_SERIAL=y`, `CONFIG_MSM_GENI_SERIAL=y` | ya | Driver serial MSM/GENI | `TERKONFIRMASI` |
| `CONFIG_VIDEO=y`, `CONFIG_VIDEO_SIMPLE=y` | ya | Video/simple framebuffer | `TERKONFIRMASI` |
| `CONFIG_USB_FUNCTION_FASTBOOT=y` | ya | Fastboot peripheral | `TERKONFIRMASI` |
| `CONFIG_CONSOLE_RECORD=y`, `_INIT_F=y`, `_OUT_SIZE=0x6000` | ya | Buffer console 24 KiB | `TERKONFIRMASI` |
| `CONFIG_FASTBOOT_CMD_OEM_CONSOLE=y` | ya | `fastboot oem console` | `TERKONFIRMASI` |
| `# CONFIG_REQUIRE_SERIAL_CONSOLE is not set` | ya | Tidak bergantung serial console wajib | `TERKONFIRMASI` |

Kapasitas EFI/FAT:

- `EFI_LOADER` default `y` untuk `SYS_CPU=armv8` dan `imply FAT`, `imply FAT_WRITE`, `imply FAT_RENAME` di Kconfig — `TERKONFIRMASI`.
- `EFI_BOOTMGR` default `y`; `CMD_BOOTEFI` dan `CMD_BOOTEFI_BOOTMGR` default `y` saat EFI loader aktif — `TERKONFIRMASI`.
- File `.config` hasil build final tidak dibaca, jadi status aktif pada biner rilis tetap `INDIKASI`.

### 4.3 Apakah sweet memerlukan patch khusus?

Bukti yang dibaca:

- U-Boot memiliki `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` dengan identitas `xiaomi,sweet`, `qcom,sm7150`, `qcom,board-id = <46 0>` — `TERKONFIRMASI`.
- Workflow build tinggal memilih `CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`; tidak ada langkah patch khusus sweet dalam workflow yang dibaca — `TERKONFIRMASI` untuk file tersebut. `INDIKASI` untuk kesimpulan umum.
- DTS U-Boot sweet secara eksplisit:

```dts
chosen {
    /*
     * Serial engine with the debug UART operates in SPI mode on sweet
     * So disable console and remove stdout-path
     */
    /delete-property/ stdout-path;
    bootargs = "console=null";
};
```

Artinya console U-Boot sweet **tidak** memakai `0xa88000` sebagai stdout default — `TERKONFIRMASI`. Jalur diagnostik yang tersedia adalah console record / `fastboot oem console` / USB ACM menu, bukan asumsi UART — `TERKONFIRMASI` pada level konfigurasi. `/dev/ttyHS0` yang terlihat pada MIUI **tidak** disamakan dengan jalur debug UT `0xa88000`; kesetaraan keduanya `BELUM DIKETAHUI`.

Tidak ditemukan patch board-specific sweet di luar DTS pada sumber yang dibaca — `INDIKASI`. Perilaku ABL, DTBO, dan AVB pada unit tetap `BELUM DIKETAHUI`.

### 4.4 Pengemasan menjadi Android boot image

Workflow `.github/workflows/build-images.yml` pada commit `f8c04469…`:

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
| Payload mentah | `u-boot-nodtb.bin`, raw ARM64 binary | `TERKONFIRMASI` |
| Kompresi | gzip | `TERKONFIRMASI` |
| DTB | DTB sweet digabung setelah gzip | `TERKONFIRMASI` |
| Pembungkus | Android boot image via fork `osm0sis/mkbootimg` | `TERKONFIRMASI` |
| Header version | Tidak ada `--header_version`; source fork memakai default `0` | `INDIKASI` |
| Cmdline / ramdisk | Tidak ada `--cmdline` atau `--ramdisk` pada perintah mkbootimg U-Boot | `TERKONFIRMASI` |
| Base / kernel offset / page | `0x0`, `0x00008000`, 4096 | `TERKONFIRMASI` |
| Format akhir | Android boot image, bukan FIT | `TERKONFIRMASI` |

Perbedaan ini penting: UT memakai header boot **v2** dengan DTB terpisah; image U-Boot release kemungkinan header **v0** dengan payload U-Boot+DTB — `INDIKASI` untuk header v0, `TERKONFIRMASI` untuk perbedaan tujuan payload.

### 4.5 Environment boot dan pemilihan DTB

`board/qualcomm/qcom-phone.env`:

```sh
stdin=serial,button-kbd
stdout=serial,vidconsole
stderr=serial,vidconsole
preboot=scsi scan; part start scsi 0 userdata userdata_start; ...
bootcmd=bootefi bootmgr; pause; run menucmd
bootmenu_0=Boot=bootefi bootmgr; pause
bootmenu_1=Enable serial console gadget=run serial_gadget
bootmenu_3=Enable fastboot mode=run fastboot
bootmenu_9=Dump bootargs=fdt print /chosen bootargs; pause
```

Mekanisme DTB dari `arch/arm/mach-snapdragon/board.c`:

1. `board_fdt_blob_setup()` membandingkan FDT internal U-Boot dengan FDT dari previous stage (`get_prev_bl_fdt_addr()`).
2. FDT internal yang valid dipertahankan (`ret = -EEXIST`); bila tidak valid, FDT external dari ABL dipakai (`*fdtp = external_fdt`). Informasi `/memory` diambil dari internal bila tersedia, dengan fallback ke external.
3. `configure_env()` membaca root `compatible`; untuk `"xiaomi,sweet", "qcom,sm7150"` menghasilkan `board=xiaomi-sweet`, `soc=sm7150`, lalu `fdtfile=qcom/sm7150-xiaomi-sweet.dtb`.
4. `get_cmdline()` membaca `/chosen/bootargs` dari FDT yang disiapkan previous stage.
5. `bootcmd=bootefi bootmgr` menyerahkan proses ke systemd-boot pada ESP.

Semua mekanisme di atas `TERKONFIRMASI` pada level source. Namun `bootefi bootmgr` tidak memindai semua partisi secara bebas: ia membaca `BootNext`/`BootOrder`/`Boot####`; bila `BootOrder` tidak ada, hasilnya `EFI_NOT_FOUND`. Fallback `/EFI/BOOT/BOOTAA64.EFI` hanya dipakai bila load option memiliki device path tanpa filename. Variabel EFI dapat disimpan sebagai `/ubootefi.var` pada ESP bila `CONFIG_EFI_VARIABLE_FILE_STORE` aktif — `TERKONFIRMASI` pada source. Isi ESP, `BootOrder`, `Boot####`, dan `/ubootefi.var` belum dibaca — `BELUM DIKETAHUI`.

Android ramdisk dari `boot.img` UT juga tidak otomatis dipakai oleh jalur EFI. Bila payload yang dimuat adalah systemd-boot, `initrd` berasal dari entri BLS; bila kernel EFI dimuat langsung oleh `bootmgr`, initrd harus melalui LoadFile2/`Boot####` FilePathList — `TERKONFIRMASI` pada source. DTB sampai ke kernel melalui UEFI configuration table, `fdtfile`, atau `dtb=`, bukan melalui kolom DTB pada header boot Android v2 — `TERKONFIRMASI` pada source. Pilihan runtime antara FDT internal dan FDT ABL, keberhasilan pencarian entri boot, serta eksekusi aktual pada unit `sweet` tetap `BELUM DIKETAHUI`.

---

## 5. C. Artefak lokal

### 5.1 Pencarian artefak pmOS

Pencarian READ-ONLY dilakukan untuk:

- `boot-xiaomi-sweet.img`
- `rootfs-xiaomi-sweet.img`
- `rootfs-xiaomi-sweet.img.xz`
- `u-boot-sm7150-xiaomi-sweet.img`
- `*xiaomi-sweet*.img`
- `*sweet*.img`

Lokasi yang diperiksa: `/storage/emulated/0`, `/data/data/com.termux/files/home`, dan `/data/data/com.termux/files/usr/tmp/opencode`.

| Temuan | Keterangan | Klasifikasi |
|---|---|---|
| `boot-xiaomi-sweet.img` | Tidak ditemukan sebagai file | `TERKONFIRMASI` |
| `rootfs-xiaomi-sweet.img` / `.xz` | Tidak ditemukan sebagai file | `TERKONFIRMASI` |
| `u-boot-sm7150-xiaomi-sweet.img` | Tidak ditemukan sebagai file | `TERKONFIRMASI` |
| `git log --all --name-only` pada repo aktif | Tidak ada riwayat file pmOS image | `TERKONFIRMASI` |
| `/storage/emulated/0/Download/boot_sweet.img` dan `UT-SWEET-WINDOWS/backup/boot_sweet.img` | 134217728 byte, SHA-256 `11c19be5…` = backup partisi boot MIUI | `TERKONFIRMASI` |
| `work/dryrun/boot.img`, `mockart/boot.img`, `boot-new.img` | placeholder/mock, bukan pmOS | `TERKONFIRMASI` |
| Artefak UT rebuild final | Ada, bukan pmOS | `TERKONFIRMASI` |

Ketiadaan file lokal **tidak** dibaca sebagai bukti pmOS gagal boot. Demikian pula gejala layar hitam tidak dipakai untuk menyimpulkan penyebabnya; root cause tetap `BELUM DIKETAHUI`.

### 5.2 Sumber dan metode memperoleh artefak pmOS — tanpa menjalankan

| Artefak | Sumber | Metode | Status |
|---|---|---|---|
| `boot-xiaomi-sweet.img`, `rootfs-xiaomi-sweet.img.xz` | GitHub Actions `Kanishka-Developer/xiaomi-sweet-pmos-builds` | Pilih run sukses dari Actions, unduh artifact `xiaomi-sweet-*-v6.10`, ekstrak zip, dekompres xz | Tidak diunduh; workflow berstatus `disabled_inactivity` dan retensi 7 hari, ketersediaan `BELUM DIKETAHUI` |
| `boot.img`, `<codename>.img` | `pmbootstrap export` dari pmaports + kernel yang dipin | Jalankan `pmbootstrap install` + `pmbootstrap export` di lingkungan terpisah | Tidak dijalankan pada audit ini |
| `u-boot-sm7150-xiaomi-sweet.img` | GitHub Release `sm7150-mainline/u-boot` tag `2025-12-02` | Unduh asset rilis bila diperlukan, verifikasi SHA-256 `56ee9de8…` | Tidak diunduh |
| Firmware sweet | `sm7150-mainline/firmware-xiaomi-sweet` | Unduh arsip pada commit pin yang dipilih, verifikasi checksum | Tidak diunduh ulang; tar pin UT sudah ada lokal |

### 5.3 Artefak UT yang sudah ada

| File | Ukuran | Hash | Klasifikasi |
|---|---:|---|---|
| `boot.img` | 16424960 | SHA-256 `a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf` | `TERKONFIRMASI` |
| `Image.gz` | 14309052 | SHA-256 `0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d` | `TERKONFIRMASI` |
| `initramfs.cpio.gz` | 2018681 | SHA-256 `75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044` | `TERKONFIRMASI` |
| `sm7150-xiaomi-sweet.dtb` | 90088 | SHA-256 `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` | `TERKONFIRMASI` |
| `ubuntu.img` | 6442450944 | SHA-256 `1aa832018b49d109be412f8135e4f915e5c7cd7af2c9f4996996e9da15f38dd9` | `TERKONFIRMASI` |
| `sm7150-pmos-6.13.4.config` | 235563 | SHA-256 `b2a398951f7d546d96a15b0d2c35602faea4d8d9203c5b4ea9eb195014d60eca` | `TERKONFIRMASI` |
| Firmware tar UT | 52565846 | SHA-512 `b916f8761cf3e3390bdc4131125a65b808c9e46b6c5937196d8ab7c76ddc8f0923ba4f311cf11ba2ba0b41fd6d877282eeda66f5f787a4f4e0a2247390f6545f` | `TERKONFIRMASI` |
| GPU tar UT | 3922 | SHA-512 `93a57ec896c35537587190e2da7c6e97025e8df90603b6bc5309d24404bf96cdf54187ebd53c6006d5772adf152a09e0e7c1b3481f5cfe48a0b6f1bfc8c0ac1a` | `TERKONFIRMASI` |

Catatan: clone `/data/data/com.termux/files/home/ut-sweet-kernel/kernel-sm7150` adalah `android_kernel_xiaomi_sm6150` commit `72e559208bc0fe2e3494a34034899eee8766e83b`, **bukan** source mainline yang dipakai artefak UT — `TERKONFIRMASI`. Jangan dipakai sebagai baseline.

---

## 6. D. Perbandingan dengan Ubuntu Touch

### 6.1 Header `boot.img` UT

| Field | Nilai | Klasifikasi |
|---|---|---|
| Magic | `ANDROID!` | `TERKONFIRMASI` |
| Header version | 2 | `TERKONFIRMASI` |
| Page size | 4096 | `TERKONFIRMASI` |
| Header size | 1660 | `TERKONFIRMASI` |
| Kernel | 14309052 byte @ `0x00008000` | `TERKONFIRMASI` |
| Ramdisk | 2018681 byte @ `0x01000000` | `TERKONFIRMASI` |
| DTB | 90088 byte @ `0x01f00000` | `TERKONFIRMASI` |
| Board name | `sweet` | `TERKONFIRMASI` |
| Cmdline | `console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet` | `TERKONFIRMASI` |

Kernel hasil dekompresi `Image.gz` berawal `4d 5a 40 fa` (`MZ`, PE/EFI stub) — `TERKONFIRMASI`. Namun file yang dikirim ke systemd-boot harus berupa EFI executable yang dapat dimuat langsung; `Image.gz` tidak otomatis memenuhi itu — `BELUM DIKETAHUI`.

### 6.2 Tabel perbedaan

| Komponen | pmOS generik / U-Boot | pmOS nightly Kanishka v6.10 | UT saat ini | Klasifikasi |
|---|---|---|---|---|
| Tahap setelah ABL | U-Boot second stage | Kernel Linux langsung | Kernel Linux langsung | `TERKONFIRMASI` |
| Format boot | Android boot image berisi U-Boot+DTB | Android boot image header v2 kernel+ramdisk+DTB | Android boot image header v2 kernel+ramdisk+DTB | `TERKONFIRMASI` |
| Kernel | `v6.13.4` commit `641573a6…` | branch `v6.10` | `v6.13.4` commit `641573a6…` | `TERKONFIRMASI` |
| Config kernel | `config-postmarketos-qcom-sm7150.aarch64` | config kernel v6.10 | salinan config pmOS generik + fragment UT | `TERKONFIRMASI` |
| EFI kernel | Aport mencari `vmlinuz.efi`; config punya `EFI_STUB=y`, `EFI_ZBOOT` tidak aktif | tidak relevan | `Image.gz` mengandung PE/EFI stub setelah dekompresi | `TERKONFIRMASI` |
| DTB kernel | dari source kernel v6.13.4 | dari source kernel v6.10 | dari source kernel v6.13.4, hash `d7a8c4be…` | `TERKONFIRMASI` |
| DTB U-Boot | DTS terpisah di U-Boot, `console=null`, `stdout-path` dihapus | tidak ada | tidak dipakai | `TERKONFIRMASI` |
| Initramfs | pmOS mkinitfs/systemd; ESP `initrd` | pmOS mkinitfs di `boot.img` | busybox minimal + `/init` + `utroot`, 2018681 byte | `TERKONFIRMASI` |
| Cmdline | `options` di `loader/entries/*.conf` | `console=null` pada deviceinfo | header boot image UT | `TERKONFIRMASI` |
| Firmware | `msm-firmware-loader` + `linux-firmware-*` di generik; aport lama pin `576efde…` | pin `576efde…` | pin `cdd8f9c…` + GPU `bad0fd4…` + Ubuntu `linux-firmware` | `TERKONFIRMASI` |
| Rootfs | `userdata` pmOS | rootfs pmOS `xz` | `ubuntu.img` ext4 label `UTROOT`, 6 GiB | `TERKONFIRMASI` |
| Boot manager | systemd-boot dari ESP FAT32 | tidak ada | tidak ada | `TERKONFIRMASI` |
| Keberhasilan runtime | `BELUM DIKETAHUI` | `BELUM DIKETAHUI` | `BELUM DIKETAHUI` | `BELUM DIKETAHUI` |

### 6.3 Kernel config: keselarasan dan selisih

Config dasar UT adalah byte-identik dengan pmOS generik:

```text
CONFIG_ARCH_QCOM=y
CONFIG_EFI_STUB=y
CONFIG_EFI_GENERIC_STUB=y
# CONFIG_EFI_ZBOOT is not set
CONFIG_EFI_ARMSTUB_DTB_LOADER=y
CONFIG_EFI_EARLYCON=y
CONFIG_EFI_PARAMS_FROM_FDT=y
CONFIG_SCSI_UFS_QCOM=y
CONFIG_MMC_SDHCI_MSM=y
CONFIG_MMC_QCOM_DML=y
CONFIG_FW_LOADER_COMPRESS_ZSTD=y
CONFIG_DRM_MSM=y
CONFIG_ATH10K_SNOC=m
CONFIG_QRTR_MHI=m
CONFIG_QCOM_RMTFS_MEM=y
```

Fragment UT menambah/menegaskan:

| Opsi | pmOS base | UT fragment | Alasan UT | Klasifikasi |
|---|---|---|---|---|
| `CONFIG_EXT4_FS`, `F2FS_FS`, `BLK_DEV_LOOP`, `DEVTMPFS` | `y` | ditegaskan `y` | mount `ubuntu.img` via loop | `TERKONFIRMASI` |
| `CONFIG_DRM_PANEL_K6_38_0C_0A` | `m` | `y` | console panel sebelum modul tersedia | `TERKONFIRMASI` |
| `CONFIG_TOUCHSCREEN_GOODIX_GTX8` | `m` | `y` | input awal | `TERKONFIRMASI` |
| `CONFIG_BACKLIGHT_QCOM_WLED` | `m` | `y` | backlight awal | `TERKONFIRMASI` |
| `CONFIG_HID_MULTITOUCH`, audio/NFC/battery | sebagian `m` | ditegaskan | modul dipasang di rootfs, bukan initramfs | `TERKONFIRMASI` |

Config final hasil `olddefconfig + merge_config` tidak disimpan sebagai artefak; karenanya konfigurasi biner final berstatus `INDIKASI`, bukan `TERKONFIRMASI`.

### 6.4 Initramfs UT

Isi initramfs yang dibaca dari artifact:

```text
bin/busybox + applet sh, losetup, mount, umount, switch_root, echo, cat, mkdir, sleep
sbin/blkid + libc/libblkid
/init
/newroot, /run/utroot, /dev, /proc, /sys
```

`/init`:

1. membaca `/proc/cmdline`;
2. mencocokkan `utroot=`, `utroot_fallback=`, `utroot_fstype=`, `utroot_opts=`;
3. mount carrier;
4. `losetup` `/ubuntu.img`;
5. mount loop ke `/newroot`;
6. `switch_root /newroot /sbin/init`;
7. retry 20 kali bila carrier belum muncul.

Ini **tidak** sama dengan initramfs pmOS dan tidak boleh ditimpa oleh initramfs pmOS — `TERKONFIRMASI`.

### 6.5 Firmware

| Sumber | Commit | Status | Klasifikasi |
|---|---|---|---|
| UT firmware sweet | `cdd8f9cc…` | Tar lokal ada, SHA512 cocok dengan pin | `TERKONFIRMASI` |
| UT GPU ZAP | `bad0fd43…` | Tar lokal ada, SHA512 cocok dengan pin | `TERKONFIRMASI` |
| pmOS aport lama | `576efde…` | Berbeda dari pin UT; mencakup juga `cdspr.jsn`, sensor ACDB/DSP | `TERKONFIRMASI` |
| firmware repo `main` | `5a42e654…` | Path berubah ke `usr/lib/firmware/.../xiaomi/sweet/...` | `TERKONFIRMASI` |
| pmOS generik | tidak memakai aport sweet langsung | `msm-firmware-loader` + `linux-firmware-*` | `TERKONFIRMASI` |

Rekomendasi disiplin: samakan **path yang diminta DTS** dan daftar file yang diperlukan kernel, bukan sumber blob lintas-commit. Jangan menimpa pin UT dengan `576efde…` atau `5a42e654…` tanpa build dan verifikasi ulang.

### 6.6 Komponen yang perlu disamakan

| Komponen | Tindakan konseptual | Klasifikasi |
|---|---|---|
| Kernel source | Pertahankan `v6.13.4` / `641573a6…` | `TERKONFIRMASI` |
| Kernel config | Pertahankan config dasar pmOS generik + fragment UT; arsipkan config final hasil merge | `TERKONFIRMASI` |
| DTB kernel | Pertahankan DTB dari commit kernel yang sama; jangan pakai DTB U-Boot sebagai DTB kernel | `TERKONFIRMASI` |
| Firmware | Pertahankan satu pin UT yang terverifikasi; samakan path `qcom/sm7150/sweet/` sesuai DTS | `TERKONFIRMASI` |
| Boot chain | Jika U-Boot dipakai, tambahkan ESP FAT32 + systemd-boot + EFI kernel UT; jangan menyalin `boot-xiaomi-sweet.img` Kanishka | `TERKONFIRMASI` |
| Cmdline | Pindahkan cmdline UT ke `options` entry systemd-boot bila memakai U-Boot | `TERKONFIRMASI` |
| Initramfs | Pertahankan initramfs UT; sesuaikan hanya bila pindah ke ESP | `TERKONFIRMASI` |
| Rootfs | Pertahankan `ubuntu.img` label `UTROOT`; jangan pakai rootfs pmOS | `TERKONFIRMASI` |

---

## 7. E. Rencana migrasi bertahap

Rencana ini adalah **desain read-only**, bukan perintah eksekusi. Tidak ada tahap yang dijalankan dalam audit ini.

### Tahap 1 — Baseline kernel dan DTB pmOS

| Gate | Kriteria | Klasifikasi |
|---|---|---|
| Pin kernel | `v6.13.4` / `641573a636580b92a2bb293440d5affb2301e8cb` | `TERKONFIRMASI` |
| Pin config | SHA-256 `b2a39895…` untuk base config pmOS | `TERKONFIRMASI` |
| Pin DTB | SHA-256 `d7a8c4be…`, 90088 byte, dari source yang sama | `TERKONFIRMASI` |
| Larangan | Jangan memakai kernel `v6.10`, DTB `v6.10`, atau DTB U-Boot untuk kernel | `TERKONFIRMASI` |
| Yang belum | Arsip config final hasil merge belum tersedia sebagai artefak | `BELUM DIKETAHUI` |

### Tahap 2 — Baseline U-Boot sweet

| Gate | Kriteria | Klasifikasi |
|---|---|---|
| Pin U-Boot | `tauchgang` / `f8c04469…`, release `2025-12-02` | `TERKONFIRMASI` |
| Artefak | `u-boot-sm7150-xiaomi-sweet.img`, 626688 byte, SHA-256 `56ee9de8…` | `TERKONFIRMASI` |
| Format | Android boot image, payload gzip raw U-Boot + DTB sweet | `TERKONFIRMASI` |
| DTB U-Boot | DTS U-Boot sweet, `console=null`, `stdout-path` dihapus | `TERKONFIRMASI` |
| Larangan | Jangan menganggap `boot-xiaomi-sweet.img` Kanishka sebagai U-Boot | `TERKONFIRMASI` |
| Yang belum | Byte biner release belum diverifikasi lokal | `BELUM DIKETAHUI` |

### Tahap 3 — Pengujian boot environment

| Gate | Kriteria | Klasifikasi |
|---|---|---|
| Pemeriksaan statik | Hash, header, DTB, payload, dan daftar ESP dicocokkan sebelum apa pun dijalankan | `TERKONFIRMASI` |
| Jalur U-Boot | `bootcmd=bootefi bootmgr` harus mencapai systemd-boot pada source; runtime `BELUM DIKETAHUI` | `TERKONFIRMASI` |
| Entri EFI | `BootOrder`/`Boot####` atau fallback `BOOTAA64.EFI` harus tersedia; `/ubootefi.var` bila file-store aktif | `TERKONFIRMASI` |
| Isi ESP | Partisi, FAT, entri boot, DTB, dan path initrd belum dibaca | `BELUM DIKETAHUI` |
| Initrd EFI | Android ramdisk tidak otomatis dipakai; `initrd` BLS/systemd-boot atau LoadFile2 harus memuat initramfs UT | `TERKONFIRMASI` |
| DTB EFI | DTB harus sampai via configuration table/`fdtfile`/`dtb=`, bukan kolom DTB boot header v2 | `TERKONFIRMASI` |
| Diagnostik | console record / `fastboot oem console` / USB ACM, bukan asumsi `0xa88000` | `TERKONFIRMASI` |
| Risiko | ABL/DTBO/AVB pada unit belum dikarakterisasi | `BELUM DIKETAHUI` |
| Batas | Tidak ada flash permanen; pengujian apa pun memerlukan otorisasi terpisah | `TERKONFIRMASI` |

### Tahap 4 — Integrasi initramfs Ubuntu

| Gate | Kriteria | Klasifikasi |
|---|---|---|
| File | `initramfs.cpio.gz` UT, SHA-256 `75a4631e…` | `TERKONFIRMASI` |
| `/init` | Tetap memakai `utroot`, `losetup`, `switch_root` | `TERKONFIRMASI` |
| Jika U-Boot | `initrd` di `loader/entries/ut.conf` harus menunjuk initramfs UT | `TERKONFIRMASI` |
| Cmdline | `init=/init`, `root=/dev/ram0`, `utroot=...` harus masuk ke `options` | `TERKONFIRMASI` |
| Larangan | Jangan memakai initramfs pmOS | `TERKONFIRMASI` |

### Tahap 5 — Integrasi `ubuntu.img`

| Gate | Kriteria | Klasifikasi |
|---|---|---|
| Image | ext4, label `UTROOT`, 6 GiB, SHA-256 `1aa83201…` | `TERKONFIRMASI` |
| Pembawa | microSD/partisi pembawa dengan label `UTROOT`; jangan `/data` yang FBE | `TERKONFIRMASI` |
| Fallback | `/dev/mmcblk0p1`, `/dev/mmcblk1p1`, `/dev/sda1`, `/dev/block/mmcblk0p1` sudah ada di `/init` | `TERKONFIRMASI` |
| Larangan | Jangan menyentuh `super`, `vendor`, `system`, `dtbo`, `vbmeta`, `/data` Android | `TERKONFIRMASI` |
| Yang belum | Keberhasilan mount saat boot UT belum dibuktikan | `BELUM DIKETAHUI` |

---

## 8. Tabel inventaris komponen

| Komponen | Lokasi file | Format | Fungsi | Status verifikasi | Dapat digunakan untuk UT atau tidak |
|---|---|---|---|---|---|
| Nightly Kanishka | `xiaomi-sweet-pmos-builds@af4ff811…` | Workflow + config | Build pmOS v6.10 lama | `TERKONFIRMASI` | Tidak sebagai baseline v6.13.4/U-Boot |
| `boot-xiaomi-sweet.img` | Tidak ada lokal; nama di workflow | Isi aktual `BELUM DIKETAHUI` | Boot image pmOS lama | `BELUM DIKETAHUI` | Tidak; bukan artefak UT |
| `rootfs-xiaomi-sweet.img.xz` | Tidak ada lokal; nama di workflow | xz rootfs | Rootfs pmOS | `BELUM DIKETAHUI` | Tidak; UT pakai `ubuntu.img` |
| Kernel pmOS generik | `sm7150-mainline/linux@v6.13.4` | Source git | Kernel 6.13.4 | `TERKONFIRMASI` | Ya, sudah dipakai UT |
| Config kernel pmOS | `pmaports@generic/.../config-postmarketos-qcom-sm7150.aarch64` | Kconfig | Baseline driver sweet | `TERKONFIRMASI` | Ya, sudah disalin UT |
| DTB kernel sweet | `dtbs/qcom/sm7150-xiaomi-sweet.dtb` | DTB | Hardware description kernel | `TERKONFIRMASI` | Ya |
| U-Boot sweet | `u-boot@tauchgang/f8c04469…` | Android boot image, metadata | Bootloader second stage | `TERKONFIRMASI` | Ya sebagai opsi, bukan keharusan |
| U-Boot DTS sweet | `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` | DTS | Identitas board U-Boot, `console=null` | `TERKONFIRMASI` | Ya, tetapi bukan DTB kernel |
| U-Boot env | `board/qualcomm/qcom-phone.env` | Teks env | `bootefi bootmgr`, menu, diagnostik | `TERKONFIRMASI` | Ya |
| systemd-boot | ESP FAT32 `cache` | EFI executable | Memuat kernel EFI; artefak ESP aktual belum dibaca | `TERKONFIRMASI` | Ya bila kernel EFI UT tersedia |
| Variabel boot EFI | `/ubootefi.var`, `BootOrder`, `Boot####` | Variabel UEFI | Memilih payload `bootefi bootmgr`; isi aktual belum dibaca | `TERKONFIRMASI` | Ya setelah diverifikasi |
| Fallback EFI | `/EFI/BOOT/BOOTAA64.EFI` | PE/EFI application | Fallback bila device path tanpa filename | `TERKONFIRMASI` | Ya bila tersedia |
| Boot entry BLS | `loader/entries/*.conf` | Teks | `linux`, `initrd`, `options`, `devicetree` | `TERKONFIRMASI` | Ya setelah cmdline UT dipindahkan |
| Initrd UEFI | LoadFile2 / `Boot####` FilePathList | UEFI load file | Memuat initramfs UT; Android ramdisk tidak otomatis dipakai | `TERKONFIRMASI` | Ya setelah path diverifikasi |
| Kernel UT | `Image.gz` | gzip dari PE/EFI stub | Kernel UT 6.13.4 | `TERKONFIRMASI` | Ya untuk direct boot; EFI langsung `BELUM DIKETAHUI` |
| Initramfs UT | `initramfs.cpio.gz` | gzip CPIO | `/init`, `utroot`, loop mount | `TERKONFIRMASI` | Ya |
| Firmware UT | tar `cdd8f9c…` + `bad0fd4…` | Blob | DSP/modem/GPU/video/WiFi | `TERKONFIRMASI` | Ya, pin yang dipertahankan |
| Firmware pmOS lama | aport `576efde…` | Blob | Referensi lama | `TERKONFIRMASI` | Jangan dicampur |
| `ubuntu.img` | artefak rebuild | ext4 label `UTROOT` | Rootfs UT | `TERKONFIRMASI` | Ya |
| Boot image UT | `UT-SWEET-WINDOWS/images/boot.img` | Android header v2 | Baseline direct boot | `TERKONFIRMASI` | Ya |
| ABL → U-Boot | docs/source U-Boot | Android boot image + FDT handoff | Mekanisme boot pada desain; runtime `BELUM DIKETAHUI` | `TERKONFIRMASI` | Ya sebagai opsi |

---

## 9. Penutup

Tidak ada perintah `fastboot`, reboot, flash, `dd`, penulisan partisi/microSD, build, perubahan source/config/image, commit, atau push yang dijalankan. Artefak UT yang ada tidak diubah. Di repo aktif, satu-satunya berkas baru adalah laporan ini; laporan pendukung read-only berada di luar repo pada `/storage/emulated/0/Download/docs/audits/UBOOT_EFI_UBUNTU_COMPATIBILITY.md`.

Keputusan khusus untuk jalur U-Boot → EFI → kernel: **NEEDS MORE SOURCE EVIDENCE**. Arsitektur tidak bertabrakan, tetapi `.config` final, isi ESP, entri `BootOrder`/`Boot####`, initrd UEFI, dan perilaku runtime belum terverifikasi — `BELUM DIKETAHUI`.

Kesimpulan akhir: **Tahap 1 sebaiknya memakai baseline pmOS generik v6.13.4 yang sudah selaras dengan UT pada kernel, config, dan DTB; nightly Kanishka v6.10 harus diperlakukan sebagai generasi lama. U-Boot sweet adalah opsi arsitektur dengan pin source jelas, tetapi bukan pengganti otomatis untuk `boot.img` UT dan belum memiliki bukti runtime pada unit ini. Firmware harus tetap memakai satu pin yang terverifikasi dan tidak dicampur dengan pin pmOS lain.**
