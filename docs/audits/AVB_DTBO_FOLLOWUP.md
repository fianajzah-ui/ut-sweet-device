# Tahap 4 — Tindak lanjut Audit AVB dan DTBO Ubuntu Touch `sweet`

Tanggal audit: 2026-11-29

Baseline repository: `4ff4564cb4556573c8590b2f9a6bd08b7497508c` (`main`, sudah berisi laporan Tahap 3).

## Ruang lingkup dan batasan

Audit tahap ini hanya membaca dan menghitung ulang data yang sudah ada di perangkat serta salinan sementara di luar repository:

- `docs/audits/AVB_BOOT_AUDIT.md` sebagai baseline Tahap 3;
- partisi `boot`, `vbmeta`, `vbmeta_system`, `vbmeta_vendor`, dan `dtbo` melalui `/dev/block/by-name/...` dengan `su -c dd` / `su -c sha256sum` **read-only**;
- salinan partisi di `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/`;
- salinan kerja Tahap 4 di `/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/`;
- artifact boot Ubuntu Touch lokal di
  `/data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-220d33785f4c33a95974a83f804c92214bd5b051`;
- dokumentasi AOSP AVB dan `avbtool` lokal `/data/data/com.termux/files/usr/bin/avbtool`.

Tidak ada flash, penulisan partisi, perubahan `vbmeta`, `dtbo`, `boot`, source, artifact build, commit, atau push yang dilakukan. Tidak ada `ubuntu.img` atau image besar lain yang diunggah. Semua file yang dibuat hanya berada di direktori sementara `/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/`.

Laporan ini sengaja **tidak** menyimpulkan bahwa AVB harus dimatikan, dan **tidak** merekomendasikan flashing sebelum risiko di bawah dipahami dan disetujui.

---

## 1. Ringkasan PASS / WARNING / FAIL / UNKNOWN

| # | Temuan | Status | Ringkasan |
|---|---|---|---|
| 1 | Footer AVB pada partisi `boot` saat ini | PASS | Footer `AVBf` v1.0 terbaca ulang; field `original_image_size`, `vbmeta_offset`, dan `vbmeta_size` konsisten secara struktural. |
| 2 | Hubungan footer vs hash descriptor `boot` | WARNING | `original_image_size=15572992`, tetapi hash descriptor `Image Size=22257664`. Keduanya bukan field yang sama; namun selisihnya menunjukkan metadata stok tidak konsisten untuk image yang sama. |
| 3 | Cakupan dump `boot` | PASS | Dump 134.217.728 byte mencakup rentang descriptor 22.257.664 byte, jadi mismatch digest bukan karena dump terpotong. |
| 4 | Reproduksi digest `boot` | FAIL | `SHA256(salt || boot[0:22257664])` tidak sama dengan digest descriptor. Juga tidak cocok untuk `15572992` maupun `134217664` byte. |
| 5 | Struktur vbmeta utama dan chain | PASS | `vbmeta` utama valid, `SHA256_RSA2048`, `Flags: 0`, chain ke `vbmeta_system`; digest vbmeta gabungan cocok dengan `/proc/cmdline`. |
| 6 | Makna `vbmeta.size=7488` | PASS | Bukan ukuran vbmeta utama saja: `4480` (utama) + `3008` (`vbmeta_system`) = `7488`. |
| 7 | Makna `verifiedbootstate=orange`, `flash.locked=0`, `veritymode=enforcing`, `Flags=0` | WARNING | Keempatnya berbeda lapisan. Orange/unlocked tidak membuktikan AVB “disable”, enforcing bukan bukti bootloader memverifikasi `boot.img`, `Flags=0` hanya berarti bit disable tidak disetel. |
| 8 | Kebijakan enforcement bootloader untuk boot berikutnya | UNKNOWN | Tidak ada log bootloader/getvar yang menunjukkan apakah error verifikasi akan diabaikan atau fatal. |
| 9 | Format tabel DTBO partisi | PASS | Header DTBO big-endian valid: 1 entry, `dt_size=214242`, `dt_offset=64`, FDT magic benar. |
| 10 | `dtbo_idx=0` vs DTBO entry | PASS / UNKNOWN | Entry yang ada adalah indeks 0 dan prop `ro.boot.dtbo_idx=0`; ini konsisten, tetapi tidak membuktikan cara bootloader memilih/menerapkan entry. |
| 11 | Identitas `qcom,msm-id` / `qcom,board-id` DTBO | PASS | DTBO dan DTB UT sama-sama `msm-id <0x16d 0x00>` dan `board-id <0x2e 0x00>`. |
| 12 | Kompatibilitas struktural overlay DTBO terhadap DTB UT | WARNING | DTB UT tidak punya `/__symbols__`; overlay memakai 87 target berbasis label dan 137 label fixup. `fdtoverlay` gagal dengan `FDT_ERR_BADOVERLAY`. |
| 13 | Reproduksi digest `dtbo` | FAIL | `SHA256(salt || dtbo[0:7078877])` tidak sama dengan digest descriptor; varian FDT-only dan header+FDT juga tidak cocok. |
| 14 | Aplikasi DTBO oleh bootloader saat boot nyata | UNKNOWN | Tidak ada serial log/bootloader log yang membedakan “diabaikan” vs “diterapkan dan gagal”. |
| 15 | Verifikasi tanda tangan vbmeta offline | UNKNOWN | Tidak tersedia `openssl` dan tidak ada public key OEM yang dipercaya; hanya struktur dan digest yang diverifikasi. |
| 16 | Kesiapan akhir | CONDITIONAL | Kesimpulan Tahap 3 tetap berlaku: layak secara struktural, tetapi bukan `GO` tanpa syarat. Tidak ada blocker baru yang terbukti, namun dua ketidakpastian utama tetap ada. |

