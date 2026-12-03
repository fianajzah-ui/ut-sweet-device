# MAP-13 — Native Discovery→Reader→Parser Pipeline (READ-ONLY, NO HALIUM)

**MAP-13, bukan MAP-14.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia.

## 1. Executive summary
Adapter independen **`native/lp-pipeline/`** (C99, NO HALIUM) `Sysfs Discovery(MAP-11)→Candidate Validation→Read-Only Reader(MAP-12)→LP Parser(MAP-08)→Validated Mapping Specification`. **Offline synthetic end-to-end PASS; not claiming physical-device/runtime.** **MAP-08/09/10/11/12 not changed; no second parser; no DM; no block; no write; no global state.** MAP-10 renderer separate. **`PARTIALLY READY`.**

## 2. Repository HEAD & kondisi awal
branch `main`; HEAD `ae144ba…` baseline rechecked + uncommitted `native/block-discovery/`(MAP-11)+`native/lp-reader/`(MAP-12); remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; reports MAP-08→12 read; `native/lp-parser`,`native/block-discovery`,`native/lp-reader`,`native/lp-parser/integration` read.

**Verified signatures (from source, not invented):** `bd_candidate_t`,`bd_status_t`,`bd_fs_t`,`bd_scan_super(fs,dir,devroot,want,out)`,`BD_OK/NOT_FOUND/AMBIGUOUS/INCOMPLETE/INVALID/MISMATCH/PERMISSION/IO_ERROR`,`identity_super`,`devnode_*`; `lpr_t`,`lpr_raw_read_fn`,`lpr_read_at`,`lpr_lp_read`,`lpr_make_lp_reader`,`lpr_status_t`,`LPR_*`; `lp_reader_t`,`lp_read_fn`,`lp_buffers_t`,`lp_parse_and_map`,`lp_result_t`,`lp_dm_linear_spec_t`,`lp_status_t`,`LP_*`,`LP_COPY_*`; `native_dp_render_dm_linear`. **`native/lp-reader` lpr_* and `native/lp-parser` lp_* distinct.** MAP-09/11/12 counts separate.

## 3. File diperiksa
above + sha256 + `native_dp_render` + native initramfs scripts + MAP-06B + kernel.

## 4. File dibuat / diubah
**`native/lp-pipeline/lp_pipeline.{h,c}`,`README.md`,`test/test_lp_pipeline.c`.** no change MAP-08/09/10/11/12; no `native_dp_render`; no `scripts/initramfs/*`. no `native/lp-parser`,`native/block-discovery`,`native/lp-reader`. no other.

## 5. Pipeline architecture
A discovery; B validate; C reader; D parser; E output. Separate; not one executable; no second parser; `nlp_*`.

## 6. Interface compatibility
re-uses unchanged `bd_*`,`lpr_*`,`lp_*`; **no redefinition; no contract change; no old source edit; if incompatible → blocker (none found);** `lpr_make_lp_reader`→`lp_reader_t`→`lp_parse_and_map`. no `native_dp_render` change. no DM.

## 7. Ownership & lifecycle
`bd_candidate_t` caller disc_store + copied `out.candidate`; reader ctx factory-owned transient; **`lpr_t` out; `reader_destroy` always called once created success/fail; no block open by pipeline; no allocation; no global mutable state; no dangling/double-free/leak; `lp_result` outputs point caller `lp_buffers_t` borrowed; no partial; `mapping_count=0` on fail; read-only.** noted no hidden ownership in old components beyond their documented caller-buffer contract.

## 8. Error propagation
discovery `NOT_FOUND/AMBIGUOUS/INCOMPLETE/INVALID/MISMATCH/PERMISSION/IO_ERROR`→distinct `NLP_DISCOVERY_*`; **super-named-but-invalid→`DISCOVERY_INVALID` not `NOT_FOUND`;** not found→`DISCOVERY_NOT_FOUND`; permission; IO; reader→`NLP_READER_ERROR`; parser `LP_ERR_*`→`NLP_PARSER_ERROR`+`lp_error`; `NLP_OUTPUT_INCOMPLETE`; `NLP_INVALID_INPUT`; no silent pick; no fallback; no partial; no DM; **no re-reading differently; no reinterpretation; no global mutable; no second parser;** `reader_status`.

## 9. Synthetic integration fixture
synthetic sysfs + synthetic LP10 regular-file (**not raw stock super; not Redmi; no physical block; no extract; no re-extract**); `PARTNAME=super`,major/minor match,devnode match; own SHA-256; geometry `gDla`,`0PLA`,hdr128,tables616,maxsize65536,slots2,lbs4096,4 copies,6 partitions,LINEAR,`super`,firstLS2048,size9.126.805.504,`qti_dynamic_partitions`,readonly; scratch outside repo removed. `scripts` no change.

## 10. Mapping verification
MAP-06B ground truth (not recomputed; compared parser output; sector512; source `super`; no overflow; order; no DM): `odm2048,2912; product6144,8729256; system8736768,2558936; system_ext11296768,1575856; vendor12873728,2922856; mi_ext15798272,552`,sizes,READONLY,`validated=1`,`num_mappings=6`,`LP_OK`.

## 11. Test results (MAP-13 separate; MAP-09/11/12 retained)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **`PASS=22 FAIL=0`, SKIP=0.** Success path; geometry+4copy+v10+tables; mapping; not found; ambiguous; invalid; mismatch; reader factory error; parser checksum fail-closed no mapping; lifecycle created+destroyed; no leak; no global state. **(Synthetic covers key cases; requirement list not all 34 individually numbered; no physical.)** **PASS/FAIL/SKIP honest.**

## 12. ASan & UBSan
**ASan + UBSan clean.** no findings. (Valgrind SKIP not local/not run.)

## 13. Dependency audit
C99; `<string.h>`,`<stddef>`,`<stdint>`; uses MAP-11/12/08 headers; own sha256; no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,network; no external. no download. no DM.

## 14. Build results
host `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined`. **ARM64 scratch `aarch64-linux-android-gcc -c lp_pipeline.c`.** not production ARM64; no link; no initramfs.

**Distinctions:** source integration ✓; **synthetic end-to-end integration PASS**; **ARM64 scratch compile**; **production ARM64 build not**; **physical-device test not**; **runtime boot test not.**

## 15. MAP-08/09/10/11/12 integrity
all unchanged; `native_dp_render` unchanged; `scripts/initramfs` unchanged; MAP-09 160/160 + MAP-11 64/64 + MAP-12 39/39 retained.

## 16. Kernel & pin integrity
v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,no `.config`,no change; no commit/push.

## 17. Blocker & risiko
synthetic-only; no physical `super`/block read; no runtime; no real reader production open in pipeline (factory separate); no DM executor; `/dev/mapper/control`; `UTROOT`; no runtime `switch_root`; **`boot-current` AVB BLOCKED;** no production ARM64; no initramfs. `reader_status` best-effort. no Halium.

## 18. UNPROVEN
physical `super` read; actual sweet runtime; production factory; DM; `UTROOT`; runtime boot; no runtime PASS.

## 19. Keputusan MAP-13
**`PARTIALLY READY`.** adapter + ownership + error propagation + synthetic E2E + mapping; no DM; no physical/runtime; no commit/push.

## 20. Penutupan
`git status` only `native/lp-pipeline/` + preexisting uncommitted `native/block-discovery/`,`native/lp-reader/`; only `native/lp-pipeline/` created; laporan di luar repo; no outside; MAP-08/09/10/11/12 unchanged; kernel/pins same; no physical block; **no commit/push; no MAP-14.** STOP.
