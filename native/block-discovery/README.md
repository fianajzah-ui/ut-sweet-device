# `native/block-discovery` — Native Sysfs Block-Device Discovery (MAP-11, C99, NO HALIUM)

READ-ONLY. Finds physical partition candidates named `super` via **sysfs**, validates identity, resolves device node read-only. **Does not open/read/write block devices; no `dd`; no mount; no DM; no `liblp`; no `libdevmapper`; no `dmsetup`; no Android runtime; no `by-name` assumption; no `mknod`/symlink; no `userdata`/microSD/loop/`ubuntu.img` fallback; no A/B inference; `metadata_slot_count=2`≠A/B.** Separate `native/lp-parser/` (MAP-08/09) + `native/lp-parser/integration/` (MAP-10) **unchanged**; **`lp_parse_and_map` not called**; **interface MAP-10 unchanged.** No Halium.

## Files
`block_discovery.h`, `block_discovery.c`, `README.md`, `test/test_block_discovery.c`.

## Sysfs fields used (read-only, small text)
`/sys/class/block/<name>/...` (or `/sys/dev/block/<maj:min>`): `dev` (major:minor, required), `size` (512-byte sectors, required, zero→invalid, overflow→invalid), `ro` (0/1 optional, unknown if absent/malformed), `partition` (optional number), `uevent` (`PARTNAME`,`DEVNAME`,`MAJOR`,`MINOR`,`DEVTYPE`, unknown keys ignored, no inference; `PARTNAME=super` required identity). Kernel block `name` not assumed (`sda`,`sde`,`mmcblk`,etc.). `/dev/<name>` node resolution read-only via `stat_node` callback (**not created; not read; no `/dev/block/by-name` reliance**). No `sdcard`.

## Statuses (fail-closed)
`FOUND`(BD_OK),`NOT FOUND`,`AMBIGUOUS`(>1 valid→no silent pick),`INCOMPLETE`(sysfs kurang/invalid `dev`/`size`),`INVALID`(nama/major/minor/size/partname/loop),`MISMATCH`(node not found/not block/major-minor mismatch),`PERMISSION`,`IO_ERROR`. `bd_parse_u64_dec` strict unsigned + overflow; `bd_parse_major_minor` strict + `<2^32`; `bd_parse_ro`; `bd_parse_uevent`.

## Output `bd_candidate_t`
kernel_name; sysfs_path; major; minor; size_sectors(512); size_bytes(checked ×512); is_partition; partition_number; has_partname; partname; read_only; devnode_path; devnode_found; devnode_is_block; devnode_major; devnode_minor; devnode_matches; status; identity_super. `bd_scan_result_t` (num_entries; num_super_found; status; cap).

## Filesystem abstraction (testable)
`bd_fs_t{ctx,list_dir(ctx,dir,emit,emit_ctx),read_file(ctx,path,buf,cap,&len),stat_node(ctx,path,&is_block,&maj,&min)}`. Production binds sysfs+dev read-only; tests bind **synthetic in-memory sysfs**. `bd_scan_super(fs,sysfs_block_dir,devnode_root,want_partname,out)`.

## LP parser interface (separate; not merged)
On `FOUND`, output identity (`kernel_name`,major,minor,devnode,size,`PARTNAME=super`,`sysfs_path`) sufficient for next read-only component to verify before calling MAP-08 `lp_parse_and_map`; **NOT called here; no block read; no `LP_*` coupling.** MAP-10 render untouched.

## Testing (MAP-11 separate; MAP-09 160/160 unchanged)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/block-discovery/block_discovery.c native/block-discovery/test/test_block_discovery.c` → **PASS=64 FAIL=0**. Synthetic sysfs; no physical block device; no real super read; **not** Redmi runtime test; not runtime integration. Cases: single/none/duplicate; kernel-name independent; major/minor valid+malformed+overflow+no-colon; PARTNAME super/different/absent/invalid/case; `size` 0/malformed/overflow; `ro` 0/1/absent/malformed; partition incomplete; `dev` missing; node match/mismatch/not-block/not-found/stat-error; sysfs permission; invalid name; arithmetic overflow; buffer cap; no userdata/microSD/loop; fail-closed ambiguous. MAP-09 160/160 retained.

See `native/lp-parser/`, `native/lp-parser/integration/INTEGRATION.md`, `docs/audit/MAP-06B*`,`MAP-10*`, `~/MAP-11-...`.
