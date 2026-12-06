# `native/dm-executor` — Native Device Mapper Executor (MOCK BACKEND ONLY, MAP-14, C99, NO HALIUM)

READ-ONLY. Validated mapping (MAP-13/MAP-08 `lp_dm_linear_spec_t`) → **DM op plan** → **MOCK backend** → verify → cleanup. **NO real Device Mapper operation; no ioctl; no `/dev/mapper/control`; no `dmsetup`; no `mknod`; no `losetup`; no shell; no production backend; no `libdevmapper`; no `liblp`; no block read/write; no mount; no UTROOT; no Halium/Android.** MAP-08/09/10/11/12/13 + MAP-10 renderer unchanged. No global mutable state. Not Linux DM runtime.

## Files
`dm_executor.h`,`dm_executor.c`,`dm_table.h`,`dm_table.c`,`README.md`,`test/`.

## Input validation (fail-closed; no recompute parser)
pipeline `NLP_SUCCESS`; `validated==1`; num_maps!=0 (`DMX_ERR_EMPTY`); **`lp_dm_linear_spec_t`/`dmx_mapping_t` source read; no re-computation; order preserved;** `partition_name`+`source_block_device` safe (no token/slash/whitespace injection; no NUL-inside; `DMX_NAME_MAX`); `source`=terminated identity `super` (safe; **no runtime path assumption; no path invented; source==name, `super` from MAP-13**); `target_type==LINEAR=0` (else `DMX_ERR_TARGET`); `length_sectors!=0` no empty range; **sector=512**; no negative(uint64); **integer overflow** `offset+len`,`logical+len`,`num*`,counts; `DMX_ERR_OVERFLOW`; **duplicate logical names→`DMX_ERR_DUP`; overlap same-source→`DMX_ERR_OVERLAP`;** `DMX_ERR_COUNT`; no invalid output; no partial. `DMX_ERR_STATE`.

## dm-linear serialization (`dm_table.c`)
`"<logical_start_sector> <length_sectors> linear <source_block_device> <source_offset_sectors>\n"`; sector512; `dmx_render_linear`; `DMX_TARGET_TYPE linear`; `DMX_SECTOR_BYTES=512`; **safe lengths; NUL; no truncation-as-success (`DMX_ERR_BUFFER`/8); no overflow; token-safe name; no `/dev/block` path assumption; no injection; no DM call.** Conceptual; no ioctl struct fabrication.

## Operation planning (Linux dm-ioctl UAPI semantics; verified local `dm-ioctl.h`; NOT executed)
`DM_DEV_CREATE`(create) → `DM_TABLE_LOAD`(load **inactive slot; no suspend needed**) → **`DM_DEV_SUSPEND_CMD`+`DM_SUSPEND_FLAG` clear → RESUME** (moves **inactive→active**, destroys old active, resumes; **not always-suspend**; `DM_SUSPEND_FLAG=1<<1`; suspend set→suspend) → `DM_DEV_STATUS`(status verify active) → (retain) → **`DM_DEV_SUSPEND_CMD`+`DM_SUSPEND_FLAG` set → SUSPEND** → `DM_DEV_REMOVE`. `DM_READONLY_FLAG=1<<0`,`DM_NOFLUSH_FLAG=1<<11`,`DM_ACTIVE_PRESENT_FLAG=1<<5`. `struct dm_ioctl`,`dm_target_spec`,`dm_name_list`,`DM_*`; **`dm-ioctl.h`. No invented struct/flag; no ioctl here.** `DM_TABLE_CLEAR`/`DM_DEV_WAIT` noted not used. Kernel `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`; `CONFIG_BLK_DEV_DM`≠runtime; production backend NOT available.

## Backend abstraction (MOCK ONLY)
`dmx_backend_fn(ctx,dmx_mock_event_t*)->0/!0`. Mock records sequence (`dmx_mock_event_t{op,name,mock_id,mapping_index,table,...}`); accepts create/table/resume/status/suspend/remove; returns consistent `mock_id`; **simulate error each stage + partial; no real device; no open; no ioctl.** `dmx_mock_t{backend,ctx,log,log_cap,log_len,next_mock_id}` caller. Future production Linux backend = interface only, not implemented. `dmx_op_t`.

## Lifecycle & cleanup & error precedence
per mapping **create→load→resume→status**; ordered; then cleanup reverse; **only ids successfully created; `remove` only created; no remove-before-create; no double remove; no double free; no dangling; no cleanup others' mapping; no global state; no partial success.** `dmx_result_t{status,cleanup_status,mappings_total,mappings_done,mappings_removed,any_created,active_left}`; `active_left==0`. **`DMX_ERR_CLEANUP` separate + `cleanup_status`; error not hidden; original error retained; `DMX_ERR_STATUS_VERIFY`,`DMX_ERR_BACKEND`,`DMX_ERR_SERIALIZE`,... `DMX_ERR_STATE`.** `dmx_status_str`,`dmx_op_str`. cleanup always; `double cleanup`→no double remove.

## Synthetic ground truth (MAP-06B; not recomputed)
`odm 2048,2912; product 6144,8729256; system 8736768,2558936; system_ext 11296768,1575856; vendor 12873728,2922856; mi_ext 15798272,552`,source `super`,sector512,readonly,order; `num_maps=6`. no change. no runtime `super` path.

## Testing (MAP-14 separate; **synthetic mock**; not Linux DM; MAP-09/11/12/13 retained)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **PASS=58 FAIL=0**. regression **MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22.** ASan+UBSan; Valgrind SKIP. no external; no download. scratch.

## Blockers / not claimed
no production DM backend; no ioctl; no `/dev/mapper/control`; no runtime mapping; no physical block; no `super` read; no UTROOT; no `libdevmapper`; runtime `super` path; `boot-current` AVB separate. **Mock execution ≠ Linux DM runtime.** no commit/push.