---

## 2. Inventaris dan hash yang dipakai

### 2.1 Partisi aktif

```text
$ su -c 'blockdev --getsize64 /dev/block/by-name/boot'
134217728

$ su -c 'blockdev --getsize64 /dev/block/by-name/vbmeta'
131072

$ su -c 'blockdev --getsize64 /dev/block/by-name/dtbo'
33554432
```

Nilai final yang terpakai dalam audit:

```text
boot   -> /dev/block/sde49  size=134217728
vbmeta -> /dev/block/sde10  size=131072
dtbo   -> /dev/block/sde45  size=33554432
```

Hash partisi aktif:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  /dev/block/by-name/boot
caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae  /dev/block/by-name/vbmeta
f46c9e6bbb153139aac85ce7d40203383e356f5da68e71da92b0023e38002822  /dev/block/by-name/dtbo
```

Salinan Tahap 3 yang dipakai kembali:

```text
11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5  part/boot-current.img
caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae  part/vbmeta.img
```

Salinan Tahap 4:

```text
2ea02d46c109a4d490aec183ff73cebc67863144fb41a10672e07202ee8e7d73  dtbo-first7078877.bin
595a2d667905c5904f35f1494d3f68e84c692c514d1d3fd7e65d60e85a41b67a  dtbo-entry0.dtb
11c94101e436bb68e736f64800357e8ccd488cbb03e612e131bcaa6f47812411  dtbo-entry0.dts
```

Artifact UT yang diaudit ulang:

```text
a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf  boot.img
d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d  dtbs/qcom/sm7150-xiaomi-sweet.dtb
```

### 2.2 Kondisi repository saat audit dimulai

```text
$ git rev-parse HEAD
4ff4564cb4556573c8590b2f9a6bd08b7497508c

$ git status --porcelain=v1 --untracked-files=all
( Kosong )

$ git diff --stat
( Kosong )
```

Laporan ini dibuat sebagai file baru dan sengaja dibiarkan belum di-commit serta belum di-push.

---

## 3. Metode reproduksi digest AVB

Metode ini dipakai ulang secara independen, bukan hanya mempercayai keluaran `avbtool`.

Sumber implementasi lokal:

```text
$ grep -nE "hashlib\.new|ha\.update" /data/data/com.termux/files/usr/bin/avbtool | head
2099:    ha = hashlib.new(self.hash_algorithm)
2100:    ha.update(self.salt)
2101:    ha.update(data)
```

Artinya hash descriptor AVB dihitung sebagai:

```text
SHA<algo>(salt_bytes || image_data[0:image_size])
```

dengan `image_size` berasal dari descriptor, bukan dari footer dan bukan dari ukuran partisi.

Snippet reproduksi yang dipakai:

```python
import hashlib

def avb_hash(salt_hex, algo, data, image_size):
    ha = hashlib.new(algo)
    ha.update(bytes.fromhex(salt_hex))
    ha.update(data[:image_size])
    return ha.digest()
