# MAP-14 — Native Device Mapper Executor (MOCK BACKEND ONLY, READ-ONLY, NO HALIUM)

**MAP-14, bukan MAP-15.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia.

## 1. Executive summary
Komponen **`native/dm-executor/`** (C99, NO HALIUM): validated mapping(MAP-13/MAP-08)→**DM op plan**→**MOCK backend**→verify→cleanup. **MOCK BACKEND ONLY.** **Tidak ada operasi Device Mapper sungguhan; no `/dev/mapper/control`; no DM ioctl; no `dmsetup`; no `mknod`; no `losetup`; no shell; no production backend; no `libdevmapper`; no `liblp`; no block read/write; no mount; no UTROOT; no Halium; no global state.** MAP-08→13 unchanged. **`PARTIALLY READY`.** not Linux DM runtime; mock≠real.

## 2. Repository HEAD & kondisi awal
`main`; HEAD `ae144ba…` + uncommitted native MAP-11..13; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes. read MAP-08→13 reports + source `native/lp-parser`,`native/lp-parser/integration`,`native/block-discovery`,`native/lp-reader`,`native/lp-pipeline`,`native_dp_render`. verified `lp_dm_linear_spec_t`,`lp_result_t`,MAP-13 `nlp_output_t`,`NLP_SUCCESS`,`mapping_count`,`num_mappings`,`validated`. kernel v7.2 DM facts rechecked read-only. **no signature invented.** no change old.

## 3. File diperiksa
above + `dm-ioctl.h`,`dm-linear.c`,config-used.

## 4. File baru
**`native/dm-executor/dm_executor.{h,c}`,`dm_table.{h,c}`,`README.md`,`test/test_dm_executor.c`.** nothing else. no pin.

## 5. DM executor architecture
1 validate; 2 op plan; 3 serialize; 4 mock backend; 5 verify status; 6 cleanup. `dmx_execute`,`dmx_mock_t`,`dmx_backend_fn`,`dmx_mock_event_t`,`dmx_result_t`,`dmx_mapping_t`. separated.

## 6. Input validation
source actual; pipeline `NLP_SUCCESS`; validated; count!=0; name; source `super`; target `LINEAR`; sector512; **range no empty/negative; overflow; order; dup names; overlap; no recompute; no partial; fail-closed.** `DMX_ERR_*`.

## 7. Table serialization
`"start len linear source offset"`;512;NUL;no truncation;overflow;token-safe;no path invented. `dmx_render_linear`. (no DM struct packed fabrication.)

## 8. Operation planning
`DM_DEV_CREATE`,`DM_TABLE_LOAD`(inactive,no suspend),**`DM_DEV_SUSPEND`+flag clear→resume inactive→active**,`DM_DEV_STATUS`,**`DM_DEV_SUSPEND`+`DM_SUSPEND_FLAG`→suspend**,`DM_DEV_REMOVE`. `DM_SUSPEND_FLAG=1<<1`. **DM_SUSPEND both suspend & resume; not always-suspend.** `DM_READONLY`,`DM_NOFLUSH`,`DM_ACTIVE_PRESENT`. no invented. no ioctl. no production backend.

## 9. Backend abstraction
mock-only `dmx_backend_fn`. records; `mock_id`; error injection each; partial; no real device; no `/dev/mapper/control`,`ioctl`,`dmsetup`,`mknod`,`losetup`,shell; **no accidental real-DM path; future Linux backend interface only.**

## 10. Mock operation sequence
per partition create→table-load→resume→status; ordered; then reverse cleanup suspend+remove; `table` dm-linear; `name`; `mock_id`. `DMX_OP_*`.

## 11. Lifecycle & cleanup
failure any stage; partial multi; only created removed; no remove-before-create; no double remove; no double free; no dangling; no global; **cleanup error `DMX_ERR_CLEANUP`+`cleanup_status`, not hidden; `active_left==0`; no double cleanup.** `DMX_ERR_STATUS_VERIFY`,`BACKEND`,`SERIALIZE`. error precedence.

