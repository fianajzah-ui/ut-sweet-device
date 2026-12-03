# MAP-17 — Native Initramfs UTROOT Contract Reconciliation (READ-ONLY, NO HALIUM)

**MAP-17, bukan MAP-18.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia. **Read-only audit + patch proposal; NOT implementing.**

## 1. Executive summary
Contract reconciliation across native initramfs, rootfs builder, docs, MAP-03→16, `native/utroot-discovery`, mount/`switch_root`. **Finds deeper conflict than MAP-16 noted.** **No source changed; nothing silently picked; no build/rootfs/mount/fs-write/block/DM; no pin/kernel change.**

**Three (four) distinct contracts coexist:**
- **(a) Native UT current source contract:** `scripts/initramfs/init` **`LABEL_WANTED=pmOS_root`,`FSTYPE_WANTED=ext4`** + `scripts/build-rootfs.sh` **`mke2fs -t ext4 -b4096 -L pmOS_root`** + `configs/boot/cmdline.txt` **`root=LABEL=pmOS_root rootfstype=ext4 rootwait`** + `ROOTFS_LABEL=pmOS_root` + `mke2fs -L pmOS_root`(docs/04) + `LABEL_WANTED=pmOS_root`(docs/04). **Internally consistent: `ext4`+`pmOS_root`.**
- **(b) Native direct-ext4 design doc:** `docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md` **`LABEL=UTROOT`+`TYPE=ext4`,`blkid -L UTROOT` (not sole; major/minor `stat -L`);** target `UTROOT`.
- **(c) MAP-16 / `native/utroot-discovery` target:** `UTD_LABEL=UTROOT`,`UTD_FSTYPE=ext4`.
- **(d) Standalone-Linux (separate arch, `docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md`):** `UTROOT` `/storage/7F0B-7809/ubuntu.img`,`utroot=LABEL=UTROOT:/ubuntu.img`,**`ubuntu.img`,microSD,loop,`fallback /dev/mmcblk0p1`,`KUNKUN` label** — **NOT** native mainline NO-HALIUM target; **excluded; no `ubuntu.img`/microSD/loop/fallback; NOT adopted.** `docs/audit/MAP-01A...` `pmOS_root` target-UT note.

**Canonical decision:** **Not silently chosen.** Evidence forms TWO self-consistent chains: **current source (a) `pmOS_root`** vs **target design+MAP-16+MAP-17 user (b/c) `UTROOT`.** **A concrete source-level inconsistency between current `scripts/initramfs/init`+`scripts/build-rootfs.sh` and the `UTROOT` target is VERIFIED.** No hard proof current `pmOS_root` boots; no hard proof `UTROOT` can't. **Recommend canonical `ext4`+`UTROOT`** for native UT mainline (per MAP-16/17 + design doc + `native/utroot-discovery`), **but NOT applied**; **current source must be reconciled by explicit future patch (§15); `PARTIALLY READY`, not `BLOCKED`-hard (no silent choice; not runtime); not `VERIFIED`.** Hmm precisely: **`BLOCKED`** for *final canonical* pending owner decision? See §18 `PARTIALLY READY` with blocked sub-item.

**MAP-16 contract `ext4`+`UTROOT` + safe provider + no fallback + identity matching is PARTIAL but NOT sufficient for mount; must be reconciled with current `pmOS_root` source first.** no `UBUNTU`/`UTROOT` artifact.

## 2. Repository baseline
`main`; HEAD `ae144ba…`; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; no user changes; only uncommitted `native/*`; no source modified. read MAP-03→16. `git status` before/after. `native/utroot-discovery`,`native/lp-*`,`native/block-discovery`,`native/dm-executor`. no source edits.

## 3. Source audit (`Rootfs Builder → ext4 creation → label → initramfs discovery → candidate validation → mount policy → switch_root`)