```

Untuk descriptor yang memuat dua partition hash (`boot`, `dtbo`), descriptor diambil dari auxiliary block vbmeta utama dengan `avbtool` lokal:

```python
import importlib.util, importlib.machinery
loader = importlib.machinery.SourceFileLoader('avbtool_local', '/data/data/com.termux/files/usr/bin/avbtool')
spec = importlib.util.spec_from_loader('avbtool_local', loader)
avb = importlib.util.module_from_spec(spec)
loader.exec_module(avb)

blob = open('part/vbmeta.img','rb').read()
h = avb.AvbVBMetaHeader(blob[:256])
main = blob[:256 + h.authentication_data_block_size + h.auxiliary_data_block_size]
aux = main[256 + h.authentication_data_block_size:
           256 + h.authentication_data_block_size + h.auxiliary_data_block_size]
descs = avb.parse_descriptors(aux[h.descriptors_offset:
                                  h.descriptors_offset + h.descriptors_size])
```

Status metode: **PASS**. Metode ini sesuai dengan implementasi `avbtool` lokal dan dokumentasi AOSP.

---

## 4. AVB footer boot: field yang dibaca ulang

### 4.1 Footer

Footer berada 64 byte terakhir partisi boot:

```text
$ su -c 'dd if=/dev/block/by-name/boot iflag=skip_bytes,count_bytes skip=134217664 count=64 status=none' | xxd -g4
00000000: 41564266 00000001 00000000 00000000  AVBf............
00000010: 00eda000 00000000 00eda000 00000000  ................
00000020: 00000380 00000000 00000000 00000000  ................
00000030: 00000000 00000000 00000000 00000000  ................
```

Dekode:

```text
magic                 = AVBf
version               = 1.0
original_image_size   = 0x00eda000 = 15572992
vbmeta_offset         = 0x00eda000 = 15572992
vbmeta_size           = 0x00000380 = 896
footer offset         = 134217728 - 64 = 134217664
```

`avbtool info_image --image boot-current.img` menunjukkan hal yang sama:

```text
Footer version:           1.0
Image size:               134217728 bytes
Original image size:      15572992 bytes
VBMeta offset:            15572992
VBMeta size:              896 bytes
```

Status footer: **PASS**.

### 4.2 Hubungan ke layout boot image stok

`unpack_bootimg --boot_img boot_sweet.img --format info` menunjukkan:

```text
kernel_size: 14405656
ramdisk size: 811008
dtb size: 344721
page size: 4096
boot image header version: 2
boot header size: 1660
```

Perhitungan padding 4096:

```text
header   -> akhir page pertama        = 4096
kernel   -> 4096 + 14405656           -> 14413824
ramdisk  -> 14413824 + 811008         -> 15224832
DTB      -> 15224832 + 344721         -> 15572992
```

Jadi `original_image_size=15572992` benar-benar sesuai akhir komponen boot image stok yang ter-page-align.

### 4.3 Hubungan dengan hash descriptor `boot`

Hash descriptor di vbmeta utama dan di embedded vbmeta menyatakan:

```text
Image Size:      22257664 bytes
Hash Algorithm:  sha256
Salt:            a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f
Digest:          8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
```

Perbandingan ukuran:

```text
footer original_image_size       = 15572992
hash descriptor image_size       = 22257664
selisih                          =  6684672
vbmeta_offset                    = 15572992
vbmeta_size                      =      896
akhir embedded vbmeta            = 15573888
footer start                     = 134217664
padding antara vbmeta dan footer = 118643776
```

Interpretasi yang benar:

- `original_image_size` adalah ukuran image boot “asli” sebelum vbmeta ditaruh di dalam partisi.
- `vbmeta_offset` / `vbmeta_size` menunjukkan lokasi blob vbmeta yang disisipkan di dalam partisi boot.
- `image_size` pada hash descriptor adalah jumlah byte dari awal partisi yang dimasukkan ke hash AVB. Ini **bukan** sinonim dengan `original_image_size`.
- Pada image yang benar-benar konsisten, descriptor `image_size` biasanya sama dengan `original_image_size`. Pada dump ini tidak sama, sehingga metadata stok yang tersedia tidak konsisten untuk satu image yang sama.

Kemungkinan penyebab (belum bisa dibedakan dengan data yang ada):

1. `vbmeta` berasal dari build/OTA yang berbeda dengan isi partisi `boot` saat ini.
2. Hash descriptor tidak diperbarui saat footer/vbmeta disisipkan atau saat partisi di-resize.
3. Partisi `boot` saat ini bukan pristine image yang diharapkan descriptor tersebut.

Yang **tidak** bisa disimpulkan: bahwa perangkat “rusak”, bahwa ada tampering, atau bahwa AVB harus dinonaktifkan.

Status hubungan metadata: **WARNING**. Status konsistensi digest: **FAIL** (bagian 6).

---

## 5. vbmeta utama, vbmeta_system, dan `vbmeta.size=7488`

### 5.1 Struktur vbmeta utama

Ringkasan parser:

```text
Minimum libavb version:   1.0
Header Block:             256 bytes
Authentication Block:     320 bytes
Auxiliary Block:          3904 bytes
Algorithm:                SHA256_RSA2048
Rollback Index:           0
Flags:                    0
Rollback Index Location:  0
Release String:           'avbtool 1.2.0'
```

Descriptors:

```text
Chain partition: vbmeta_system, rollback_index_location=2,
                 public_key_sha256=c5d3c71bc70d58e3e0409ca9d9b34c0dbac1d2f09a5de948a4b8f090f1926965,
                 flags=0

