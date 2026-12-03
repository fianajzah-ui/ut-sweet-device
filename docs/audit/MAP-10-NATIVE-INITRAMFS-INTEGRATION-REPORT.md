# MAP-10 — Native Initramfs Integration

**MAP-10, bukan MAP-11.** Perangkat sweet M2101K6G SM7150; **NO HALIUM**; kernel v7.2 + pins sama; native UT. **READ-ONLY terhadap perangkat; tidak ada block device; tidak seluruh super ulang; tidak ada DM mapping; tidak membuat/memformat partisi/UTROOT; tidak ada rootfs; tidak ada mount; tidak membuat boot.img/initramfs produksi; tidak ada flash/reboot/runtime testing; tidak ada commit/push; tidak mengubah di luar scope; tidak menimpa user changes.** Bahasa Indonesia. Source integration implemented **terbatas**; **PARTIALLY INTEGRATED; NOT runtime; no MAP-11.**

## 1. Executive summary

Target `ABL→Android boot.img→Kernel v7.2→Native UT Initramfs→Dynamic Partition Discovery→LP Parser→Device Mapper→UTROOT→switch_root→Ubuntu Touch`. **Tidak ada klaim bootchain berfungsi.** MAP-06B LP stock verified; MAP-07; MAP-08 C99 `native/lp-parser/`; **MAP-09 160/160 + ASan/UBSan**; not re-audit. `scripts/initramfs/init` + `scripts/build-initramfs.sh` native UT **tidak diubah**. **Komponen integrasi terpisah** `native/lp-parser/integration/`. Parser **independen DM**. **Device Mapper executor not implemented; block-device discovery not implemented; UTROOT not created; runtime not tested.** Toolchain **`aarch64-linux-android-gcc` NDK r30 + clang + ld.lld aarch64** available; production `lp_metadata.c`+`sha256.c`+render compile **scratch Android-aarch64 `.o`**; **not production ARM64 initramfs binary; target-Linux-ARM64 libc/linker not proven.**

## 2. File diperiksa

`native/lp-parser/lp_metadata.{h,c}`,`sha256.{h,c}`,`test/`,`README`,`native/lp-parser/integration/*`,`scripts/initramfs/init`(886,`LABEL=UTROOT`,`NEWROOT`,`switch_root`,`/proc`,`/sys`,`/dev`,devtmpfs,`blkid`,`stat -L`,`/newroot/sbin/init`,`MAX_RETRY`,no-loop/no-fsck/no-ubuntu.img),`scripts/build-initramfs.sh`(36,busybox+applets+blkid+libs→`initramfs.cpio.gz`,no-Halium,not built kita),MAP-04/05/06B/07/08/09. Kernel v7.2 `CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS`,`CONFIG_DEVTMPFS_MOUNT`,`CONFIG_EXT4_FS`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,`CONFIG_SCSI_UFSHCD`,`CONFIG_SCSI_UFS_QCOM`,`dm-ioctl.h`.

## 3. File dibuat / diubah

**Dibuat `native/lp-parser/integration/`:**
- `native_dp_render.h`,`native_dp_render.c` — separate; render `lp_dm_linear_spec_t`→`"<start> <len> linear <srcname> <offset>\n"`; no DM; no exec; bounded; name-safe; `validated`; `LINEAR`; no block.
- `INTEGRATION.md` — architecture/order/interface/deps/blockers.
**MAP-08 5 sources untouched; `scripts/initramfs/init`/`build-initramfs.sh` unchanged; no other repo change; no Halium deletion; scratch outside repo; no production binary in repo.**

## 4. Arsitektur integrasi

**A. Audit:** native `/init` existing; pseudo-fs; discovery; deps; ARM64; placement; error; `switch_root`; no merge DM. **B. Parser interface (no DM coupling).** **C. Separation 1-7 (§ INTEGRATION.md):** discovery→parser→spec→render→**DM separate**→UTROOT separate→mount/switch_root separate. **D. Safe order** §INTEGRATION. **E. Bounded implementation** separate component; parser independent; no kernel/pins; no destructive existing change; **no claim built ARM64 prod; no runtime; blockers.**

