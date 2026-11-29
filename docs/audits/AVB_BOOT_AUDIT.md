# Tahap 3 — Audit AVB dan Boot Image Ubuntu Touch `sweet`

Tanggal audit: 2026-11-29

## Ruang lingkup

Audit ini hanya membaca:

- repository source di `~/ut-sweet-device`, baseline `66068517a4d4999e0447a9f005914b6675c0a2de`;
- artifact rebuild lokal di
  `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051`;
- file bootimage stok/MIUI lokal `/storage/emulated/0/Download/boot_sweet.img`;
- partisi `boot`, `vbmeta`, `vbmeta_system`, dan `vbmeta_vendor` melalui pembacaan read-only `/dev/block/by-name/...`.

Tidak ada flash, penulisan partisi, perubahan vbmeta/DTBO, perubahan source, perubahan artifact, commit, atau push yang dilakukan selama audit ini. File image besar tidak disalin ke dalam laporan ini; hanya hash, ukuran, dan potongan output teks yang disertakan.

---

## 1. Ringkasan PASS / WARNING / FAIL / UNKNOWN

| # | Temuan | Status | Ringkasan |
|---|---|---|---|
| 1 | Format `boot.img` Ubuntu Touch | PASS | Header Android v2 valid, page size 4096, `unpack_bootimg` berhasil membaca seluruh komponen. |
| 2 | Kesesuaian field header dengan boot stok | PASS | Header version, page size, alamat kernel/ramdisk/tags/DTB sama dengan stok. |
| 3 | Integritas komponen di dalam `boot.img` UT | PASS | Kernel, ramdisk, dan DTB di dalam bootimage identik dengan artifact lokal. |
| 4 | Ukuran image vs partisi boot | PASS | UT `boot.img` 16.424.960 byte, jauh di bawah batas build 100.663.296 byte dan partisi aktual 134.217.728 byte. |
| 5 | Baris cmdline | WARNING | UT memakai cmdline Ubuntu Touch dan menghilangkan sejumlah parameter Qualcomm/MIUI; perilaku hardware mainline belum terbukti. |
| 6 | DTB dan DTBO | WARNING | DTB UT berbeda struktur dengan DTB stok; overlay DTBO stok menargetkan `qcom,sdmmagpie` dan label simbol yang tidak ada di DTB UT. |
| 7 | AVB footer pada `boot.img` UT | WARNING | Tidak ada footer AVB dan tidak ada boot signature. Stok memiliki footer AVB di akhir partisi. |
| 8 | Konsistensi descriptor AVB `boot` dengan partisi saat ini | FAIL | Digest `boot` di `vbmeta` tidak bisa direproduksi dari `boot_sweet.img`/partisi boot saat ini. Ini bukan kegagalan format UT, tetapi ketidaksesuaian data boot↔vbmeta. |
| 9 | Kebijakan enforcement bootloader | UNKNOWN | Perangkat dalam keadaan unlocked/orange sehingga verifikasi bootloader mungkin tidak aktif, tetapi tidak bisa diasumsikan untuk percobaan berikutnya. |
| 10 | Aplikasi DTBO oleh bootloader terhadap DTB UT | UNKNOWN | Tidak ada log bootloader yang menunjukkan apakah DTBO partition tetap diterapkan ke DTB UT. |
| 11 | Kesiapan untuk pengujian pertama | CONDITIONAL | Tidak ada blocker struktural pada header/ukuran. Ada dua risiko yang belum terverifikasi: AVB enforcement dan DTBO overlay. |

Kesimpulan singkat: **boot.img layak untuk pengujian pertama secara struktural, tetapi bukan `GO` tanpa syarat.** Sebelum percobaan apa pun, risiko AVB dan DTBO pada bagian bawah laporan harus dipahami dan disetujui. Audit ini tidak menyatakan bahwa AVB harus dimatikan.

---

## 2. Inventaris file dan hash

### 2.1 Artifact Ubuntu Touch

Path:

```text
/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051
```

Hash artifact utama:

```text
a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf  boot.img
0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d  Image.gz
75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044  initramfs.cpio.gz
d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d  dtbs/qcom/sm7150-xiaomi-sweet.dtb
```

Ukuran:

