# MAP-UBOOT-PUBLISH-01 — REPOSITORY PUBLICATION & README UPDATE REVIEW

**No commit/push.** Prepared review; user must inspect then approve. No deletion; no pre-existing removal; no `git clean/reset/checkout`,`rm`; no `git add` in this stage; no secrets; no cache; no device; no pin/artifact change; no rebuild.

## Repo
User says `fianajzah-ui/ut-sweet-device-push`; **actual remote `fianajzah-ui/ut-sweet-device`, branch `main`, project dir `/data/data/com.termux/files/home/ut-sweet-device-push`.** No rename.

## Audit 73 changes
`git status --porcelain=v1 --untracked-files=all` count was **73** + our later adds. `git status --ignored=matching`,`.gitignore`.
- **Modified pre-existing**: `README.md`,`configs/boot/cmdline.txt`,`docs/04-BUILD-CI.md`,`docs/05-RENCANA-LANJUT.md`,`redmi.md`,`scripts/build-initramfs.sh`,`scripts/build-rootfs.sh`,`scripts/initramfs/init`,`scripts/make-esp.sh`,`scripts/ut-mainline.sh`,`scripts/verify-artifacts.sh`. **preserved; README appended; not reverting.**
- **Untracked pre-existing + ours** `native/*`,`scripts/test-utroot-contract.sh`,`.github/workflows/map37b-cleanup-probe.yml`,`ESP-INTEGRATION-AUDIT.md`,`MAP-*`,`ROOTFS-UBPORTS...`,`docs/RECOVERY`,`docs/BACKUP`,`scripts/...`,`MAP-UBOOT-*`,`MAP-ESP-*`,`MAP-UBOOT-PUBLISH-*`,`MAP-UBOOT-CLEANUP-*`.
- **Ours MAP-UBOOT-PUBLISH/CLEANUP** `MAP-UBOOT-PUBLISH-01-REVIEW.md`,`MAP-UBOOT-CLEANUP-01-INVENTORY.md`,README update.
- **Ignored**: `work/`,`out/`,`scripts/__pycache__/`,`.aider*`,`*.pyc`.
- **No secrets**; no `.env`,`id_rsa`,`token`,`key`,`hosts.yml`,`gh` tokens; `gh` auth outside repo not touched.