## 5. Urutan boot

Kernel→`/init`; `/proc`,`/sys`,`/dev`,devtmpfs; preflight; discovery; `super`; read-only LP; validate; spec; render; DM separate future; `UTROOT` separate; ext4/`/sbin/init`; `mount ro→remount,rw`; `switch_root`. `scripts/initramfs/init` already does UT parts; **not changed; not runtime.**

## 6. Parser interface

`lp_reader_t`,`lp_read_fn`,`lp_buffers_t`,`lp_parse_and_map`,`lp_status_t`,`LP_ERR_*`,`lp_dm_linear_spec_t`,`lp_dm_linear`; `native_dp_render_dm_linear`. read-only; checksum; bounds; fail-closed; no partial. **no DM.** source blockdev name not runtime path.

## 7. Dependency audit

C99; own SHA-256; `<string.h>`; no `liblp`,`libdevmapper`,`dmsetup`,Halium,Android-runtime-required,network,big-alloc. Toolchain `aarch64-linux-android-gcc`,`clang`,`ld.lld`,`aarch64-linux-android`. Object scratch. **libc/runtime,static/dynamic linker,target initramfs,discovery,DM-native deps unproven.** no Halium `rd-prebuilt` claim.

## 8. Hasil pengujian (offline)

- **source integration checks PASS** (review; `git status`; no changes outside native; existing init not touched).
- **dependency checks PASS** (no new external; no Halium).
- **interface consistency PASS** (`lp_dm_linear_spec_t`↔render; no DM).
- **static analysis PASS** (`-Wall -Wextra` clean; compile Android aarch64 `.o` scratch).
- **build test**: host/scratch compile production + render **PASS (scratch object, not production)**; target production ARM64 initramfs **SKIP/BLOCKED** (no full target env; no download).
- **parser independence DM PASS**; **kernel/pins integrity PASS** (`git diff` empty tracked; no `.config`).
- MAP-09 **160/160 + sanitizer** retained.
Statuses **PASS/FAIL/SKIP/UNPROVEN/BLOCKED** honest; **no runtime PASS.**

## 9. Kernel/pin integrity

v7.2 `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`;LLVM18.1.3;`c260b3af…`;`7.1.0-sm7150+`;`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`BOOT_HEADER_VERSION=2`,`CONFIG_BLK_DEV_DM*`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,kernel/config/DTB/toolchain/workflow **not changed**; no tracked diff; no commit/push.

## 10. Blocker & risiko

**Block-device discovery not implemented; DM executor not implemented (no `libdevmapper`/`dmsetup` local-native; `dm-ioctl` no native executor; `CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`); `/dev/mapper/control` runtime UNPROVEN; `super` runtime node UNPROVEN; production ARM64 initramfs binary not built; target libc/linker not proven; no initramfs production; `UTROOT` not created; no runtime `switch_root`; `boot-current` AVB BLOCKED (MAP-01E/F/G/02/03/04/05/06/07/08/09; not repeated); ABL sweet NOT FOUND; DTBO/AVB runtime UNPROVEN; no `liblp` source; `ZERO`/multi rejected (not full); no built UT rootfs.** `boot-current` not used for building.

## 11. UNPROVEN

runtime `/dev`,`/dev/mapper/control`,`super`,`UTROOT`,`/sbin/init`,`switch_root`,mount,rootfs; production ARM64; target libc; discovery; DM execution; AVB/ABL/DTBO; no runtime; not claiming integrated boot.

## 12. Keputusan MAP-10

**`PARTIALLY INTEGRATED`.** Terpisah `native_dp_render` + `INTEGRATION.md`; parser independent; architecture/order/interface/deps; **no DM; no runtime; no production binary; blockers.** Not `PASS`, not `BLOCKED` hard, not `NOT IMPLEMENTED` (limited integration added). File `~/MAP-10-NATIVE-INITRAMFS-INTEGRATION-REPORT.md`.

**git status & diff recorded; kernel v7.2 & pins sama; no commit/push; no MAP-11.** STOP menunggu persetujuan eksplisit.