```text
16424960 boot.img
14309052 Image.gz
 2018681 initramfs.cpio.gz
   90088 dtbs/qcom/sm7150-xiaomi-sweet.dtb
```

### 2.2 Boot image stok/MIUI

Path:

```text
/storage/emulated/0/Download/boot_sweet.img
```

Hash:

```text
md5:     dbfee80cbd3cb1edb060c21020482262
sha256:  11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
```

Partisi boot aktual dibaca read-only dan identik:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  boot-current.img
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  /storage/emulated/0/Download/boot_sweet.img
```

Artinya file `boot_sweet.img` adalah salinan partisi boot saat ini, bukan sekadar artifact lama. Label “stok” tidak dapat dibuktikan lebih jauh dari data yang ada; ramdisknya tidak mengandung marker Magisk, tetapi digestnya tidak cocok dengan descriptor vbmeta (lihat bagian 6).

### 2.3 Partisi AVB

Hash salinan read-only:

```text
caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae  vbmeta.img
34613fd4e0205ff6e053d24de88d341546f0c260e33f836256236e9d8180ca2b  vbmeta_system.img
fa43239bcee7b97ca62f007cc68487560a39e19f74f3dde7486db3f98df8e471  vbmeta_vendor.img
```

Digest vbmeta dari partisi:

```text
$ avbtool calculate_vbmeta_digest --image vbmeta.img --hash_algorithm sha256
c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018

$ getprop ro.boot.vbmeta.digest
c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018
```

Keduanya cocok.

Properti boot relevan:

```text
ro.boot.flash.locked=0
ro.boot.vbmeta.device_state=unlocked
ro.boot.verifiedbootstate=orange
ro.boot.veritymode=enforcing
ro.boot.vbmeta.size=7488
ro.boot.vbmeta.invalidate_on_error=yes
ro.boot.dtbo_idx=0
ro.boot.dtb_idx=0
ro.boot.hardware=qcom
ro.boot.hwc=GLOBAL
ro.product.device=sweet
ro.product.model=M2101K6G
ro.build.version.release=13
ro.build.version.incremental=V14.0.2.0.TKFIDXM
```

Ukuran partisi aktual:

```text
boot  -> /dev/block/sde49  size=134217728
vbmeta -> /dev/block/sde10 size=131072
dtbo  -> /dev/block/sde45  size=33554432
```

---

## 3. Analisis Android Boot Image Header

Pemeriksaan memakai parser AOSP:

```text
$ unpack_bootimg --boot_img <UT>/boot.img --out unpack-ut
boot magic: ANDROID!
kernel_size: 14309052
kernel load address: 0x00008000
ramdisk size: 2018681
ramdisk load address: 0x01000000
second bootloader size: 0
kernel tags load address: 0x00000100
page size: 4096
os version: 13.0.0
os patch level: 2023-02
boot image header version: 2
product name: sweet
boot header size: 1660
dtb size: 90088
dtb address: 0x0000000001f00000
```

```text
$ unpack_bootimg --boot_img boot_sweet.img --out unpack-stock
boot magic: ANDROID!
kernel_size: 14405656
kernel load address: 0x00008000
ramdisk size: 811008
ramdisk load address: 0x01000000
second bootloader size: 0
kernel tags load address: 0x00000100
page size: 4096
os version: 13.0.0
os patch level: 2023-02
boot image header version: 2
product name:
boot header size: 1660
dtb size: 344721
dtb address: 0x0000000001f00000
```

### 3.1 Tabel perbandingan header

| Field | Ubuntu Touch | Stok/MIUI | Status |
|---|---:|---:|---|
| Magic | `ANDROID!` | `ANDROID!` | PASS |
| Header version | 2 | 2 | PASS |
| Page size | 4096 | 4096 | PASS |
| Header size | 1660 | 1660 | PASS |
| Kernel size | 14.309.052 | 14.405.656 | INFO |
| Kernel address | `0x00008000` | `0x00008000` | PASS |
| Ramdisk size | 2.018.681 | 811.008 | INFO |
| Ramdisk address | `0x01000000` | `0x01000000` | PASS |
| Second size/address | 0 / 0 | 0 / 0 | PASS |
| Tags address | `0x00000100` | `0x00000100` | PASS |
| OS version / patch | 13.0.0 / 2023-02 | 13.0.0 / 2023-02 | PASS |
| Product name | `sweet` | kosong | INFO |
| Recovery DTBO size | 0 | 0 | INFO |
| DTB size | 90.088 | 344.721 | WARNING |
| DTB address | `0x01F00000` | `0x01F00000` | PASS |
| Boot signature | tidak ada (header v2) | tidak ada (header v2) | INFO |
| AVB footer | tidak ada | ada | WARNING |

### 3.2 Offset komponen

Offset dihitung ulang dari header dan divider halaman 4096:

| Komponen | UT offset | UT end | Stok offset | Stok end |
|---|---:|---:|---:|---:|
| Header | 0 | 4096 | 0 | 4096 |
| Kernel | 4096 | 14.313.148 | 4096 | 14.409.752 |
| Ramdisk | 14.315.520 | 16.334.201 | 14.413.824 | 15.224.832 |
| Second | 16.334.848 | 16.334.848 | 15.224.832 | 15.224.832 |
| DTB | 16.334.848 | 16.424.936 | 15.224.832 | 15.569.553 |
| Akhir image (page-aligned) | 16.424.960 | — | 15.572.992 | — |

Pencarian byte mentah mendukung perhitungan ini:

```text
UT:    gzip magic  [4096, 14315520]
       dtb magic   [16334848]
