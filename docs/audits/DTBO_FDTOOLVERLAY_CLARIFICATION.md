# Klarifikasi — Kontrol `fdtoverlay` di Bagian 4.6

Tanggal audit: 2026-11-29  
Objek: `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md`, bagian 4.6  
Sifat: **audit read-only**. Laporan asli, DTB, DTBO, source, partisi, dan konfigurasi perangkat **tidak diubah**. Tidak ada commit, push, flash, atau penulisan partisi.

## 0. Ringkasan klarifikasi

Bagian 4.6 menyatakan bahwa kontrol DTB stok "juga gagal `FDT_ERR_BADOVERLAY`" tanpa merinci penyebabnya. Pemeriksaan lanjutan menunjukkan hal berikut.

1. **FAKTA:** base DTB stok yang dipakai adalah `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-stock/dtb`. File ini **memiliki** node `/__symbols__` (1054 kunci).
2. **FAKTA:** seluruh 137 label `/__fixups__` dan seluruh 41 label `target = <&...>` unik ditemukan di `/__symbols__` stok, dengan phandle target bukan nol. Jadi kegagalan kontrol stok **bukan** karena simbol eksternal hilang.
3. **FAKTA:** dengan `fdtoverlay` v1.8.1 yang diinstrumenkan, **baik base stok maupun base UT gagal lebih awal** di tahap penyesuaian referensi lokal (`/__local_fixups__`), sebelum pencarian simbol eksternal dilakukan.
4. **FAKTA:** baris `base blob does not have a '/__symbols__' node, ...` pada keluaran base UT adalah **pesan bantuan umum** yang dicetak `fdtoverlay.c` setelah *ada* kegagalan aplikasi apa pun bila base tidak punya simbol. Pesan itu **bukan bukti** bahwa ketiadaan simbol yang menyebabkan `FDT_ERR_BADOVERLAY` pada percobaan ini.
5. **UNKNOWN:** penyebab struktural persis dari ketidaksesuaian `/__local_fixups__` dan apakah overlay akan lolos ke tahap resolusi simbol setelah masalah lokal diperbaiki.

Kesimpulan: bagian 4.6 perlu dibaca dengan catatan ini — ketiadaan `/__symbols__` di DTB UT tetap **fakta struktural**, tetapi **bukan penyebab yang terbukti** untuk error `fdtoverlay` yang diamati.

---

## 1. FAKTA — identitas file yang dipakai

| Peran | Path | Ukuran | SHA-256 |
|---|---|---:|---|
| Base DTB stok | `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-stock/dtb` | 344721 | `0678dd26235d8c60d1253fdca5d91443f09196f4613b89452c55f5fc5143660d` |
| Dekompilasi base stok | `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/dts/stock.dts` | 460186 | `27ac4d9bb92c7e4a37e10c357b6daec0fbc58fccee241522f9db3ee6c7e31315` |
| Salinan kontrol Tahap 4 | `/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/stock-base-check.dts` | 460186 | `27ac4d9bb92c7e4a37e10c357b6daec0fbc58fccee241522f9db3ee6c7e31315` |
| Base DTB UT | `/data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-ut/dtb` | 90088 | `d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d` |
| DTBO entry 0 | `/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb` | 214242 | `595a2d667905c5904f35f1494d3f68e84c692c514d1d3fd7e65d60e85a41b67a` |

Bukti bahwa dekompilasi dan salinan kontrol identik:

```text
27ac4d9bb92c7e4a37e10c357b6daec0fbc58fccee241522f9db3ee6c7e31315  .../audit-stage3/dts/stock.dts
27ac4d9bb92c7e4a37e10c357b6daec0fbc58fccee241522f9db3ee6c7e31315  .../audit-stage4/stock-base-check.dts
```

Jadi "DTB stok" yang dimaksud di bagian 4.6 adalah **binary `unpack-stock/dtb`**, bukan file DTS dan bukan DTB UT.

