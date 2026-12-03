# MAP-01E — Investigasi Forensik AVB Boot Hash Mismatch

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, command, kode dipertahankan. **READ-ONLY sepenuhnya.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED**.
Blocker AVB sebelumnya (MAP-01B/C/D): `boot` hash digest `8178fa32…` tidak direkonsiliasi; status **BLOCKED**. Audit ini **tidak** memaksakan kecocokan.

## 1. Ringkasan eksekutif

- **File yang benar-benar di-hash:** implementasi `avbtool` lokal `/data/data/com.termux/files/usr/bin/avbtool`, class `AvbHashDescriptor.verify()` (TAG=2), bila `partition_name` tidak kosong **tidak** memakai `image_containing_descriptor` melainkan membuka **`os.path.join(image_dir, self.partition_name + image_ext)`**, di mana `image_dir=os.path.dirname(image_filename)`, `image_ext=os.path.splitext(image_filename)[1]`. Untuk descriptor `partition_name=b'boot'`, artefak `--image X`, ia membaca **`<dirname(X)>/boot<ext(X)>`** (di sini `boot.img`), **bukan selalu file `X`**. Kemudian `data = image.read(self.image_size)`; `sha256(salt‖data)`.
- **Sibling `boot.img`:** `/sdcard/KOS-DIAG/boot.img` **tidak ada**; artefak stok adalah `/sdcard/KOS-DIAG/boot-current.img`. Bukti: `ls` gagal; invocation `avbtool verify_image --image /sdcard/KOS-DIAG/boot-current.img` (tanpa salinan scratch) berakhir `FileNotFoundError … '/sdcard/KOS-DIAG/boot.img'`. **Kemungkinan konfusi sibling-name BENAR-BENAR ADA di implementasi** dan menjelaskan kegagalan `FileNotFoundError`, **dan dapat menjelaskan klaim `mismatch` jika pemanggilan sebelumnya memakai `image_dir` yang memuat `boot.img` berbeda**. **Tapi** bukti lokal kita menunjukkan: invocation mismatch sebelumnya dijalankan di **scratch kosong** dengan satu salinan **byte-identical** `cp …/boot-current.img $S/boot.img` (`cmp` IDENTICAL; SHA256 sama `480282ad…c522`) → `avbtool verify_image --image boot.img` mencetak `sha256 digest of boot.img does not match digest in descriptor`. Sibling yang di-hash **identik byte** dengan `boot-current.img`. **Jadi sibling-name confusion TIDAK membuktikan mismatch pada artefak ini.**
- **Verifikasi independen (read-only, tanpa menyalin/mengubah apa pun, mengurai vbmeta sendiri dari byte artefak):** `vbmeta` `AVB0`; auth0; aux640; **alg=0 `NONE`**; `pubkey_len=0`; `desc_off=0`; `desc_len=592`; `rollback=0`; `flags=0`; `rloc=0`; release `avbtool 1.1.0`. Hash descriptor **tag=2**; `partition_name=b'boot'`(len4); **`image_size=22.257.664`**; `hash_algorithm=b'sha256'`; `salt_len=32`; `digest_len=32`; `dflags=0`; `nbf=184`; salt `a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f`; digest `8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632`. Range `[0,22.257.664)` len=22.257.664; `SHA256(salt‖img[0:22.257.664])`=`f491a9a78a42a2c7d7caea45098bacfa04721538f77eece10fbfd6238778ab16` ≠ digest. Range `[0,22.315.008)` len=22.315.008; `salt‖…`=`c43410adb623c500282aa9dbcc37704f143f9db4ebeec0af3278c1bef62721aa` ≠ digest. Tanpa salt juga tidak. Konsisten `avbtool info_image` + `verify_image`. **Salt & digest benar; parser benar; ukuran benar; digest tidak cocok.**
- **Kritis — batas `image_size` vs isi artefak:** hv2 DTB region `dtb_size=3.276.863` @19.034.112 → **DTB end=22.310.975**; `original_image_size`=`vbmeta_offset`=**22.315.008**. **`image_size`=22.257.664 TIDAK mengakhiri image; ia berhenti DI DALAM FDT #14.** FDT#14 start 21.915.596 size 395.206 → FDT#14 end 22.310.802; FDT#15 22.310.802..22.310.975. `image_size`=22.257.664 < FDT#14 end. Gap `[22.257.664, 22.315.008)` = **57.344 B = 14×4096**: `[22.257.664,22.310.975)` 53.311 B **non-kosong** (sisa FDT#14 + FDT#15; 47.471 nonzero byte total gap; string FDT `/soc/...`,`qcom,rtic-id`,`MP_DATA`); `[22.310.975,22.315.008)` **4.033 B NOL**. Setelah `vbmeta_offset+vbmeta_size=22.315.904`, pad nol → `AVBf` footer @134.217.664 → file 134.217.728. **Bagian selisih BUKAN seluruhnya padding; BUKAN "trailing __fixups__ appended"; BUKAN indeks/struktur ekstra;** ia **sisa DTB + zero pad**. (Koreksi atas formulasi "trailing fixups" di laporan sebelumnya.) `image_size` & `original_image_size` keduanya %4096==0; `original = image + 14 pages`.
- **Inkonsistensi terbukti:** descriptor `image_size`=22.257.664 **≠** `original_image_size`=`vbmeta_offset`=22.315.008 **≠** akhir isi image 22.310.975; rentang hash berhenti mid-FDT#14. **Inkonsistensi artefak-level VERIFIED.** **Penyebab mismatch digest tidak dapat dibuktikan** dari artefak lokal saja. **Jangan menebak; tidak ada metadata diubah.**
- **Algorithm `NONE`:** `verify_vbmeta_signature` mengembalikan `True` untuk `alg_name=='NONE'` ("not signed"), **tapi `AvbHashDescriptor.verify()` tetap dijalankan** → hash tetap diperiksa. Dua lapis dipisah. `NONE` ≠ AVB dimatikan; `NONE` ≠ digest valid. **AVB signature-layer tidak ada public key (`pubkey_len=0`, auth0); artifact structure `AVBf`+vbmeta `AVB0` VERIFIED; device enforcement UNPROVEN.**
- **Hasil blocker AVB:** **tetap BLOCKED.** Bukan "dapat ditutup". Bukan PARTIAL: kendala konkret terbukti (digest tak cocok + inkonsistensi ukuran) namun penyebab root-cause tak terbukti. Klasifikasi per pertanyaan §8.