STOCK: gzip magic  [4096, 14413824]
       dtb magic   [15224832]
```

### 3.3 Integritas komponen UT

Komponen yang diekstrak dari `boot.img` identik dengan artifact berdiri sendiri:

```text
0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d  unpack-ut/kernel
0c27c2b296149839348db67516899f27bd0aa68b370094e0e5def1e3f74a966d  Image.gz

75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044  unpack-ut/ramdisk
75a4631e27813c17d7c992d735268d68ecc5d52e8c940ea625e8d6424a6bc044  initramfs.cpio.gz

d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d  unpack-ut/dtb
d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d  dtbs/qcom/sm7150-xiaomi-sweet.dtb
```

Status: **PASS**. Tidak ada ketidaksesuaian antara source artifact dan isi bootimage.

### 3.4 Source generator

File yang relevan:

```text
scripts/make_bootimg.py
scripts/build-all.sh
configs/pins.env
configs/boot/cmdline.txt
```

Nilai pin boot:

```text
BOOT_HEADER_VERSION="2"
BOOT_PAGE_SIZE="4096"
BOOT_BASE="0x00000000"
BOOT_KERNEL_ADDR="0x00008000"
BOOT_RAMDISK_ADDR="0x01000000"
BOOT_SECOND_ADDR="0x00000000"
BOOT_TAGS_ADDR="0x00000100"
BOOT_DTB_ADDR="0x01f00000"
BOOT_OS_VERSION="13.0.0-2023-02"
BOOT_PARTITION_SIZE="100663296"
BOOT_CMDLINE_FILE="configs/boot/cmdline.txt"
```

`scripts/make_bootimg.py` menulis header v2 berukuran 1660 byte, melakukan padding ke 4096, lalu menaruh kernel, ramdisk, dan DTB. Script ini tidak menambahkan footer AVB dan tidak menulis boot signature. Hal itu konsisten dengan hasil inspeksi biner.

Status: **PASS** untuk konsistensi source-generator dengan artifact.

---

## 4. Analisis cmdline

Source:

```text
$ cat configs/boot/cmdline.txt
console=tty0 rw init=/init root=/dev/ram0 rootwait loop.max_part=0 utroot=LABEL=UTROOT:/ubuntu.img utroot_fallback=/dev/mmcblk0p1:/ubuntu.img utroot_fstype=auto utroot_opts=rw androidboot.hardware=qcom androidboot.device=sweet
```

Stok:

```text
androidboot.hardware=qcom androidboot.memcg=1 lpm_levels.sleep_disabled=1 video=vfb:640x400,bpp=32,memsize=3072000 msm_rtb.filter=0x237 service_locator.enable=1 swiotlb=1 androidboot.usbcontroller=a600000.dwc3 loop.max_part=7 buildvariant=user
```

Perbedaan penting:

- UT menambahkan parameter Ubuntu Touch yang memang dibutuhkan initramfs: `init=/init`, `root=/dev/ram0`, `utroot=...`, `utroot_fallback=...`, `utroot_fstype=auto`, `utroot_opts=rw`.
- UT memakai `console=tty0`, sedangkan cmdline stok tidak menentukan `console=`.
- UT memakai `loop.max_part=0`; stok memakai `loop.max_part=7`.
- UT tidak membawa `androidboot.memcg=1`, `lpm_levels.sleep_disabled=1`, `video=vfb:...`, `msm_rtb.filter=...`, `service_locator.enable=1`, `swiotlb=1`, `androidboot.usbcontroller=a600000.dwc3`, dan `buildvariant=user`.

Risiko:

1. Parameter yang hilang mungkin tidak diperlukan pada kernel mainline, tetapi tidak bisa dibuktikan tanpa boot log. Terutama `androidboot.usbcontroller` dan `video=vfb` berpotensi memengaruhi USB dan early framebuffer.
2. `loop.max_part=0` berbeda dengan stok. Jika initramfs bergantung pada partisi loop, nilai ini perlu diverifikasi terhadap implementasi `scripts/initramfs/init`. Audit sebelumnya sudah memverifikasi simulasi `resolve_dev LABEL=UTROOT`, tetapi itu bukan pengujian kernel-boot penuh.

Status: **WARNING**. Ini bukan kerusakan format, tetapi sumber ketidakpastian hardware.

Data tambahan yang dibutuhkan:

- `dmesg` atau serial log dari kernel UT saat boot pertama;
- konfigurasi kernel mainline untuk USB gadget, framebuffer/simple-framebuffer, dan loop;
- konfirmasi bahwa `loop.max_part=0` memang disengaja dan kompatibel dengan `scripts/initramfs/init`.

---

## 5. Analisis DTB dan DTBO

### 5.1 DTB di dalam bootimage

Root DTB UT:

```text
model = "Xiaomi Redmi Note 10 Pro";
compatible = "xiaomi,sweet", "qcom,sm7150";
qcom,msm-id = <0x16d 0x00>;
qcom,board-id = <0x2e 0x00>;
```

Root DTB stok:

```text
model = "Qualcomm Technologies, Inc. SDMMAGPIE SoC";
compatible = "qcom,sdmmagpie";
qcom,msm-id = <0x16d 0x00>;
qcom,board-id = <0x00 0x00>;
```

DTB UT adalah device DTB mandiri untuk `sweet`, sedangkan DTB stok adalah base SoC DTB generik yang dilengkapi DTBO. Ukuran DTS hasil dekompilasi:

```text
121605  ut.dts
460186  stock.dts
```

Jumlah node terbuka juga berbeda jauh:

```text
UT:    726 pattern node-level
STOK: 1105 pattern node-level
```

Status DTB UT sebagai identitas perangkat: **PASS** (`compatible`, `model`, `msm-id`, dan `board-id` sesuai `sweet`).

Status kesamaan dengan DTB stok: **WARNING** karena perbedaan struktur besar dan sangat mungkin bukan sekadar versi kompilator.

### 5.2 DTBO partition

File overlay lokal `/data/data/com.termux/files/usr/tmp/opencode/dtbo-sweet.dts` (352.890 byte, 437 fragmen) menunjukkan:

```text
/dts-v1/;
/plugin/;