Hash descriptor: boot, image_size=22257664, sha256, flags=0
Hash descriptor: dtbo, image_size=7078877,  sha256, flags=0

Hashtree descriptor: mi_ext,  image_size=262144,    sha256, flags=0
Hashtree descriptor: odm,     image_size=1384448,   sha1,   flags=0
Hashtree descriptor: vendor,  image_size=1472798720, sha1,  flags=0
```

`vbmeta_vendor` tetap tidak dikenali sebagai vbmeta image:

```text
$ avbtool info_image --image vbmeta_vendor.img
Given image does not look like a vbmeta image.
```

Status struktur: **PASS**. Peran `vbmeta_vendor`: **UNKNOWN**.

### 5.2 Kenapa cmdline menyebut 7488

Dokumentasi AOSP menyatakan `androidboot.vbmeta.size` adalah **total ukuran semua vbmeta struct** yang dipakai, termasuk root dan chained vbmeta. Kode AOSP menjumlahkan `slot_data->vbmeta_images[n].vbmeta_size`.

Perhitungan lokal:

```text
vbmeta utama       = 256 + 320 + 3904 = 4480 byte
vbmeta_system      = 256 + 320 + 2432 = 3008 byte
total              = 4480 + 3008      = 7488 byte
```

Digest:

```text
$ cd part
$ avbtool calculate_vbmeta_digest --image vbmeta.img --hash_algorithm sha256
c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018