## 2. Metodologi

READ-ONLY. Sumber baseline: `~/MAP-01B-STOCK-SWEET-BOOT-ARTIFACT-EVIDENCE-AUDIT.md`, `~/MAP-01C-BOOT-DTB-DTBO-AVB-RECONCILIATION.md`, `~/MAP-01D-BOOTCHAIN-RECONCILIATION.md`. Artefak: `/sdcard/KOS-DIAG/boot-current.img`, `/sdcard/KOS-DIAG/dtbo-current.img`. **Tidak ada** mengubah repository/file sumber; **tidak ada** mengubah `boot.img`,`dtbo.img`,vbmeta,AVB footer,descriptor,DTB,DTBO; **tidak ada** `dd`; **tidak ada** block partition; **tidak ada** flash/reboot/build/workflow; **tidak ada** image repack/truncate/konversi; **tidak ada** clone/download; **tidak ada** commit/push; **tidak memulai MAP-02/MAP-01E-tahap-lain/B.3.** Satu-satunya file baru: laporan ini. Tidak ada penulisan scratch selain **membaca**; MAP-01C scratch sebelumnya tidak disentuh. Perintah read-only memakai Python read; `avbtool` di-set read-only (`ImageHandler(..., read_only=True)`; earlier scratch copy sudah dihapus dari pertimbangan; hanya `ls`,`cmp`,`sha256sum`,`stat`,`git status`). **Heredoc shell quoted `'EOF'`.** Baseline artefak **tidak dianggap fakta yang dipaksakan**; semua diverifikasi ulang.

## 3. Sumber AOSP `avbtool` yang digunakan

