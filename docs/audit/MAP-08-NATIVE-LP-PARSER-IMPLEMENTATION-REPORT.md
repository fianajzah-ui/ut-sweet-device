# MAP-08 — Implementasi Native LP Metadata Parser (LP Metadata 10.0)

**MAP-08, bukan MAP-09.** Perangkat sweet M2101K6G SM7150; target **NO HALIUM**; kernel v7.2 tak diubah. **Implementasi source-only, READ-ONLY terhadap perangkat; tidak ada build/test runtime; tidak ada Device Mapper; tidak ada commit/push.** Bahasa Indonesia; nama teknis dipertahankan. Status honest: **IMPLEMENTED / PARTIAL / NOT IMPLEMENTED / NOT TESTED / BLOCKED.**

## 1. Executive summary

Source native LP parser standalone **C99** ditambahkan di **`native/lp-parser/`** (working tree, **no commit**). Mendukung **LP Metadata 10.0** (`gDla`,`0PLA`,hdr128,tables,`metadata_slot_count`,`logical_block_size`,**version major=10**, **4-copy** primary/backup slots,**SHA-256** geometry/header/tables checksums,**fail-closed**,**LINEAR**,no `liblp`/`libdevmapper`/`dmsetup`/Android/Halium). **Tidak memerlukan `liblp`,`libdevmapper`,`dmsetup`,Android runtime,Halium.** Output **`lp_dm_linear_spec_t` mapping SPECIFICATION** konseptual dm-linear; **tidak membuat mapping Device Mapper sungguhan; tidak ada `DM_*` ioctl; tidak ada `dmsetup`.** **`ZERO`/multi-extent ditolak `LP_ERR_EXTENT_TYPE` (fail-closed), bukan diklaim; `LP_ERR_PARTITION_SIZE` reserved; partition size diturunkan extents.** `UTROOT` not created. **NOT TESTED**; no build kita; no runtime PASS. MAP-06B not re-parsed. Keputusan **`MAP-08: PARTIALLY IMPLEMENTED`.**

## 2. Repository & baseline