$ getprop ro.boot.vbmeta.digest
c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018
```

Perhitungan manual:

```text
sha256(vbmeta_utama)              = df680c0c25f8a39078717a2798ade0f02467879d28ebc23a64bae9b0374f8dc4
sha256(vbmeta_utama || system)    = c44f0d0407bf9cc00cdab18a6284f5bfafd88b536ff5472a4c7bd06761134018
```

Jadi `7488` bukan kontradiksi dengan header utama `4480`, dan digest di cmdline bukan sekadar hash file `vbmeta.img` tunggal. Ini adalah koreksi terhadap pembacaan Tahap 3 yang berhenti pada angka `4480`.

Status: **PASS**.

### 5.3 Arti empat status yang sering tertukar

| Sinyal | Nilai | Arti sebenarnya | Tidak berarti |
|---|---|---|---|
| `androidboot.verifiedbootstate` | `orange` | Bootloader melaporkan device dalam keadaan **UNLOCKED** (AOSP boot-flow: orange untuk unlocked). | Bukan bukti verifikasi gagal, bukan pula bukti verifikasi selalu dilewati untuk boot berikutnya. |
| `ro.boot.flash.locked` | `0` | Properti bootloader bahwa flash lock tidak aktif; mendukung status unlocked. | Bukan daftar kebijakan AVB, bukan jaminan semua error verifikasi non-fatal dalam semua skenario. |
| `androidboot.veritymode` | `enforcing` | Mode penanganan error dm-verity di HLOS. Bersama `invalidate_on_error=yes` ini memetakan ke `RESTART_AND_INVALIDATE` pada tabel AOSP AVB. | Bukan bukti bootloader successfully memverifikasi `boot.img`. |
| `vbmeta Flags` | `0` | Bit `HASHTREE_DISABLED` (bit 0) dan `VERIFICATION_DISABLED` (bit 1) tidak disetel di vbmeta header tersebut. | Bukan “AVB mati”, bukan pula pernyataan bahwa bootloader tidak menjalankan AVB. |

Rujukan konsep AOSP:

- `verifiedbootstate=orange` ↔ perangkat `UNLOCKED`.
- Pada mode `UNLOCKED`, AVB dapat memperlakukan verification errors sebagai non-fatal bila bootloader memanggil `avb_slot_verify()` dengan `AVB_SLOT_VERIFY_FLAGS_ALLOW_VERIFICATION_ERROR`.
- Namun implementasi bootloader tetap menentukan apakah flag itu dipakai, slot mana yang dipilih, dan error mana yang dianggap fatal. Itu tidak terlihat dari data statis di sini.

Status interpretasi: **WARNING**. Status kebijakan aktual: **UNKNOWN**.

### 5.4 Verifikasi tanda tangan offline

Tidak dilakukan verifikasi kriptografis tanda tangan vbmeta terhadap public key OEM karena:

- `openssl` tidak tersedia di lingkungan (`FileNotFoundError`);
- public key root OEM yang dipercaya tidak tersedia sebagai file lokal;
- yang terbukti hanyalah struktur header, chain descriptor, dan digest vbmeta yang cocok dengan cmdline.

Status: **UNKNOWN**.

---

## 6. Reproduksi digest hash descriptor

### 6.1 `boot`

Data:

```text
descriptor image_size = 22257664
salt                  = a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f
expected digest       = 8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
dump length           = 134217728
covers descriptor     = True
```

Hasil:

```text
N=15572992   computed=a4af324abcf823143a4c23b09d9e60c64e555875f7ab0023c4a413e9497d2fa1  match=False
N=22257664   computed=a163e636b88ade87ae163ba4b4902f4f26cdbc8b30c3b00c3bac4fd659426de0  match=False
N=134217664  computed=2d7094da3a432364da4a6ee4738d7c75d8f5de94e9751afce9d85decd6504b49  match=False
```

Status: **FAIL** untuk konsistensi descriptor↔partisi boot saat ini.

Catatan penting:

- UT `boot.img` juga tidak akan cocok dengan descriptor ini; ukurannya 16.424.960 byte dan tidak memiliki footer AVB.
- Kegagalan ini **tidak** membuktikan bahwa boot akan ditolak. Perangkat saat ini menyala dalam keadaan unlocked/orange meskipun descriptor boot tidak cocok. Itu menunjukkan toleransi dalam keadaan tertentu, bukan jaminan untuk semua boot berikutnya.

### 6.2 `dtbo`

Data:

```text
descriptor image_size = 7078877
salt                  = e720fdba039d4a89b29136e912c99cc4a477de9cce32a058cc5c2ae112ceb429
expected digest       = 1cc3dfe2c7ba8aa2f469d1fffcaf0cd20ab95eced833c9c405143d258d6695a8
local bytes           = 7078877
covers descriptor     = True
sha256(local bytes)   = 2ea02d46c109a4d490aec183ff73cebc67863144fb41a10672e07202ee8e7d73
```

Hasil:

```text
FDT only (offset 64..214305)   n=214242   computed=9166fe9e2cbc332e7d0b03240e40ce56a4139a92acb5ae91791c03ac88708521  match=False
table header + entry + FDT     n=214306   computed=b393c16ec3f08820dce5a9287ed4be2b2955691f0be90b77ab5d5166387d4b28  match=False
descriptor range               n=7078877  computed=0357b8df59e948e775f12d92cdb0bb17696fbbc757f79162cbb792713e548b70  match=False
```

Status: **FAIL** untuk konsistensi descriptor↔partisi `dtbo` saat ini.

Karena:

- hash rentang penuh descriptor sudah dihitung dan tetap tidak cocok;
- hash hanya FDT dan hash header+FDT juga tidak cocok;

maka mismatch ini bukan sekadar salah memilih antara “FDT saja” dan “tabel + FDT”. Data `dtbo` aktif memang tidak sesuai dengan descriptor di vbmeta yang ada.

### 6.3 Penyebab mismatch yang memungkinkan

Data yang ada mendukung daftar ini, tetapi belum bisa memilih satu:

1. Partisi `boot` dan/atau `dtbo` saat ini bukan image pristine yang dipakai saat vbmeta dibuat.
2. vbmeta berasal dari build firmware lain. Bukti tidak langsung: fingerprint saat ini
   `Redmi/sweet_id/sweet:13/TKQ1.221013.002/V14.0.2.0.TKFIDXM:user/release-keys`,
   sedangkan prop dalam vbmeta boot menyebut build id `RKQ1.210614.002` dengan versi MIUI yang sama.
3. Descriptor stale setelah OTA/resize partisi; ditunjukkan oleh ketidaksesuaian `original_image_size` vs `image_size` pada boot.
4. Dump partition benar, tetapi metadata AVB sudah tidak menggambarkannya.

Tidak ada bukti untuk menyatakan tampering, korupsi fisik, atau keharusan mematikan AVB.

---

## 7. DTBO: format, metadata, dan indeks

### 7.1 Header tabel

`mkdtimg` tidak tersedia, jadi header diparse manual dari `dtbo-first7078877.bin`.

```text
$ su -c 'dd if=/dev/block/by-name/dtbo iflag=count_bytes count=7078877 status=none' > dtbo-first7078877.bin
$ xxd -g4 -l 96 dtbo-first7078877.bin
00000000: d7b7ab1e 00034522 00000020 00000020
00000010: 00000001 00000020 00001000 00000000
00000020: 000344e2 00000040 00000000 00000000
00000030: 00000000 00000000 00000000 00000000
00000040: d00dfeed 000344e2 ...
```

Field tabel DTBO disimpan big-endian:

```text
magic             = 0xd7b7ab1e
total_size        = 214306
header_size       = 32
dt_entry_size     = 32
dt_entry_count    = 1
dt_entries_offset = 32
page_size         = 4096
version           = 0
```

Entry indeks 0:

```text
dt_size  = 214242 (0x000344e2)
dt_offset= 64      (0x00000040)
id       = 0
rev      = 0
flags    = 0
custom   = 0, 0, 0
```

FDT dimulai tepat di offset 64 dengan magic `d00dfeed`.

Koreksi terhadap catatan kerja sementara: pembacaan awal dengan endianness salah sempat menghasilkan angka `total_size=214050` dan `dt_size=214050`. Angka itu **tidak dipakai**; nilai final adalah `total_size=214306` dan `dt_size=214242`.

Status format: **PASS**.

### 7.2 Entry 0 dan `dtbo_idx=0`

```text
$ getprop ro.boot.dtbo_idx
0