Sumber lokal `/data/data/com.termux/files/usr/bin/avbtool` (python; release vbmeta `avbtool 1.1.0`; CLI prints `avbtool 1.1.0`, dtbo `avbtool 1.2.0`). Tidak download. Simbol & baris (snapshot lokal):
- `AvbHashDescriptor` **TAG=2**, `RESERVED=60`, `SIZE=132`, `FORMAT_STRING='!QQ Q 32s L L L L 60s'`; `verify()` (≈baris 2075–2108): `if not self.partition_name: image_filename=image_containing_descriptor.filename; image=image_containing_descriptor; else: image_filename=os.path.join(image_dir, self.partition_name + image_ext); image=ImageHandler(image_filename, read_only=True)`; `data=image.read(self.image_size)`; `ha=hashlib.new(self.hash_algorithm); ha.update(self.salt); ha.update(data); digest=ha.digest()`; `if self.digest and digest!=self.digest: … '{} digest of {} does not match digest in descriptor'; return False`; else `'Successfully verified {} hash of {} for image of {} bytes'`. **"Nothing to do" TIDAK untuk AvbHashDescriptor.**
- `Avb.verify_image` (≈2913–2985): `image_dir=os.path.dirname(image_filename)`; `image_ext=os.path.splitext(image_filename)[1]`; `image=ImageHandler(image_filename, read_only=True)`; `_parse_image(image)`; `offset=footer.vbmeta_offset`; read vbmeta; `verify_vbmeta_signature(header, vbmeta_blob)`; public key `pubkey_len`; descriptors `.verify(image_dir, image_ext, …, image_containing_descriptor=image, …)`. `--image` (`args.image.name`).
- `verify_vbmeta_signature` (≈997–1015): `lookup_algorithm_by_type`; **`if alg_name=='NONE': return True`** ("not signed"); else openssl signature. → **Algorithm NONE melewati verifikasi *signature*, BUKAN verifikasi *hash descriptor*.**
- `AvbVBMetaHeader` `SIZE=256`, `FORMAT_STRING='!4s2L 2Q L 2Q 2Q 2Q 2Q 2Q Q L L 47s x 80x'`, `MAGIC=b'AVB0'`, `RESERVED=80`. Footer `AVBf` `HEADER_FORMAT='<I4H4I'`, `original_image_size`,`vbmeta_offset`,`vbmeta_size`. `_parse_image`. `ImageHandler(read_only=True)`. `info_image` (`print_desc` Hash). `mkdtboimg` **tidak** relevan AVB boot.
- Catatan footer `AVBf` vs vbmeta `AVB0` dibedakan. `print_partition_digests`, `calculate_vbmeta_digest` tidak dipakai untuk mencocokkan; verifikasi independen memakai struktur di atas.
- (Earlier `FileNotFoundError` di attempt `--image /sdcard/KOS-DIAG/boot-current.img` tanpa sibling `boot.img` tercatat sebagai bukti §4.)

## 4. Path & identitas artefak

**boot-current.img**: path `/sdcard/KOS-DIAG/boot-current.img`; size **134.217.728**; SHA256 **`480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`**; magic `ANDROID!`; file tetap; sibling `/sdcard/KOS-DIAG/boot.img` **tidak ada**; `original_image_size`=22.315.008≠size partisi-image; footer padded ke 134.217.728. Konsisten MAP-01B/01C/01D.
**Sibling `boot.img`:** tidak ada di `/sdcard/KOS-DIAG`; `work/dryrun/boot.img` (16.384 B, SHA256 `aabbec7e…443`, tanpa `AVBf`, bukan stok) **tidak** di image_dir artefak stok. Scratch MAP-01C `map01c/boot.img` byte-identical (tidak dipakai ulang).
**File yang benar-benar dibaca pada invocation kita:** run `verify_image --image boot-current.img` (tanpa sibling) → sibling dicari `boot.img`, **gagal FileNotFoundError**; **footer+vbmeta tetap terbaca dari file input** sebelum kegagalan hash; hash-file aktual **tidak terverifikasi dari output** → UNPROVEN untuk itu; run scratch identik `boot.img` → hash-file = scratch copy byte-identical boot-current; run independen kita → hash-file = `/sdcard/KOS-DIAG/boot-current.img`. **Footer/vbmeta source** = file input; **digest source** = sibling/path join §3; **digest target** = descriptor dalam vbmeta; **file digest** SHA256 file ≠ digest field.
**Apakah file aktual dapat dipastikan?** `FileNotFoundError`+`cmp`+sha256 → untuk invocation kita **VERIFIED**; untuk invocation "sebelumnya" di luar sesi ini **UNPROVEN** (tidak ada log path).
**dtbo-current.img** konsisten MAP-01B/01C; `dtbo` digest VERIFIED; tidak relevan mismatch `boot`. Pin kernel tidak disentuh.