## README update (`README.md` appended; pre-existing kept)
- goal **Ubuntu Touch 24.04 LTS Native Mainline sweet/M2101K6G**,no HALIUM/Native LP.
- arch **U-Boot Tauchgang `f8c04469…@tauchgang`→ESP FAT32→systemd-boot v255→kernel v7.2 EFI→native initramfs→UTROOT ext4 `LABEL=UTROOT`**,`root=LABEL=UTROOT rootfstype=ext4 rootwait`,`console=null`,`/dev/console`,`switch_root`.
- status `PASS-static` vs runtime `UNPROVEN`,not claiming `SYSTEMD`.
- Kernel v7.2 `1fe3d262…`,KVER`7.1.0-sm7150+`,DTB`6f7a67ec…`,`c260b3af…`,modules893; U-Boot U1 v0 `ANDROID!`,`e6c05bbd…`,`page4096`,`kaddr`,`kernel=gzip+DTB`,`ANDROID_BOOT_IMAGE*`,workflow run `47531864082`,no ABL/AVB claim; ESP `esp.img`,`a73d023d…`,`C12A7328`,`BOOTAA64.EFI`,`systemd-bootaa64`,loader,`ubuntu.conf`,`systemd-boot255`,no device; initramfs `82f8ed7f…`,`LABEL=UTROOT`,`MAX_RETRY`,no `mknod`; UTROOT `ut-sweet-sweet-utroot.ext4`,6GiB,`LABEL=UTROOT`,UUID,`e2fsck`,`/sbin/init→systemd255`,`libsystemd*255`,libc+loader,firmware,`7ae7fa5e…`,`userdata sda34` not applied.
- **OrangeFox installer NOT READY**: `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`,`.sha256`,`payload-manifest`,`installer.sh`,`update-binary`,`updater-script`,CHECK_ONLY/blocked INSTALL,`scripts/map-uboot-18-dry-run.sh`,`scripts/uboot-verify-sweet.py`,`scripts/gpt-esp-create.py`,`docs/00`,no `mknod`.
- **microSD backup-only** `/mnt/media_rw/6B5B-75B3/UT-SWEET-BACKUP`,exfat,ZIP+`.sha256`+reports+`payload-manifest`,`cmp`+SHA256+readback+`unzip -t`,not ready.
- **MAP-UBOOT-18→21** results `PASS=9 FAIL=1 UNPROVEN=5`,18A PASS-static,18B NOT READY,19 offline e2fsck/resize/debugfs/systemd255,20 NOT READY concrete,20A backup-only verified,21 offline GPT PASS; `C12A7328`,`sde` gap,ESP `[243712,260095]`,not real `sde`.
- **Overall NOT READY — NO DEVICE INSTALLATION/BOOT TEST**; no `INSTALL`,`fastboot flash/erase/boot`,reboot,GPT,`mkfs`,`mknod`,`flash_all_lock`,vbmeta.
- **Blockers** `C12A7328`+FAT32 ESP real + `mkfs.fat`,OFOX `sgdisk` runtime + no static ARM64 + own `gpt-esp-create`,`update-binary` `OUTFD/ZIP`,`updater-script`,`unzip -p`,backup+tested recovery,`boot sde49`,**ABL v0**,**AVB orange/unlocked/AVB0/veritymode policy**,`userdata`→UTROOT+`resize2fs`,`root=`,`/dev/console`,`switch_root`,`SYSTEMD`.
- **GitHub Actions build** `docs/04`,`build-mainline`,`build-uboot-sweet`,`build-kernel-v7.2`,`build-systemd-boot`,`build-rootfs-only`,`mode=build`,`scripts/build-all`,`.github/workflows/build-uboot-sweet.yml`,pinned `ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-`,`qcom_defconfig+qcom-phone.config+tauchgang.config`,`qcom,sm7150-xiaomi-sweet`,`osm0sis mkbootimg`,`scripts/build-kernel`,`build-initramfs`,`build-systemd-boot`,`make-esp`,`build-rootfs`,`fetch-firmware`,`configs/pins.env`,`docs/00`,no flashing.
- **Recovery retained** `docs/00`,`docs/RECOVERY`,`docs/BACKUP`,`MAP-UBOOT-11→15`,`fox_sweet`,`recovery`,**MIUI14 sweet `V14.0.2.0.TKFIDXM` + Linux `fastboot`**,`flash_all.bat`(not `.sh`,not `flash_all_lock.sh`),`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`images/*`,full checksummed backup+`sha256`+`crc32`,manifest+readback,`orange`,`unlocked`,no vbmeta change,tested restore,protected partitions,no flashing. `docs/00`.

## Final list to publish (proposed; not committed)

**Source/config:** `README.md`, `.github/workflows/build-uboot-sweet.yml`, `scripts/uboot-verify-sweet.py`, `scripts/map-uboot-18-dry-run.sh`, `scripts/gpt-esp-create.py`, `scripts/gpt-esp-create`(if name variant? no; actual `.py`), `docs/00-KEBIJAKAN-TIDAK-FLASH.md`, `docs/RECOVERY.md`, `docs/BACKUP-STRATEGY.md`, `docs/04-BUILD-CI.md`, `docs/05-RENCANA-LANJUT.md`, `docs/06-DRIVER-DAN-FIRMWARE.md`, `docs/BOOT-ARCHITECTURE`,`docs/DEVICE-STORAGE`,`docs/ROOTFS-UTROOT`, `scripts/*`, `native/*`, `configs/*`, `.github/workflows/*`, `rootfs-overlay/*`, `redmi.md`.
**Pre-existing modified (preserve; approve separately if committing):** list above.
**MAP reports:** `MAP-UBOOT-01..21`,`MAP-UBOOT-18A/18B`,`MAP-UBOOT-20A`,`MAP-UBOOT-17A`,`MAP-UBOOT-PUBLISH-01`,`MAP-UBOOT-CLEANUP-01`,`MAP-ESP-*`,`MAP-01..*`,`STAGE-*`,`ESP-INTEGRATION`,`ROOTFS-UBPORTS`.
**Small artifacts/checksums/docs inside repo if desired:** `UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`,`payload-manifest.json`,`MAP-UBOOT-*`,`docs`,`SHA256SUMS`.
**Explicitly excluded** below.

## Exclusions (intentional; preserve locally)
- **1.7GB ZIP** `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip` **not Git**; release/GitHub Actions artifact + microSD backup + `.sha256`+`payload-manifest`.
- **microSD backup** `/mnt/media_rw/6B5B-75B3/UT-SWEET-BACKUP`,`/mnt/media_rw`,not repo.
- **kernel/U-Boot/ESP/UTROOT artifacts** `vmlinuz.efi`,`initramfs.cpio.gz`,`esp.img`,`ut-sweet-sweet-utroot.ext4`,`u-boot-*.img`,`u-boot-nodtb.bin*`,`u-boot.dtb`,`uboot-dtb`,DTB,`systemd-bootaa64.efi`,`BOOTAA64.EFI`,`modules`,`SHA256SUMS`(in artifacts),not Git unless small docs; `/tmp/opencode`,`.../usr/tmp`,`out`,`work`.
- **`work/`,`out/`,`__pycache__`,`.aider*`,`.pyc`,`scripts/__pycache__`,`cache`,`temp`,`/tmp`,`node_modules`,`gh-artifact`,`adb.log`,`node-compile-cache`.**
- **backups** `/sdcard`,`OF_BackupIMEI`,`gpt_*` backup,`~/recovery_out`,`recovery_out`,MIUI14 `V14.0.2.0...tgz`,`super.img`,`userdata.img`,`flash_all*`,`crclist`,`sparsecrclist`,`rawprogram`,`patch`,`partition.xml`,protected,not repo.
- **`docs/00` no-flash preserved; no secrets; no U-Boot source pinned repo nested; no pinned kernel/U-Boot payload change; no `Native LP`/`HALIUM`.**
- **U-Boot `u-boot` pinned repo `@f8c04469` separate**,not nested in project publish.

## Validation
`git diff --check` **CLEAN**; `git status`,`git diff`,`git check-ignore`,`git ls-files`,`.gitignore`,size+`du`,no secret scan; `unzip -t`; `sha256sum`; no source artifact changed.
**NOT READY unchanged.** No commit/push.

## Approval prompt
Inspect this list + `git diff`. If approved separately, stage only listed scope; **do not** `git add .`; **do not** stage pre-existing unrelated without choice; **do not** stage 1.7GB ZIP/work/out/tmp/backups; run `git diff --cached --check`. **Not committing/pushing now. Stopped.**