$ getprop ro.boot.dtb_idx
0
```

Fakta:

- tabel hanya memiliki satu entry, yaitu indeks 0;
- properti bootloader melaporkan `dtbo_idx=0`.

Ini konsisten. Namun tidak bisa dibuktikan apakah bootloader:

1. benar-benar memilih entry 0 dari tabel ini;
2. hanya memakai nilai default 0;
3. menerapkan entry itu ke DTB yang memuat UT atau ke DTB lain.

Status konsistensi angka: **PASS**. Status perilaku bootloader: **UNKNOWN**.

### 7.3 Identitas DTBO

Hasil dekompilasi entry 0:

```text
$ su -c 'dd if=/dev/block/by-name/dtbo iflag=skip_bytes,count_bytes skip=64 count=214242 status=none' > dtbo-entry0.dtb
$ dtc -I dtb -O dts -o dtbo-entry0.dts dtbo-entry0.dtb
```

Root DTS:

```text
/dts-v1/;
/plugin/;

/ {
    model = "SWEET";
    compatible = "qcom,sdmmagpie-qrd", "qcom,sdmmagpie", "qcom,qrd";
    qcom,msm-id = <0x16d 0x00>;
    qcom,board-id = <0x2e 0x00>;
    ...
};
```

Perbandingan identitas:

| Sumber | `compatible` | `msm-id` | `board-id` |
|---|---|---|---|
| DTBO entry 0 | `qcom,sdmmagpie-qrd`, `qcom,sdmmagpie`, `qcom,qrd` | `<0x16d 0x00>` | `<0x2e 0x00>` |
| DTB UT | `xiaomi,sweet`, `qcom,sm7150` | `<0x16d 0x00>` | `<0x2e 0x00>` |
| DTB base stok | `qcom,sdmmagpie` | `<0x16d 0x00>` | `<0x00 0x00>` |

Fakta penting: `msm-id` dan `board-id` DTBO cocok dengan DTB UT. Jadi pernyataan Tahap 3 bahwa overlay “menargetkan `qcom,sdmmagpie` sementara UT adalah `xiaomi,sweet`” terlalu menyederhanakan. Yang lebih tepat:

- ID perangkat cocok;
- string `compatible` root berbeda;
- kompatibilitas struktural overlay ditentukan oleh target path/label dan fixup, bukan oleh `msm-id` saja.

Status identitas ID: **PASS**. Status kompatibilitas struktural: **WARNING**.

### 7.4 Fragmen, target, dan fixup

Statistik dari `dtbo-entry0.dts`:

```text
top-level fragment@N nodes : 106
target = <&label> refs      : 87
target-path refs            : 0
__overlay__ occurrences     : 412
all fragment@ mentions      : 437
distinct __fixups__ labels  : 137
```

Contoh target yang dipakai:

```text
&soc
&mdss_mdp
&tlmm
&sm6150_snd
&sde_dp
&pm6150l_gpios
&bolero
&slim_aud
&qupv3_se4_i2c
&thermal_zones
```

Contoh label dalam `__fixups__`:

```text
soc
lpass_core_hw_vote
bolero
L10A
...
```

Pemeriksaan simbol:

```text
$ for f in stock.dtb ut.dtb dtbo-entry0.dtb; do strings "$f" | grep -c '^__symbols__$'; done
stock.dtb        : 1
ut.dtb           : 0
dtbo-entry0.dtb  : 1
```

DTB UT tidak memiliki simbol `soc`, `bolero`, `mdss_mdp`, dan lain-lain yang dibutuhkan overlay.

Uji offline dengan `fdtoverlay` pada salinan sementara (tidak menyentuh partisi):

```text
$ fdtoverlay -i unpack-ut/dtb -o ut-plus-stock-overlay.dtb -v dtbo-entry0.dtb 2>&1 | head
Failed to apply 'dtbo-entry0.dtb': FDT_ERR_BADOVERLAY
base blob does not have a '/__symbols__' node, make sure you have compiled the base blob with '-@' option