## 5. Tabel rentang byte (boot-current.img; basis absolut file)

| Awal | Akhir eksklusif | Ukuran | Isi yang terbukti |
|---|---|---|---|
| 0 | 4.096 | 4.096 | header `ANDROID!` hv2 p4096 hdr1660; cmdline; `kernel_size`… |
| 4.096 | 18.161.664 | 18.156.950→18.161.664 pad | kernel gzip 4.14.190-perf; pad→page |
| 18.161.664 | 19.034.112 | 871.576→872.192 pad | ramdisk gzip; pad |
| 19.034.112 | 22.310.802 | → | DTB region start; FDT0…FDT14 (16 FDT total region 3.276.863→22.310.975); **FDT#11 @20.724.488 sdmmagpie**; **FDT#14 @21.915.596→22.310.802** |
| **22.257.664** | 22.310.802 | 53.119 | **dalam FDT#14; `image_size` boundary; non-kosong; string FDT `/soc/…`, dll.** |
| 22.257.664 | 22.310.975 | 53.311 | sisa FDT#14 + FDT#15 (`qcom,rtic-id`,`MP_DATA`); **non-kosong** |
| 22.310.802 | 22.310.975 | 173 | **FDT#15 stub** |
| 22.310.975 | 22.315.008 | **4.033** | **nol** (DTB end→`vbmeta_offset`, page pad 4096) |
| 22.257.664 | 22.315.008 | **57.344 =14×4096** | **gap selisih**; non-kosong 47.471; **`image_size`→`original_image_size`; BUKAN seluruh padding** |
| **22.257.664** | **22.257.664** | **0** | **`image_size` hash range end (exclusive)**; hash `[0,22.257.664)` |
| 22.315.008 | **22.315.904** | **896** | **appended vbmeta `AVB0`** (hdr256+auth0+aux640; HashDesc+Props); hash @desc; no signature; no chain |
| 22.315.008 | 22.315.008 | 0 | `original_image_size`=`vbmeta_offset`; **`image_size`≠`original_image_size`** |
| 22.315.904 | 134.217.664 | pad | nol padding |
| **134.217.664** | **134.217.728** | **64** | **AVB footer `AVBf` v1.0** (`orig`,`voff`,`vsize`; LE) |
| 134.217.728 | 134.217.728 | 0 | end file (128 MiB) |

Page size Android **4096**; `image_size`,`original_image_size`,`vbmeta_offset` %4096==0; `original=image+14 pages`; footer size64; vbmeta 896; total `vbmeta_offset+896`→pad→footer→file end. **hv2 actual DTB end 22.310.975 vs descriptor `image_size` 22.257.664 vs `original_image_size` 22.315.008.** Hash rentang **bukan** diperpanjang ke `original_image_size`. (Tidak ada hashtree/dm-verity untuk `boot`; Hash Descriptor, bukan Hashtree.)

## 6. Perhitungan hash

File stok asli read-only; tidak truncate/copy/modify. Path lengkap + size + SHA256 file tercatat §4. Salt & digest dibaca dari descriptor byte (bukan hardcode). **Rumus `SHA256(salt ‖ image_data)`.**
- range A `[0, image_size-1]` = `[0,22.257.663]` end-excl `22.257.664` len=22.257.664; computed `f491a9a78a42a2c7d7caea45098bacfa04721538f77eece10fbfd6238778ab16`; **target `8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632`; tidak cocok.**
- range B `[0, original_image_size-1]`=`[0,22.315.007]` end-excl `22.315.008` len=22.315.008; computed `c43410adb623c500282aa9dbcc37704f143f9db4ebeec0af3278c1bef62721aa`; **tidak cocok.**
- rentang lain hanya jika didukung struktur: `d[:n]` tanpa salt; `salt‖[0:22.310.975]`,`salt‖[0:22.315.904]`,`salt‖[0:134.217.664]`,`salt‖[0:134.217.728-64]`; padded-zeros-to-`vbmeta_offset`; n={…}; `image_size`+padded; **semua tidak cocok**; `avbtool verify_image` reproduksi. **Rentang lain tidak didukung format; tidak diuji berlebihan; tidak memaksakan.** `bytes read` tercatat; **read penuh; tidak truncation.**
- **avbtool sebenarnya:** `image.read(self.image_size)` (image_size), `ha.update(self.salt); ha.update(data)`, `digest!=self.digest`, file `os.path.join(image_dir, partition_name+image_ext)`. **Sama dengan independen kita; konsisten kegagalan.** Digest `boot` di **artifact** tidak cocok; **AVB device-level tidak disimpulkan.**

