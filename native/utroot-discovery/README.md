# `native/utroot-discovery` — Native Ubuntu Touch UTROOT Discovery (MAP-16, C99, NO HALIUM)

READ-ONLY, discovery-only. Finds & validates **`ext4` + `LABEL=UTROOT`** rootfs candidate. **No mount; no `switch_root`; no fsck; no `mkfs`/`tune2fs`/`e2label`/`resize2fs`; no superblock read; no block open; no physical device; no `mknod`; no partition/label change; no `userdata`/microSD/loop/`ubuntu.img` fallback; no Android logical-as-UTROOT; no DM; no `liblp`/`libdevmapper`/`dmsetup`; no Android; no Halium; no global state.**

## Separation
(1) candidate enumeration; (2) device identity validation; (3) filesystem metadata inspection; (4) `UTROOT` label; (5) `ext4` type; (6) uniqueness; (7) final result. Candidates from a safe provider (MAP-11/MAP-14 read-only); **no hardcoded `/dev/block/by-name/UTROOT`,`/dev/mapper/UTROOT`,`/dev/sdX`,`/dev/mmcblkXpY`,kernel name; path only from validated provider; not created.** `utd_fs_inspect_fn` synthetic metadata; **not reading block superblock.** `utd_validate_candidate`,`utd_scan`.

## Candidate
`utd_candidate_t{device_name,device_path,major,minor,has_id,size_bytes(!=0),read_only,klass,device_matches,fs_metadata_ok,fs_type=ext4,fs_label=UTROOT,fs_uuid(optional,not invented),has_uuid,candidate_error}`. `utd_class_t` `BLOCK,USERDATA,MICROSD,LOOP,UBUNTU_IMG,ANDROID_LOGICAL,UNKNOWN`. min `has_id`,`device_matches`,`size!=0`,safe name,`fs_metadata_ok`,`ext4`,`UTROOT`,`klass==BLOCK`; **forbidden classes reject; no fallback.**

## Status (fail-closed; preserve cause)
`FOUND`,`NOT_FOUND`,`AMBIGUOUS`(>1 distinct valid → no pick; no silent first; duplicate identity counted once),`INVALID_INPUT`,`METADATA_UNAVAILABLE`,`PERMISSION`,`IO_ERROR`,`UNSUPPORTED_FS`,`WRONG_LABEL`,`CANDIDATE_MISMATCH`,`INVALID_DEVICE`,`ERROR`. **not collapse permission/IO/metadata into NOT_FOUND; `candidate_error` retained.**

## MAP-15 integration boundary
MAP-15 validates `super`/LP mapping; **MAP-16 finds UTROOT rootfs; `super` not rootfs; `system/vendor/product/odm/system_ext/mi_ext` Android logical not auto UTROOT; no new mapping; no parser change; no `super`→rootfs; no `userdata` fallback; UTROOT separate not created.**

## Repo note
`scripts/initramfs/init` **currently `LABEL_WANTED=pmOS_root`** + comment `pmOS_root`; `docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md` says `LABEL=UTROOT`. MAP-16 target `UTROOT`. **Conflict noted; NOT modifying; NOT runtime; not claim current `scripts/initramfs/init` finds UTROOT; not change `LABEL_WANTED`.** `FSTYPE_WANTED=ext4`. no UTROOT artifact.

## Testing
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined …` → **PASS=29 FAIL=0**. Synthetic. Regression actual: MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58; **MAP-15 36/36.** ASan+UBSan. **no `UTROOT` proof; no physical; no runtime; no mount.**

## Status
`PARTIALLY READY`. `UTROOT` actual `NOT FOUND LOCALLY`/`UNPROVEN`. no `VERIFIED` runtime. no commit/push. no MAP-17.
