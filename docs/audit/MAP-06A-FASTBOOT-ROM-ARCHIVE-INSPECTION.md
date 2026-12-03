# MAP-06A — Fastboot ROM Archive Inspection (READ-ONLY)

**MAP-06A, bukan MAP-07/MAP-08.** Perangkat Xiaomi Redmi Note 10 Pro Global sweet M2101K6G SM7150. Target **NO HALIUM** (tidak disentuh; no MAP-07/MAP-08). **READ-ONLY; tidak mengekstrak arsip; tidak membuat salinan; tidak mengubah/menghapus arsip; tidak download ulang; tidak membaca block device; tidak mengakses `super` perangkat; tidak `dd`; tidak build/flash/reboot; tidak mengubah repo/pins.** Inspeksi `tar` listing + streaming read in-memory (`tar -tzf`,`tar -xO`,`tarfile`,header parse); **tidak menulis file ekstraksi.** Bahasa Indonesia; nama teknis dipertahankan. Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE.**

## 1. Tujuan

Menemukan apakah Fastboot ROM `.tgz` Xiaomi Redmi Note 10 Pro sweet baru diunduh memuat `super.img`,`super.img_sparsechunk.*`,`images/super.img`, Metadata LP, konfigurasi Dynamic Partitions. **No assumption `.tgz` mengandung `super.img` sebelum diperiksa.**

## 2. Artefak

1. **`/sdcard/Download`** diperiksa; **`.tgz` baru diunduh ditemukan**: `/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`.
   - **Nama lengkap** `sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`; sweet global `V14.0.2.0.TKFIDXM`,Android13,`2023-03-21`; suffix `8e9aac828d`.
   - **Ukuran** **6.192.054.823 byte** (`stat`).
   - **SHA256** **`1f57945a6086710d7f46f4dfc3feb252303d14016bba3a2a39c002eab49dac40`** (`sha256sum`, read-only).
   - **89 entries**; root `sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0/`,`images/`; `flash_all*.bat`,XML,`.mbn`,`.bin`,`.img`,`NON-HLOS`,`gpt_*`,`partition.xml`,`rawprogram*`,`patch*`,`userdata.img`,`metadata.img`,`cache`,`cust`,`recovery`,`vbmeta*`,`super`. **No extraction.**
   (konteks MAP-06: `miui_…13.0.zip` separate; not this.)
2. **Matching `META-INF/`/version:** root `sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0`, name `V14.0.2.0.TKFIDXM`,`13.0`,`2023-03-21`,`images/`,fastboot flash scripts; **not claiming kriptografis Xiaomi; no signing check kita.**

## 3. Pemeriksaan nama

Cari `super.img`,`super.img_sparsechunk.*`,`super_empty.img`,`metadata.img`,`vbmeta.img`,`dynamic_partitions_op_list`,`images/`,`super`,`sparsechunk`,`lp_`,`dynamic`,`partition`:
- **`images/super.img` FOUND.**
- **No `super.img_sparsechunk.*`.**
- **No `super_empty.img`.**
- **`images/metadata.img` FOUND** (metadata partition image, not LP metadata; **not `metadata` LP artifact;** not separate LP).
- **`images/vbmeta.img` FOUND** (8.192) + `images/vbmeta_system.img` (4.096).
- `images/partition.xml`,`images/rawprogram*`,`images/gpt_*`,`images/patch*` (GPT; not LP `super` inner; **GPT read not kita**); `images/userdata.img`,`images/cache.img`,`images/metadata.img`; `flash_all*`.
- **`dynamic_partitions_op_list` NOT in this .tgz** (it was in MIUI zip MAP-06; **not LP metadata anyway**); no `dynamic_partitions_op_list` hit; no `lp_metadata` named; **no separate LP.** `images/` present. **metadata LP must be inside `super.img`; not read kita MAP-06A.**

## 4. Kandidat super

- **`sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0/images/super.img`** size **8.055.743.804 byte** (`tar -tzv`,`m.size`=8055743804). `metadata.img`=49.228. `partition.xml`=18.115. `vbmeta`=8.192,`vbmeta_system`=4.096.
- **SPARSE image!** header (streamed first 32 bytes read-only): `magic=0xed26ff3a` (`3a ff 26 ed`,**Android sparse** `SPARSE_HEADER_MAGIC`), `major=1 minor=0`,`file_hdr_sz=28`,`chunk_hdr_sz=12`,**`blk_sz=4096`**,**`total_blks=2228224`**,**`total_chunks=395`**,`image_checksum`. **Total output bytes = total_blks×blk_sz = 9.126.805.504.** Not raw LP-first; must be interpreted as Android sparse → unsparse in-memory/future read-only (not done; no disk extraction; not MAP-07).
- **No `super.img_sparsechunk.*` separate files**; sparse chunks are internal to `super.img`. `super_empty` no.

## 5. Sparse chunks completeness

Single `super.img`; no `super.img_sparsechunk.N` sequence to order. **Streamed sparse chunk table read-only in-memory (no extraction): `total_chunks`=395 == parsed=395; `Σ(chunk_sz)`=2.228.224 == `total_blks`=2.228.224; ordered chunks; complete in archive; no missing chunk number; no `super.img_sparsechunk.*`.** (Android sparse `CHUNK_TYPE_RAW/FILL/DONT_CARE/CRC`,`total_blks`,`total_chunks`; not full LP validation kita.) Archive integrity not re-proven beyond gzip reading + sha256 source. **Sparse `super` completeness in `.tgz` VERIFIED; LP metadata inside not validated MAP-06A.**

## 6. `dynamic_partitions_op_list` & LP

`dynamic_partitions_op_list` NOT in `.tgz`; **not pengganti LP metadata.** `metadata.img` is `metadata` partition, **not** `super` LP `LpMetadata`. `gpt_*`,`partition.xml`,`rawprogram*`,`flash_all` not LP `super`. **LP inside `super.img` not read kita**; format MAP-05; `liblp` NOT FOUND. **Separate LP metadata NOT FOUND in this archive.**

## 7. Keputusan akhir

**`SUPER IMAGE FOUND`.**
`/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`,SHA256 `1f57945a…ac40`,6.192.054.823 B,`images/super.img`,8.055.743.804 B,**Android sparse magic 0xed26ff3a,total_blks2.228.224,total_chunks395 complete, blk4096, total9.126.805.504.** Not `SUPER SPARSE CHUNKS FOUND` (single sparse; no `super.img_sparsechunk.*`); not `LP METADATA FOUND SEPARATELY`; not `SUPER IMAGE NOT FOUND`; not `INSUFFICIENT EVIDENCE`. **Hanya inventory; no extraction; no MAP-07; no LP re-do; no build/flash/block read kita; repo clean; pins sama; NO HALIUM.** STOP.