---

## 2. FAKTA — apakah base stok punya `/__symbols__`

```text
$ grep -n -E '^[[:space:]]*__symbols__[[:space:]]*\{' .../audit-stage3/dts/stock.dts
15849:	__symbols__ {
```

```text
$ strings .../audit-stage3/unpack-stock/dtb | grep -c '^__symbols__$'
1
```

Jumlah kunci simbol yang terdeteksi pada blok tersebut: **1054**. Contoh pembacaan langsung dari binary:

```text
$ fdtget -t s .../unpack-stock/dtb /__symbols__ soc
/soc
$ fdtget -t x .../unpack-stock/dtb /soc phandle
21c
$ fdtget -t s .../unpack-stock/dtb /__symbols__ q6core
/soc/qcom,msm-audio-apr/qcom,q6core-audio
```

Pencocokan seluruh label terhadap simbol stok:

```text
stock_symbols            : 1054
fixup_labels             : 137
missing_fixup_labels     : 0
target_labels_unik       : 41
missing_target_labels    : 0
no_phandle_target_labels : 0
```

Sebaliknya, base UT:

```text
$ strings .../audit-stage3/unpack-ut/dtb | grep -c '^__symbols__$'
0
```

**FAKTA:** base stok punya `/__symbols__` dan semua label overlay dapat dipetakan ke simbol valid; base UT tidak punya `/__symbols__`.

---

## 3. FAKTA — perintah dan error lengkap

Versi tool:

```text
$ fdtoverlay -V
Version: DTC 1.8.1
$ dtc --version
Version: DTC 1.8.1
```

### 3.1 Kontrol base stok

Perintah persis:

```sh
fdtoverlay -i /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-stock/dtb -o /dev/null -v /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb 2>&1
```

Keluaran lengkap:

```text
Failed to apply '/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb': FDT_ERR_BADOVERLAY
input  = /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-stock/dtb
output = /dev/null
overlay[0] = /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb

Exit code: 1
```

Tidak ada baris `base blob does not have a '/__symbols__' node` pada kontrol ini.

### 3.2 Base UT

Perintah persis:

```sh
fdtoverlay -i /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-ut/dtb -o /dev/null -v /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb 2>&1
```

Keluaran lengkap:

```text
Failed to apply '/data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb': FDT_ERR_BADOVERLAY
base blob does not have a '/__symbols__' node, make sure you have compiled the base blob with '-@' option
input  = /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/unpack-ut/dtb
output = /dev/null
overlay[0] = /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb

Exit code: 1
```

---

## 4. FAKTA + INTERPRETASI — mengapa kontrol stok juga gagal

Untuk mengetahui tahap kegagalan, source dtc v1.8.1 disalin ke direktori sementara (`/data/data/com.termux/files/usr/tmp/opencode/audit-stage5b/dtc181/`), diberi cetakan debug pada jalur `FDT_ERR_BADOVERLAY`, lalu dikompilasi sebagai binary **`fdtoverlay_dbg` terpisah**. Binary sistem `/usr/bin/fdtoverlay` tidak diganti. Tidak ada file DTB/DTBO yang dimodifikasi untuk percobaan ini.

Urutan `fdt_overlay_apply()` pada dtc v1.8.1 (`libfdt/fdt_overlay.c:1041`):

```c
overlay_adjust_local_phandles(fdto, delta);        /* :1054 */
overlay_update_local_references(fdto, delta);      /* :1059  <-- gagal di sini */
overlay_fixup_phandles(fdt, fdto);                 /* :1064  resolusi /__symbols__ base */
overlay_prevent_phandle_overwrite(fdt, fdto);      /* :1069 */
overlay_merge(fdt, fdto);                          /* :1073 */
overlay_symbol_update(fdt, fdto);                  /* :1077 */
```

Hasil instrumentasi, **identik untuk kedua base**:

```text
DEBUG_LOCAL_PROP_MISSING node=qcom,dsi-display@0 prop=qcom,dsi-display-list
DEBUG_BADOVERLAY line 233
```

Pada kode asli, titik itu adalah:

```c
tree_val = fdt_getprop_w(fdto, tree_node, name, &tree_len);   /* fdt_overlay.c:227 */
if (!tree_val) {
        if (tree_len == -FDT_ERR_NOTFOUND)
                return -FDT_ERR_BADOVERLAY;                   /* :230 */
        return tree_len;                                      /* :232 */
}
```

**FAKTA:** `fdt_getprop_w()` tidak menemukan properti `qcom,dsi-display-list` pada node yang diharapkan oleh peta `/__local_fixups__`, sehingga `overlay_update_local_references()` mengembalikan `FDT_ERR_BADOVERLAY`.

**INTERPRETASI:** kegagalan terjadi pada tahap **referensi lokal di dalam overlay**, sebelum `overlay_fixup_phandles()` membaca `/__symbols__` base. Karena:

- base stok **punya** `/__symbols__` dan semua label overlay cocok, maka ketiadaan simbol eksternal **tidak mungkin** menjadi penyebab kegagalan kontrol stok;
- urutan kode menunjukkan kategori yang sama juga menjadi kegagalan pertama pada base UT.

Dekompilasi DTBO menunjukkan properti `qcom,dsi-display-list` memang ada pada `fragment@36/__overlay__/qcom,dsi-display` (21 phandle, nilai `0x57…0x6b`) dan entri `/__local_fixups__`-nya berisi 21 offset (`0x00` sampai `0x50`). Namun instrumen melaporkan node `qcom,dsi-display@0`. Hubungan pasti antara keduanya tidak saya selesaikan lebih lanjut.

Percobaan bantu lain: dua baris `qcom,dsi-display-list = <...>` pada blok `/__local_fixups__` di salinan DTS sementara dihapus, lalu DTS dikompilasi ulang dengan `dtc -@` menjadi DTBO sementara. `fdtoverlay` tetap gagal dengan pesan debug yang sama, karena `dtc` membangkitkan kembali peta local fixup dari referensi phandle di DTS. Ini memperkuat bahwa masalahnya ada pada konsistensi internal peta local fixup, bukan pada pilihan base DTB. **UNKNOWN:** detail struktural yang persis salah.

---

## 5. FAKTA + INTERPRETASI — klasifikasi penyebab

| Kategori | Status pada percobaan ini | Bukti |
|---|---|---|
| Simbol eksternal tidak ada di base (`/__symbols__`) | **Fakta struktural pada UT, tetapi BUKAN penyebab yang terbukti untuk error ini** | UT: 0 simbol; stok: 1054 simbol, 137/137 label cocok. Kedua base gagal di tahap yang sama sebelum resolusi simbol. |
| Label-fixup eksternal tidak cocok / phandle nol | **Tidak teramati pada stok; UNKNOWN pada UT** | Stok: `missing=0`, `no_phandle=0` untuk 137 label dan 41 label target. UT tidak pernah mencapai tahap ini. |
| Target fragment tidak valid (`target`/`target-path`) | **Tidak menjadi penyebab yang teramati** | 87 fragment semuanya memakai `target = <&label>`; 0 memakai `target-path`; 41 label unik semuanya ada di simbol stok. Lookup target tidak tercapai karena gagal lebih awal. |
| Format `/__fixups__` / `/__local_fixups__` | **Organisasi umum terbaca, tetapi ada ketidaksesuaian isi** | 382 referensi, 206 sel lokal, panjang kelipatan 4 (tidak ada `BADOVERLAY` pada pemeriksaan panjang di `fdt_overlay.c:224`); namun `fdt_getprop_w()` gagal pada `qcom,dsi-display-list`. |
| Kapasitas buffer / header rusak | **Tidak teramati** | Error yang keluar hanya `FDT_ERR_BADOVERLAY`, bukan `FDT_ERR_NOSPACE` atau `FDT_ERR_BADMAGIC`. |
| Sebab lain (mis. implementasi bootloader vendor) | **UNKNOWN** | Tidak ada source/binary bootloader `sweet` atau log bootloader pada artifact lokal. |

