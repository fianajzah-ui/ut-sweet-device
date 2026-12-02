# AVB FOOTER PADA PENULISAN BOOT VIA TERMUX — Klarifikasi `copy_boot_avb_footer()`

Tanggal: 2026-11-29  
Perangkat: Xiaomi Redmi Note 10 Pro (`sweet`)  
Repo aktif: `/data/data/com.termux/files/home/ut-sweet-device-push`  
HEAD: `65ba6753b2f0aec6568dcf277734d79a59649230`  
Status: **TIDAK ADA BLOCKER BARU** — kesimpulan `CONDITIONAL GO` dari audit sebelumnya tetap berlaku. Ada **WARNING** berupa footer AVB usang yang akan tetap berada di ujung partisi, dan **UNKNOWN** untuk kebijakan enforcement bootloader.

Audit ini read-only. Tidak ada `dd`, penulisan partisi, flash, reboot, perubahan `vbmeta`/`dtbo`/`boot`, perubahan artefak, commit, atau push. Satu-satunya tulisan adalah laporan ini.

---

## 1. Ringkasan PASS / WARNING / FAIL / UNKNOWN

| Komponen | Status | Catatan |
|---|---|---|
| Dokumentasi AOSP AVB | **PASS** | Footer disimpan di akhir partisi dan menunjuk ke lokasi blob VBMeta |
| Kode `fastboot.cpp` AOSP | **PASS** | `copy_boot_avb_footer()` hanya menyalin footer jika **image sumber punya footer** |
| Footer AVB di partisi boot saat ini | **PASS** | `AVBf` v1.0 di offset `134217664`, 64 byte terakhir partisi |
| Field footer | **PASS** | `original_image_size=15572992`, `vbmeta_offset=15572992`, `vbmeta_size=896` |
| Konsistensi hash descriptor stok | **FAIL** (eksisting) | `avbtool verify_image` gagal mencocokkan digest **sebelum** ada perubahan apa pun |
| `boot.img` UT hasil rebuild | **PASS** struktural / **WARNING** implikasi | Tidak memiliki footer/signature AVB |
| Prediksi penulisan via Termux `dd` | **PASS** | Footer lama tetap di ujung partisi; blob vbmeta lama tertimpa data UT |
| Perlukah footer disalin/dibuat? | **TIDAK** | `fastboot flash` juga tidak akan menyalin karena sumber UT tanpa footer |
| `fastboot --disable-verification flash boot` | **WARNING** | Jangan dipakai; patcher fastboot mengharapkan footer di image boot |
| Kebijakan bootloader saat verifikasi gagal | **UNKNOWN** | Tidak ada log bootloader/getvar yang menentukan |
| Kesimpulan keseluruhan | **CONDITIONAL GO** | Tidak berubah dari `FINAL_BOOT_READINESS.md` dan `TERMUX_BOOT_WRITE_READINESS.md` |

---

## 2. Apa yang dikatakan AOSP

Dokumentasi resmi AVB (`https://source.android.com/docs/security/features/verifiedboot/avb`, merujuk ke `external/avb/README.md`) menyatakan:

> AVB's key features include ... a common footer format for signing partitions ...

> Finally, at the end of the partition is a footer which has the offset of the VBMeta struct.

`avbtool` lokal juga mendefinisikan:

```python
class AvbFooter(object):
  MAGIC = b'AVBf'
  SIZE = 64
  FORMAT_STRING = ('!4s2L'  # magic, 2 x version.
                   'Q'      # Original image size.
                   'Q'      # Offset of VBMeta blob.
                   'Q' +    # Size of VBMeta blob.
                   '28x')   # reserved
```

Artinya footer adalah struktur 64 byte di **ujung partisi**, bukan di ujung data boot aktual jika partisi lebih besar dari image.

### 2.1 Perilaku `fastboot` Android

Dari `platform/system/core/fastboot/fastboot.cpp` (AOSP 12):

```cpp
static void copy_boot_avb_footer(const std::string& partition,
                                 struct fastboot_buffer* buf) {
  if (buf->sz < AVB_FOOTER_SIZE) {
    return;
  }
  uint64_t footer_offset = buf->sz - AVB_FOOTER_SIZE;
  if (0 != data.compare(footer_offset, AVB_FOOTER_MAGIC_LEN,
                        AVB_FOOTER_MAGIC)) {
    return;                       // <-- tidak ada footer: tidak disalin
  }
  ...
  lseek(fd.get(), partition_size - AVB_FOOTER_SIZE, SEEK_SET);
  write(footer);                  // <-- footer dipindah ke ujung partisi
}
```

dan dipanggil hanya untuk `boot`, `boot_a`, atau `boot_b`:

```cpp
if (partition == "boot" || partition == "boot_a" || partition == "boot_b") {
  copy_boot_avb_footer(partition, buf);
}
```

Kesimpulan penting:

1. `fastboot flash boot` **memindahkan** footer yang ada di image ke akhir partisi jika ukuran partisi lebih besar dari image.
2. Jika image sumber **tidak punya footer**, fungsi ini **return lebih awal** dan tidak menambah footer.
3. `fastboot --disable-verification flash boot ...` akan memanggil `rewrite_vbmeta_buffer(..., vbmeta_in_boot=true)` pada perangkat tanpa partisi `vbmeta`, lalu mencari footer di `buf->sz - 64`; jika tidak ada, fastboot `die(...)`.

Ini menjadi dasar perbandingan dengan penulisan dari Termux.

---

## 3. Fakta di perangkat

### 3.1 Dump boot MIUI adalah dump partisi penuh

```text
/sdcard/Download/boot_sweet.img
size   : 134217728 byte
sha256 : 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
md5    : dbfee80cbd3cb1edb060c21020482262
```

Ukuran ini sama dengan partisi boot (`134217728` byte), jadi footer memang berada di ujung dump, bukan di ujung image boot aktual.

### 3.2 Footer terbaca valid

64 byte terakhir:

```text
41564266 00000001 00000000 0000000000eda000 0000000000eda000 0000000000000380 00000000...
```

Parsing:

```text
magic                = AVBf
version              = 1.0
original_image_size  = 15572992 byte
vbmeta_offset        = 15572992 byte
vbmeta_size          = 896 byte
footer offset        = 134217728 - 64 = 134217664
```

Status: **PASS** secara struktural.

### 3.3 Blob VBMeta di dalam boot

Pada `offset 15572992`, 896 byte, ditemukan magic `AVB0`. `avbtool info_image` melaporkan antara lain:

```text
Algorithm: NONE
Hash descriptor:
  Image Size: 22257664 byte
  Partition Name: boot
  Digest: 8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632
Prop: com.android.build.boot.fingerprint -> RKQ1.210614.002/...
```

Fingerprint di metadata boot ini lebih lama daripada fingerprint sistem saat ini (`TKQ1.221013.002`).

### 3.4 Verifikasi offline saat ini sudah gagal — sebelum ada perubahan

Perintah read-only:

```sh
/data/data/com.termux/files/usr/bin/python3 \
  /data/data/com.termux/files/usr/bin/avbtool \
  verify_image --image /dev/block/by-name/boot
```

Hasil:

```text
vbmeta: Successfully verified footer and NONE vbmeta struct in /dev/block/by-name/boot
sha256 digest of /dev/block/by-name/boot does not match digest in descriptor
Error verifying descriptor.
```

Digest aktual yang dihitung langsung dari partisi:

```text
sha256(first 22257664 byte boot) = 377d8d2251748ca12b09a798c411b53d62edf8400eb056d7cd38b42a3c9eed00
sha256(first 15572992 byte boot) = fcc07b25a58680d5af98bd8a2ac22c47a4a778ac2a4ff79ca35fe8a273f2f84f
```

Keduanya **tidak** sama dengan `8178fa32...` di descriptor. Jadi metadata AVB di dalam boot image memang sudah usang/tidak searah sejak awal. Perangkat tetap boot normal ke MIUI.

Status: **FAIL untuk konsistensi metadata lama**, tetapi **bukan blocker baru** dan bukan hasil dari tindakan apa pun pada audit ini.

### 3.5 `boot.img` Ubuntu Touch

```text
path   : /data/data/com.termux/files/usr/tmp/opencode/ut-artifacts-rebuild-.../boot.img
size   : 16424960 byte
sha256 : a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf
```

- `grep -abo AVBf` → tidak ada.
- `avbtool info_image` → `Given image does not look like a vbmeta image.`
- 64 byte terakhir berisi string table DTB (`regulator-always-on`, `vin-supply`, …) diikuti padding nol, bukan footer.

Status: **PASS** sebagai image Android boot v2; **WARNING** karena tidak membawa AVB footer/signature.

---

## 4. Efek tepat penulisan dari Termux (simulasi, tanpa eksekusi)

Target yang sudah diverifikasi ulang pada audit sebelumnya:

```text
/dev/block/by-name/boot -> /dev/block/sde49
ukuran partisi          = 134217728 byte
```

Jika `boot.img` UT (`16424960` byte) ditulis dari awal partisi:

