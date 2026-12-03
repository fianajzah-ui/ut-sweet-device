# MAP-12 — Native Read-Only LP Metadata Reader (READ-ONLY, NO HALIUM)

**MAP-12, bukan MAP-13.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia.

## 1. Executive summary
Komponen **`native/lp-reader/`** (C99, NO HALIUM) read-only reader menghubungkan **`MAP-11 block discovery → LP metadata reader → MAP-08 parser`**. Bounded `read-at` pada offset; **no write; no shared offset; no partial-as-success; EINTR retry; short read/EOF→error; no fallback; no repair; no synthetic-real confusion.** **Tidak membuka/membaca block device fisik; no `/dev/block`; no raw super read; no 9.1GB copy; no DM; no mount; no `liblp`/`libdevmapper`/`dmsetup`/Android.** MAP-08/09/10/11 unchanged; `lp_reader_t`,`lp_read_fn`,`lp_buffers_t`,`lp_parse_and_map` read from source, not redefined. MAP-09 160/160 + MAP-11 64/64 retained. **`PARTIALLY READY`.**

## 2. Repository HEAD & kondisi awal
branch `main`; **HEAD `ae144ba512e473e4f4a699daa17afbf102bcea03`** (pre-MAP-11 baseline rechecked; MAP-11 uncommitted `native/block-discovery/` present); remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; source aktual MAP-08/10/11 read. `native/lp-parser/`,`native/block-discovery/`,`native/lp-parser/integration/`,`native_dp_render`. MAP-08→11 reports read. `lp_reader_t{read,ctx,size}`,`lp_read_fn(int(*)(void*,uint64_t,void*,size_t))`,`lp_buffers_t`,`lp_parse_and_map`,`LP_ERR_*`,`bd_candidate_t`,`bd_scan_super`,`native_dp_render_dm_linear`. **signature tak diubah; no invented.** no commit/push.

## 3. File diperiksa
`lp_metadata.{h,c}`,`sha256`,`native_dp_render`,`block_discovery.{h,c}`,`native/block-discovery/test`,`native/lp-parser/test`,docs MAP-08/09/10/11,MAP-06B,kernel `dm-ioctl`.

## 4. File dibuat / diubah
**`native/lp-reader/lp_reader.{h,c}`,`README.md`,`test/test_lp_reader.c`.** no change MAP-08/09/10/11; no other.

## 5. Reader architecture
Separated: (1) block discovery MAP-11; (2) device identity MAP-11; (3) **read-only metadata reader MAP-12**; (4) LP parsing MAP-08; (5) mapping spec MAP-08; (6) DM **not implemented**; (7) `UTROOT` **not implemented**. not one executable. `lpr_make_lp_reader`→`lp_reader_t`.

## 6. Read-only guarantees
no write API; no `O_CREAT`; no repair; no metadata change; no fallback; no open block in MAP-12; no `mknod`; no symlink; no shared offset; no whole-image read. `lpr_raw_read_fn` read-only.

## 7. Offset & bounded-read design
`source id`,`offset`,`buf`,`len`. len0 no-op; NULL→err; len checked; `offset+len` overflow→`LPR_ERR_OVERFLOW`; `offset>size`/`+len>size`→`LPR_ERR_BOUNDS`; `uint64` no negative; `offset+got` checked; backend overrun→`LPR_ERR_IO`. **partial reads loop; short read→`LPR_ERR_SHORT_READ`; EOF→`LPR_ERR_EOF`/`SHORT_READ`; no partial-as-success.** `EINTR`→retry; max; I/O error propagated. **`pread` (no shared file offset) test backend; mekanisme setara.** bounded small reads; geometry/headers/tables; **no full super.**

## 8. MAP-11 ↔ MAP-08 hubungan
`bd_candidate_t`→(already verified `super`,block,major/minor,devnode,size,read-only)→**next read-only verify**→`lpr_t`→`lp_reader_t`→`lp_parse_and_map`. **Adapter terpisah; tidak mengubah MAP-11/MAP-08; tidak memanggil parser dengan data tak tervalidasi; no auto call in MAP-11; no DM.**