/ {
    model = "SWEET";
    compatible = "qcom,sdmmagpie-qrd", "qcom,sdmmagpie", "qcom,qrd";
    qcom,msm-id = <0x16d 0x00>;
    qcom,board-id = <0x2e 0x00>;

    fragment@0 {
        target = <&soc>;
        ...
    };
    ...
};
```

Fragmen menargetkan simbol-simbol seperti:

```text
&soc
&bolero
&sm6150_snd
&slim_aud
&dai_mi2s0
&qupv3_se4_i2c
&tlmm
&pm6150l_gpios
&thermal_zones
&mdss_mdp
```

Pemeriksaan label simbol:

```text
UT:
__symbols__ tidak ditemukan
soc=0 bolero=0 sm6150_snd=0 slim_aud=0 mdss_mdp=0 ...

STOK:
soc=1 bolero=1 sm6150_snd=1 slim_aud=1 mdss_mdp=1 ...
```

Artinya overlay DTBO stok tidak memiliki path/label yang cocok jika diterapkan langsung ke DTB UT. Ada dua kemungkinan:

1. Bootloader melewati overlay karena DTB UT sudah mandiri — ini tidak bermasalah.
2. Bootloader tetap mencoba menerapkan DTBO dan gagal atau menghasilkan DTB rusak — ini berpotensi menyebabkan bootloop atau hang early boot.

Tidak ada data bootstrap/log yang membedakan kedua kemungkinan ini.

Status: **WARNING** untuk konflik struktur, **UNKNOWN** untuk perilaku bootloader.

Data tambahan yang dibutuhkan:

- UART/serial log sebelum kernel memulai;
- dokumentasi atau `fastboot getvar` yang menjelaskan kebijakan DTBO pada `sweet`;
- konfirmasi apakah bootloader memilih DTBO berdasarkan `board-id`, `compatible`, atau indeks saja.

Tidak ada tindakan terhadap partisi `dtbo` yang disarankan dalam audit ini.

---

## 6. Analisis AVB footer, vbmeta, dan descriptor

### 6.1 Footer pada bootimage UT

Pencarian magic:

```text
UT:    AVBf count 0
       AVBT count 0
       ANDROID! count 1 at offset 0