## 12. Partial failure behavior
create/table/resume/status/next-partition/suspend/remove failure; **still cleanup created; active_left 0 or reported remove-fail; `DMX_ERR_CLEANUP`; no hiding; no partial success.** `mappings_done`/`mappings_removed`.

## 13. Synthetic mapping verification
MAP-06B `odm2048,2912; product6144,8729256; system8736768,2558936; system_ext11296768,1575856; vendor12873728,2922856; mi_ext15798272,552`,`super`,sector512,readonly,order; not recomputed; `num_maps=6`; also `num_maps=1`,`0`. no runtime source.

## 14. Test results (MAP-14 separate; **synthetic mock**; not Linux DM; no runtime; not Redmi)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **`PASS=58 FAIL=0`, SKIP=0.** **Regression:** **MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22** retained. cases 40-list core (valid6/1/empty/pipeline/dup/name/source/target/zero/overflow/order/serializer small-buf/no truncation/stage each/partial/cleanup/remove-fail/double-cleanup/no-double-remove/no-active/no-create-op/no-global/no prod/no ioctl...). `DMX_ERR_COUNT`,`BUFFER` reserved. honest.

## 15. ASan & UBSan
**ASan+UBSan clean.** Valgrind SKIP (not local/not run).

## 16. Dependency audit
C99; `<string.h>`,`<stddef>`,`<stdint>`; no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,network; no DM ioctl backend; no external; no download.

## 17. Build results
host `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined`. **ARM64 scratch `aarch64-linux-android-gcc -c dm_executor.c`.** not production.

**Distinctions:** source implementation ✓; **mock execution PASS**; **Linux UAPI compatibility** (read `dm-ioctl.h`,semantics; not runtime); **production backend not**; **physical-device DM operation not**; **runtime boot not.**

## 18. UAPI verification
`DM_DEV_CREATE_CMD`,`DM_TABLE_LOAD_CMD`,`DM_DEV_SUSPEND_CMD`,`DM_DEV_REMOVE_CMD`,`DM_DEV_STATUS_CMD`,`DM_SUSPEND_FLAG=1<<1`,`DM_READONLY_FLAG=1<<0`,`DM_NOFLUSH_FLAG=1<<11`,`DM_ACTIVE_PRESENT_FLAG=1<<5`,`DM_TABLE_CLEAR`,`DM_DEV_WAIT`,`DM_VERSION`,`struct dm_ioctl`,`dm_target_spec`,`dm-linear`; **not executed.** `DM_TABLE_LOAD`→inactive no suspend; `DM_SUSPEND` both; resume flag clear.

## 19. Kernel v7.2 & pin integrity
`fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,**no change; no build kernel; no pin.**

## 20. MAP-08→13 integrity
all unchanged; `native_dp_render`;`scripts/initramfs` unchanged; no second parser; no `native_dp_render` change.

## 21. Blocker & risiko
no production backend; no ioctl; no `/dev/mapper/control`; no runtime `super`; no runtime `super` path; no DM runtime; no physical block; `UTROOT`; **`boot-current` AVB BLOCKED;** no production ARM64; mock-only; `DMX_ERR_COUNT`/`BUFFER` reserved.

## 22. UNPROVEN
real Linux DM create/load/resume/status/remove; runtime mapping; `/dev/mapper/control`; physical; runtime boot; production backend; `UTROOT`. `PARTIALLY READY`.

## 23. Keputusan MAP-14
**`PARTIALLY READY`.** mock-only executor + plan + serialize + validate + lifecycle + tests; no real DM; no commit/push.

## 24. Penutupan
`git status` only `native/dm-executor/` + preexisting native; diff reviewed; MAP-08→13 unchanged; kernel/pins same; no `/dev/mapper/control`; no ioctl; no block; **no commit/push; no MAP-15.** STOP.
