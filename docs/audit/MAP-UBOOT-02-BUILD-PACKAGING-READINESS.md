# MAP-UBOOT-02 — U-BOOT TAUCHANG BUILD & PACKAGING READINESS (sweet / SM7150-AC)

Read-only. No edit/patch/build/workflow/commit/push/device; pin unchanged; kernel/initramfs/ESP/UTROOT artifacts untouched. Build capability ≠ packaging readiness ≠ ABL runtime; runtime UNPROVEN. Source/configured/build/runtime distinguished. Continues MAP-UBOOT-01.

## Pinned source (verified read-only) + NAME DISCREPANCY
- Repo `sm7150-mainline/u-boot`, commit `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`, U-Boot `2026.01-rc3`, clang 21.1.8. remote `github.com/sm7150-mainline/u-boot`. Pin NOT changed. `git rev-parse HEAD`=pin (detached).
- **"tauchang" vs "tauchgang".** Prompt pins branch **`tauchang`** + fragment **`tauchang`**; actual repo branch is **`tauchgang`**, fragment **`U/configs/tauchgang.config`**, checkout dir `u-boot-tauchgang`, pmOS `sm7150-mainline/u-boot@tauchgang`, `scripts/build-all.sh` comment `branch tauchgang`. There is no `tauchang`. **PASS = repo+commit verified; FAIL = literal `tauchang` name does not exist; correct name `tauchgang`.** Not renaming pin; `scripts/build-all.sh` uses `tauchgang`. (Map-UBOOT-01 used `tauchgang`.) If user literally requires `tauchang`, that is a FAIL/mismatch but commit pin `f8c04469…` itself is on `tauchgang`.
- Config chain `qcom_defconfig` + `qcom-phone` + `tauchgang`. `qcom-phone` actual `U/board/qualcomm/qcom-phone.config`; fragment `U/configs/tauchgang.config`. DTB `qcom/sm7150-xiaomi-sweet`, `CONFIG_DEFAULT_DEVICE_TREE="qcom/sm7150-xiaomi-sweet"`, `CONFIG_OF_UPSTREAM=y`, DTS `U/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` (`model="Xiaomi Redmi Note 10 Pro"`, `compatible="xiaomi,sweet","qcom,sm7150"`; **U-Boot DTS compatible ≠ kernel sweet `qcom,sm7150-xiaomi-sweet`**; `board_fdt_blob_setup`, `fdtfile=qcom/sm7150-xiaomi-sweet.dtb`, `U/arch/arm/mach-snapdragon/board.c:207,487`; `fdtfile` derived from compatible → sweet). sweet=Snapdragon 732G/SM7150-AC. No `sweet_defconfig`. No pin change.
- Target project repo `~/ut-sweet-device-push` `scripts/build-all.sh`, `scripts/`, `.github/workflows/`, prior `STAGE-B1-ABL-COMPATIBILITY-AUDIT.md`, `MAP-01*`, `STAGE-B2`, `docs/audits/PMOS_*`. (Project root has `STAGE-B1...`, not inside `scripts/`.)

## 1. Correct target binary for sweet + format

STATUS: PASS-source(raw U-Boot output) / PASS-reference(ABL-wrapped variant) / UNPROVEN-ABL / UNPROVEN-runtime.