```

`avbtool`:

```text
$ avbtool info_image --image <UT>/boot.img
/data/data/com.termux/files/usr/bin/avbtool: Given image does not look like a vbmeta image.
```

UT `boot.img` juga tidak memiliki `boot_signature_size` karena memakai header v2.

Status: **WARNING**. Format bootimage tetap valid untuk Android header v2, tetapi image tidak membawa AVB footer/signature seperti bootimage stok.

### 6.2 Footer pada boot image stok

```text
$ avbtool info_image --image boot_sweet.img
Footer version:           1.0
Image size:               134217728 bytes
Original image size:      15572992 bytes
VBMeta offset:            15572992
VBMeta size:              896 bytes
--
Algorithm:                NONE
Rollback Index:           0
Flags:                    0
Release String:           'avbtool 1.1.0'
Descriptors:
    Hash descriptor:
      Image Size:            22257664 bytes
      Hash Algorithm:        sha256
      Partition Name:        boot
      Salt:                  a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f
      Digest:                8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
      Flags:                 0
    Prop: com.android.build.boot.fingerprint -> 'Redmi/sweet_id/sweet:13/RKQ1.210614.002/V14.0.2.0.TKFIDXM:user/release-keys'
    Prop: com.android.build.boot.os_version -> '13'
    Prop: com.android.build.boot.security_patch -> '2023-02-01'
```

Catatan penting: file berukuran 134.217.728 byte adalah dump partisi penuh. Footer AVB berada di offset 134.217.664; image boot sebenarnya berakhir pada 15.572.992 byte, sesuai dengan perhitungan offset komponen.

Ada inkonsistensi internal pada data stok: footer menyebut `original_image_size=15572992`, tetapi hash descriptor menyebut `Image Size=22257664`.

Status: **WARNING** untuk inkonsistensi ukuran descriptor, **FAIL** untuk reproduksi digest seperti ditunjukkan berikut.

### 6.3 vbmeta utama

Ringkasan `avbtool info_image --image vbmeta.img`:

```text
Minimum libavb version:   1.0
Header Block:             256 bytes
Authentication Block:     320 bytes
Auxiliary Block:          3904 bytes
Public key (sha1):        b2a02f1e56e366d727a1a8e089762fe0b91bbc84
Algorithm:                SHA256_RSA2048
Rollback Index:           0
Flags:                    0
Rollback Index Location:  0
Release String:           'avbtool 1.2.0'
Descriptors:
    Chain Partition descriptor:
      Partition Name:          vbmeta_system
      Rollback Index Location: 2
      Flags:                   0
    Hash descriptor:
      Image Size:            22257664 bytes
      Hash Algorithm:        sha256
      Partition Name:        boot
      Salt:                  a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f
      Digest:                8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
      Flags:                 0
    Hash descriptor:
      Image Size:            7078877 bytes
      Hash Algorithm:        sha256
      Partition Name:        dtbo
      Salt:                  e720fdba039d4a89b29136e912c99cc4a477de9cce32a058cc5c2ae112ceb429
      Digest:                1cc3dfe2c7ba8aa2f469d1fffcaf0cd20ab95eced833c9c405143d258d6695a8
      Flags:                 0
    Hashtree descriptor:
      Partition Name:        mi_ext
      ...
    Hashtree descriptor:
      Partition Name:        odm
      ...
    Hashtree descriptor:
      Partition Name:        vendor
      ...
