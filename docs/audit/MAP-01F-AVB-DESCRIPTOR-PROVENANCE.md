# MAP-01F — Investigasi Asal-Usul AVB Descriptor dan Stock Boot Image

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, command, kode dipertahankan. **READ-ONLY sepenuhnya.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED**.
Tujuan: cari bukti asal-usul Hash Descriptor `boot` pada stock `boot-current.img`. **Tidak** mengasumsikan image rusak/dimodifikasi/valid; penyebab mismatch MAP-01E (`8178fa32…` vs `f491a9a7…`) tidak ditarik sebagai kesimpulan. Perhitungan MAP-01E tidak diulang; hanya validasi silang dengan tujuan baru (provenance/source semantics).

## 1. Ringkasan eksekutif

- **Proses pembentukan stock AVB descriptor: TIDAK ditemukan.** Tidak ada source AOSP/Qualcomm signing pipeline, `mkbootimg`, `avbtool add_hash_footer`, `BOARD_AVB*`, build log, atau script lokal yang membentuk stock `boot-current.img`. Repo lokal `scripts/make_bootimg.py` hanya membuat **hv2 tanpa AVB**; **`mkbootimg` biner tidak ada**; avbtool repo hanya dipakai untuk *audit* (`info_image`,`calculate_vbmeta_digest`,`verify_image`). Stock sweet (`Redmi/...V14.0.2.0.TKFIDXM`, avbtool `1.1.0`) AVB ditambahkan di **hulu Xiaomi/AOSP**. **Asal-usul historis: UNPROVEN.** **Tidak menyimpulkan proses historis hanya dari source generik.**
- **Fakta byte-level tetap.** `image_size`=22.257.664 **berhenti di tengah FDT#14**; `original_image_size`=`vbmeta_offset`=22.315.008; `original−image_size`=**57.344=14×4096**; `original`%4096==0; hv2 page4096; kernel end18.161.664; ramdisk end19.034.112; DTB start19.034.112; **DTB `dtb_size`=3.276.863 → DTB end22.310.975**; FDT#14@21.915.596 size395.206→end22.310.802; FDT#15 22.310.802→22.310.975; `[22.257.664,22.310.975)`53.311 non-kosong; `[22.310.975,22.315.008)`4.033 nol; vbmeta896→pad→`AVBf`64; file134.217.728. MAP-01E konsisten.
- **DTB = satu blob `dtb_size` berisi 16 FDT digabungkan** (concatenated FDT magic `d0 0d fe ed`, masing-masing `totalsize`; FDT#15 stub; `[DTBend,orig)` pad nol). **Semua FDT berada di dalam rentang DTB header.** FDT#14/FDT#15 **bukan** dibuktikan ditambahkan setelah AVB. hv2 format hanya `dtb_size`,**bukan** `dtb_count`.
- **Rekonsiliasi source vs artifact (KRITIS).** AOSP `avbtool` lokal `add_hash_footer` (baris ~3806–4030): menangkap `original_image_size`; menangani existing-footer truncate; menghitung `hasher.update(image.read(image.image_size))`; **`h_desc.image_size = image.image_size`**; digest dihitung **sebelum** padding; `if image_size % block: truncate(+pad)`; `vbmeta_offset = image.image_size`; `original_image_size` (footer) = original pre-append; `vbmeta_size=len(vbmeta_blob)`; footer; `AvbFooter` `!4s2LQQQ` **SIZE64**. **Pada jalur ini `h_desc.image_size == original_image_size == vbmeta_offset` (sebelum pad; `==` setelah pad bila aligned).** Format libavb **tidak secara keras memaksa `image_size==original_image_size` di parser** (`AvbHashDescriptor.verify` hanya memakai `image_size`; `AvbFooter` terpisah; `_parse_image`; `AvbHashDescriptor.verify`), **tapi artefak stock melanggar invariant yang dihasilkan avbtool lokal.** Apakah perbedaan **sah** menurut implementasi yang ditemukan? **Dua lapis:** format `AvbHashDescriptor`+`AvbFooter` tidak melarang secara hard **jika dihasilkan pipeline lain/Qualcomm fork/manual**, **tapi `add_hash_footer` avbtool 1.1.0 lokal tidak memproduksinya; `image_size<original` + `original=image+14p` + `image_size` mid-FDT = inkonsistensi artifact-level; bukti bahwa perbedaan "sah" dari pipeline sweet = UNPROVEN.** **Tidak** disimpulkan artefak rusak; **tidak** disimpulkan valid.
- **Penyebab hash mismatch: TIDAK ditemukan; UNPROVEN; blocker tetap BLOCKED.** Bukan dapat ditutup; bukan berubah PARTIAL otomatis. **PARTIAL** hanya untuk sub-klaim (mekanisme source VERIFIED; artifact inconsistency VERIFIED; historis UNPROVEN; penyebab digest tak terbukti). Lihat §8/§9.

## 2. Ruang lingkup & batasan

READ-ONLY. Dilarang & dipatuhi: mengubah file repository; `boot-current.img`,`dtbo-current.img`,vbmeta,`AVBf`,descriptor; kernel/DTB/DTBO/ramdisk/`.config`; `dd`; block partition; flash/reboot/build/workflow; boot image repack/konversi; clone/download; commit/push; **MAP-02/MAP-01G/B.3**. Satu-satunya file baru: laporan ini di luar repo. **Tidak ada perintah `add_hash_footer` dieksekusi** (hanya membaca source); tidak ada `mkbootimg` dijalankan. Perhitungan MAP-01E tidak diulang; hanya `git status`, `grep`, `sed`, `python` read-only, `cmp`, `sha256sum`, `stat`. Pin tidak disentuh. Bahasa Indonesia; nama teknis dipertahankan. Heredoc quoted `'EOF'`.

## 3. Baseline artefak

**boot-current.img** `/sdcard/KOS-DIAG/boot-current.img`; **134.217.728**; SHA256 **`480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`**; `ANDROID!`; hv2; p4096; hdr1660; stock sweet `V14.0.2.0.TKFIDXM`,`Redmi/sweet_id/sweet`; `qcom,sdmmagpie`. `AVBf`1.0; `AVB0`; **orig=`voff`=22.315.008; `vsize`=896; auth0; aux640; alg `NONE`(0); rollback0; rloc0; Flags0; `avbtool 1.1.0`; `pubkey_len`0; no chain; Hash `boot` sha256 `image_size`22.257.664 salt `a31734c3…1f` digest `8178fa32…6632`; Props.** Baseline MAP-01B/01C/01D/**MAP-01E**: digest tidak cocok; `salt‖[0:image_size]`=`f491a9a7…b16`; `salt‖[0:original]`=`c43410ad…1aa`; sibling boot.img byte-identical pada scratch mismatch → sibling confusion **bukan** penyebab artefak ini; `original`=image+14p; image_size mid-FDT#14; MAP-01E koreksi (gap = sisa DTB + pad, bukan `__fixups__` appended). **dtbo-current.img** konsisten; dtbo digest VERIFIED; `avbtool 1.2.0`. Kernel pin `fd78d179…`,config `c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,U-Boot `f8c04469…`,systemd `db11bab…`(tak ditemukan) — tidak diubah.

## 4. Investigasi asal-usul descriptor

**Kata kunci ditelusuri** read-only di repo lokal, build scripts, `.github`, configs, `docs/audits`, artefak, source `avbtool`, scratch: `add_hash_footer`,`add-hash-footer`,`AvbHashDescriptor`,`image_size`,`original_image_size`,`vbmeta_offset`,`boot.img`,`mkbootimg`,`mkbootimg.py`,`avbtool.py`,`BOARD_AVB_BOOT`,`BOARD_BOOTIMAGE_PARTITION_SIZE`,`BOARD_AVB_ALGORITHM`,`BOARD_AVB_BOOT_ADD_HASH_FOOTER_ARGS`,`BOARD_AVB`,`original_image_size`. **Hasil:** **tidak ada** bukti lokal perintah/konfigurasi yang membentuk stock `boot-current.img`; **tidak ada** `BOARD_*`; **tidak ada** log signing Xiaomi; `mkbootimg` biner tak ada; `scripts/make_bootimg.py` tak menambah AVB; avbtool repo hanya audit; laporan AVB sebelumnya juga tak punya provenance pembuatan. Repo UT sendiri memakai pola `mkbootimg` + append AVB terpisah (docs AVB UT; `scripts/make_bootimg.py`; prior `AVB_FOOTER…`) tapi **hanya untuk image UT**, **bukan** bukti proses stock sweet. **Bukti perintah `avbtool add_hash_footer` pada stock: UNPROVEN/absen.** Semantik `add_hash_footer` di source avbtool lokal = **source-level generic**, **bukan** bukti firmware/sweet/Xiaomi memakainya; **jangan menyimpulkan proses historis dari source generik.**
**Descriptor sebelum/sesudah DTB?** **Tidak ada bukti.** Struktur memerlukan `image_size`,`original`,`voff`,`vsize`,DTB hv2 stabil; descriptor tidak bisa diverifikasi sampai layout diketahui; **namun urutan runtime `add_hash_footer` (DTB sudah dalam image → hash full image → append vbmeta) VERIFIED source**; apakah pada pembuatan stock **DTB digabung sebelum AVB** (must, karena hash mencakup DTB & `original` di belakang DTB) **secara logis didukung artifact**, **secara historis UNPROVEN**. **DTB lengkap sebelum AVB?** logis + byte **PARTIAL**; bukti perintah **UNPROVEN**.
**Ukuran saat descriptor dibuat?** `h_desc.image_size=image.image_size`; normal=`original`; artefak `image_size`=22.257.664 vs `original`=22.315.008; apakah `add_hash_footer` memakai ukuran lebih pendek saat hashing → **tidak terbukti**; avbtool lokal **tidak** mengizinkan itu (hash full current image; set sama). **`image_size` lebih pendek = hipotesis (§8), bukan bukti.** Tidak mengasumsikan.

## 5. Struktur boot image & batas DTB

**hv2** (`ANDROID!`,header_version=2,header_size1660,pad→page4096; `kernel_size`,`kernel_addr`,`ramdisk_size`,`ramdisk_addr`,`second`,`tags`,`os_version`,`name`,`cmdline`,`id`,`extra_cmdline`,`recovery_dtbo`,`header_size`,`dtb_size`,`dtb_addr`). Rentang (absolut file):

| Awal | Akhir excl | Ukuran | Isi |
|---|---|---|---|
| 0 | 4.096 | 4.096 | header + pad |
| 4.096 | 18.161.664 | k→pad | kernel gzip 18.156.950; **kernel end18.161.664** |
| 18.161.664 | 19.034.112 | r→pad | ramdisk gzip871.576; **ramdisk end19.034.112** |
| 19.034.112 | 22.310.975 | **3.276.863** | **DTB single blob `dtb_size`; `dtb_addr0x1f00000`; 16 concatenated FDT** (FDT0@+0…FDT11 sdmmagpie…FDT14@21.915.596→22.310.802,FDT15→22.310.975); **DTB end22.310.975** |
| **22.257.664** | 22.310.802 | 53.119 | **dalam FDT#14; `image_size` boundary; non-kosong** |
| 22.257.664 | 22.310.975 | 53.311 | sisa FDT#14+FDT#15 |
| 22.310.802 | 22.310.975 | 173 | FDT#15 stub |
| 22.310.975 | **22.315.008** | **4.033** | **nol; DTB→`vbmeta_offset`** |
| **22.257.664** | 22.257.664 | hash end-excl | **`image_size`**; MAP-01E; bukan diperpanjang ke `original` |
| **22.315.008** | **22.315.008** | orig=voff | **`original_image_size`=`vbmeta_offset`**; `original≠image_size`; `original≠DTBend`; `original≠partition-size`; `original=image+14p` |
| 22.315.008 | 22.315.904 | **896** | vbmeta `AVB0` |
| 22.315.904 | 134.217.664 | pad | nol |
| **134.217.664** | **134.217.728** | **64** | **`AVBf` v1.0** |
| 134.217.728 | 134.217.728 | 0 | end 128MiB |

**Semantik:** `image_size`(descriptor) = byte yang di-hash; `original_image_size`(footer)=image sebelum append vbmeta/pad; `vbmeta_offset`; `vbmeta_size`; `original` **bisa** berbeda `image_size` secara format, **tapi** di sini melewati seluruh DTB; **DTB bukan `dtb`-count; satu blob 16 FDT; semua FDT dalam `dtb_size`; `image_size` memotong FDT#14 namun FDT#14/#15 tetap bagian image & `dtb_size`.** Kemungkinan perbedaan antara ukuran **sebelum DTB / setelah DTB / sebelum AVB**: `kernel+ramdisk` end=19.034.112; `+DTB`→22.310.975; `+pad`→22.315.008=`original`; **`image_size`22.257.664 keduanya di antara**; sebelum-DTB `image_size` tidak terbukti (tidak ada image tanpa DTB lokal); **tidak dibuat image tanpa DTB.**

## 6. Rekonsiliasi AVB footer & descriptor (`avbtool` lokal)

**`AvbFooter`** (`class AvbFooter` ~2380; `SIZE=64`; `!4s2L QQQ`; `MAGIC=b'AVBf'`; ver major/minor; **`original_image_size`**; **`vbmeta_offset`**; **`vbmeta_size`**). **`AvbHashDescriptor`** (`TAG=2`;`SIZE=132`;`!QQ Q 32s L L L L 60s`;`image_size`;`hash_algorithm`;`partition_name`;`salt`;`digest`;`flags`;`reserved`;`num_bytes_following`;`AvbVBMetaHeader`SIZE256;`AVB0`; `Avb.verify_image`; `AvbHashDescriptor.verify`; `image_containing_descriptor` vs `os.path.join(image_dir,partition_name+image_ext)`). **`add_hash_footer`** ~3806; CLI `add_hash_footer` ~5733; **urutan:** existing footer truncate→`original_image_size`→**hash `salt‖image[0:image_size]`**→**set `h_desc.image_size=image.image_size`**→`_generate_vbmeta_blob([h_desc],…)`→**append vbmeta + `original`**→**pad image**→`vbmeta_offset=image.image_size`→append→`AvbFooter(original_image_size, vbmeta_offset, vbmeta_size)`. (Padding **setelah** digest.) **`original_image_size` semestinya image sebelum footer/vbmeta (truncated original); `vbmeta_offset` setelah pad**; **`h_desc.image_size` semestinya identik `original` pada jalur normal avbtool**; `image_size==vbmeta_offset` bila aligned; `original`&`vbmeta_offset` selalu `==`.
**Apakah perbedaan sah menurut implementasi yang ditemukan?** `image_size`≠`original` **tidak** otomatis melanggar parser; **jalur `add_hash_footer` avbtool 1.1.0 tidak memproduksinya; `original==vbmeta_offset` selalu; `image_size==original` normal.** Stock melanggar `image_size==original` + image_size mid-FDT + `original==vbmeta_offset` **tetap**. **Implementasi AOSP generic vs sweet:** tidak ada source signing sweet; **tidak ada bukti Qualcomm fork/manual pipeline**; **artifact-level inkonsistensi VERIFIED; pipeline-historis UNPROVEN;** **bukti perbedaan "sah" pada sweet UNPROVEN.** **Separasi:** AOSP source `PARTIAL→VERIFIED source`, sweet runtime UNPROVEN, `NONE` hanya signature-layer (MAP-01E) tidak diulang.
**Asal-usul DTB/transformasi:** concatenated FDT (16) tidak butuh transformasi khusus; **tidak ada bukti** penambahan/penghapusan FDT, perubahan panjang, repacking setelah AVB, penambahan metadata pasca-descriptor; `original` di belakang DTB **tidak** bukti FDT#14/15 ditambahkan setelah AVB; hv2 DTB append sebelum AVB secara logis+artifact **PARTIAL**; historis **UNPROVEN.** `mkbootimg` (non-AVB lokal) → AVB external **PARTIAL** source; historis **UNPROVEN.**

## 7. Matriks hipotesis

| Hipotesis | Bukti pendukung | Bukti penyangkal | Status |
|---|---|---|---|
| Salah memilih file untuk hashing | avbtool `os.path.join(image_dir,pn+ext)`; MAP-01E `FileNotFoundError boot.img`; sibling mechanism | sibling scratch byte-identical; independent hash asli sama; mismatch tetap; no sibling stock | **mekanisme VERIFIED; instance ini UNPROVEN; bukan penyebab** |
| Descriptor dibuat dengan ukuran lebih pendek | `image_size`22.257.664 < `original`22.315.008; mid-FDT#14 | avbtool `image_size=image.image_size`+full hash+set same; no signing log; digest tetap tak cocok pada range itu | **UNPROVEN** (hipotesis, bukan bukti) |
| DTB berubah setelah descriptor dibuat | `image_size` mid-FDT14; gap non-kosong; `original` melewati DTB | semua FDT dalam `dtb_size`; no historis; FDT valid; dtbo ok; `original` aligned | **UNPROVEN** (tidak dibuktikan historis; tidak dinyatakan rusak) |
| Proses repacking setelah AVB | `original`+gap+appended vbmeta; `add_hash_footer` re-append; hv2 re-pad | idempotent truncate avbtool; no artifact re-append proof; FDT stok utuh; no local re-pack tooling output; no before/after pair | **UNPROVEN** |
| Interpretasi footer/descriptor keliru | menyebut `original`=partition vs `image_size`; sibling-name; NONE | parser re-trace byte+source benar; `original`=pre-append; `image_size`=hash range; dua lapis; tidak ada field kedua | **PARTIAL**: misread dicegah; sisa inkonsistensi artefak nyata |
| Artefak stock tidak konsisten | `image_size<original`; mid-FDT; digest tak cocok; `original=image+14p`; no source | `AVBf`+`AVB0`+`hv2`+FDT valid; no corruption proof; no repack proof; device effect UNPROVEN | **PARTIAL**: inkonsistensi artifact-level VERIFIED; **tidak** sama dengan "rusak"; `NONE`≠invalid |

## 8. Matriks bukti

| Klaim | Status | Bukti |
|---|---|---|
| baseline MAP-01B/C/D/E + artefak konsisten; pin sama | VERIFIED (baca) | paths; hashes; no changes |
| artefak stock & SHA256 & `AVBf`/`AVB0`/`hv2` | VERIFIED | byte; `480282ad…c522` |
| `image_size`22.257.664; `original`=`voff`22.315.008; selisih57.344=14p; aligned; mid-FDT#14 | VERIFIED | §5; MAP-01E |
| kernel end18.161.664; ramdisk end19.034.112; DTB start19.034.112 | VERIFIED | hv2 byte |
| DTB `dtb_size`3.276.863→end22.310.975; 16 concatenated FDT; FDT14/15; `totalsize`; `d0 0d fe ed`; no extra appended `__fixups__` | VERIFIED | split; `dtc`; MAP-01C/E |
| sisaFDT14+FDT15 53.311 non-kosong; zero pad4.033; vbmeta896; `AVBf`64; padded→partition | VERIFIED | byte scan |
| `image_size` vs `original` dua batas; `original`≠`image_size`; `original`=pre-append; `original`==`vbmeta_offset` | VERIFIED format; PARTIAL artifact | avbtool; footer |
| `AvbHashDescriptor.verify` memakai `image_size`,salt; `image_size`==original invariant avbtool | VERIFIED source | avbtool ~1969–2108 |
| `add_hash_footer`: hash full `image.image_size`; set `image_size`; append after digest; `original`; truncate; pad; `vbmeta_offset`; `AvbFooter` | VERIFIED source | ~3806–4030; CLI |
| `mkbootimg` lokal & `make_bootimg.py` hv2 **tanpa AVB**; mkbootimg biner absent | VERIFIED; provenance UNPROVEN | repo |
| `BOARD_AVB*`/`BOARD_AVB_BOOT*`/`BOARD_BOOTIMAGE_PARTITION_SIZE`/`add_hash_footer` stock | UNPROVEN (absen) | grep |
| proses pembentukan stock descriptor ditemukan | **UNPROVEN** | no signing source/logs |
| descriptor sebelum/sesudah DTB lengkap | PARTIAL logical/artifact; UNPROVEN historis | §4 §6 |
| `image_size` lebih pendek saat hash | UNPROVEN | §7; not proven |
| FDT14/15 ditambahkan setelah AVB | UNPROVEN | §7 |
| repacking setelah AVB | UNPROVEN | §7 |
| perbedaan image_size/original "sah" pada sweet | PARTIAL format; UNPROVEN pipeline | §6 |
| artifact stock tidak konsisten | **PARTIAL** | §6 §7; tidak="rusak" |
| penyebab digest mismatch terbukti | **UNPROVEN + BLOCKED** | MAP-01E konsisten |
| blocker | **BLOCKED** | §9 |
| `NONE`=all off | **tidak** | MAP-01E; source |
| device AVB enforcement/origin runtime | UNPROVEN | no ABL/runtime |

## 9. Blocker & hal yang belum terbukti

**Blocker konkret (BLOCKED):** (1) boot `image_size`=22.257.664 mid-FDT#14; (2) `image_size`≠`original`=`voff`=22.315.008 (+14p); (3) digest `8178fa32…` tidak direproduksi `SHA256(salt‖[0:image_size])`=`f491a9a7…`; (4) invariant `image_size==original` avbtool lokal dilanggar; **penyebab root-cause tak terbukti; metadata tak diubah; mismatch tak dipaksakan.** Bukti tak cukup menandai artefak "rusak", "dimodifikasi", atau "valid"; tidak ada concrete incompatibility baru selain blocker ini.
**UNPROVEN:** proses pembentukan stock AVB; command `add_hash_footer` stock; `BOARD_*`; signing key/provenance; Qualcomm fork; mkbootimg AVB chain historis; DTB digabung timing (historis); FDT14/15 ditambahkan setelah AVB; repacking setelah AVB; `image_size` shorter-at-signing; image tanpa DTB; before/after pair; sweet-specific `image_size==original` policy; device enforcement; original signed reference. (AOSP generic `add_hash_footer` semantics VERIFIED; sweet application UNPROVEN.)
**Klasifikasi ringkas Investigasi A–E:** A PARTIAL (source-generic VERIFIED; historis UNPROVEN); B VERIFIED structure + PARTIAL boundary; C PARTIAL (AOSP semantics VERIFIED; artifact inconsistency VERIFIED; sweet pipeline UNPROVEN); D PARTIAL (16-FDT structure VERIFIED; transform historis UNPROVEN); E hypothesis matrix done; **global BLOCKED.**

## 10. Jawaban penutup wajib

1. **Proses pembentukan stock AVB descriptor berhasil ditemukan?** **UNPROVEN** — tidak; hanya semantik generic `avbtool` source + artifact. Tidak ditemukan perintah/konfigurasi stock lokal.
2. **Bukti descriptor dibuat sebelum/sesudah DTB lengkap?** **PARTIAL** logical/artifact (DTB dalam rentang hash & `original` di belakang DTB; `add_hash_footer` hash image penuh lalu append); **UNPROVEN** historis.
3. **Perbedaan `image_size` vs `original_image_size` sah menurut implementasi AOSP yang ditemukan?** **PARTIAL** format (`AvbHashDescriptor.verify` vs `AvbFooter` terpisah; tak hard-equality di parser); **BUT** avbtool `add_hash_footer` lokal menghasilkan `image_size==original==vbmeta_offset`; artefak melanggar; **sah-pada-sweet UNPROVEN; inkonsistensi artifact-level VERIFIED.**
4. **FDT#14 & FDT#15 terbukti ditambahkan setelah descriptor dibuat?** **UNPROVEN**; keduanya dalam `dtb_size`; `image_size` memotong FDT14 bukan bukti penambahan setelah AVB.
5. **Bukti boot image mengalami repacking setelah AVB descriptor dibuat?** **UNPROVEN.**
6. **Penyebab hash mismatch sudah terbukti?** **UNPROVEN + BLOCKED.**
7. **Blocker dapat ditutup/tetap BLOCKED/berubah PARTIAL?** **tetap BLOCKED.** (Sub-klaim PARTIAL; penyebab digest & provenance tak terbukti; tidak ada perubahan artefak/AVB.)
8. **Bukti tambahan paling bernilai investigasi berikutnya?** **Artefak referensi original + provenance read-only**: (a) original signed `boot.img` **sebelum** `add_hash_footer` (byte) + salinan **setelah** (pair) untuk bandingkan `image_size`/`original` & `SHA256(salt‖…)`; (b) **source/versi `avbtool` + pipeline (`mkbootimg`→`avbtool add_hash_footer`) Xiaomi/AOSP** + `BOARD_AVB*` + `BOARD_BOOTIMAGE_PARTITION_SIZE` + **signing log** read-only; (c) pastikan `<dirname>/boot.img` sibling byte-identical; (d) **source ABL `sweet` read-only** untuk `original_image_size`/`image_size` handling & enforcement; (e) `vbmeta` partisi **dari backup file** (bukan block read); (f) backup `boot-miui-backup.img`. **Tidak** modifikasi AVB/memaksakan hash.

## 11. Kesimpulan

Fakta byte MAP-01E dikuatkan; hv2+16FDT+DTB batas dipetakan; **padding/sisa DTB dipisah; `image_size`≠`original`; `image_size` mid-FDT14; original+14p; no appended __fixups__; `AVBf`/`AVB0` valid**; semantik AOSP `add_hash_footer`/`AvbFooter`/`AvbHashDescriptor` ditelusuri; **`image_size==original` invariant avbtool lokal; artefak melanggar; pipeline stock tak ditemukan; tidak menyimpulkan proses historis generik; tidak menyatakan rusak/valid; penyebab mismatch tidak dibuktikan; blocker `boot` AVB tetap BLOCKED.** `Algorithm NONE` dua-lapis. Repo bersih; artefak tak diubah.

## 12. Rekomendasi berikutnya (butuh persetujuan; tidak dieksekusi)

Lihat §10 poin 8. **Jangan** modifikasi AVB/artefak; **jangan** memaksakan digest; **jangan** membuat vbmeta; **jangan** memulai tahap lain tanpa instruksi eksplisit.

## 13. Penutup

Ringkasan Indonesia §1/§9/§10. File: `~/MAP-01F-AVB-DESCRIPTOR-PROVENANCE.md`. **Repository bersih** (`git status --porcelain` kosong). **Semua pin tidak berubah.** **Artefak tidak dimodifikasi.** **Tidak ada build/flash/reboot/`dd`/akses block partition/clone/download/commit/push.** **Tidak memulai MAP-01G, MAP-02, atau B.3.** BERHENTI menunggu instruksi pengguna.