### 5.1 Catatan penting tentang pesan `base blob does not have a '/__symbols__' node`

Pada `fdtoverlay.c:66-83` (v1.8.1) urutannya adalah:

```c
ret = fdt_path_offset(tmp, "/__symbols__");
has_symbols = ret >= 0;
ret = fdt_overlay_apply(tmp, tmpo);
...
if (ret) {
        fprintf(stderr, "\nFailed to apply '%s': %s\n", name, fdt_strerror(ret));
        if (!has_symbols)
                fprintf(stderr, "base blob does not have a '/__symbols__' node, "
                                "make sure you have compiled the base blob with '-@' option\n");
}
```

**INTERPRETASI:** pesan tersebut adalah petunjuk yang dipicu oleh `has_symbols == false` **setelah** `fdt_overlay_apply()` gagal karena alasan apa pun. Ia tidak menjamin bahwa ketiadaan simbol adalah akar penyebab `FDT_ERR_BADOVERLAY`. Karena kontrol stok yang **memiliki** simbol gagal di titik yang sama, bagian 4.6 tidak boleh dibaca sebagai "UT gagal karena tidak ada `/__symbols__`" tanpa klarifikasi ini.

---

## 6. UNKNOWN — batas klarifikasi

1. Struktur persis yang menyebabkan `/__local_fixups__` tidak cocok dengan node overlay (terutama kasus `qcom,dsi-display-list` / `qcom,dsi-display@0`).
2. Apakah, setelah masalah local fixup diperbaiki, aplikasi akan lanjut dan **kemudian** gagal pada resolusi 137 label eksternal di base UT.
3. Apakah library overlay bootloader `sweet` (mis. `ufdt`) lebih toleran terhadap ketidaksesuaian ini atau terhadap ketiadaan `/__symbols__`.
4. Apakah bootloader benar-benar memanggil jalur overlay saat memakai DTB UT, atau mengabaikan DTBO seperti mekanisme generik yang dibahas di bagian 6 laporan utama.
5. Perilaku AVB/enforcement — di luar ruang lingkup klarifikasi ini.

---

## 7. Kesimpulan

**FAKTA:** file base stok yang diuji adalah `unpack-stock/dtb` dan ia memiliki `/__symbols__` (1054 kunci). Seluruh 137 label fixup dan 41 label target dapat dipetakan di sana. Kontrol stok tetap gagal `FDT_ERR_BADOVERLAY`, dan instrumentasi dtc 1.8.1 menunjukkan kegagalan pertama ada pada penyesuaian `/__local_fixups__` (`qcom,dsi-display-list`), sebelum resolusi simbol eksternal. Hal yang sama terjadi pada base UT.

**INTERPRETASI:** kontrol stok gagal karena masalah internal DTBO pada peta local fixup, bukan karena simbol eksternal. Ketiadaan `/__symbols__` di DTB UT tetap menjadi masalah struktural tersendiri, tetapi tidak terbukti sebagai penyebab error `fdtoverlay` yang diamati.

**UNKNOWN:** apakah overlay akan lolos setelah perbaikan local fixup dan apakah bootloader perangkat terdampak. Status keseluruhan tetap **CONDITIONAL GO**. Tidak ada perubahan pada laporan asli, DTB, DTBO, source, partisi, atau repository selain pembuatan catatan ini.

SHA-256 laporan asli setelah klarifikasi (tidak berubah):

```text
4514113a7196d8ee122e1477be0b784b931eb8a06947275ffdddeb695ecc2207  docs/audits/DTBO_COMPATIBILITY_COMPLETION.md
```