## 7. Rekonsiliasi ukuran (matematis & byte-level)

`image_size`=22.257.664; `original_image_size`=`vbmeta_offset`=22.315.008; selisih **57.344=14×4096**; `image_size`%4096==0; `original`%4096==0; page **4096**; hv2 `dtb_size=3.276.863`→DTB end22.310.975; `kernel`→18.161.664; `ramdisk`→19.034.112; DTB start19.034.112. Footer **64** @`len-64`=134.217.664→134.217.728; vbmeta **896** @22.315.008→22.315.904→pad→footer. `image_size` **bukan** `original_image_size`; `original` **bukan** partition size; `original` ≠ DTB end; `image_size` **mid-FDT#14**; gap non-kosong + zero pad. **`image_size` & `original_image_size` = dua batas berbeda**, BUKAN otomatis invalid hanya karena beda; **tapi inkonsisten dengan isi artefak & target digest.** Padding/trailing fixups **tidak** menjelaskan mismatch; **bagian selisih BUKAN seluruh padding**; trailing zero **4.033** hanya bagian. Tidak ada trailing `__fixups__` appended di luar FDT.

## 8. Validasi struktur Hash Descriptor & matriks bukti

**Descriptor** (AOSP `AvbHashDescriptor`): tag=2; `num_bytes_following`=184; header `!QQ Q 32s L L L L 60s`; `image_size` off; `hash_algorithm` 32s NUL; `partition_name_len`=4; `salt_len`=32; `digest_len`=32; `flags`=0; `reserved60`; layout `partition_name‖salt‖digest‖pad8`; **endianness big-endian `!`**; descriptor `d_off=0`,`d_len=592`, `SIZE=132`, padded to 8; `AvbVBMetaHeader` `!4s2L…`, `SIZE=256`, little? **AVB = big-endian `!`** (avbtool uses `!`); DTBO `0xd7b7ab1e` BE separate. `partition_name=b'boot'`; **Hash Descriptor, bukan Hashtree**; berasal vbmeta `AVB0` dalam `AVBf` footer; `image_containing_descriptor` vs sibling §3. **Tidak ada footer/vbmeta kedua yang membingungkan** (satu `AVBf`, satu `AVB0`; `AVBf`-scan hanya satu; FDT `d0 0d fe ed` bukan AVB). Parser **membaca `image_size` offset tepat**; **bukan Hashtree field**; **tidak** mengubah descriptor.

| Pertanyaan | Status | Bukti | Kesimpulan |
|---|---|---|---|
| 1 `avbtool` sebelumnya benar-benar meng-hash `boot-current.img`? | PARTIAL | §3/§4 source + `cmp` + runs; **FileNotFoundError sibling**; scratch identik; invocation eksternal tak ter-log | pada run kita VERIFIED; klaim historis eksternal UNPROVEN |
| 2 kemungkinan `avbtool` justru meng-hash sibling `boot.img`? | VERIFIED (mekanisme) / UNPROVEN (instance ini) | `os.path.join(image_dir, partition_name+image_ext)`; `/sdcard/.../boot.img` absent→error; scratch identik→mismatch; `work/dryrun/boot.img` beda-dir & no AVB | **konfusi sibling MUNGKIN & nyata mekanisme; TIDAK menjelaskan mismatch artefak ini** |
| 3 digest cocok jika file & rentang byte benar? | **BLOCKED** | salt+digest parse benar; `sha256(salt‖[0:image_size])`=f491a9a7…≠8178fa32…; rentang lain gagal; avbtool sama | **tidak cocok pada artefak ini** |
| 4 57.344 B data sah/fixups/padding/kombinasi? | VERIFIED structure | §5 §7 | **kombinasi: sisa FDT#14 + FDT#15 (non-kosong) + 4.033 nol pad; BUKAN seluruh padding; BUKAN __fixups__ appended** |
| 5 `image_size` descriptor konsisten struktur artefak? | **BLOCKED** (inkonsisten terbukti) | `image_size` mid-FDT#14; `image_size`<`original`<DTBend<…; `original`=image+14p; target digest tak cocok | **inkonsistensi artefak-level; penyebab digest tak terbukti** |
| 6 penyebab mismatch berhasil dibuktikan? | **UNPROVEN + BLOCKED** | semua hipotesis diuji read-only; penyebab root-cause tak ditemukan; metadata tak diubah | **tidak dibuktikan; tidak ditebak** |
| 7 blocker AVB dapat ditutup/PARTIAL/tetap BLOCKED? | **BLOCKED** | 3-6; kendala konkret + root-cause absent | **tetap BLOCKED**; bukan PARTIAL; bukan ditutup |
| `Algorithm NONE` → semua AVB nonaktif? | **tidak** | `verify_vbmeta_signature NONE→True`; HashDesc tetap; `pubkey_len=0` auth0 | dua lapis dipisah |
| `AVBf` footer/`AVB0`/tag2/salt/digest/offset/align/no chain/no key | VERIFIED | byte + source | §3-§8 |
| device enforcement / orange-unlocked / rollback policy | UNPROVEN | no ABL/runtime; MAP-01B/01C docs PARTIAL | tidak disimpulkan |