```

Interpretasi:

- vbmeta utama masih bertanda tangan dan `Flags: 0`; tidak ada tanda vbmeta “verification disabled”.
- Ada hash descriptor untuk `boot` dan `dtbo`.
- Ada chain descriptor ke `vbmeta_system`.
- Digest vbmeta cocok dengan `ro.boot.vbmeta.digest` seperti ditunjukkan di bagian 2.3.

`vbmeta_system` juga valid dan `Flags: 0`, berisi hashtree descriptor untuk `product`, `system`, dan `system_ext`. `vbmeta_vendor` tidak dikenali sebagai vbmeta image:

```text
$ avbtool info_image --image vbmeta_vendor.img
/data/data/com.termux/files/usr/bin/avbtool: Given image does not look like a vbmeta image.
```

Peran `vbmeta_vendor` tidak bisa ditentukan hanya dari data ini; tidak relevan langsung untuk validasi `boot.img`.

Status: **PASS** untuk struktur dan konsistensi digest vbmeta, **UNKNOWN** untuk peran `vbmeta_vendor`.

### 6.4 Reproduksi digest boot

Algoritma hash descriptor AVB:

```text
SHA256(salt_bytes || image_data[0:image_size])
```

Salt descriptor:

```text
a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f
```

Digest yang diharapkan:

```text
8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
```

Hasil reproduksi:

```text
boot-current.img N=15572992   a4af324abcf823143a4c23b09d9e60c64e555875f7ab0023c4a413e9497d2fa1
boot-current.img N=22257664   a163e636b88ade87ae163ba4b4902f4f26cdbc8b30c3b00c3bac4fd659426de0
boot-current.img N=134217664  2d7094da3a432364da4a6ee4738d7c75d8f5de94e9751afce9d85decd6504b49