- U-Boot `make` emits `u-boot.bin` (raw flat binary; **this is what `scripts/build-all.sh:82-90` checks `u-boot.bin` + copies to `$ARTIFACT_DIR/u-boot.bin`**), plus `u-boot.elf`,`u-boot`→bin,`u-boot-nodtb.bin`,`u-boot.dtb`,`u-boot-dtb.bin`,`u-boot.itb`(FIT),`u-boot.efi`,`u-boot-nodtb.bin.gz`,`u-boot.map`,`u-boot.lds`,`u-boot.sym`,`u-boot.cfg`,`System.map`.
- **ABL-ready sweet target** (source+reference, NOT proven on device): Xiaomi ABL → **Android boot image `boot.img`**, `kernel` field = **gzip(raw U-Boot raw binary) + sweet DTB** ("U-Boot disguised as Linux kernel"), `mkbootimg`, **header v0**, partition `boot`; pmOS sweet artifact **`u-boot-sm7150-xiaomi-sweet.img`** (reference `STAGE-B1`; note pmOS **626688 bytes** sha256 `56ee9de8…`, GitHub metadata only, **not byte-read here**; **not raw `u-boot.bin`; not FIT**; `u-boot-nodtb.bin.gz + dtb`), `CONFIG_ANDROID_BOOT_IMAGE=y`. OR raw `u-boot.bin`→`boot` **UNPROVEN**. `u-boot.efi` is for **U-Boot→EFI**, not ABL→U-Boot. `CONFIG_FIT=y`≠sweet FIT-alone. `CONFIG_CMD_ABOOTIMG` not set. `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`. No `sweet_defconfig`. `CONFIG_BOOTMETH_ANDROID` not set.
- **Separate handoffs**: (A) ABL→U-Boot (format/partition/AVB/FDT/start addr; pmOS doc/source not sweet byte+runtime; **UNPROVEN here**); (B) U-Boot→Linux kernel (`CONFIG_ANDROID_BOOT_IMAGE` reads Android **or** EFI stub `vmlinuz.efi`+initrd+DTB `CONFIG_BOOTMETH_EFI_BOOTMGR`; separate); (C) U-Boot→ESP/systemd-boot (`CONFIG_EFI_LOADER`,`CMD_BOOTEFI`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFI*`,`bootefi bootmgr`,`CONFIG_BLKMAP`; **our scope MAP-UBOOT-01**). `CONFIG_ANDROID_BOOT_IMAGE=y` does NOT prove ABL needs wrapper; `CONFIG_EFI*` does NOT prove ABL→U-Boot. Cite `STAGE-B1` §1-5,`MAP-UBOOT-01`.

## 2. Exact build command + toolchain + dependencies + outputs

STATUS: PASS-source (script contents read-only); build NOT executed; UNPROVEN actual build.

Exactly as `scripts/build-all.sh:28-90` (read-only evidence; **not run**; user forbids build). `U=.../u-boot-tauchgang`.
```
git clone https://github.com/sm7150-mainline/u-boot.git "$U"   # if absent
git -C "$U" checkout --detach f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd
test "$(git -C "$U" rev-parse HEAD)" = f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make -C "$U" qcom_defconfig
cat "$U/configs/tauchgang.config" >> "$U/.config"          # tauchgang, not tauchang
cat "$U/board/qualcomm/qcom-phone.config" >> "$U/.config"
"$U/scripts/config" --file "$U/.config" --set-str CONFIG_DEFAULT_DEVICE_TREE qcom/sm7150-xiaomi-sweet
make -C "$U" olddefconfig
# Kconfig self-checks (scripts/build-all.sh): grep ^CONFIG_X=y for
#  CONFIG_ARCH_SNAPDRAGON CONFIG_CLK_QCOM_SM7150 CONFIG_PINCTRL_QCOM_SM7150
#  CONFIG_UFS CONFIG_QCOM_UFS CONFIG_PHY_QCOM_QMP_UFS CONFIG_MMC_SDHCI_MSM
#  CONFIG_FIT CONFIG_BOOTSTD_FULL CONFIG_BLKMAP CONFIG_CMD_BLKMAP
#  CONFIG_EFI_LOADER CONFIG_CMD_BOOTMENU
# + ENV_DEFAULT_ENV_TEXT_FILE=board/qualcomm/qcom-phone.env
# + DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet
make -C "$U" -j"$(nproc)"
test -f "$U/u-boot.bin"  # build-all FATAL check
# build-all then: cp u-boot.bin $ARTIFACT_DIR/u-boot.bin ; build-systemd-boot.sh ; make-esp.sh
```
- **ARCH=arm64; CROSS_COMPILE=aarch64-linux-gnu-.** Upstream docs `doc/board/qualcomm/board.rst`,`phones.rst`: `aarch64-linux-gnu-gcc`. **Toolchain/deps** (not verified installed, not run): GCC/Binutils aarch64 cross `aarch64-linux-gnu-gcc/-as/-ld/-objcopy`, or clang `CLANG=1 CROSS_COMPILE=aarch64-linux-gnu-`, `CROSS_COMPILE_PERL`, `python3`+`pylibfdt`+`setuptools`, `swig`, `bc`,`bison`,`flex`,`make`,`gmake`,`pkg-config`,`openssl`,`dtc`,`fdtget`,`libssl-dev`,`libgnutls28-dev`,`libelf`,`uuid`,`coreutils`,`git`, `ninja`(optional), `pahole`(optional). `CCACHE`. `HOSTCC` host gcc. (Read-only; not building; not asserting packages present.) `mkbootimg` (**external**; `scripts/mkbootimg`? not in repo; `which mkbootimg`=no; pmOS uses `mkbootimg`; **not invoked by current `build-all.sh`**); `mtools`+`mkfs.vfat` for ESP (`make-esp.sh`, not U-Boot build).
- Outputs `u-boot.bin`,`u-boot.dtb`,`u-boot-nodtb.bin`,`u-boot.elf`,`u-boot.itb`,`u-boot.efi`,`u-boot.map`,`u-boot.lds`,`u-boot.sym`,`u-boot.cfg`,`System.map`. `.config`,`include/generated`,`dtbs`. `build-all` consumes `u-boot.bin`. `CONFIG_BOOTEFI_HELLO_COMPILE` builds test app (not target). **Build success NOT claimed.**

## 3. Packaging U-Boot into Android Boot Image for ABL

STATUS: PASS-source capability (U-Boot can be wrapped + U-Boot can *read* Android); **project does NOT produce it**; UNPROVEN-ABL.

- U-Boot source `U/include/android_image.h`, `CONFIG_ANDROID_BOOT_IMAGE=y`,`ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`,`CMD_ABOOTIMG` not set, `U/cmd/abootimg.c`(not built), `U/boot/android*`,`U/drivers/...`, `CONFIG_BOOTMETH_ANDROID` not set, `CONFIG_BOOTSTD_FULL=y`,`CONFIG_FIT=y`. Android boot image is a **container around U-Boot**, not proof ABL accepts U-Boot. `STAGE-B1`.
- **Method (source/reference; not executed here; no `mkbootimg` in repo):**
  `gzip` raw `u-boot-nodtb.bin` (U-Boot raw binary) + append **sweet DTB** (`u-boot.dtb` / kernel sweet dtb per reference; note which DTB runtime UNPROVEN) → `mkbootimg --kernel <gzip(u-boot-nodtb.bin)+dtb> --ramdisk <empty/''> ...` OR reference `mkbootimg … --kernel .output/uboot-dtb` / `u-boot-nodtb.bin.gz + dtb`, header **v0**, flash `boot`. pmOS sweet artifact `u-boot-sm7150-xiaomi-sweet.img`. Our repo current `scripts/build-all.sh` does **not** run `mkbootimg`; `scripts/` has **no** `make_bootimg.py`/`mkbootimg`. `STAGE-B1` cites **older `d7ec44a`** repo had `scripts/make_bootimg.py`+`mkbootimg` Android **header v2** kernel payload; current pinned tree does not. `CONFIG_ANDROID_BOOT_IMAGE` only affects U-Boot *reading* Android images.
- Current `scripts/build-all.sh` output = raw `u-boot.bin` + later `build-systemd-boot.sh`+`make-esp.sh`; **raw `u-boot.bin`→ABL UNPROVEN→BLOCKED** per `STAGE-B1`. Not inventing a wrapper; not changing packaging; read-only.
- ABL-specific UNPROVEN: proprietary Xiaomi ABL; no sweet ABL source; no sweet byte-read; no AVB/dm-verity/vbmeta; partition `boot`; `kernel_addr`; `os_version`; `page_size`; header version for **this sweet**; `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`; recovery/DTBO; `fastboot` not used. (Prior repo `MAP-01*`,`STAGE-B1` `ANDROID!`, Android header v2 etc are evidence, not proof.)

## 4. Android Boot Image header / version / size / alignment / load address / components

STATUS: PASS-source (U-Boot structures `U/include/android_image.h`); sweet device values UNPROVEN.

- magic `ANDROID!` (`ANDR_BOOT_MAGIC`,8); `ANDR_BOOT_NAME_SIZE=16`; `ANDR_BOOT_ARGS_SIZE=512`,`ANDR_BOOT_EXTRA_ARGS_SIZE=1024`; `ANDR_GKI_PAGE_SIZE=4096`; `VENDOR_BOOT_MAGIC="VNDRBOOT"`; `BOOTCONFIG`.
- **v0** `andr_boot_img_hdr_v0`: `kernel_size`,`kernel_addr`,`ramdisk_size`,`ramdisk_addr`,`second_size`,`second_addr`,`tags_addr`,`page_size`,`header_version`,`os_version`,`name[16]`,`cmdline[512]`,`id[8]`,`extra_cmdline[1024]`; layout header 1 page + kernel n + ramdisk m + second o pages; align `n=(kernel+page-1)/page`,`m=(ramdisk+page-1)/page`,`o=(second+page-1)/page`. pmOS sweet = **v0**; old project ref = **v2**. **v1**: `recovery_dtbo_size`,`recovery_dtbo_offset`,`header_size`. **v2**: `dtb_size`,`dtb_addr`. **v3** `andr_boot_img_hdr_v3`: `kernel_size`,`ramdisk_size`,`os_version`,`header_size`,`reserved[4]`,`header_version`,`cmdline[1536]`,`signature_size`(v4); separate `andr_vnd_boot_img_hdr` `VNDRBOOT`,`kernel_addr`,`ramdisk_addr`,`dtb_addr`,`vendor_ramdisk_table`. `header_version` at constant offset for version check.
- os_version encoding `A.B.C`/`Y-M-D` bits. `page_size`,`header_size`,`kernel_addr`,`tags_addr`,`dtb_addr`, alignment from sweet ABL vendor boot/vendor cmdline NOT in U-Boot source → UNPROVEN. `CONFIG_TEXT_BASE=0x0`,`CONFIG_POSITION_INDEPENDENT=y`,`CONFIG_SYS_LOAD_ADDR=0xA0000000`,`CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`, raw U-Boot relocatable; exact ABL `kernel_addr` still UNPROVEN. No `Native LP`.
- Components: header, `kernel`=U-Boot(+DTB per method), `ramdisk`, `second`, `recovery_dtbo`, `dtb`,`vendor_boot`,`vendor_cmdline`,`cmdline`,`id`,`os_version`,`name`,`tags`,`AVB/vbmeta`; which present depends header version + sweet ABL (UNPROVEN). Our chain still needs ESP `systemd-boot`,kernel,initramfs,kernel-dtb on FAT32 ESP (MAP-ESP/MAP-UBOOT-01; not modified).

## 5. Separate script / workflow to build U-Boot WITHOUT build-all.sh?

STATUS: FAIL (no separate U-Boot-only script/workflow in current pinned project); PASS `scripts/build-all.sh` contents.

- `scripts/` has **no** `build-uboot.sh`/`build-u-boot.sh`. U-Boot build is **embedded in `scripts/build-all.sh` lines 28-90** (`U_BOOT_SRC`,`U_BOOT_PIN`, clone/checkout, pin check, ARCH/CROSS, `qcom_defconfig`, append `tauchgang`+`qcom-phone`, set `DEFAULT_DEVICE_TREE`, `olddefconfig`, Kconfig grep checks, `make`, `u-boot.bin`, copy; then it proceeds to `build-systemd-boot.sh` + `make-esp.sh` + says "no partition written"). Cannot use `build-all.sh` U-Boot section alone without running rest (read-only note; no edit suggested).
- `.github/workflows/`: no `build-uboot.yml`/`u-boot` workflow; `build-mainline.yml` calls `scripts/build-all.sh`; `build-systemd-boot.yml`,`build-kernel-v7.2.yml`,`build-rootfs-only.yml`,`build-mainline.yml`,...; `build-all.sh` not U-Boot-only. `scripts/build-systemd-boot.sh`,`scripts/make-esp.sh`,`scripts/build-kernel.sh`,`scripts/build-initramfs.sh` are separate but NOT U-Boot. Pinned U-Boot repo itself `make` is the standalone U-Boot build; project lacks thin wrapper. Not creating one (read-only). `scripts/ut-mainline.sh`,`scripts/verify-artifacts.sh`,`scripts/efi-verify.sh`,`scripts/device-preflight.sh` separate (not U-Boot build).
- Note `scripts/build-all.sh` says pinned Kconfig includes `PINCTRL_QCOM_SM7150`,`FIT`,`BOOTSTD_FULL`,`BLKMAP`,`CMD_BLKMAP`,`CMD_BOOTMENU`,`MMC_SDHCI_MSM`,`EFI_LOADER`,`CMD_*`,`ENV_DEFAULT_ENV_TEXT_FILE`,`DEFAULT_DEVICE_TREE`; MAP-UBOOT-01 earlier listed subset; measured `.config` has all. `CONFIG_PINCTRL_QCOM_SM7150=y` (not only `PINCTRL_QCOM`).

## 6. Match packaging with sweet references in project repo

STATUS: PASS citation; UNPROVEN device; no packaging invented.

- `STAGE-B1-ABL-COMPATIBILITY-AUDIT.md` (~/.home `STAGE-B1...`, project): "postmarketOS + Tauchgang describe ABL handing off to U-Boot on `sweet` via Android boot image container whose `kernel` payload is gzip'd raw U-Boot + sweet DTB (`mkbootimg`, header v0, partition `boot`), then U-Boot `bootefi bootmgr → systemd-boot on ESP`"; **`ABL→U-Boot` UNPROVEN; raw `u-boot.bin` UNPROVEN→BLOCKED; `CONFIG_ANDROID_BOOT_IMAGE=y`≠ABL contract; `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`; `CMD_ABOOTIMG` not set; `CONFIG_CMD_BOOTEFI_BOOTMGR=y`; `bootefi bootmgr`; `CONFIG_BLKMAP`,`CMD_BLKMAP`; `CONFIG_OF_UPSTREAM`; no `sweet_defconfig`.
- pmOS sweet `sm7150-mainline/pmaports`/`device-qcom-sm7150`,`sm7150-mainline/u-boot@tauchgang f8c04469…`, release `2025-12-02`, `u-boot-sm7150-xiaomi-sweet.img` **626688 sha256 56ee9de8…** (metadata; not byte read); pmOS U-Boot second stage `boot`=U-Boot-as-kernel, `cache`=ESP, `systemd-boot`,`firmware-xiaomi-sweet`; `pmOS_UBOOT...`. **Not touching Native LP / UTROOT / cache**; mention only as reference. `STAGE-B2-SWEET-UBOOT-HARDWARE-AUDIT.md`.
- Current `scripts/build-all.sh` pinned `U_BOOT_PIN=f8c04469…`,`U_BOOT_REPO`,`tauchgang`,`qcom_defconfig`+`tauchgang.config`+`qcom-phone.config`,`CONFIG_DEFAULT_DEVICE_TREE`,`u-boot.bin`; `scripts/make-esp.sh` produces FAT32 ESP; `scripts/build-systemd-boot.sh`. Older `d7ec44a` `make_bootimg.py`+`mkbootimg` header-v2 **not current**. `MAP-01*`,`MAP-03`,`MAP-04`,`MAP-UBOOT-01`. Reconcile: current project's NEW chain = `ABL→(? U-Boot packaging, UNPROVEN)→U-Boot→ESP systemd-boot→EFI`; pmOS reference = `ABL→Android-boot-U-Boot→U-Boot→ESP systemd-boot→EFI`. Same U-Boot pin & `bootefi bootmgr`, but project doesn't emit pmOS `.img`.
- **kernel/initramfs/ESP/UTROOT unchanged** (read-only; not modified).

## 7. Pre-readiness checklist (binary + packaging before "ready"; NOT device proof)

- PIN repo `sm7150-mainline/u-boot@f8c04469…@tauchgang`; name corrected `tauchgang` (prompt `tauchang` FAIL); no pin change. [ ]
- CONFIG `ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-`, `qcom_defconfig`,`tauchgang`,`qcom-phone`,`olddefconfig`, result `.config`; `ARCH_SNAPDRAGON`,`CLK_QCOM_SM7150`,`PINCTRL_QCOM_SM7150`,`QCOM_RPMH`,`DM_REGULATOR_QCOM_RPMH`,`SPMI(_MSM)`,`PMIC_QCOM`,`UFS`,`QCOM_UFS`,`PHY_QCOM_QMP_UFS`,`MMC_SDHCI_MSM`,`SCSI`,`BLK`,`PARTITIONS`,`EFI_PARTITION`,`FS_FAT`,`EFI`,`EFI_LOADER`,`EFI_BOOTMGR`,`CMD_BOOTEFI`,`CMD_BOOTEFI_BINARY`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFILOADER`,`BOOTMETH_EFI_BOOTMGR`,`BOOTSTD_FULL`,`FIT`,`BLKMAP`,`CMD_BLKMAP`,`CMD_BOOTMENU`,`OF_CONTROL`,`OF_UPSTREAM`,`OF_SEPARATE`,`DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`,`ENV_DEFAULT_ENV_TEXT_FILE=qcom-phone.env`,`POSITION_INDEPENDENT`,`TEXT_BASE`,`SYS_LOAD_ADDR`,`CONSOLE`,`PANIC_HANG`,`CMD_PAUSE`,`BOOT_RETRY`,`RETRY_BOOTCMD`,`ANDROID_BOOT_IMAGE`,`ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`; **no `=m`; nothing disabled-required; CMD_GPT not set non-blocker; CMD_ABOOTIMG not set; BOOTMETH_ANDROID not set; `CONFIG_NULL_TTY=m` is kernel not U-Boot**. [ ]
- BUILD toolchain present; `make` success; `u-boot.bin` exists; hashes `sha256sum u-boot.bin u-boot.nodtb.bin u-boot.dtb u-boot.efi .config`; `u-boot.cfg`; nothing else changed; no artifact touched. (not verified read-only) [ ]
- BINARY format `u-boot.bin` raw; or `u-boot-nodtb.bin.gz`+`dtb`; `u-boot.efi` not ABL target; `u-boot.itb` not sweet FIT-alone; correct sweet DTB `qcom/sm7150-xiaomi-sweet`; `console=null` DTB + root appended at systemd-boot layer (not lost). [ ]
- ANDROID boot image wrapper for ABL (UNPROVEN/FAIL-current-project): `mkbootimg` present; `ANDROID!`; header_version=sweet(v0 reference); page_size=sweet; `kernel_size`=gzip(u-boot)+dtb size; `kernel_addr`=sweet; `ramdisk_size=0`/valid; `second_size=0`; `tags_addr`; `header_size`; `cmdline`; `extra_cmdline`; `os_version`; alignment page padded; `kernel`=gzip raw U-Boot + sweet DTB; output `u-boot-sm7150-xiaomi-sweet.img`-style; size/hash; `ANDROID_BOOT_IMAGE*`; AVB per sweet; partition `boot`. [ ]
- NO raw `u-boot.bin`→ABL claim; NO `CONFIG_ANDROID_BOOT_IMAGE`→ABL claim; NO FIT-alone; NO `CONFIG_EFI*`→ABL claim. [ ]
- ESP chain (MAP-ESP/MAP-UBOOT-01): FAT32 ESP; `EFI/boot/BOOTAA64.EFI`+`EFI/systemd/systemd-bootaa64.efi`; `loader/loader.conf`; `ubuntu.conf` `vmlinuz.efi`,`initramfs.cpio.gz`,`devicetree`,`options root=LABEL=UTROOT rootfstype=ext4 rootwait`; `root=LABEL=UTROOT` preserved; `bootefi bootmgr`; kernel sweet dtb sha256 `6f7a67ec…`; initramfs `82f8ed7f…`; not modified. [ ]
- Runtime UNPROVEN: no device; no U-Boot run; no ABL; no ESP read; no kernel; no UTROOT.
- `preboot=scsi scan; part start scsi 0 userdata...; blkmap...`,`bootcmd=bootefi bootmgr`,`pause`,`bootmenu` `qcom-phone.env`; `CONFIG_BOOT_RETRY` phone; no Native LP; UTROOT untouched.
- No `mknod`/`mkfs` run here; `mkfs.vfat` only referenced (make-esp, not executed).

## 8. Blockers + unprovable items

**FAIL (hard, at project level):** literal `tauchang` vs actual `tauchgang`; **no separate U-Boot-only script/workflow**; **current `scripts/build-all.sh` does NOT emit Android boot image / `mkbootimg`; raw `u-boot.bin`→ABL not proven; no `mkbootimg` tool in repo; no `make_bootimg.py` current (old d7ec44a ref); no sweet `u-boot-sm7150-xiaomi-sweet.img` byte; no `sweet_defconfig`; `CMD_ABOOTIMG` not set; `BOOTMETH_ANDROID` not set.**
**UNPROVEN (not asserting false):** build not run (read-only); `olddefconfig` not re-run; toolchain presence; `mkbootimg` presence; actual `u-boot.bin` hash/size; **ABL→U-Boot format**; `mkbootimg` header version sweet; page_size; load addrs; kernel_addr; dtb_addr; tags; os_version; ramdisk/second; `ANDROID_BOOT_IMAGE`→ABL; AVB; which DTB wins (U-Boot vs systemd-boot vs kernel ESP; MAP-UBOOT-01); UFS/PHY/PMIC/clock/board runtime; sweet ABL source; pmOS artifact byte; runtime ESP; runtime boot; console visibility; systemd-boot; kernel; UTROOT. **No source/config blocker for U-Boot→ESP (MAP-UBOOT-01); ABL→U-Boot packaging + project raw `u-boot.bin` + lack of separate U-Boot-only script are the gaps.**
**No automatic repair; no patch; read-only.**

## Levels
Source capability PASS; configured PASS `.config`(=y,0=m); build capability UNPROVEN(not built; existing artifact inspected only); packaging readiness PASS-reference + FAIL-current-project + UNPROVEN-ABL; runtime UNPROVEN. Stopped after report. Read-only; pin `sm7150-mainline/u-boot@f8c04469…@tauchgang` unchanged; no edit/patch/rebuild/workflow/commit/push/device; no kernel/initramfs/ESP/UTROOT/Native LP/HALIUM change.
