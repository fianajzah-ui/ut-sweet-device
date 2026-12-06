# `native/lp-validation` — Native Logical Partition Mapping Validation (MAP-15, C99, NO HALIUM)

READ-ONLY. Validates consistency `MAP-06B ground truth → MAP-08 parser → MAP-13 pipeline → MAP-14 DM executor input`. **Independent checked-arithmetic validation; does NOT recompute/replace parser output; truth not adjusted to match output; no DM; no block; no raw super; no change MAP-08..MAP-14.** `native/lp-parser`,`native/lp-parser/integration`,`native/block-discovery`,`native/lp-reader`,`native/lp-pipeline`,`native/dm-executor` unchanged. No Halium.

## Ground truth (MAP-06B, fixed)
LP10.0 (`major10`;`gDla`/`0PLA`),sector512,lbs4096,slots2(not A/B),`super`,size9.126.805.504→`LPV_SUPER_SECTORS`17825792,firstLS2048,alignment1MiB/off0,group`qti_dynamic_partitions`,readonly,1 LINEAR each. `LPV_TRUTH[6]`:
`odm2048,2912`,`product6144,8729256`,`system8736768,2558936`,`system_ext11296768,1575856`,`vendor12873728,2922856`,`mi_ext15798272,552`,size bytes; `logical_start=0`,`source_offset=start`.

## `lpv_input_t`
`pipeline_status`(NLP_SUCCESS=0),`mapping_count`,`num_mappings`,`maps`,`num_maps`,`expect_truth`. `lpv_mapping_t` subset. `lpv_validate`,`lpv_check_serialized_linear`,`lpv_status_t LPV_ERR_*`,`LPV_TRUTH`. no recompute-parser.

## Validation
pipeline success; `validated`; counts consistent (`mapping_count==num_mappings==num_maps`,nonzero); names safe no injection; **source `super`; `LINEAR`; length!=0; read-only;** sector512; **logical+source overflow; `source_offset+len<=LPV_SUPER_SECTORS`; `source_offset>=first_logical_sector`; no source range past super; no logical empty; order preserved; truth match exact when `expect_truth`; duplicate names; source overlap; no partial.** `LPV_ERR_*`. note logical partitions are distinct devices (`logical_start=0`); source overlap checked on `super`. **metadata slot count2≠A/B.** alignment (`LPV_ALIGNMENT_*`,`LPV_LOGICAL_BLOCK_SIZE`) not confused with sector unit; first-LS vs source; source range vs logical.

## Serialization check (not calling DM backend; serializer-only)
`lpv_check_serialized_linear` expected `"start len linear source offset\n"`, independent ground truth; no truncation; NUL; token-safe. no DM.

## Testing (MAP-15 separate; synthetic; NOT real `super`; not Redmi; no runtime; not mock-DM runtime)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **PASS=36 FAIL=0**. Adversarial + counts + order + overflow + truth + serializer. **Regression:** MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58 actual. ASan+UBSan. no download. scratch.

## Not claimed
no real DM; no ioctl; no `/dev/mapper/control`; no runtime mapping; no physical block; no raw `super` re-read; no `liblp`/`libdevmapper`; no `UTROOT`; no kernel/pin change; no commit/push. no MAP-16. `LPV_ERR_LOGICAL_OVERLAP` defined; logical partitions distinct.
