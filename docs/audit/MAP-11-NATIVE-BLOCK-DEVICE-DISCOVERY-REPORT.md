# MAP-11 — Native Block Device Discovery (READ-ONLY, NO HALIUM)

**MAP-11, bukan MAP-12.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`; **no commit/push**; no physical block; no raw super; no DM; no mount; no build kernel; no pin change. Bahasa Indonesia.

## 1. Executive summary
Komponen independen **C99** `native/block-discovery/` (`block_discovery.{h,c}`,`README`,`test/`) menemukan kandidat partisi **`PARTNAME=super`** melalui **sysfs read-only**, validasi identitas, resolusi device node read-only, **fail-closed**. **Native `Native Initramfs→Block Device Discovery→LP Parser`.** **Tidak** membaca LP metadata; **tidak** `lp_parse_and_map`; **tidak** DM; **tidak** membuka/membaca block device; **tidak** membuat node/symlink; **tidak** Halium/Android/`liblp`/`libdevmapper`/`dmsetup`. **MAP-08/09/10 source unchanged; interface MAP-10 unchanged; MAP-09 160/160 retained.** MAP-06B not re-done. **`PARTIALLY READY`.** not runtime.

## 2. Repository awal
branch `main`; **HEAD `ae144ba512e473e4f4a699daa17afbf102bcea03`**; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; `git status` bersih before; no user changes; `native/lp-parser/` MAP-08/09/10 + docs present; no repo pengganti; `native/block-discovery` baru. Kernel v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,no pin change.

## 3. File diperiksa
`native/lp-parser/`(lp_metadata,sha256,integration `native_dp_render`,README,test),`native/lp-parser/integration/INTEGRATION.md`,MAP-06B,MAP-07,MAP-08,MAP-09,MAP-10 reports,`docs/lp-parser`,`docs/dynamic-partitions`,`scripts/initramfs`,kernel `dm-ioctl`,config.

## 4. File dibuat / diubah
**`native/block-discovery/block_discovery.h`,`block_discovery.c`,`README.md`,`test/test_block_discovery.c`.** No `scripts/initramfs` change; no MAP-08/09/10 change; no `native_dp_render` change; no `.config`; no other repo. no build artifact in repo; scratch.

## 5. Arsitektur discovery
Dipisah: **(1) discovery sysfs; (2) validasi identitas; (3) resolusi device node; (4) LP parsing (terpisah,tidak dipanggil).** `/init`…→`bd_scan_super`→(kandidat)→next read-only verify→MAP-08 `lp_parse_and_map`(future). `bd_fs_t` callbacks read-only.

## 6. Sysfs fields
`/sys/class/block/<name>/` + optional `/sys/dev/block/<maj:min>`; `dev`,`size`,`ro`,`partition`,`uevent`. `name`→kernel_name; `dev`→major/minor; `size`→512-sector→bytes×512 checked; `ro`; `partition`; uevent `PARTNAME`,`DEVNAME`,`MAJOR`,`MINOR`,`DEVTYPE`. unknown ignored; no inference; no hardcoded `sda`/`sde`; no `/dev/block/by-name/super` assumption.

## 7. Kandidat `super`
Identity = **`PARTNAME=super`** (case-sensitive; safe name; not kernel name; not size; not device kind; **not `metadata_slot_count=2`/A/B**; no `_a/_b`). require `dev`+`size` ok, size!=0, devnode matches; no loop. Global `FOUND` only `num_super_found==1`,**>1→AMBIGUOUS**,0→NOT FOUND. `qcom,sdmmagpie`, stock LP6 not used to fake runtime; sweet super actual runtime node UNPROVEN.

## 8. Device node verification
`<devroot>/<kernel_name>` read-only `stat_node`: block device; major/minor==sysfs. **not created; not symlink; not read; not opened.** `MISMATCH`; `devnode_found/is_block/major/minor/matches`. no `mknod`. `/dev/block/by-name` not required.

## 9. Fail-closed
`FOUND/NOT FOUND/AMBIGUOUS/INCOMPLETE/INVALID/MISMATCH/PERMISSION/IO_ERROR`. malformed `dev`,`size`,`ro`,`partition`,`PARTNAME`,major/minor; overflow (`size*512`,parse,counts); `size==0`; missing `dev`/`size`; no partname; invalid name; permission; no silent pick; **no userdata/microSD/loop/ubuntu.img fallback; no `lp_parse_and_map`.** `bd_parse_*` strict. `size_bytes` checked. cap.

## 10. Interface → LP parser
Separate. `bd_candidate_t` output; **MAP-08 `lp_reader_t` reader is next; `lp_parse_and_map` not called; no block read; no LP read; no DM; no `dm-linear`; MAP-10 `native_dp_render_dm_linear` unchanged.** `LP_*` untouched.

## 11. Dependency audit
C99; `<string.h>`,`<stdio.h>`,`<stdint.h>`,`<stddef.h>`; no external; no Android; no Halium; no `liblp`; no `libdevmapper`/`dmsetup`; no DM; no download. read-only sysfs; synthetic test.

## 12. Synthetic tests (MAP-11 separate; **not** synthetic MAP-09; MAP-09 unchanged 160/160)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/block-discovery/block_discovery.c native/block-discovery/test/test_block_discovery.c`. **`PASS=64 FAIL=0`; ASan+UBSan clean; SKIP=0.** Cases (20 listed + parsers): single PARTNAME=super; not found; duplicate; kernel-name independent; major/minor valid+malformed+overflow+no-colon+non-digit; no PARTNAME/different/case/invalid; `size`0/malformed/overflow; `ro`0/1/malformed; partition incomplete; `dev` missing; `partition` optional; node match/mismatch/not-block/not-found/stat-error; sysfs permission; invalid kernel name; arithmetic overflow; cap; no userdata/microSD; no loop; fail-closed ambiguous; `u64`/`maj:min`/`ro` edge. **Not** physical Redmi test; **not** real super test; **not** runtime.

## 13. Kernel & pin integrity
v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`CONFIG_BLK_DEV_DM*`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,no change; **MAP-08/09/10 source not changed; `native/lp-parser` retained.** no commit/push.

## 14. Blocker & risiko
Synthetic-only; **no runtime sysfs on sweet**; actual `super` kernel name/major/minor/devnode/`PARTNAME` runtime **UNPROVEN**; `PARTNAME=super` runtime; `devnode` availability; permission `CAP`; no real scan; **no LP-read; no DM executor; no `/dev/mapper/control`; `boot-current` AVB BLOCKED (not repeated); `UTROOT` not created; no runtime boot.**

## 15. UNPROVEN
actual sweet `super` name/node/maj/min; `PARTNAME=super` runtime; `ro` runtime; sizes runtime; `/dev` runtime; LP read; DM; `UTROOT`; runtime integration; no runtime PASS.

## 16. Keputusan MAP-11
**`PARTIALLY READY`.** native sysfs discovery source implemented + interface; **not runtime; no real device; no LP read; no DM; no commit/push.**

## 17. Penutupan
`git status` only `native/block-discovery/`; full diff reviewed; no diff outside scope; kernel/pins same; MAP-08/09/10 not changed; no physical block access; **no commit/push; no MAP-12.** STOP.
