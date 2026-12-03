# MAP-06B — Native Super Image LP Metadata Forensic Analysis (READ-ONLY, bounded in-memory)

**MAP-06B, bukan MAP-07/MAP-08.** Perangkat Xiaomi Redmi Note 10 Pro Global sweet M2101K6G SM7150. Target **NO HALIUM**. **READ-ONLY sepenuhnya.** Bahasa Indonesia; nama teknis, identifier, path, kode dipertahankan. Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE**.

## 0. Batasan (dipatuhi)

**Tidak mengekstrak `super.img`; tidak membuat salinan raw; tidak sparse-expanded image; tidak temp file; tidak membaca seluruh 9.1GB ke RAM; tidak mengubah arsip; tidak mengakses block device; tidak build; tidak menulis parser/kode; tidak fixture; tidak membuat initramfs/rootfs; tidak membuat device-mapper mapping; tidak membuat partisi; tidak flash/reboot; tidak `dd`; tidak clone/download; tidak commit/push; tidak memulai MAP-07/MAP-08; no Halium; tidak mengubah kernel v7.2/pins.** Pemeriksaan **in-memory bounded** (`tarfile` streaming `r:gz`,`extractfile`,`tar -xO`-equivalent, read only needed region ≤ ~8MB logical buffer; never write). Satu-satunya file baru: laporan ini. `git status` bersih. Pin `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,U-Boot `f8c04469…`,systemd `db11bab…`,`BOOT_*`,kernel `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812`,v7.2 `dm-linear`,`dm-ioctl`,MAP-05 sama. **no `UTROOT` created.** `memory sufficient`; no workaround extraction. `dynamic_partitions_op_list` not pengganti.

## 1. Identitas arsip & anggota

- **Arsip** `/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`; size 6.192.054.823; **SHA256 `1f57945a6086710d7f46f4dfc3feb252303d14016bba3a2a39c002eab49dac40`**; stock Fastboot ROM `sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0`,V14.0.2.0.TKFIDXM,Android13,2023-03-21.
- **Anggota** `sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0/images/super.img` (no leading space; MAP-06A inventory). size **8.055.743.804**; inside-archive; no extraction.

## 2. Sparse header & validasi 395 chunks (read-only streaming)

**Android Sparse** `SPARSE_HEADER_MAGIC 0xed26ff3a`; version **1.0**; `file_hdr_sz=28`;`chunk_hdr_sz=12`;`blk_sz=4096`;**`total_blks=2228224`**;**`total_chunks=395`**;`image_checksum`; not `tar -xO` raw — must interpret sparse.
**Validasi semua 395 chunks** (ordered; in-memory): `total_chunks`=395==parsed=395; **`Σ chunk_sz`=2.228.224==`total_blks`**; logical output **9.126.805.504** == `total_blks×blk_sz`. **Chunk types `CHUNK_TYPE_RAW=0xCAC1`,`CHUNK_TYPE_FILL=0xCAC2`,`CHUNK_TYPE_DONT_CARE=0xCAC3`,`CHUNK_TYPE_CRC32=0xCAC4`. Not semua chunk RAW.** We validate input bounds, output bounds, payload length, logical output offset, `chunk_sz`/`total_sz`; FILL 4-byte; DONT_CARE zeros logical; RAW; CRC read not re-checked-kita; no mismatch. sparse **header/footer CRC32** no separate; `image_checksum`. **Sparse valid VERIFIED.** MAP-06A consistent. No LP yet until sparse-unsparse logical.

## 3. LP Geometry discovery (primary + backup; no invented offsets)

Logical sparse-unsparse region read only:
- **Primary `LpMetadataGeometry` @logical offset 4096**: `magic=0x616c4467` (`gDla`);`struct_size=52`;`checksum[32]`;**`metadata_max_size=65536`**;**`metadata_slot_count=2`**;**`logical_block_size=4096`**.
- **Backup `LpMetadataGeometry` @logical offset 8192** identical. **No rewrite.** `geometry backup` VERIFIED. `metadata_max_size`=65536; `metadata_slot_count`=**2**. `metadata` region base=12288.
**No invented offset/size; no source `metadata_format.h` locally (MAP-05 NOT FOUND); format inferred & checksum-verified from artifact itself + Android LP names; not claiming liblp presence; no local struct source needed for read-only forensic; parts not checkable marked.**

## 4. Metadata copies (primary + backup; slot topology)

`metadata_slot_count=2`. metadata slot size=65536. Found **4 `0PLA` copies**, all **checksum-valid**:
| copy | logical offset | header_checksum | tables_checksum | version | tables_size |
|---|---|---|---|---|---|
| slot0 primary | 12.288 | **ok** | **ok** | 10.0 | 616 |
| slot0 backup | 77.824 (=12.288+65.536) | ok | ok | 10.0 | 616 |
| slot1 primary | 143.360 (=12.288+2×65.536) | ok | ok | 10.0 | 616 |
| slot1 backup | 208.896 (=12.288+3×65.536) | ok | ok | 10.0 | 616 |
**4 `LP_METADATA_HEADER_MAGIC=0x414c5030` (`0PLA`)** total; slot0 primary==slot0 backup; slot1 primary==slot1 backup; **slot0==slot1 identical**; no incomplete copy; none gagal checksum; `metadata slot index`0/1. **Valid metadata copies=4.** No metadata repair; no selecting by assumption; selection rule = valid magic+header_size+`header_checksum`+`tables_checksum`+bounds+version + identical content; no writing.
**`metadata_slot_count=2` VERIFIED but NOT A/B proof.** **No `_a/_b`, no slot-suffix partition names; no virtual-A/B flags; `block_device slot_index=0`; no `_a/_b`; no A/B boot;** **Dynamic Partitions ≠ Metadata slots ≠ A/B boot ≠ Virtual A/B.** `metadata_slot_count=2` proven exact; **A/B not concluded.** (`docs`/`MAP-06.1` pmOS `system_a/b` NOT sweet; not applied.)

## 5. LP header

`LpMetadataHeader` `magic=0x414c5030`,**`major_version=10`**,**`minor_version=0`**(**LP metadata version 10.0**; header field `header_size=128`),`header_size=128`,**`header_checksum[32]` SHA-256 recomputed ok (checksum field zeroed)**,**`tables_size=616`**,**`tables_checksum[32]` SHA-256 recomputed ok**,`tables_size`,**`LpMetadataTableDescriptor`** `partitions{offset0,num_entries6,entry_size52}`,`extents{offset312,num_entries6,entry_size24}`,`groups{offset456,num_entries2,entry_size48}`,`block_devices{offset552,num_entries1,entry_size64}`,`flags=0`,reserved. **version source `liblp` NOT local but artifact-verified; no fabricated.** header/tables VERIFIED.

## 6. Partition table (all 6; `LpMetadataPartition` name36 attr first num group)

| name | attributes | first_extent | num_extents | group_index | logical size |
|---|---|---|---|---|---|
| `odm` | **0x1 `LP_PARTITION_ATTR_READONLY`** | 0 | 1 | 1 | **1.490.944** |
| `product` | 0x1 | 1 | 1 | 1 | **4.469.379.072** |
| `system` | 0x1 | 2 | 1 | 1 | **1.310.175.232** |
| `system_ext` | 0x1 | 3 | 1 | 1 | **806.838.272** |
| `vendor` | 0x1 | 4 | 1 | 1 | **1.496.502.272** |
| `mi_ext` | 0x1 | 5 | 1 | 1 | **282.624** |
**6 partitions. No `system_a/_b`,no `UTROOT`,no `userdata`,no `metadata`,no `super`,no `pmOS`,no `microSD`,no A/B.** sizes match `dynamic_partitions_op_list` & group max; `UTROOT` target separate. group_index=1 (`qti_dynamic_partitions`; group0 `default`). **Partition names real from metadata.**

## 7. Extent table (all 6; `LpMetadataExtent`, sector=512 units, 1 each)

`num_sectors`,**`target_type=LP_TARGET_TYPE_LINEAR=0`**,`target_data`,`target_source=0`. No **ZERO** extent. one LINEAR extent each:
| partition | num_sectors | target_data(512s) | target_source | phys range | notes |
|---|---|---|---|---|---|
| odm | 2912 | 2048 | 0 | 2048→4960 | `super` blockdev0 |
| product | 8729256 | 6144 | 0 | 6144→8.735.400 | |
| system | 2558936 | 8.736.768 | 0 | 8.736.768→11.295.704 | |
| system_ext | 1575856 | 11.296.768 | 0 | 11.296.768→12.872.624 | |
| vendor | 2922856 | 12.873.728 | 0 | 12.873.728→15.796.584 | |
| mi_ext | 552 | 15.798.272 | 0 | 15.798.272→15.798.824 | end < `super` |
**Validation:** extent refs `first_extent+num`, tsrc<num_block_devices(1); physical in `super` (`first_logical_sector=2048`,size9.126.805.504); **no overlap; no OOB; integer-overflow safe; no invalid; no partial**; logical ordering; `dm-linear` mapping **`(start,length,target=linear,target_data="super <offset_sectors>")`** per partition **possible to specify** (not created). MAP-05. no dm-verity.

## 8. Group & block-device tables

**Groups** `LpMetadataPartitionGroup` name36 flags u32 max u64 (48):
- `default` flags0 **max_size0**;
- **`qti_dynamic_partitions` flags0 `maximum_size=9.122.611.200`** (==`dynamic_partitions_op_list`; **not `super` total 9.126.805.504**); membership all6.
**`LpMetadataBlockDevice`** `first_logical_sector=2048`,**`alignment=1048576`**,`alignment_offset=0`,**`size=9.126.805.504`**,**`partition_name=super`**,`flags=0`,`slot_index=0`,reserved; num=1; tsrc0. `logical_block_size=4096`; extent sector=512; alignment 1MiB; no `_a/_b`; physical `super` **not** read kita; GPT not read kita; no runtime `/dev`.

## 9. `UTROOT`

**`UTROOT` NOT PRESENT IN STOCK METADATA.** partitions only §6; no `UTROOT`,no `TYPE=ext4` stock proof here. `UTROOT`+`LABEL=UTROOT`+`TYPE=ext4` = **Ubuntu Touch design target separate (MAP-04/MAP-05); NOT APPLICABLE stock; no partition created; no metadata modified; no mapping.** Stock logical partitions (`system`,`vendor`,`product`,`odm`,`system_ext`,`mi_ext`) distinct.

## 10. Keterkaitan MAP-05

- **LP structure spec** matches actual; `LpMetadata*` names now artifact-verified; `liblp` source still NOT FOUND locally (read-only forensic ≠ adding liblp).
- **Parser requirements** supported: read `super` read-only; validate geometry+backup; **version10.0**; select valid copy; checksum; table bounds; refs; `LINEAR`(here only); `ZERO` handling required though absent; attrs readonly; no A/B; no `UTROOT` stock; **no Halium.**
- **Extent handling** simple 1-extent/partition; still must implement multiextent/`ZERO`/overlap/bounds/overflow rejection; `dm-linear`.
- **Device-mapper** kernel v7.2 `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,`dm-ioctl.h`,`DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`/dev/mapper/control`; **kernel support; native `libdm`/`dmsetup` NOT FOUND; userspace mapping not created; runtime UNPROVEN.**
- **Slot assumptions** `metadata_slot_count=2`≠A/B; not `_a/_b`. **`UTROOT` separate.**
- **MAP-05 corrections:** "metadata_slot_count UNPROVEN"→**VERIFIED=2**; "sweet version NOT FOUND"→**VERIFIED 10.0**; "actual extents NOT FOUND"→**VERIFIED**; "metadata NOT FOUND"→**VERIFIED inside sparse `super`**; `liblp` source still NOT FOUND; runtime mapping UNPROVEN.
- **What became proven/unproven:** proven=sparse valid;4 copies checksum-valid;geometry;version;6 partitions;extents;groups;bdev;`qti_dynamic`;readonly;noA/B names;no UTROOT. unproven=runtime `super` node;GPT;`/dev/mapper`;actual dm-linear success;UTROOT;ABL/DTBO/AVB;AVB `boot-current` BLOCKED; sweet LP **source** liblp not local but artifact valid.

## 11. Blocker tersisa

**`boot-current` AVB BLOCKED**; `boot-current` not used; no AVB re-do kita (MAP-01E/01F/01G/02/03/04/05/06 not repeated). **No native parser implemented; `liblp`/`metadata_format.h` NOT FOUND locally** (artifact checksums verify format but no source); **no `libdm`/`dmsetup` native; no runtime `super`/`/dev/mapper`; no actual dm-linear mapping created; `UTROOT` not stock & not created; no built UT initramfs/rootfs; no sweet ABL source; DTBO/AVB runtime UNPROVEN; no sweet runtime; no MAP-07/MAP-08; no implementation.** Dynamic partitions ≠ A/B; `metadata_slot_count=2` not A/B. `qti_dynamic_partitions`.

## 12. Keputusan akhir

**`LP METADATA FULLY VERIFIED`.**
*Caveat:* not claiming runtime mapping/`liblp`-source; kernel DM PARTIAL; `UTROOT` not stock; ABL/DTBO/AVB `boot-current` BLOCKED separate.

1. **Sparse image valid? VERIFIED** magic/version/hdr/chunk/blk/totals/395/Σ/9.126.805.504/no mismatch.
2. **LP geometry valid? VERIFIED** primary+backup@4096/8192 `gDla`,`metadata_max_size`65536,`logical_block_size`4096,checksum.
3. **Berapa metadata slots? `metadata_slot_count=2`.** (not A/B.)
4. **Berapa metadata copies valid? 4** (slot0 primary+backup, slot1 primary+backup; identical; checksums ok).
5. **Versi LP metadata? `major=10 minor=0`, header128, `0PLA`.**
6. **Logical partitions stock? `odm`,`product`,`system`,`system_ext`,`vendor`,`mi_ext`** sizes§6 readonly attr; groups; no `userdata`;no A/B names.
7. **Extent topology setiap partition?** §7 one `LINEAR` extent each; sector512; tsrc0; no `ZERO`; no overlap/OOB; sizes.
8. **A/B terbukti? NO.** `metadata_slot_count=2` + no `_a/_b` + no slot suffix + no virtual-A/B + no A/B boot; Dynamic≠A/B.
9. **`UTROOT` ada? NOT PRESENT IN STOCK METADATA**; separate design.
10. **Cukup merancang native LP parser? YES `LP METADATA FULLY VERIFIED` data + MAP-05 spec; `liblp` source not local; runtime mapping UNPROVEN; no implementation.**
11. **Sweet-specific parser testing sekarang memungkinkan? YES** offline read-only real `super` inside `.tgz`; plus synthetic; **no runtime kita; no build kita.**

**Repo bersih; pins sama; artefak/arsip tak diubah; no extraction/copy/raw/no parser/no build/flash/reboot/`dd`/partition/block-read/DM-op/Halium/AVB-modify; no MAP-07/MAP-08.** STOP.