| Tahap | Source | Var/fungsi | Input→Output | Status | Bukti / UNPROVEN |
|---|---|---|---|---|---|
| Rootfs builder | `scripts/build-rootfs.sh` | `ROOTFS_DIR`,`IMAGE`,`mke2fs -t ext4 -b4096 -L pmOS_root -d`,`mke2fs -d` no loop | rootfs tree→ext4 `pmOS_root` image (not mount; not run) | **PARTIAL** (source; `-L pmOS_root`; no UTROOT; no actual label read; no build) | label `pmOS_root` VERIFIED source; generated label NOT re-checked; runtime UNPROVEN |
| `scripts/build-rootfs.sh` `docs/04` | `ROOTFS_LABEL=pmOS_root`,`mke2fs -L pmOS_root`,`verify-artifacts.sh blkid` | docs | `pmOS_root` | PARTIAL | source vs actual; not run |
| Boot cmdline | `configs/boot/cmdline.txt` | `root=LABEL=pmOS_root rootfstype=ext4 rootwait ...` | root resolve | PARTIAL | actual passed UNPROVEN; conflicts `UTROOT` design |
| Initramfs discovery | `scripts/initramfs/init` | `LABEL_WANTED=pmOS_root`,`FSTYPE_WANTED=ext4`,`MAX_RETRY`,`NEWROOT`,`blkid`,`stat -L`,mountinfo,`ROOT/ROOTDELAY/ROOTFSTYPE` | candidate→`/newroot` (not run) | PARTIAL | `pmOS_root` current; **not `UTROOT`**; no runtime |
| `scripts/build-initramfs.sh` | busybox+applets+blkid+libs→cpio; `LABEL_WANTED=pmOS_root`(docs) | not run | `initramfs.cpio.gz`(not built) | PARTIAL | no built artifact; no `UTROOT` |
| Candidate validation | `native/utroot-discovery` + `scripts/initramfs` | `utd_scan`,`stat -L` major/minor,`ext4`,label,uniqueness,forbidden | `FOUND`... | PARTIAL | synthetic PASS; **`UTROOT` target vs `pmOS_root`**; no physical |
| Mount policy | `scripts/initramfs/init`,design | `mount ro→verify→remount,rw`,`mount --move`,no fsck,no verity assumption | rootfs→`/newroot`(not run) | UNPROVEN | `ro→rw` source; **actual UT needs; not mounted; not claim correct**; no production audit complete; see §12 |
| `switch_root` | `scripts/initramfs/init`,design,`native/lp-parser/integration`,**`native/utroot-discovery` no** | `exec busybox switch_root -c /dev/console /newroot /sbin/init`,`/sbin/init`,`init=`,UT init target | `/sbin/init` systemd UT | PARTIAL | `/sbin/init` check; **actual rootfs `/sbin/init` NOT FOUND; no runtime**; no MAP-16 call |
| Init target | `scripts/build-rootfs.sh`,`docs/boot`,`scripts/initramfs`,UT packages | `init=/sbin/init`,`/sbin/init`,systemd UT24.04.5 | | PARTIAL | `/sbin/init` existence not actual; no runtime |

## 4. `pmOS_root` reference audit
`scripts/initramfs/init` `LABEL_WANTED=pmOS_root`,comment; `scripts/build-rootfs.sh` `mke2fs -L pmOS_root`; `configs/boot/cmdline.txt` `root=LABEL=pmOS_root`;`docs/04` `ROOTFS_LABEL=pmOS_root`,`mke2fs -L pmOS_root`,`LABEL_WANTED=pmOS_root`,`rootfs-xiaomi-sweet.img ext4 pmOS_root`,`verify-artifacts`; `docs/audit/MAP-01A`. **no `UTROOT`.** **current chain self-consistent.** not changed.

## 5. `UTROOT` reference audit
`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md` `LABEL=UTROOT`,`TYPE=ext4`,`LABEL=UTROOT` source-of-truth,`blkid -L UTROOT` not sole,`stat -L`,no `ubuntu.img`/loop,`switch_root→/sbin/init`,`systemd`,**`scripts/initramfs/init` says pmOS_root** (conflict in same doc noted upstream); `docs/architecture/native-mainline-no-halium` target; MAP-03/04/10 `UTROOT`; **MAP-16 `UTD_LABEL=UTROOT`;** **MAP-16 found `scripts/initramfs/init` `pmOS_root`**; **MAP-15 `super` not rootfs.** no built `UTROOT`.

