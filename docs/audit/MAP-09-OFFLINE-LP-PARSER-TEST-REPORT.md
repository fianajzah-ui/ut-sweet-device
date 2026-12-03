# MAP-09 — Offline Native LP Metadata Parser Testing

**MAP-09, bukan MAP-10.** Perangkat sweet M2101K6G SM7150; **NO HALIUM**; kernel v7.2 + pins sama. **READ-ONLY terhadap perangkat; tidak ada block device; tidak ada Device Mapper; `dmsetup` tidak dipakai; tidak ada build kernel/initramfs/rootfs; tidak ada Halium; tidak ada clone/download; tidak ada commit/push.** Bahasa Indonesia. MAP-08 not re-done; MAP-06B not re-parsed. Scope berubah hanya `native/lp-parser/`. **Build host-native parser + test executable + harness + synthetic fixture diizinkan MAP-09.**

## 1. Baseline

`~/ut-sweet-device-push`; branch **`main`**; **HEAD `d7ec44a5cb537d6ef5b13a0c6b16de7e95a05b0a`**; `git status --short` before only `?? native/` (MAP-08), no user changes touched. Five MAP-08 sources present. Kernel `fd78d179…`,LLVM18.1.3,`c260b3af…`,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`; **not changed.** References MAP-07/06B/08 read.

## 2. Source tested & changes

`native/lp-parser/lp_metadata.{h,c}`,`sha256.{h,c}`,`README.md`. **Only change during MAP-09: production fix `check_td` strict `t->sz==min_sz`** (reject invalid `entry_size`; no forward-compat ambiguity) + removed unused `cmp_range`. No other production change; no kernel/initramfs/rootfs/DTB/boot change; no pin.

**Bugs found & fixed (in scope):** (a) test harness issues (geometry mutator only broke primary → backup-only valid; tables-checksum mutation broke header checksum first; propagate didn't copy header table-descriptors across copies; TM no-partial on `name_bounded`) — harness only; (b) **`kind` copy kind overwritten by later slot** → preserve first chosen kind; (c) **`entry_size` only `>=min` accepted → strict `==min`.** No regressions (160/160). No out-of-bounds/crash (ASan/UBSan). No partial mapping observed.

## 3. Test harness & fixtures

Separate `native/lp-parser/test/test_lp.c` (not production). Bounded; **no raw `super` 9.1GB; no sparse expansion; no real metadata modified; no fixture extracted from disk.** **Synthetic fixture** generator building in-memory valid LP10 `super`-like source (geometry@4096/8192 `gDla`, region12288, slot stride65536, slot0/1 primary+backup `0PLA`,tables616, proper SHA-256 checksums) with **sweet MAP-06B values**; mutation + re-checksum + propagate helpers. **`mem_read`** read-only reader. Build output **scratch `/data/data/com.termux/files/usr/tmp/opencode/map09`** outside repo; **no artifact in repo; no binary added.**

**Harness build:** `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/lp-parser/lp_metadata.c native/lp-parser/sha256.c native/lp-parser/test/test_lp.c -o …/test_lp`.

## 4. Golden test — **synthetic reference, NOT real-byte test**

**`synthetic reference test`; NOT `real metadata byte test`.** No raw LP byte file local (MAP-06B read-only; not re-extract; no block read; not claim real metadata). **Ground truth MAP-06B; expected not adjusted to output; differences investigated.**

**Golden result `LP_OK`:** geometry max65536 slots2 lbs4096; version **10.0**; hdr128 tables616; `LP_COPY_BOTH_IDENTICAL`,not degraded; `super`,first_logical_sector2048,alignment1048576,align0,size9.126.805.504; `qti_dynamic_partitions`max9.122.611.200; `default`max0; **6 partitions;6 extents;2 groups;1 blockdev;num_mappings=6;** READONLY attr=1; `validated=1`.
**Six partitions size:** odm1490944 product4469379072 system1310175232 system_ext806838272 vendor1496502272 mi_ext282624.
**Mapping (start,length sectors512 + source_offset_bytes=start×512, linear,`super`,length==size_sectors):**
`odm 2048,2912; product 6144,8729256; system 8736768,2558936; system_ext 11296768,1575856; vendor 12873728,2922856; mi_ext 15798272,552.` matches MAP-06B/MAP-07 exactly.

## 5. SHA-256 known vectors (independent)

`""`→`e3b0c442…7852b855`; `"abc"`→`ba7816bf…0015ad`; `"abcdbcde…nopq"`→`248d6a61…b06c1`; 1,000,000 `'a'`→`cdc76e5c…c7112cd0`. **Not self-checking only.** geometry/header/tables checksum recompute tested + mutation. **PASS.**

## 6. Geometry tests

primary valid; backup valid; primary invalid→backup; backup invalid→primary; killed primary backup-only; killed backup primary-only; both invalid→fail; **magic `gDla`; struct_size52; checksum; differ (maxsize32768 vs65536)→`LP_ERR_GEOMETRY_INCONSISTENT`; maxsize0→`LP_ERR_METADATA_MAX_SIZE`; slot_count0→`LP_ERR_SLOT_COUNT`; slot_count huge(100000)→`LP_ERR_SLOT_COUNT`; `logical_block_size=0`→`LP_ERR_LOGICAL_BLOCK_SIZE`;** no `num_mappings` partial. **Note:** breaking primary-only leaves backup valid→ok (not error).

## 7. Metadata copy tests

**4 identical→`LP_COPY_BOTH_IDENTICAL`,degraded0;** one copy invalid→`LP_OK` degraded + `LP_COPY_BACKUP`; backup invalid→`LP_OK` degraded + `LP_COPY_PRIMARY`; slot0 backup invalid→degraded; **both valid but differ→`LP_ERR_AMBIGUOUS_METADATA`;** all copies invalid→fail; **slot1 differs→`LP_ERR_AMBIGUOUS_METADATA`;** metadata OOB→fail; no silent selection; no write. **Copy locations per geometry.**

## 8. Checksum tests

geometry checksum; header checksum; tables checksum (mutate table bytes); byte mutation; magic; truncated; all→fail. **tables-checksum-field@48 mutation breaks header_checksum first (both inside header; `LP_ERR_HEADER_CHECKSUM`)** noted.

## 9. Table parsing tests

partition/extent/group/blockdev counts; table `offset`; `entry_size`(strict); count overflow→`LP_ERR_BOUNDS`/`LP_ERR_TABLE_DESCRIPTOR`; **invalid extent ref→`LP_ERR_REFERENCE`; group ref→; blockdev `target_source`→; `num_extents=0`→; name bounded→OK; `LP_ERR_OVERFLOW`.** partition size derived. `num_mappings=0` on error.

## 10. Extent & mapping tests

**LINEAR valid;** LINEAR OOB→`LP_ERR_EXTENT_RANGE`; `target_source` invalid→`LP_ERR_REFERENCE`; **`ZERO`→`LP_ERR_EXTENT_TYPE`** (recognized not emitted); unsupported→`LP_ERR_EXTENT_TYPE`; **multi-extent→`LP_ERR_EXTENT_TYPE`;** **overlap→`LP_ERR_OVERLAP`;** sector512; offset×512; `LP_PARTITION_ATTR_READONLY=1` output; **non-readonly attr passthrough** (no reject; stock readonly; `LP_ERR_ATTRIBUTE` reserved); sector overflow→`LP_ERR_OVERFLOW`. `no partial`.

## 11. Fail-closed & sanitizers

Every invalid→error; `num_mappings==0`; no partial; no OOB; no crash. **AddressSanitizer + UndefinedBehaviorSanitizer clean**; no external deps. error codes `lp_status_t` `LP_ERR_*` consistent.

## 12. Dependency audit

**No Halium; no `liblp`; no `libdevmapper`; no `dmsetup`; no Android runtime; no external network; no block device; host-native compiles.** `sha256` own; `rd32le/rd64le`; checked arithmetic. No `parse-android-dynparts`,`rd-prebuilt`.

**ARM64 cross-build:** **not verified.** `clang -target aarch64-linux-gnu -fsyntax-only` reaches missing host sysroot `asm/types.h`; **no local ARM64 sysroot; no external download; not claim.** Host-native **PASS**.

## 13. Results

**160 PASS / 0 FAIL.** Production warnings clean; harness trivial warnings cleaned. Build output scratch outside repo.

### PASS/FAIL/SKIP
- Golden synthetic reference: PASS. SHA-256 vectors: PASS. geometry: PASS. copy selection: PASS. checksum: PASS. tables: PASS. extent/mapping: PASS. fail-closed: PASS. sanitizer: PASS. deps: PASS.
- `name...` non-readonly passthrough: PASS (not rejected). `ZERO`: PASS (rejected output). multiextent: PASS (rejected).
- **SKIP**: real metadata byte test (no raw LP file; MAP-06B; not re-extract; synthetic only); ARM64 cross-build (no sysroot; not download); runtime device test (forbidden); DM test (forbidden); fuzz (not run; recommend MAP-10); liblp parity (no local liblp).

## 14. Real vs synthetic vs host vs ARM64 vs runtime

**synthetic fixture test** ✓; **real metadata byte test** ✗ (not claimed; synthetic MAP-06B reference); **host-native test** ✓ clang; **ARM64 cross-build** ✗ (no sysroot); **runtime device test** ✗ (forbidden; no block; no DM). `NOT TESTED` honesty.

## 15. Batasan & rekomendasi MAP-10 (tidak dimulai)

Bounded synthetic; `ZERO`/multiextent rejected not full; `LP_ERR_ATTRIBUTE`/`PARTITION_SIZE` reserved; strict `entry_size`; no `liblp` parity; minor semantic; no runtime `super`; no DM executor; no `UTROOT`. **MAP-10:** fuzz (randomized reader), `liblp` differential if locally available, ARM64 native build with local sysroot/toolchain, `libdevmapper`/`dmsetup` runtime future, `/dev/mapper/control`, `super` read-only source, `UTROOT`. **not auto.**

## 16. Verifikasi akhir & keputusan

Repo scope only `native/lp-parser/**`; no repo outside; no `.git`; no commit/push; no binary artifact in repo; no `.config`/pin/kernel/initramfs/rootfs/boot change; **no block device; no DM state change; no flash/reboot; no `dd`; no Halium; no MAP-10.** kernel v7.2 pins same.

## `MAP-09: PASS`

Host-native offline testing of MAP-08 native LP10 parser: **160/160 PASS; sanitizers clean; fail-closed; no partial mapping; synthetic MAP-06B golden matches exactly; no external deps; no Halium.** **Limitations:** synthetic (not real-byte), no ARM64 sysroot, no liblp parity, no runtime/DM (forbidden), `ZERO`/multiextent rejected. File `~/MAP-09-OFFLINE-LP-PARSER-TEST-REPORT.md`. **STOP; no MAP-10 without explicit approval.**
