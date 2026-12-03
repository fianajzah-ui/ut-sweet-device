# MAP-16 — Native Ubuntu Touch UTROOT Discovery (READ-ONLY discovery-only, NO HALIUM)

**MAP-16, bukan MAP-17.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia.

## 1. Executive summary
Komponen **`native/utroot-discovery/`** (C99, NO HALIUM): native discovery + validasi **`ext4` + `LABEL=UTROOT`**. Alur `MAP-11→12→08→13→14→MAP-15→MAP-16`. **Discovery-only.** **No mount; no `switch_root`; no fsck; no mkfs/tune2fs/e2label/resize2fs; no superblock read; no block open; no physical; no `mknod`; no partition/label change; no `userdata`/microSD/loop/`ubuntu.img` fallback; no DM; no change MAP-08..15.** **`PARTIALLY READY`.** `UTROOT` actual `NOT FOUND LOCALLY`/`UNPROVEN`.

## 2. Repository HEAD & kondisi awal
`main`; HEAD `ae144ba…`+uncommitted native; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; read MAP-03→15 relevan + `scripts/initramfs/init`,`scripts/build-initramfs.sh`,rootfs-builder + MAP-08..15 components; verified no `UTROOT` artifact.

**Important conflict discovered:** actual **`scripts/initramfs/init` `LABEL_WANTED=pmOS_root`** + comment `pmOS_root`; **`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md` `LABEL=UTROOT`.** MAP-16 target `UTROOT`. **`scripts/initramfs/init` not modified; `LABEL_WANTED` not changed; not claim current native initramfs finds UTROOT.** `FSTYPE_WANTED=ext4`,no ubuntu.img/loop/exFAT/fsck,`stat -L`,`MAX_RETRY`. (Prior MAP claims `UTROOT` vs current source `pmOS_root` flagged honestly.)

## 3. Bukti keberadaan/ketiadaan UTROOT
**`UTROOT` not stock LP** (MAP-06B six Android `system/vendor/product/odm/system_ext/mi_ext`); **not created; no rootfs image local; `LABEL=UTROOT` design vs `pmOS_root` source conflict; runtime UNPROVEN.** no block read. `scripts/build-rootfs.sh`,`rootfs-builder-*`,`docs/01`,`docs/00`,`docs/03`,`docs/boot`.

## 4. Rootfs builder & initramfs source audit
`scripts/initramfs/init` `pmOS_root` currently; `FSTYPE_WANTED=ext4`,`NEWROOT`,`switch_root`(not called by MAP-16),no ubuntu.img/loop/exFAT/fsck,`blkid`,`stat -L`,major/minor,`/sbin/init`; `scripts/build-initramfs.sh`; doc says `UTROOT`; **not changed; no build.** rootfs UT 24.04.5/24.04 NOT FOUND built; no `/sbin/init` actual; `rootfs-builder` sources only.

## 5. Discovery architecture
`candidate enumeration→identity→fs inspection→label→type→uniqueness→result`. `utd_candidate_t`,`utd_scan`,`utd_validate_candidate`,`utd_fs_inspect_fn`. candidates from validated read-only provider; **no hardcoded paths/names; `super` not rootfs; no assumption.** no open block. no mount.

## 6. Candidate identity validation
`has_id`,`device_name`,`major`,`minor`,`size_bytes!=0`,`device_matches`,`klass`,`device_path`(if given,not invented),`read_only`. `UTD_INVALID_DEVICE`,`UTD_CANDIDATE_MISMATCH`. forbidden `userdata`,`microSD`,`loop`,`ubuntu.img`,Android logical. no `mknod`.

## 7. Filesystem metadata abstraction
`utd_fs_inspect_fn`,`fs_type`,`fs_label`,`fs_uuid`(optional not invented),`has_uuid`,`fs_metadata_ok`,`read_only`. **synthetic provider; not reading superblock; no block; metadata not claim real UTROOT.** `fs_metadata_ok` else `UTD_METADATA_UNAVAILABLE`.

## 8. Label & filesystem validation
**`fs_label=="UTROOT"`,`fs_type=="ext4"`.** `UTD_WRONG_LABEL`,`UTD_UNSUPPORTED_FS`. note repo currently `pmOS_root`.

## 9. Candidate uniqueness
`UTD_OK` hanya `distinct==1`; `>1→UTD_AMBIGUOUS` no silent first; duplicate identity counted once; `num_valid_utroot`. `UTD_NOT_FOUND`. no global.

## 10. Error propagation
`candidate_error`; `PERMISSION`,`IO_ERROR`,`METADATA_UNAVAILABLE`,`UNSUPPORTED_FS`,`WRONG_LABEL`,`CANDIDATE_MISMATCH`,`INVALID_DEVICE`,`INVALID_INPUT`,`ERROR`; **not collapse permission/IO/metadata→NOT_FOUND; original cause kept; no hide.**

## 11. MAP-15 integration boundary
`native/lp-validation` output; `super`/LP mapping vs UTROOT; `super` not rootfs; Android logical not UTROOT; no mapping change; no `userdata` fallback. no `native/dm-executor` change.

## 12. Synthetic test results
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **`PASS=29 FAIL=0`, SKIP=0.** one UTROOT; uuid present/absent/invalid; none; wrong label; wrong fs; metadata; invalid id; size0; permission; io; two; duplicate identity; forbidden classes; mismatch; no hardcoded; no fallback; no mount/write/open API. synthetic.

## 13. ASan & UBSan
**ASan+UBSan clean.** Valgrind SKIP.

## 14. Dependency audit
C99;`<string.h>`,`<stddef>`,`<stdint>`; no `liblp`,`libdevmapper`,`dmsetup`,Android,Halium,network; no DM; no mount; no download. no `liblp`.

## 15. ARM64 build status
host `clang -std=c99 -Wall -Wextra -fsanitize=address,undefined`. **ARM64 scratch `aarch64-linux-android-gcc -c`.** not production; no kernel.

## 16. MAP-08→15 integrity
all unchanged; `scripts/initramfs` unchanged; no pin.

## 17. Kernel v7.2 & pin integrity
`fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,no `.config`,no change; no commit/push.

## 18. Blocker & risiko
**no actual `UTROOT`; repo `LABEL_WANTED=pmOS_root` vs `UTROOT` design conflict; no built rootfs; no runtime `/sbin/init`; no physical block; no mount; `PARTIALLY READY`.** `boot-current` AVB separate. no `UTROOT` claim.

## 19. UNPROVEN
actual UTROOT exists; ext4 label; `/sbin/init`; physical discovery; runtime; mount; boot. `NOT FOUND LOCALLY` rootfs. no `VERIFIED` runtime.

**Distinctions:** source impl ✓; synthetic metadata validation ✓; **actual filesystem existence not; physical not; mount not; runtime boot not.**

## 20. Keputusan MAP-16
**`PARTIALLY READY`.** discovery component + validation + fail-closed + synthetic; **no mount; no runtime; `UTROOT` not proven; conflict noted; no commit/push.**

## 21. Penutupan
`git status` only `native/utroot-discovery/` + preexisting; diff; MAP-08→15 unchanged; `scripts/initramfs` unchanged; kernel/pins; no block; no mount/fs write; no ioctl; **no commit/push; no MAP-17.** STOP.
