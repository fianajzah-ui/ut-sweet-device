# MAP-UBOOT-CLEANUP-01 — TERMUX REPOSITORY INVENTORY

**Read-only inventory.** No delete/modify; no `git clean`,`reset`,`checkout`,`rm`; no commit/push. Nothing cleaned.

## Active repo + workspace
- Project **`/data/data/com.termux/files/home/ut-sweet-device-push`**, git top-level same, branch `main`, remote `fianajzah-ui/ut-sweet-device`. repo `du`≈**1.8G**; `.git` 5.2M; `work`169M(ignored); `out`286K(ignored); `native`312K; `docs`955K; `scripts`198K; `configs`510K; `rootfs-overlay`; plus root artifacts. `.gitignore` `work/`,`out/`,`__pycache__`,`*.pyc`,`.aider*`.
- Termux home `/data/data/com.termux/files/home`, session temp `/data/data/com.termux/files/usr/tmp`, `/data/data/com.termux/files/usr/tmp/opencode` (kernel/UTROOT/ESP/U-Boot artifacts; separate `u-boot-tauchgang`,`map-native-*`,`esp-*`,`pmaports`).
- `git status --porcelain --untracked-files=all` count **73**; `git status --ignored=matching`.
- Global disk ~107G total,**~6.9G free**.

## Git status
- **M** `README.md`,`configs/boot/cmdline.txt`,`docs/04-BUILD-CI.md`,`docs/05-RENCANA-LANJUT.md`,`redmi.md`,`scripts/build-initramfs.sh`,`scripts/build-rootfs.sh`,`scripts/initramfs/init`,`scripts/make-esp.sh`,`scripts/ut-mainline.sh`,`scripts/verify-artifacts.sh`. **Pre-existing modified + our doc adds; not reverting.**
- **Untracked** `.github/workflows/map37b-cleanup-probe.yml`,`docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`,`scripts/gpt-esp-create.py`,`scripts/map-uboot-18-dry-run.sh`,`scripts/uboot-verify-sweet.py`,`native/*`,`scripts/test-utroot-contract.sh`,`MAP-*`,`MAP-UBOOT-*`,`MAP-ESP-*`,`ESP-INTEGRATION-AUDIT.md`,`ROOTFS-UBPORTS-OFFICIAL-PIPELINE-COMPARISON.md`,`UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`,`UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`,**all protected.**
- **Ignored** `work/`,`out/`,`scripts/__pycache__/`,`.aider.chat.history.md`,`.aider.input.history`,`.aider.tags.cache.v4/`,`.aider*`.
- No `git clean/reset/checkout`, no commit/push in this stage; pre-existing preserved.