$ fdtoverlay -i unpack-stock/dtb -o stock-plus-stock-overlay.dtb -v dtbo-entry0.dtb 2>&1 | head
Failed to apply 'dtbo-entry0.dtb': FDT_ERR_BADOVERLAY
```

Catatan kontrol: DTB base stok memang memiliki `/__symbols__`, tetapi uji kontrol juga gagal. Jadi kegagalan pada DTB UT tidak boleh diartikan sebagai “DTB stok pasti kompatibel”. Kesimpulan yang aman hanyalah: overlay ini **tidak terverifikasi dapat diterapkan** oleh `fdtoverlay` offline ke DTB UT yang akan dipakai UT boot image.

Status kompatibilitas struktural: **WARNING**. Status aplikasi oleh bootloader: **UNKNOWN**.

---

## 8. Koreksi terhadap laporan Tahap 3

| Tahap 3 | Koreksi / penajaman Tahap 4 |
|---|---|
| “Keadaan unlocked/orange sehingga verifikasi bootloader mungkin tidak aktif.” | Orange/unlocked berarti verification errors dapat tidak fatal jika bootloader memakai flag AVB yang sesuai. Itu tidak membuktikan AVB tidak dijalankan atau bahwa error selalu diabaikan pada boot berikutnya. |
| “DTBO menargetkan `qcom,sdmmagpie`, UT `xiaomi,sweet`/`qcom,sm7150`.” | `qcom,msm-id` dan `qcom,board-id` justru cocok. Yang bermasalah adalah target label/`__symbols__`/fixup dan fakta bahwa `fdtoverlay` gagal, bukan sekadar string `compatible`. |
| “`vbmeta.size=7488` vs header `4480` tidak dijelaskan.” | `7488 = 4480 + 3008` (vbmeta utama + `vbmeta_system`), sesuai definisi AOSP bahwa digest/size mencakup semua vbmeta struct. |
| “`veritymode=enforcing` bukan bukti bootloader memverifikasi boot image.” | Dipertahankan dan diperkuat: `enforcing` adalah mode dm-verity HLOS; bersama `invalidate_on_error=yes` itu memetakan ke `RESTART_AND_INVALIDATE`, bukan ke verifikasi boot oleh bootloader. |
| “`Flags: 0` berarti tidak ada vbmeta verification disabled.” | Diperjelas: bit 0 = `HASHTREE_DISABLED`, bit 1 = `VERIFICATION_DISABLED`. Nilai 0 berarti keduanya tidak disetel; bukan berarti AVB dimatikan oleh bootloader. |
| “Footer `original_image_size` vs descriptor `Image Size` inkonsisten.” | Diperjelas: keduanya berbeda konsep. Descriptor `image_size` adalah panjang input hash; footer `original_image_size` adalah ukuran image sebelum vbmeta disisipkan. Ketidaksamaannya tetap nyata dan menjadi indikasi metadata tidak searah. |

---

## 9. Risiko nyata untuk boot pertama

| Risiko | Bukti dari audit | Gejala yang mungkin | Status |
|---|---|---|---|
| Bootloader menolak `boot.img` UT karena AVB | vbmeta memiliki descriptor `boot`, UT boot tidak punya footer dan tidak cocok dengan descriptor; enforcement policy belum teramati | Error bootloader, reboot ke fastboot, tidak masuk kernel | UNKNOWN |
| Boot lolos karena kebijakan unlocked, tetapi bukan karena image tervalidasi | `orange`, `flash.locked=0`, digest mismatch secara bersamaan | Boot masuk kernel, tetapi jangan dianggap sebagai bukti integritas boot image | WARNING |
| DTBO diterapkan ke DTB UT dan gagal | `fdtoverlay` gagal, DTB UT tanpa `__symbols__`, 137 fixup labels | Hang early boot, panel mati, driver gagal probe | UNKNOWN |
| DTBO diabaikan bootloader | DTB UT sudah mandiri; tidak ada log yang memastikan | Kemungkinan baik, tetapi belum terbukti | UNKNOWN |
| Hilangnya perangkat input/USB/framebuffer | Sudah dibahas Tahap 3: cmdline UT menghilangkan parameter Qualcomm/MIUI | ADB tidak muncul, tanpa console, sleep abnormal | WARNING |
| Salah tindakan mitigasi | Tidak ada bukti bahwa menulis vbmeta/DTBO diperlukan | Bisa merusak keadaan yang sekarang sudah bisa boot | WARNING |

Risiko paling penting tetap dua hal: **kebijakan AVB bootloader** dan **perlakuan bootloader terhadap DTBO**. Keduanya belum bisa diputuskan dari data read-only.

---

## 10. Data yang masih dibutuhkan

1. Serial/UART log bootloader sebelum kernel UT mulai, terutama baris AVB/slot/DTBO.
2. `fastboot getvar all` atau dokumentasi bootloader resmi `sweet` tentang kebijakan AVB/unlocked.
3. Firmware pristine `V14.0.2.0.TKFIDXM` yang benar-benar menghasilkan descriptor `boot` 22.257.664 byte dan digest `8178fa32...`.
4. Firmware pristine `dtbo.img` yang menghasilkan digest `1cc3dfe2...`.
5. Public key OEM/root of trust dan utilitas `openssl` untuk verifikasi tanda tangan vbmeta offline.
6. `dmesg`/serial log dari boot UT pertama jika diizinkan.
7. Konfirmasi apakah bootloader memilih DTBO berdasarkan `msm-id`, `board-id`, `dtbo_idx`, atau kombinasi lain.

---

## 11. Rekomendasi berikutnya

1. **Jangan** menulis `vbmeta`, `boot`, `dtbo`, atau partisi lain hanya karena mismatch digest pada laporan ini.
2. **Jangan** menyimpulkan AVB harus dinonaktifkan. Keadaan unlocked/orange sudah menjelaskan mengapa image yang tidak cocok masih bisa menyala saat ini, tetapi belum menjelaskan boot berikutnya.
3. Jika pengujian pertama tetap disetujui, siapkan capture serial log dan jangan anggap boot sukses sebagai bukti integritas AVB.
4. Cari firmware pristine yang cocok dengan descriptor, lalu hitung ulang:
   - `SHA256(salt_boot || boot_pristine[0:22257664])`
   - `SHA256(salt_dtbo || dtbo_pristine[0:7078877])`
5. Simpan atau minta dokumentasi/getvar bootloader sebelum membahas perubahan vbmeta.
6. Untuk DTBO, kumpulkan bukti bootloader application. Sampai ada bukti, perlakukan DTB UT sebagai mandiri dan jangan mengubah partisi `dtbo`.
7. Pertahankan keputusan Tahap 3: **CONDITIONAL GO**, bukan `GO` tanpa syarat.

---

## 12. Keputusan akhir

```text
Footer AVB parsing:             PASS
Boot descriptor consistency:    FAIL
DTBO descriptor consistency:    FAIL
Vbmeta structure/digest:        PASS
Vbmeta signature trust:         UNKNOWN
Bootloader AVB policy:          UNKNOWN
DTBO table format:              PASS
DTBO index/ID consistency:      PASS
DTBO overlay applicability:     WARNING / UNKNOWN
Overall first-boot readiness:   CONDITIONAL GO, unchanged from Stage 3
```

Laporan Tahap 4 ini dibuat tanpa commit dan tanpa push. Persetujuan diperlukan sebelum file ini di-commit dan di-push ke branch `main`.
