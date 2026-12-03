# native/lp-parser — Native LP Metadata Parser (LP Metadata 10.0)

Standalone C99. **NO Android runtime, NO Halium, NO liblp, NO libdevmapper, NO dmsetup.**
READ-ONLY input. Output = **mapping SPECIFICATION** (`lp_dm_linear_spec_t`, dm-linear conceptual). **Does NOT create a real Device Mapper mapping**; emits no `DM_*` ioctl; no kernel change.

## Files
- `lp_metadata.h` — API, constants, structures, `lp_status_t`, `lp_reader_t` callback, `lp_parse_and_map()`.
- `lp_metadata.c` — geometry, metadata copy selection, header/tables checksum (SHA-256), table parse, validation, mapping-spec generation.
- `sha256.h` / `sha256.c` — minimal self-contained SHA-256 (no external dep).
- No test fixture, no test executable, no binary, no build artifact (MAP-08 scope).

## Reader abstraction
`lp_reader_t { read(ctx,offset,buf,len)->0/!0; size; }`. Bounded reads checked `offset+len<=size`. Caller provides an offline/streaming read-only source (e.g. a logical unsparsed `super` view); **no block device access; no read-only-path assumption; no raw copy created.**

## Format (LP Metadata 10.0; checksum-verified; no invented offsets)
`LpMetadataGeometry` 52B `gDla`, primary@4096 backup@8192, sha256(checksum-zeroed); `metadata_max_size`,`metadata_slot_count`,`logical_block_size`.
`LpMetadataHeader` 128B `0PLA`, **major=10**, header_size=128, `header_checksum@12` sha256(zeroed), `tables_size`, `tables_checksum@48` sha256, `LpMetadataTableDescriptor` `offset,num_entries,entry_size` @80/92/104/116; region@12288; slot stride `metadata_max_size`; primary/backup pairs.
**Minor version:** LP10.0 artifact carries no separate `minor` byte at header+8 (offset+8 = `header_size=128`); header layout is checksum-verified; **major==10** required; minor recorded as `0`. (If a stricter minor-field layout is required, verify against Android `liblp`, which is NOT local — see blocker.)
`LpMetadataPartition` 52B name36 attr `first_extent_index` `num_extents` `group_index`; `LP_PARTITION_ATTR_READONLY=1`.
`LpMetadataExtent` 24B `num_sectors`,`target_type`,`target_data`,`target_source`, sector=512, `LP_TARGET_TYPE_LINEAR=0`,`LP_TARGET_TYPE_ZERO=1`.
`LpMetadataPartitionGroup` 48B name36 `flags` `maximum_size`. `LpMetadataBlockDevice` 64B `first_logical_sector`,`alignment`,`alignment_offset`,`size`,name36,`flags`.
Struct sizes match sweet `tables_size=616`.

## Metadata copy selection (fail-closed; no writes/repair)
Per slot read primary+backup. Both valid+identical→ok; one valid→`degraded` (copy used); both valid but differ→`LP_ERR_AMBIGUOUS_METADATA`; none→error. Across slots, all valid copies must be identical else `LP_ERR_AMBIGUOUS_METADATA`. Geometry primary+backup must agree. Sweet `metadata_slot_count=2`, 4 identical copies.

## Validation order (before any mapping; no partial output on error)
magic→size→checksum→bounds→version→table descriptors (offset/count/entry_size/no overflow)→references→extent type→extent range→**overlap**→... `num_mappings=0` on any error. **`LP_ERR_*` clear codes.**

## Mapping spec output
Only **`num_extents==1` + `LINEAR`** partitions emitted (safe); **`ZERO`/multi-extent rejected `LP_ERR_EXTENT_TYPE`** (not silently converted); `dm-linear` conceptual `start length linear <src> <offset>`, sector 512; `source_block_device` name (e.g. `super`); **no runtime device path; no mapping created.** Stock sweet 6 partitions (see MAP-06B) fit; **`UTROOT` not created; no metadata modified.**

## Blockers / not implemented
Native `liblp` source NOT FOUND locally; not tested/built (MAP-08 no build); `libdevmapper`/`dmsetup` not used; **`ZERO` extent + multiextent safe handling returns error currently**; no Device Mapper executor (separate); no `UTROOT`; `boot-current` AVB unrelated; no runtime `super` path. See `~/MAP-08-...REPORT.md`.