## 9. Backend pemisahan
`lpr_mem_raw_read` synthetic; `lpr_file_open_ro_regular`+`lpr_file_raw_read` **regular-file read-only (`O_RDONLY`,`S_ISREG`,`pread`)** test; `lpr_script_raw_read` `EINTR`/short/IO. **Production:** device node verified MAP-11 opened O_RDONLY separately **not in MAP-12**; **no block backend implemented; not opening block device; synthetic regular-file ≠ block device production.**

## 10. Synthetic fixture design
Synthetic regular-file + in-memory + scripted; valid LP10 (geometry `gDla`,`0PLA`,hdr128,tables616,maxsize65536,slots2,lbs4096,4 copies,6 partitions `system/vendor/product/odm/system_ext/mi_ext`,LINEAR,`super`,firstLS2048,size9.126.805.504,`qti_dynamic_partitions`,readonly; MAP-06B-derived); **own SHA-256 checksums; NOT actual stock `super.img` bytes; synthetic reference; not Redmi; no re-extract; scratch outside repo removed.**

## 11. Test results (MAP-12 separate; MAP-09 unchanged; MAP-11 unchanged)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/lp-reader/lp_reader.c native/lp-reader/test/test_lp_reader.c native/lp-parser/lp_metadata.c native/lp-parser/sha256.c`. **`PASS=39 FAIL=0`, SKIP=0.**
Cases: offset0/normal/end; `len0`; short read; partial completed (not false success); EOF; empty; null; invalid; EINTR retry+exceeded; I/O; overflow; bounds; sequential+non-sequential no shared offset; regular file `O_RDONLY`; geometry primary/backup; 4 copies; header; tables; file short read; no write; file not found; **integration `lp_parse_and_map` `LP_OK` 6+6 synthetic LP10; geometry;version;copy;names;mapping `super`;product fields.** `EINTR` scripted; permission→IO/`LPR_ERR_PERMISSION` open. `PERMISSION DENIED` explicit. no fallback. `no partial`. **PASS/FAIL/SKIP honest.**

## 12. ASan & UBSan
**AddressSanitizer + UndefinedBehaviorSanitizer clean.** no sanitizer findings. scratch.

## 13. Dependency audit
C99; `<string.h>`,`<stdio.h>`,`<stdint.h>`,`<stddef.h>`,POSIX `unistd/fcntl/errno/sys/stat` guarded `LPR_HAVE_POSIX`; own SHA-256 via parser; no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,network,external. no DM. no download.

## 14. Build results
host `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined`. **ARM64 scratch `aarch64-linux-android-gcc … -c lp_reader.c`** produced object scratch; **not production ARM64 binary; no full link/initramfs; not claim.** no initramfs production. no kernel build.

**Distinctions:** synthetic regular-file test ✓; **parser integration test** synthetic ✓; **ARM64 build** scratch `.o`, not prod; **physical device test** ✗ (forbidden); **runtime test** ✗.

## 15. Kernel & pin integrity
v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,no `.config`,no `CONFIG_DM_VERITY`,`CONFIG_BLK_DEV_DM*`,`dm-linear.o`,no change; **MAP-08/09/10/11 not changed.** no commit/push.

## 16. Blocker & risiko
synthetic-only; **no physical block read**; actual sweet production opening + pread on verified node not run; no runtime `super`; no LP real read in MAP-12 runtime; **no block backend**; no DM; `/dev/mapper/control`; `UTROOT`; **`boot-current` AVB BLOCKED; no runtime boot; no production ARM64.** no fallback.

## 17. UNPROVEN
production O_RDONLY block node read; actual super read; `EINTR` real device; `ro`/sizes runtime; LP real; DM; `UTROOT`; runtime; no runtime PASS. `PERMISSION` real. `metadata_slot_count=2`≠A/B (not re-argued).

## 18. Keputusan MAP-12
**`PARTIALLY READY`.** read-only reader + bounds + fail + integration interface; **synthetic tests PASS; no physical/runtime; no DM; no commit/push.**

## 19. Penutupan
`git status` only `native/lp-reader/` (+ preexisting `native/block-discovery/` uncommitted MAP-11); full diff; no outside scope; MAP-08/09/10/11 unchanged; kernel/pins same; no physical block access; **no commit/push; no MAP-13.** STOP.