**Separate `docs/architecture/STANDALONE_LINUX_ARCHITECTURE.md`:** `UTROOT`+`ubuntu.img`+microSD+loop+fallback `mmcblk0p1`+`KUNKUN`, `utroot=LABEL=UTROOT:/ubuntu.img`. **Not native mainline NO-HALIUM; excluded; no adoption; no `ubuntu.img`; no microSD; no loop; no fallback.** Hmm `fallback` forbidden. not merge.

## 6. Rootfs builder behavior
`mke2fs -t ext4 -b4096 -L pmOS_root`,no `UTROOT`,`mke2fs -d`,no loop mount; no actual image run; no actual label read. `scripts/build-initramfs.sh`,`docs/04`. **Does NOT make `UTROOT`.** `rootfs` pmOS target UT mainline `ubuntu-touch-mainline`. `rootfs-builder-*` in `ut-mainline-sweet` separate pmOS/Xenial not re-checked label. no change.

## 7. Initramfs behavior
`pmOS_root`,`ext4`,no ubuntu.img/loop/exFAT/fsck,`MAX_RETRY`,`blkid`,`stat -L`,major/minor,`mount ro→remount,rw`,`mount --move`,`chroot`,console,`/sbin/init`,`switch_root`. **not `UTROOT`.** no change. no mount runtime. `ro→rw` source; **not re-validated vs UT rootfs; not claim; §12.**

## 8. MAP-16 interface assessment
`native/utroot-discovery` `UTD_LABEL=UTROOT`,`UTD_FSTYPE=ext4`,`utd_candidate_t`(identity,major/minor,size,`device_matches`,`klass`,`fs_metadata_ok`,`fs_type`,`fs_label`,`fs_uuid`,`read_only`,`candidate_error`),`utd_scan`,`UTD_*`,`UTD_CLASS_*`. Sufficient **for discovery + validation + uniqueness + error propagation**; **NOT** mount backend; output can feed next read-only stage IF canonical label reconciled. **no physical; no mount; no `super`→rootfs; no `userdata`; no Android logical; no `ubuntu.img`.** Hmm mount-readiness not sufficient yet.

## 9. Canonical contract decision
**Recommend** `Rootfs Builder → ext4 + LABEL=UTROOT → initramfs LABEL_WANTED=UTROOT + FSTYPE=ext4 + root=LABEL=UTROOT rootfstype=ext4 rootwait + rootfstype=ext4 → MAP-16 → mount → switch_root → /sbin/init UT`.
**But not applied.** `canonical design` `UTROOT` vs `current source` `pmOS_root` vs `generated rootfs` `pmOS_root` vs `actual device` UNPROVEN. **`BLOCKED`** sub-item: no silent choice; owner decision; no patch applied. not `VERIFIED`. **If owner rejects UTROOT target, retain `pmOS_root` consistent chain + adjust MAP-16 (`UTD_LABEL=pmOS_root`) — but NOT done silently.** note design doc already says `UTROOT`.

## 10. Current behavior vs target behavior
current source+builder `pmOS_root`; target `UTROOT`; `STANDALONE` excluded; actual device not read; `native/utroot-discovery` `UTROOT`. no `UTROOT` artifact. no claim current native initramfs finds UTROOT. no `VERIFIED`.

## 11. Safety & fallback policy
no `userdata`; no microSD; no loop; no `ubuntu.img`; no Android logical as UTROOT; `super` not rootfs; no pick-first-when-ambiguous→`AMBIGUOUS`; no silent fallback; no `KUNKUN`; no `fallback mmcblk0p1`; no `mkfs`/`tune2fs`/`e2label`/`resize2fs`/`fsck`-write; no metadata change; no partition change; no `utroot=` standalone; no `blkid -L UTROOT` sole. `userdata` Android no. microSD no. no block read kita.

## 12. Mount readiness (design only; not implemented; NOT claiming `ro→rw` always correct)
1 candidate FOUND; 2 ext4; 3 label canonical; 4 **identity stable recheck before mount;** 5 mount target explicit `/newroot`; 6 **fail-closed no mount on error;** 7 no forbidden fallback; 8 **UT mount policy audited** (`ro→rw`,`mount --move`,`chroot`,`/sbin/init`,`rootwait`,**not re-validated kita; NOT claiming ro→rw proven; `read_only` rootfs? UT needs `/userdata` separate etc UNPROVEN**); 9 `switch_root` only after rootfs ready; 10 **init target `/sbin/init` verified from rootfs builder + `scripts/initramfs` check; actual `/sbin/init` in built image NOT FOUND; not runtime.** `mount` not run.