**Sub-status:** Investigasi A PARTIAL→hipotesis sibling VERIFIED mekanisme / instance UNPROVEN; **mismatch BLOCKED**. B VERIFIED rentang + BLOCKED hasil. C VERIFIED struktur + inkonsistensi terbukti + BLOCKED. D VERIFIED. E VERIFIED. **Global blocker AVB `boot`: tetap BLOCKED.**

## 9. Kesimpulan

Artefak `boot-current.img` stok sweet **format valid** & footer/vbmeta **structure valid**; Hash Descriptor `boot` sha256 salt terbaca; `image_size`=22.257.664; gap57.344=14p+struktur+pad; `original`=22.315.008; `NONE` signature dilewati tapi **hash tidak**; **digest `boot` tidak dapat direproduksi**; **ukuran inkonsisten**; **penyebab root-cause tak terbukti**; **sibling `boot.img` konfusi mekanisme AOSP nyata namun tidak membuktikan penyebab pada artefak ini**; **blocker AVB tetap BLOCKED**. Tidak ada perubahan artefak/AVB; repo bersih; pin sama. (Koreksi: bagian selisih **sisa DTB FDT#14/15 + pad**, bukan "trailing __fixups__ appended".)

## 10. Rekomendasi berikutnya (butuh persetujuan pengguna; tidak dieksekusi)

1. Saat memanggil `avbtool verify_image`, pastikan `<dirname>/boot.img` yang ada **byte-identical** dengan artefak yang dimaksud atau pilih `image_dir` tepat; jangan asumsikan `--image <nama-berbeda>` meng-hash file itu. (Hanya higiene CLI read-only; **tidak** menyelesaikan mismatch.)
2. Cari provenans artefak stok (image asli saat signing; versi avbtool signing; `image_size` original 22.257.664 vs 22.315.008) **read-only**; simpan byte referensi untuk `image_size` range agar `sha256(salt‖…)` diuji terhadap digest tanpa modifikasi.
3. Bandingkan `boot-current.img` dengan backup `/sdcard/KOS-DIAG/boot-miui-backup.img` (identik MAP-01B) & partisi backup **file** (bukan block read); periksa lebih dari satu `AVBf`/`AVB0` read-only.
4. Verifikasi enforcement ABL `sweet` hanya dengan **source ABL read-only** + log runtime kemudian; `NONE`≠device pass. **Jangan** modifikasi AVB/memaksakan hash.
5. **Jangan** memulai tahap lain tanpa instruksi eksplisit pengguna.

## 11. Penutup

Ringkasan Indonesia + status tersedia di atas. File laporan: `~/MAP-01E-AVB-HASH-FORENSIC-INVESTIGATION.md`. **Repository tetap bersih** (`git status --porcelain` kosong). **Semua pin tidak berubah** (kernel `fd78d179…`, config `c260b3af…`, LLVM18.1.3, `7.1.0-sm7150+`, U-Boot `f8c04469…`, systemd `db11bab…` tak ditemukan, tak dibuat). **Tidak ada artefak dimodifikasi; tidak ada build/flash/reboot/akses block partition; tidak ada `dd`; tidak ada file repo berubah; tidak memulai MAP-02, MAP-01E tahap lain, atau B.3.** BERHENTI menunggu instruksi pengguna.
