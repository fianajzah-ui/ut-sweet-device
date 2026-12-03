# `native/lp-parser` — Native LP Metadata Parser (C99, NO HALIUM)

Standalone **C99**, read-only, no Android runtime, **no `liblp`, no `libdevmapper`, no `dmsetup`, no external deps** (own SHA-256). Source `native/lp-parser/`: `lp_metadata.{h,c}`,`sha256.{h,c}`,`README.md`,`test/test_lp.c`,`integration/`. **No production change outside; no kernel/pin.**

## LP Metadata 10.0
`gDla` geometry52 primary+backup@4096/8192 checksum + consistent; region12288; slot stride `metadata_max_size`; **major=10**,hdr128,`0PLA`,tables,`header_checksum`,`tables_checksum` SHA-256; `LpMetadataTableDescriptor`;P52/E24/G48/B64; `LpMetadataPartition`,`LpMetadataExtent`,`LpMetadataPartitionGroup`,`LpMetadataBlockDevice`; **4-copy** per `metadata_slot_count`; `LINEAR`;`ZERO` recognized but output rejected; `LP_TARGET_TYPE_*`. minor caveat: LP10.0 verified layout has no separate minor byte; `liblp` not local.

## API
`lp_reader_t`,`lp_read_fn`,`lp_buffers_t`,`lp_parse_and_map`,`lp_status_t`,`LP_ERR_*`,`lp_dm_linear_spec_t`,`LP_*`. **fail-closed; no partial; `num_mappings=0`.** Little-endian; checked arithmetic; bounds; no packed cast; `LP_ERR_AMBIGUOUS_METADATA`,`LP_ERR_NO_VALID_METADATA`,`LP_ERR_OVERLAP`,`LP_ERR_EXTENT_RANGE`,`LP_ERR_TABLE_DESCRIPTOR`,`LP_ERR_*CHECKSUM`,...

## Output (spec only; no DM)
Only `num_extents==1`+`LINEAR`; `start len linear <srcname> <offset>` sector512; **no mapping; no ioctl; no `dmsetup`.** `native_dp_render_dm_linear()` renders **text** separately (`native/lp-parser/integration/`); parser **independent DM executor** (not implemented). `UTROOT` separate.

## Testing (MAP-09 `MAP-09: PASS`, 160/160 + ASan/UBSan)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/lp-parser/lp_metadata.c native/lp-parser/sha256.c native/lp-parser/test/test_lp.c`
- **synthetic fixture test, NOT real-byte test**; synthetic LP10 matching MAP-06B; independent SHA-256 vectors; geometry;4-copy;checksum;tables;extent;overlap;`ZERO`/multi reject;fail-closed;no partial. **MAP-09 160 PASS/0 FAIL; synthetic reference, not testing against actual `super.img` bytes; no runtime; no DM; no block.** `NOT TESTED` runtime/ARM64-target-sysroot.
- **MAP-10 `PARTIALLY INTEGRATED`.** scratch Android-aarch64 `.o` via `aarch64-linux-android-gcc`; not production ARM64 initramfs; no DM.
- no `liblp` parity; no `CONFIG_DM_LINEAR` symbol needed (`dm-linear.o`); `CONFIG_DM_VERITY` off; no Halium.

See `native/lp-parser/README.md`, `docs/dynamic-partitions/`, `docs/initramfs/`, `docs/audit/MAP-0{5,7,8,9,10}*`,`MAP-06B*`.
