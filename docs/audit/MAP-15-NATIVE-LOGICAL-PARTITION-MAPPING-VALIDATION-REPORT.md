# MAP-15 — Native Logical Partition Mapping Validation (READ-ONLY, NO HALIUM)

**MAP-15, bukan MAP-16.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia.

## 1. Executive summary
Komponen **`native/lp-validation/`** (C99, NO HALIUM) independent checked-arithmetic validation `MAP-06B ground truth→MAP-08 parser→MAP-13 pipeline→MAP-14 executor`. **No recompute-parser; truth not adjusted; no DM; no block; no raw super; no runtime.** MAP-08→14 unchanged. **`PARTIALLY READY`.** no MAP-16.

## 2. Repository HEAD & kondisi awal
`main`; HEAD `ae144ba…`+uncommitted native; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; read MAP-06B/MAP-08..14 + source `native/lp-parser`,`native/lp-parser/integration`,`native/block-discovery`,`native/lp-reader`,`native/lp-pipeline`,`native/dm-executor`,`native_dp_render`,`dm-ioctl`. verified `lp_dm_linear_spec_t`,`lp_result_t`,`nlp_output_t`,`NLP_SUCCESS`,`nlp mapping_count`,`lp_result.num_mappings`,`validated`,`dmx_mapping_t`,`DMX_OK`,`dmx_render_linear`. **Regression before: MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58 actual.** no invented.

## 3. Ground truth MAP-06B (fixed; not recomputed; not adjusted to output)
LP10.0 (major10;`gDla`,`0PLA`),**sector512**,**lbs4096**,**metadata_slot_count=2** (not A/B),**`super` size9.126.805.504→17825792**,**firstLS2048**,**alignment1MiB/off0**,**`qti_dynamic_partitions`**,**readonly**,**1 LINEAR**,order. `LPV_TRUTH[6]`,`logical_start=0`,`source_offset=start`.
`odm2048,2912; product6144,8729256; system8736768,2558936; system_ext11296768,1575856; vendor12873728,2922856; mi_ext15798272,552`. source `super`.

## 4. Source/interface diperiksa
above; no signature invented; nothing changed.

## 5. Validasi parser→pipeline→executor (offline; not recompute)
`NLP_SUCCESS`,`validated`,`mapping_count==num_mappings==num_maps`,nonzero; name/source safe; `super`; `LINEAR`; order; source `super`; readonly; truth exact; no partial. `lpv_validate`.

## 6. Logical range validation
`logical_start + length` checked; no empty; overflow; `LPV_ERR_LOGICAL_OVERLAP`; **logical partitions distinct devices**; order; `logical_start=0` for our spec; logical vs source distinction; `LPV_ERR_OUT_OF_SOURCE`. no DM.

## 7. Source range validation
**byte→sector `LPV_SUPER_SIZE_BYTES/LPV_SECTOR_BYTES=17825792`;** `source_offset+length` checked; `source_end<=LPV_SUPER_SECTORS`; `source_offset>=LPV_FIRST_LOGICAL_SECTOR` (not metadata area); not past end; `LPV_ERR_OVERFLOW`,`LPV_ERR_OUT_OF_SOURCE`,`LPV_ERR_BELOW_FIRST_SECTOR`. order/truth. no mapping created.

## 8. Alignment & sector-unit validation
**sector=512; `LPV_LOGICAL_BLOCK_SIZE=4096`; alignment `LPV_ALIGNMENT_BYTES=1MiB`,`LPV_ALIGNMENT_OFFSET=0`; not confused with sector; not treat `metadata_slot_count=2` as A/B; `super` firstLS2048; source `target_data`=physical 512s; `dmx logical_start=0`; `source_offset`=512s; no alignment invention; no runtime `super` path.** `LPV_FIRST_LOGICAL_SECTOR`.

## 9. Read-only validation
`read_only==1`/`LP_PARTITION_ATTR_READONLY`; stock readonly; `LPV_ERR_NOT_READONLY`; no userdata/microSD; no partition modify; no metadata change.

## 10. DM serialization validation (not calling backend)
`lpv_check_serialized_linear`; `"start len linear source offset\n"`,512,NUL,no truncation,order,token-safe,source `super`,no injection,no buffer truncation,no change; `LPV_ERR_SERIALIZE`. **MAP-14 `dmx_render_linear` output not recomputed.** no DM backend.

## 11. Adversarial synthetic tests (MAP-15 separate; synthetic; no raw `super`; no physical; no runtime)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **`PASS=36 FAIL=0`, SKIP=0.** cases valid6/1/empty/count(3)/dup/name/token/partition-token/source `userdata`/source-token/target/zero/logical-start-overflow/logical-end-overflow/source-end-overflow/out-of-source/past-end/below-first-sector/source-overlap/order-truth/order-changed/not-readonly/not-validated/pipeline-not-success/serializer expected+mismatch+truncated+no-newline. **32 listed core + extras; no partial.**

## 12. Regression results (actual; not targets)
**MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58** retained; no changes old. (not claiming inflated.)

## 13. ASan & UBSan
**ASan+UBSan clean.** Valgrind SKIP (not local/not run).

## 14. Dependency audit
C99;`<string.h>`,`<stdio>`,`<stddef>`,`<stdint>`; no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,network; no DM; no external; no download. no new dep.

## 15. ARM64 build status
host `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined`. **ARM64 scratch `aarch64-linux-android-gcc -c lp_validate.c`.** not production ARM64; no kernel.

## 16. MAP-08→14 integrity
all unchanged; no renumber; no production change; no `native_dp_render`; no second parser; no `scripts/initramfs`.

## 17. Kernel v7.2 & pin integrity
`fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,no `.config`,no `CONFIG_DM_VERITY`,`CONFIG_BLK_DEV_DM*`,`dm-linear.o`,no change; no commit/push.

## 18. Blocker & risiko
synthetic-only; no runtime `super`; no physical block; no real DM/ioctl; `LPV_ERR_LOGICAL_OVERLAP` noted (distinct devices); `metadata_slot_count=2`≠A/B; `boot-current` AVB separate; no `UTROOT`.

## 19. UNPROVEN
physical/runtime; real DM; `/dev/mapper/control`; production `super` read; `UTROOT`; no runtime PASS. source-level `dm-linear` serialization verified, not Linux runtime.

**Source/static verification vs synthetic integration vs mock execution vs Linux runtime vs physical-device vs boot:** **source ✓; synthetic `PASS`; mock (MAP-14 retained) not called; Linux DM runtime not; physical not; boot not.**

## 20. Keputusan MAP-15
**`PARTIALLY READY`.** mapping validation + checked arithmetic + truth + order + source/logical + readonly + serialization + regression; no DM; no runtime; no commit/push.

## 21. Penutupan
`git status` only `native/lp-validation/` + preexisting native; diff reviewed; **MAP-08→14 not changed;** kernel/pins same; no block; no ioctl; no mount/runtime; **no commit/push; no MAP-16.** STOP.