| Rentang | Sebelum | Sesudah |
|---|---|---|
| `0 .. 16424959` | MIUI boot | UT boot |
| `15572992 .. 15573887` | blob `AVB0` lama (896 byte) | **tertumpuk data UT** |
| `16424960 .. 134217663` | padding MIUI lama | padding lama tidak tersentuh |
| `134217664 .. 134217727` | footer `AVBf` MIUI | **tetap utuh** |

Angka kunci:

```text
ut_end                      = 16424960
old_vbmeta_end              = 15572992 + 896 = 15573888
data UT melewati vbmeta lama = 851072 byte
tail partisi tidak tersentuh = 117792768 byte
footer survives             = ya (134217664 >= 16424960)
```

Konsekuensinya:

- Footer di ujung partisi masih berkata `vbmeta_offset=15572992`, tetapi lokasi itu kini berisi kernel/DTB UT, bukan `AVB0`.
- `avbtool verify_image --image /dev/block/by-name/boot` setelah penulisan akan gagal lebih awal (blob VBMeta tidak valid), bukan sekadar mismatch digest seperti sekarang.
- Descriptor `boot` di partisi `vbmeta` top-level juga akan mismatch karena isi partisi berubah. Kebijakan bootloader tetap **UNKNOWN**.

---

## 5. Jadi, haruskah footer disalin atau dibuat?

**Tidak.**

Alasannya:

1. Sumber `boot.img` UT tidak memiliki footer. `copy_boot_avb_footer()` AOSP juga akan berhenti lebih awal dalam kasus ini; `fastboot flash boot boot.img` tidak akan menambah footer.
2. Menyalin footer MIUI ke dalam `boot.img` UT akan membuat footer menunjuk ke `vbmeta_offset=15572992` yang berisi data UT — lebih merusak daripada kondisi saat ini.
3. Menghapus/zero footer di ujung partisi tidak disarankan. Bootloader mungkin mengharapkan footer di sana; menghapusnya menambah variabel tanpa manfaat yang terbukti.
4. Menulis `vbmeta` atau memakai `fastboot --disable-verification` juga dilarang oleh kebijakan audit sebelumnya dan tidak menyelesaikan ketidaksesuaian descriptor UT.

Kesimpulan: marker footer usang adalah **konsekuensi yang diharapkan** dari metode `dd` dengan image lebih kecil dari partisi. Ini bukan alasan untuk mengubah prosedur, tetapi harus dicatat sebagai **WARNING**.

Perbandingan metode:

| Metode | Footer akhir partisi | Catatan |
|---|---|---|
| `dd` dari Termux | Footer MIUI lama tetap ada, menunjuk ke data UT | Metode yang diminta; prediksi sesuai simulasi |
| `fastboot flash boot boot.img` | Sama, karena sumber tanpa footer | Tidak lebih aman secara AVB |
| `fastboot boot boot.img` | Tidak menyentuh partisi | Paling aman untuk uji, tapi bukan target permanen |
| `fastboot --disable-verification flash boot` | Tidak dipakai | Akan mencari footer di image UT dan gagal; jangan |

---

## 6. Baseline hash sebelum penulisan

Dibaca read-only dari partisi:

```text
/dev/block/by-name/boot   11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
/dev/block/by-name/vbmeta caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae
/dev/block/by-name/dtbo   f46c9e6bbb153139aac85ce7d40203383e356f5da68e71da92b0023e38002822
```

Footer baseline di offset `134217664` seperti pada bagian 3.2.

---

## 7. Checklist verifikasi sebelum penulisan

Lakukan ulang tepat sebelum eksekusi; semua gate harus lolos:

```sh
# identitas
getprop ro.product.device                    # sweet

# target, jangan hardcode
su -c 'readlink -f /dev/block/by-name/boot'  # /dev/block/sde49 saat audit
su -c 'blockdev --getsize64 /dev/block/by-name/boot'  # 134217728

# artefak UT
sha256sum <boot.img>  # a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf
stat -c %s <boot.img> # 16424960

# backup + partisi saat ini
sha256sum /sdcard/Download/boot_sweet.img   # 11c19be5...dcb7d5
su -c 'sha256sum /dev/block/by-name/boot'   # 11c19be5...dcb7d5

# baseline AVB
su -c 'sha256sum /dev/block/by-name/vbmeta' # caabeb05...14eae
su -c 'sha256sum /dev/block/by-name/dtbo'   # f46c9e6b...02822

# footer (opsional, read-only)
su -c 'python3 -c "f=open(\"/dev/block/by-name/boot\",\"rb\");f.seek(134217664);print(f.read(64).hex())"'
```

Jika `readlink` berubah, ukuran partisi bukan `134217728`, atau hash boot bukan `11c19be5...dcb7d5`: **berhenti**.

---

## 8. Checklist verifikasi sesudah penulisan, sebelum reboot