## 13. `switch_root` readiness (design only)
Only after §12; `exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`;`mount --move`;`chroot`;console;`/sbin/init`;**actual rootfs `/sbin/init` NOT FOUND runtime; not run; no mount; no `switch_root`.** `native/utroot-discovery` doesn't call. MAP-10 unchanged.

## 14. Regression results (actual; not targets)
**MAP-09 160/160; MAP-11 64/64; MAP-12 39/39; MAP-13 22/22; MAP-14 58/58; MAP-15 36/36; MAP-16 29/29.** no changes; not claim inflated. Shell syntax `sh -n scripts/initramfs/init` + `bash -n scripts/build-initramfs.sh`+`scripts/build-rootfs.sh` **read-only** (not run build). interface consistency MAP-16. no runtime PASS.

## 15. Proposed future patch (NOT applied)
**Future explicit approved change only; not MAP-17.** Goal canonical `ext4`+`UTROOT`. Hmm:
- `scripts/initramfs/init`: `LABEL_WANTED=UTROOT` (from `pmOS_root`).
- `scripts/build-rootfs.sh`: `mke2fs ... -L UTROOT` (from `pmOS_root`).
- `configs/boot/cmdline.txt`: `root=LABEL=UTROOT rootfstype=ext4 rootwait` (from `pmOS_root`).
- `docs/04-BUILD-CI.md`: `ROOTFS_LABEL=UTROOT`,`mke2fs -L UTROOT`,`LABEL_WANTED=UTROOT`,artifacts `rootfs...ext4 UTROOT`,`verify-artifacts blkid UTROOT`.
- `docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`: **remove `scripts/initramfs/init` `pmOS_root` conflict note** once source updated; keep `UTROOT`.
- `docs/audit/MAP-01A` note adjust; **`native/utroot-discovery` no change** (`UTD_LABEL=UTROOT`).
**Reverse patch** keep current `pmOS_root` + `native/utroot-discovery UTD_LABEL=pmOS_root`.
**Risks:** existing artifacts labeled `pmOS_root`; current cmdline `root=LABEL=pmOS_root`; no actual `UTROOT` artifact; no runtime; **not done.** **Tests:** source grep; `mke2fs` on scratch future; `blkid`; `sh -n`; MAP-09..16 regression; **future runtime read-only**; no fsck/mkfs kita; **not applied.** **No build kita.**

## 16. Blockers
**canonical `UTROOT` vs `pmOS_root` unresolved (`BLOCKED` sub-item);** source+builder currently `pmOS_root`; doc+MAP target `UTROOT`; no built `UTROOT`; no runtime; **mount not validated; `switch_root` not run; `/sbin/init` actual not found; `STANDALONE` separate not adopted; `root=...` runtime UNPROVEN; no physical block.** not silently patched.

## 17. UNPROVEN
actual label generated; actual device `root=`; actual `UTROOT`; `/sbin/init` actual; `ro→rw` correctness vs UT; runtime `switch_root`; mount; boot; **no `VERIFIED`.** standalone not applied.

## 18. Keputusan MAP-17
**`PARTIALLY READY`.** contract reconciliation + safety + mount/`switch_root` readiness + proposed patch + regression; **canonical `UTROOT` recommended NOT applied; current source `pmOS_root` self-consistent; `BLOCKED` canonical sub-item; no silent change; no runtime.** no commit/push.

**Source/static vs target vs generated rootfs vs actual device** distinguished.

## 19. Penutupan
`git status`; diff; **no source changed; MAP-08→16 unchanged; `scripts/initramfs/init`,`scripts/build-initramfs.sh`,`scripts/build-rootfs.sh`,rootfs-builder unchanged; kernel v7.2+pins same; no block; no mount/fs write; no ioctl; no fsck/mkfs/e2label; no commit/push; no MAP-18.** STOP.