UT boot.img N=15572992   9d0e91ab03e790ac0ed489fa6ba2b62b6cabc079c3f338940d7bcd7e66c3c907
UT boot.img N=22257664   eb4420daef92da73dd388de8dcb6e6c6e8f023882cfa9e85e1941169b5446573
UT boot.img N=134217664   eb4420daef92da73dd388de8dcb6e6c6e8f023882cfa9e85e1941169b5446573
```

Tidak ada satu pun yang cocok dengan digest descriptor.

Interpretasi:

- Partisi boot saat ini tidak sesuai dengan hash descriptor di vbmeta utama.
- `boot.img` UT juga tidak akan sesuai dengan descriptor tersebut.
- Namun perangkat saat ini menyala dengan `verifiedbootstate=orange` dan `flash.locked=0`. Itu menunjukkan bootloader unlock berada dalam keadaan yang memungkinkan boot image berbeda dari descriptor, tetapi **tidak membuktikan** bahwa enforcement AVB selalu dinonaktifkan untuk semua percobaan berikutnya.
- `ro.boot.veritymode=enforcing` adalah status dm-verity yang dilaporkan setelah boot; tidak boleh diartikan sebagai bukti bootloader memverifikasi boot image.

Status:

- Konsistensi descriptor↔partisi: **FAIL**.
- Enforcement bootloader: **UNKNOWN**.
- Kebutuhan mengubah vbmeta: **TIDAK DAPAT DISIMPULKAN**. Audit ini tidak merekomendasikan perubahan vbmeta.

Data tambahan yang dibutuhkan:

- boot image stok pristine dari firmware `V14.0.2.0.TKFIDXM` untuk membandingkan digest descriptor;
- log bootloader/UART saat boot normal dan saat boot dengan image tidak cocok;
- `fastboot getvar all` atau dokumentasi bootloader resmi untuk variabel AVB/verified boot.

---

## 7. Risiko bootloop atau penolakan bootloader

| Risiko | Penyebab dari data audit | Kemungkinan gejala | Mitigasi yang belum dilakukan |
|---|---|---|---|
| Penolakan bootloader karena AVB | vbmeta utama `Flags: 0`, memiliki hash descriptor `boot`; UT boot tidak cocok dan tidak punya footer | Fastboot/bootloader error, tidak masuk kernel | Jangan mengubah vbmeta hanya karena audit ini; kumpulkan log bootloader dulu. |
| Bootloop/hang karena DTBO | DTBO stok menargetkan `qcom,sdmmagpie` dan simbol yang tidak ada di DTB UT | Hang early boot, panel mati, driver gagal probe | Verifikasi apakah bootloader menerapkan DTBO ke DTB UT dari log; jangan menulis partisi `dtbo`. |
| Boot loop karena hardware cmdline | Parameter Qualcomm/MIUI hilang pada cmdline UT | USB/ADB tidak muncul, framebuffer tidak aktif, sleep abnormal | Kumpulkan `dmesg`/serial log; periksa konfigurasi kernel mainline. |
| Rootfs tidak mount | Di luar cakupan audit AVB, tetapi simulasi blkid sudah lolos pada tahap sebelumnya | Init gagal, drop ke shell/reboot | Sudah diverifikasi statis; perlu boot test nyata. |
| Kelebihan ukuran | Tidak ada: 16.424.960 < 100.663.296 < 134.217.728 | Tidak aplikabel | Tidak diperlukan. |

Risiko paling signifikan bukan format header, melainkan kebijakan bootloader terhadap AVB dan DTBO yang belum teramati secara langsung.

---

## 8. Ukuran partisi dan batas boot.img

Data:

```text
biner UT boot.img              = 16424960 byte
BOOT_PARTITION_SIZE (pin)      = 100663296 byte (96 MiB)
blockdev /dev/block/by-name/boot = 134217728 byte (128 MiB)
boot_sweet.img (dump)          = 134217728 byte
AVB original image size (stok)= 15572992 byte
```

Perhitungan:

```text
16424960 < 100663296        PASS, margin 84238496 byte
16424960 < 134217728        PASS, margin 117792768 byte
```

Status: **PASS**. Tidak ada risiko overflow partisi.

---

## 9. Keputusan akhir

### Apakah `boot.img` layak untuk pengujian pertama?

**Ya, secara struktural dan bersyarat (CONDITIONAL GO).**

Alasan:

1. Header Android boot v2 terbaca benar oleh parser AOSP.
2. Page size, alamat kernel/ramdisk/tags/DTB, dan `os_version` sesuai dengan boot stok.
3. Kernel, ramdisk, dan DTB di dalam bootimage identik dengan artifact yang sudah diverifikasi sebelumnya.
4. Ukuran image jauh di bawah batas partisi aktual maupun batas build.
5. Tidak ada perubahan source atau artifact selama audit ini.

Namun, pengujian pertama **tidak boleh dianggap aman tanpa menyampaikan dua risiko berikut**:

- AVB: vbmeta masih aktif dengan descriptor `boot`, sementara UT boot tidak cocok dengan descriptor dan tidak memiliki footer. Status enforcement bootloader masih UNKNOWN.
- DTBO: overlay stok tidak kompatibel secara struktural dengan DTB UT; apakah bootloader tetap menerapkannya masih UNKNOWN.

Rekomendasi audit: kumpulkan log bootloader/kernel saat pengujian pertama sebelum mengambil keputusan apa pun tentang vbmeta atau DTBO. Jangan melakukan flashing, menulis partisi, atau mengubah vbmeta/DTBO berdasarkan laporan ini saja.

### Status akhir

```text
Format boot.img:        PASS
Ukuran:                 PASS
Integritas artifact:    PASS
AVB data consistency:   FAIL (boot partition saat ini vs vbmeta descriptor)
AVB enforcement:        UNKNOWN
DTBO compatibility:     WARNING / UNKNOWN
Kesiapan pengujian:     CONDITIONAL GO, bukan unconditional GO
```

Laporan ini dibuat tanpa commit dan tanpa push. Persetujuan diperlukan sebelum file laporan ini di-commit dan di-push ke branch `main`.