```sh
# 1. 16424960 byte PERTAMA partisi harus sama dengan boot.img UT
#    (BUKAN hash seluruh partisi)
su -c 'head -c 16424960 /dev/block/by-name/boot | sha256sum'
# a566e05527fb9cf72b8e5a0603b439c2e31b7863012758a5566f854998cf30bf

# 1b. Opsional: hash seluruh partisi sebagai catatan, BUKAN pembanding image
su -c 'sha256sum /dev/block/by-name/boot'
# prediksi read-only: 6273aa4b0c101ae904993eb64a578ba28c2e393c3460d85798c174ef70357573
# nilai ini TIDAK akan sama dengan hash boot.img UT

# 2. ukuran partisi tetap diverifikasi terpisah
su -c 'blockdev --getsize64 /dev/block/by-name/boot'   # 134217728

# 3. target tidak berubah
su -c 'readlink -f /dev/block/by-name/boot'            # sama dengan sebelum

# 4. vbmeta dan dtbo TIDAK berubah (hash penuh masing-masing partisi)
su -c 'sha256sum /dev/block/by-name/vbmeta'            # caabeb05...14eae
su -c 'sha256sum /dev/block/by-name/dtbo'              # f46c9e6b...02822

# 5. backup MIUI tidak berubah
sha256sum /sdcard/Download/boot_sweet.img              # 11c19be5...dcb7d5

# 6. footer lama di ujung partisi tetap dicatat sebagai metadata lama yang tertinggal
su -c 'python3 -c "f=open(\"/dev/block/by-name/boot\",\"rb\");f.seek(134217664);print(f.read(64).hex())"'
# harus tetap:
# 4156426600000001000000000000000000eda0000000000000eda000000000000000038000000000000000000000000000000000000000000000000000000000
# ini BUKAN footer UT; ia menunjuk ke vbmeta_offset=15572992 yang kini berisi data UT
```

`head -c` pada butir 1 hanya membaca; tidak ada `dd` yang dijalankan pada audit ini.

Catatan penting:

- Perbandingan yang benar adalah **16424960 byte pertama** partisi terhadap SHA-256 `boot.img` UT.
- Hash seluruh partisi (`134217728` byte) tidak boleh disamakan dengan hash image (`16424960` byte). Ekor sebesar `117792768` byte sengaja tidak ditulis dan masih berisi data MIUI lama.
- Footer lama di offset `134217664` bukan bukti keberhasilan maupun kegagalan penulisan; ia hanya metadata lama yang tertinggal.
- `avbtool verify_image --image /dev/block/by-name/boot` tidak dijadikan gate. Kegagalannya sudah diprediksi pada bagian 4, dan hasil itu **tidak** membuktikan bahwa bootloader pasti menerima atau pasti menolak image UT; penerimaan bootloader tetap **UNKNOWN**.

---

## 9. Jika bootloader menolak saat reboot

1. Katakan `fastboot`/bootloader error langsung sebagai bukti AVB; **jangan** menulis `vbmeta`.
2. Masuk OrangeFox → File Manager → `/sdcard/Download/boot_sweet.img` → Flash Image → partisi `boot` (`by-name/boot`, saat audit `/dev/block/sde49`).
3. Verifikasi setelah recovery:

```text
sha256 /dev/block/by-name/boot = 11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5
sha256 /dev/block/by-name/vbmeta = caabeb056f26dc5d31efda3adfe24595279f3586614dd8d7bda247a0d4d14eae
sha256 /dev/block/by-name/dtbo = f46c9e6bbb153139aac85ce7d40203383e356f5da68e71da92b0023e38002822
```

4. Jangan menyentuh `super`, `system`, `vendor`, atau partisi lain.

---

## 10. Kesimpulan

```text
AOSP documentation/code:        PASS
Footer boot saat ini:           PASS (struktural)
Konsistensi descriptor lama:    FAIL (eksisting, bukan blocker baru)
boot.img UT tanpa footer:       PASS struktural / WARNING implementasi
Prediksi dd:                    PASS
Footer perlu disalin?           TIDAK
fastboot --disable-verification: JANGAN dipakai
AVB enforcement bootloader:     UNKNOWN
Blocker struktural baru:        Tidak ada
Overall:                        CONDITIONAL GO (tidak berubah)
```

Metode penulisan via Termux tetap dapat dilakukan setelah persetujuan eksplisit. Footer AVB MIUI yang tertinggal di ujung partisi adalah efek yang diharapkan dan **bukan** alasan untuk memodifikasi `vbmeta`, `dtbo`, atau image UT. Saya berhenti di sini dan menunggu persetujuan sebelum penulisan `boot.img`.