## Must-preserve
- **All source + Git** (`git`,`native`,`scripts`,`docs`,`configs`,`rootfs-overlay`,`.github`,`.git`,`README`,`docs/00`,`docs/RECOVERY`,`docs/BACKUP`,pins `sm7150-mainline/u-boot@f8c04469…@tauchgang`,kernel `fd78d179…`,`c260b3af…`,systemd `db11bab…`,firmware,`docs/00`,`docs` pins; not changing).
- **All `MAP-UBOOT-*`,`MAP-ESP-*`,`MAP-*`,`STAGE-*`,reports,`ESP-INTEGRATION`,`ROOTFS...`.**
- **`scripts/uboot-verify-sweet.py`,`scripts/gpt-esp-create.py`,`scripts/map-uboot-18-dry-run.sh`,`scripts/build-uboot-sweet.yml`,`.github/workflows/build-uboot-sweet.yml`,`docs/RECOVERY`,`docs/BACKUP`,`docs/00`.**
- **Kernel** `/tmp/opencode/map-native-kernel` `vmlinuz.efi`,`KVER`,`config-used`,`artifacts`,`SHA256SUMS`,`sm7150-xiaomi-sweet.dtb`,modules. **U-Boot** `/tmp/opencode/u-boot-tauchgang` source + pinned `.config`,`u-boot-nodtb.bin`,`u-boot.dtb`,U1 `u-boot-sm7150-xiaomi-sweet.img`,`uboot-dtb`,`SHA256SUMS`,`artifact-manifest`,`uboot-verify`,`uboot-build.log`,`u-boot-sweet.config`.
- **ESP** `/tmp/opencode/esp-integration-artifact` `esp.img`,`vmlinuz.efi`,`initramfs.cpio.gz`,`sm7150...dtb`,`systemd-bootaa64.efi`,`BOOTAA64.EFI`,`EFI`,loader,`ubuntu.conf`,`esp-stage`,`esp-readback`. **initramfs** `/tmp/opencode/map-native-initramfs/initramfs.cpio.gz`. **UTROOT** `/tmp/opencode/47495574904-browser-artifact/ut-sweet-sweet-utroot.ext4`,`/tmp/opencode/map-native-utroot-rootfs`.
- **Installer** `/ut-sweet-device-push/UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`,`.sha256`,`payload-manifest`,reports; `/tmp/opencode/...uboot18a-stage` source; `/tmp/18a-extract`.
- **microSD** `/mnt/media_rw/6B5B-75B3/UT-SWEET-BACKUP` ZIP+`.sha256`+reports+`payload-manifest`; `/mnt/media_rw/6B5B-75B3`,exfat `6B5B-75B3`, not format; not deleting.
- **Backup Android/MIUI/recovery**: `/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_...tgz`,`/sdcard/Download/FFiles`,`OF_BackupIMEI.zip`,`~/recovery_out`,`recovery sda30`,MIUI14 `V14.0.2.0.TKFIDXM`,`flash_all.bat`,`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`AVB0`,protected partitions,`docs/00`,`docs/RECOVERY`,`docs/BACKUP`,microSD backup. `orange`,`unlocked`,`AVB0` not modify.
- **`work/firmware-*`,`work/firmware-xiaomi-sweet-cdd8...tar.gz`,`work/firmware-adreno-gpu...`,`work/firmware-sm7150-sweet`,`work/linux-tree.json`,`work/dryrun`.**

## Candidate cleanup table (REQUIRES APPROVAL; not deleted)

| path | size | function | reason cleanup candidate | risk |
|---|---|---|---|---|
| `/ut-sweet-device-push/scripts/__pycache__/` | ~24K | Python bytecode cache | generated `.pyc`; `.gitignore` | removing harmless only after approval; not needed source; **NOT removing** |
| `/ut-sweet-device-push/.aider.tags.cache.v4/` | ~60K | aider AI tag cache (ignored) | generated cache | might affect aider perf only; **NOT removing** |
| `/ut-sweet-device-push/.aider.chat.history.md` | ~20K | aider chat history (ignored) | generated log; may contain useful context | **preserve valid info; NOT removing**; candidate after approval |
| `/ut-sweet-device-push/.aider.input.history` | ~4K | aider input history (ignored) | generated log | NOT removing |
| `/ut-sweet-device-push/.aider*` | ~88K | aider caches/logs | `.gitignore *.aider*`/`.aider*` | source not; `.aider*` **NOT removing** |
| `/ut-sweet-device-push/out/` | ~286K | ignored build output (kernel `config-used`,`dtbs`,`modules`,logs) | generated | may be evidence/pins; **NOT removing**; verify not needed |
| `/ut-sweet-device-push/work/` | ~169M | ignored work: `dryrun`,`firmware-*`,`firmware-*.tar.gz`,`firmware-sm7150-sweet`,`linux-tree.json`,`firmware-xiaomi-sweet`,`firmware-adreno-gpu` | generated downloads/staging | **firmware pinned/source; NOT removing**; only consider `dryrun` after checking |
| `/ut-sweet-device-push/work/dryrun` | size check | dry-run staging | generated | **NOT removing** |
| `/ut-sweet-device-push/work/firmware-*.tar.gz` + `work/firmware-*` | ~169M | firmware downloads/extracted | re-downloadable but pinned; `docs/06`,`scripts/fetch-firmware`,`configs/pins.env` | **protected; NOT removing** |
| `/data/.../usr/tmp/uboot18a-stage/` | ~6.1G | MAP-UBOOT-18A staging payload copy + `payload-manifest` + `META-INF` + `installer.sh`; `payload/ut-sweet...6GiB`,`esp`,`kernel`,`initrd`,`dtb`,`U1`,`systemd-boot` | duplicate payload copy; final ZIP has it; `payload-manifest` source | **copy,not original; but protect; NOT removing**; `payload-manifest` now microSD+ZIP |
| `/data/.../usr/tmp/ofox/` | ~80M | extracted OrangeFox recovery ramdisk read-only inspect (`fox_sweet`,`sgdisk`,`mkfs`,`unzip`,`sha256sum`) | inspection extract; source `~/recovery_out` | **protected source recovery; NOT removing** |
| `/data/.../usr/tmp/irdump/` | ~7.9M | extracted initramfs CPIO read-only inspect | inspection; original `map-native-initramfs` | NOT removing |
| `/data/.../usr/tmp/uboot04/` | ~728K | downloaded/extracted MAP-UBOOT-04 U1 artifact + `SHA256SUMS`,`artifact-manifest`,`uboot-verify`,`uboot-build.log`,`u-boot-sweet.config`,`uboot-dtb` | artifact source | **protected validated; NOT removing** |
| `/data/.../usr/tmp/gpt-test.img`,`gpt-test-work.img`,`gpt-backup`,`gpt-test*` | small | MAP-UBOOT-21 synthetic GPT offline test + backup | test-only; source pinned no | **candidate after approval; NOT removing**; evidence |
| `/data/.../usr/tmp/sda_*.bin`,`sde_*.bin`,`sde_gpt4k`,`sde_entries`,`sde_backup`,`gap_*.bin`,`ref-sweet-uboot.dtb`,`boot_hdr.bin`,`systemd-from-utroot`,`sweet.dts`,`active*`,`dtc_map`,`dt_to_config.out`,`blkid.txt`,`loader.conf`,`ubuntu.conf`,`ref-sweet...`,`u-boot-sm7150...img`,`ofox`,`...` | small | read-only inspection dumps / extracts | temp evidence | **NOT removing**; can approve later |
| `/data/.../usr/tmp/opencode/u-boot-tauchgang`,`map-native-*`,`esp-*`,`pmaports`,`...474955...`,`systemd-boot-artifact` | large | pinned source + validated artifacts + backups | essential | **protected; NOT removing** |
| `scripts/__pycache__` etc in repo + `node_modules`? | — | generated | `.gitignore` | **no untracked source removal; not removing** |
| `gh-artifact.*`,`adb.*`,`node-compile-cache`,`lp_metadata-*.o`,`opentui-native`,`opentui`,`opencode` | temp | harness/tool caches not project artifacts | system/tool managed | **not project cleanup; NOT removing** |

## Large files (measured candidates but protected)
`UT-SWEET...zip`1,743,450,917; `/tmp/uboot18a-stage`~6.1G duplicate; `ut-sweet-sweet-utroot.ext4`6,442,450,944; `esp.img`67,108,864; `initramfs`2,023,281; `vmlinuz.efi`13,038,080; U1 626,688; MIUI14 ROM6,192,054,823; `super`; firmware; `recovery_out`; `work/firmware`; microSD backup; U-Boot source. **No deletion.**

## Candidate list requiring explicit approval (NOT executed)
1 `scripts/__pycache__` (not source). 2 `.aider*`. 3 `out` (only after verifying no evidence needed). 4 `work/dryrun`. 5 `/tmp/ofox`,`/tmp/irdump`,`/tmp/18a-extract`,`/tmp/gpt-test*`,`/tmp/gpt-backup`,`/tmp/sda_*`,`/tmp/sde_*`,`/tmp/gap_*`,`/tmp/sweet.dts`,`/tmp/active*`,`/tmp/dtc_map`,`/tmp/blkid`,`/tmp/ref-*`,`/tmp/boot_hdr`,`/tmp/systemd-from-utroot`,`/tmp/loader.conf`,`/tmp/ubuntu.conf`,`/tmp/u-boot-sm7150...`,`/tmp/ref-sweet-uboot.dtb`. 6 `/tmp/uboot18a-stage` duplicate payload (esp. 6GiB copy) **after verifying final ZIP+microSD backup+payload-manifest safe**.
**Protected NOT candidate**: `work/firmware*`,`work/linux-tree`,source/pins,`MAP-*`,kernel,U-Boot,ESP,initramfs,UTROOT,installer,`docs/00`,recovery/ROM,GPT backup,microSD `UT-SWEET-BACKUP`,`pre-existing`.

## Stop
No file changed; no cleanup executed; no commit/push. Stopped after inventory + candidate list.