`~/ut-sweet-device-push`; branch **`main`**; **HEAD `d7ec44a5cb537d6ef5b13a0c6b16de7e95a05b0a`**; no active repo `.aider.tags.cache.v4` artifact concern; **no user changes touched; no reset/checkout -f/clean; no repo pengganti.** Before: `git status --short` empty. References MAP-04/05/06B/07 read. Kernel v7.2 `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`,LLVM18.1.3,`c260b3af…`,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`; **not changed; no `.config`; no pin.** C no other source convention; new dir minimal.

## 3. Source files created (scope parser only)

- `native/lp-parser/lp_metadata.h`
- `native/lp-parser/lp_metadata.c`
- `native/lp-parser/sha256.h`
- `native/lp-parser/sha256.c`
- `native/lp-parser/README.md`
No test fixture/test executable/binary; no other repo file changed; no prebuilt Halium `rd-prebuilt`/`ci-rd` copy; **no `parse-android-dynparts`.**

## 4. API & arsitektur

**C99, standalone.** `lp_reader_t{read,ctx,size}` read-only callback; `lp_buffers_t` caller buffers (bounded, no large dynamic alloc; `LP_TABLES_MAX=65536`; caps `LP_MAX_*`); `lp_status_t`; `lp_parse_and_map()`. Fixed-width `uint32_t/uint64_t`; **explicit little-endian** `rd32le/rd64le`; **no packed struct cast; endian/size safe; checked arithmetic `add_ovf_u64/mul_ovf_u64`; bounded memory; no DM coupling.** Clear separation: **reader** (`read_at`), **geometry validator** (`read_geometry*`), **metadata copy selector** (`load_copy`,fail-closed), **header validator** (`load_copy`), **table parser** (`parse_tables`,`check_td`), **partition/extent validator** (`parse_tables`), **mapping spec generator** (`build_mappings`). **Not merged with Device Mapper executor.** README format/bounds. `lp_status_str`.

## 5. Geometry validation

Read `LpMetadataGeometry`(52) primary@4096 + backup@8192; `magic=0x616c4467`;`struct_size=52`;**`checksum` SHA-256 zeroed-field**;`metadata_max_size!=0`;**`metadata_slot_count` 1..1024; `logical_block_size!=0`;** primary+backup valid→must agree; keduanya invalid→fail; one→ok. region=12288; slot stride `metadata_max_size`. Sweet metadata_max_size65536,slots2,lbs4096. **not rewritten.**

## 6. Metadata copy selection

**4 copy locations** slot0 primary/backup + slot1 primary/backup (not hardcoded; from geometry); per slot read both; checksum+tables; **no assumption ke-4 identik.** Rule: both valid+**identical**→`LP_COPY_BOTH_IDENTICAL`; one valid→`LP_COPY_PRIMARY/BACKUP`+`degraded=1`; **both valid but differ→`LP_ERR_AMBIGUOUS_METADATA`; none→error; geometry inconsistent→error;** across slots valid copies must be identical; no silent pick; **no metadata write/repair.** `metadata_slot` recorded. **slots≠A/B.** Sweet=4 identical. `kind`.

## 7. LP Metadata 10.0 support

**version `major==10`**; `header_size==128`; `tables_size`; `LpMetadataTableDescriptor` `offset/num_entries/entry_size`; sizes P52/E24/G48/B64; magic `0PLA`;**`header_checksum@12` sha256(zeroed); `tables_checksum@48` sha256; recomputed.** `flags=0`. **Minor:** header+8 is `header_size`, no separate minor byte in verified LP10.0 layout (checksum-verified); **minor recorded `0`; only major=10 accepted; unsupported version rejected `LP_ERR_VERSION`.** Strict minor-field variant **UNPROVEN without local `liblp`**; blocker. No casts. No external `liblp` source needed for format; runtime not claimed.

## 8. Partition & extent parsing

`LpMetadataPartition` name36,attr,`first_extent_index`,`num_extents`,`group_index`; refs (`first+num` overflow-safe vs num_extents; `group_index`); `num_extents!=0`. `LpMetadataExtent` `num_sectors`,`target_type`,`target_data`,`target_source`; `num_sectors!=0`; `target_source<num_block_devices`;**`LP_TARGET_TYPE_LINEAR=0`**;**extent range vs block device size (512-sector; `size%512==0`); overflow; `target_data+num_sectors` no OOB; no overlap global per `target_source` (`LP_ERR_OVERLAP`); logical ordering; size=sum sectors×512 `LP_ERR_OVERFLOW`.** **Stock partition size derived; no separate partition-size field.** **`LP_TARGET_TYPE_ZERO=1` recognized but output rejects; `LP_ERR_EXTENT_TYPE` for unknown; `ZERO`/multi-extent not silently converted.** `LpMetadataPartitionGroup` name/flags/maximum_size; `LpMetadataBlockDevice` fields; name NUL-safe; no `UTROOT`; no modify. `LP_ERR_REFERENCE`.

## 9. Mapping specification output

`lp_dm_linear_spec_t`. Only **`num_extents==1`+`LINEAR`** emitted (`num_extents!=1→reject`; no partial). `dm-linear` conceptual `start length linear <src> <offset>`; `logical_start_sector=0`;`size_sectors`;`size_bytes`;`source_offset_sectors=target_data`;`source_offset_bytes=target_data×512`;`length_sectors`;`target_type=LINEAR`;`target_source`;`source_block_device` name e.g.`super`;**no runtime device path; `attributes`;`metadata_slot`;`validated=1`.** `num_mappings=0` on any error; no `ZERO`/multi; **no `DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`dmsetup create/reload/remove`; no DM state change; no mapping created.** Numbers from LP; sweet 6-partition spec MAP-06B/MAP-07 unchanged.

## 10. Error handling & fail-closed

`lp_status_t` clear codes `LP_OK`,`LP_ERR_NULL`,`READ`,`MAGIC`,`GEOMETRY_SIZE`,`GEOMETRY_CHECKSUM`,`GEOMETRY_INCONSISTENT`,`METADATA_MAX_SIZE`,`SLOT_COUNT`,`LOGICAL_BLOCK_SIZE`,`BOUNDS`,`HEADER_SIZE`,`HEADER_CHECKSUM`,`TABLES_CHECKSUM`,`VERSION`,`TABLE_DESCRIPTOR`,`OVERFLOW`,`REFERENCE`,`EXTENT_TYPE`,`EXTENT_RANGE`,`PARTITION_SIZE`,`OVERLAP`,`NO_VALID_METADATA`,`AMBIGUOUS_METADATA`,`ATTRIBUTE`,`BUFFER_TOO_SMALL`. `lp_status_str`. **Fail-closed before mapping; no partial output; `num_mappings=0`; no fallback; no silent copy; no write.** §8 list. `LP_ERR_ATTRIBUTE`/`PARTITION_SIZE` reserved.

## 11. Dependency

**None.** C99 + own SHA-256 (`sha256.c`); no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,dynamic big alloc; read-only. No external source; **no download; no clone.** Kernel DM not required by parser itself.

## 12. Batasan implementasi

No DM executor; no real mapping; **`ZERO`+multiextent safe→reject not full support;** `LP_ERR_PARTITION_SIZE` unused (size derived); `LP_ERR_ATTRIBUTE` reserved; `flags` forward; **minor-version semantic caveat; `liblp` source not local; not tested/built; no runtime `super` path; no `UTROOT`; `boot-current` AVB separate BLOCKED; no kernel change.** NOT runtime PASS.

## 13. Status setiap fitur

| Fitur | Status |
|---|---|
| C99 standalone no Halium/no Android/no liblp/no libdevmapper/no dmsetup | **IMPLEMENTED** (source; **NOT TESTED**) |
| LP Metadata 10.0 (major=10,header128,tables,struct sizes,`0PLA`) | **IMPLEMENTED**; strict-minor **UNPROVEN/PARTIAL** |
| geometry primary+backup + checksum + fields + consistent | **IMPLEMENTED** |
| `metadata_max_size`,`metadata_slot_count`,`logical_block_size` | **IMPLEMENTED** |
| 4-copy / `metadata_slot_count=2` handling, no A/B | **IMPLEMENTED** (sweet; no slot→A/B) |
| copy selection + degraded + ambiguous + no write/repair | **IMPLEMENTED** |
| SHA-256 own + header/tables checksum | **IMPLEMENTED** |
| table descriptors + bounds + overflow + refs | **IMPLEMENTED** |
| partitions + extents + groups + blockdevs parse | **IMPLEMENTED** |
| `LP_PARTITION_ATTR_READONLY`, attr passthrough | **IMPLEMENTED** |
| `LINEAR` + extent range + no overlap + logical ordering + size | **IMPLEMENTED** |
| `ZERO` | recognized; output **NOT IMPLEMENTED** (rejected safe) |
| multi-extent partitions | **NOT IMPLEMENTED** safe (rejected) |
| mapping SPEC dm-linear output | **IMPLEMENTED** conceptual; **no DM**; runtime **UNPROVEN** |
| fail-closed + error codes | **IMPLEMENTED** |
| `UTROOT` | **NOT IMPLEMENTED** (not stock; separate) |
| source `liblp` parity / exact minor | **NOT TESTED/BLOCKED** (no local liblp) |
| build / test / runtime | **NOT TESTED**; no build kita (MAP-09) |
| no `libdevmapper`/`dmsetup` dependency | **IMPLEMENTED** (not used) |
| no Halium | **IMPLEMENTED** |
| no DM op / no block read / no partition write | **IMPLEMENTED** |

## 14. Rekomendasi MAP-09 (tidak dimulai; butuh persetujuan)

Static review; **offline testing** synthetic edge cases + real read-only `super` (MAP-06A/06B source; not extracting disk); invalid magic/checksum/version/size/bounds/overflow/refs/`ZERO`/multi/overlap/ambiguous/degraded/geometry; **fuzz reader**; **`liblp` reference if later locally present**; **ARM64 native build** (not kita); then (later, not MAP-08) `libdevmapper`/`dmsetup` runtime + `/dev/mapper/control` + `UTROOT`. **MAP-08 stops; no MAP-09 auto.**

## 15. Verifikasi akhir

`git status --short` only `?? native/` (5 new scope files); **no repo file di luar scope berubah; no `.git`; no reset; no commit/push.** Kernel v7.2 & **pins sama**. **No binary/fixture new; no initramfs/rootfs change; no DM op; no block device/partisi; no build/flash/reboot; no `dd`; no Halium; no `liblp`/`libdevmapper`/`dmsetup` dependency added.**

## 16. Keputusan

**`MAP-08: PARTIALLY IMPLEMENTED`.** Native LP10 parser source **IMPLEMENTED** (geometry+4-copy+checksum+tables+`LINEAR`+fail-closed+mapping-spec; no external deps; no DM); **NOT TESTED; no build; no runtime; `ZERO`/multi not full; minor/`liblp`-parity not proven; no DM executor; `UTROOT` not; `boot-current` BLOCKED separate.** File source `native/lp-parser/`. **STOP; no MAP-09 without explicit approval.**

File laporan `~/MAP-08-NATIVE-LP-PARSER-IMPLEMENTATION-REPORT.md`.
