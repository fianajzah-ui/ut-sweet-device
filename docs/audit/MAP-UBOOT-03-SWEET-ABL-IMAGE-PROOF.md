# MAP-UBOOT-03 — SWEET ABL IMAGE FORMAT & REFERENCE PROOF

Read-only. No edit/patch/build/workflow/commit/push/device; pin unchanged; kernel/initramfs/ESP/UTROOT untouched. PASS/FAIL/UNPROVEN; runtime UNPROVEN. Continues MAP-UBOOT-01/02. (This report corrects/refines MAP-UBOOT-02 where the *pinned U-Boot repo itself* ships packaging.)

Paths: U = pinned `sm7150-mainline/u-boot@f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` `.../tmp/opencode/u-boot-tauchgang`; P1 `.../tmp/opencode/pmaports` (nura fork); P2 `~/ut-mainline-sweet/pmaports-src` (`sm7150-mainline/pmaports@7aaf86b4…`); project `~/ut-sweet-device-push`. Reference image read-only `/tmp/u-boot-sm7150-xiaomi-sweet.img`.

## Reference image location + provenance
- **Not in project repo; not in pinned U-Boot tree; not in pmaports checkouts.** `find ... u-boot-sm7150-xiaomi-sweet.img`=none.
- **Fetched read-only** (no repo modification) from GitHub Releases `sm7150-mainline/u-boot` tag **`2025-12-02`**: `https://github.com/sm7150-mainline/u-boot/releases/download/2025-12-02/u-boot-sm7150-xiaomi-sweet.img` → `/tmp/u-boot-sm7150-xiaomi-sweet.img`. (GitHub API rate-limited; direct download worked.)
- **Measured**: size **626688** bytes; sha256 **`56ee9de8d92a187e5dc283689ae122dee1792af310fe8ae3796a0e6caa7714f1`** (= prior `STAGE-B1` metadata `626688`/`56ee9de8…`, **now byte-read**). Release `2025-12-02`; pinned source commit `f8c04469…`; **which exact commit/tag produced this released binary is UNPROVEN** (not claiming byte-equality to reproducible pinned build; no rebuild). Pin not changed; no project artifact touched. Name in MAP-UBOOT-02 §1 verified at byte level here.

## 1. Byte-level inspection of `u-boot-sm7150-xiaomi-sweet.img`

STATUS: PASS (image available read-only + byte-parsed); UNPROVEN-runtime(ABL); no reproducible-build byte-equality.

Android boot image **v0**. Parsed little-endian (`struct.unpack`; `U/include/android_image.h` cross-check):
- **magic** `ANDROID!` (`ANDR_BOOT_MAGIC`,8) @0.
- **kernel_size** **620561** @8; **kernel_addr** **0x8000** @12.
- **ramdisk_size** **0** @16; **ramdisk_addr** **0x1000000** @20.
- **second_size** **0** @24; **second_addr** **0xf00000** @28.
- **tags_addr** **0x100** @32.
- **page_size** **4096** @36.
- **header_version** **0** @40 (`offset remains constant`; no `header_size`,`dtb_*`,`recovery_dtbo_*`,`VNDRBOOT`,`BOOTCONFIG`; v0).
- **os_version** **0x0** @44. **name** empty16 @48. **cmdline[512]** empty @64. **id[8]** @576. **extra_cmdline[1024]** empty @608. (no `header_size`,`dtb_size`,`dtb_addr`,`recovery_dtbo`.)
- **kernel offset** = `page_size`=**4096** (1 header page); kernel padded `n=(kernel_size+page_size-1)/page_size`=152 pages → kernel area 622592; total `4096+622592=626688`. ramdisk m=0,second o=0; no pages after; end==file size. ANDR_GKI_PAGE_SIZE=4096 reference.
- **total file 626688**; nothing after padded kernel; no separate vendor_boot.
- **cmdline empty** in this reference → all `root=LABEL=UTROOT...`/`console=null` come from **DTB `chosen` + systemd-boot ESP `options`** (MAP-ESP-06/MAP-UBOOT-01), not from Android header `cmdline`. `os_version=0`,`name=""`.

## 2. Kernel payload format (byte-level)

STATUS: PASS byte-level; UNPROVEN-runtime(ABL decompress + board).

- `kernel` @4096. **First bytes `1f 8b 08 08 bf 44 2f 69 00 03 75 2d 62 6f 6f 74`**: gzip magic `1f8b`, CM=08(deflate), FLG=0x08(**FNAME**), mtime `0x692f44bf`, XFL=0, OS=3(Unix), original name **`u-boot`**. **gzip'd raw U-Boot**, not Android-kernel Image directly, not FIT.
- gzip stream decompresses (`zlib`,`eof=true`) → **raw U-Boot raw binary len 1262344**, starts ARM64 `18 00 00 14` (`b`), has **`ARM\x64`** (`ARMd`) ARM64 Linux/PE `Image` magic @offset 56 in U-Boot raw; tail `...03040000...`. (U-Boot itself emits an arm64 image header; ABL feeds gzip blob.) `CONFIG_POSITION_INDEPENDENT=y`,`CONFIG_TEXT_BASE=0x0`.
- **appended raw DTB after gzip member inside `kernel_size`**: gzip member len **525121**; immediately `DTB magic d0 0d fe ed`; `totalsize` **0x000174d0=95440**; `kernel_size`=525121+95440=**620561**; then page padding. Extracted appended DTB (`/tmp/ref-sweet-uboot.dtb` sha256 **43089b6311290c06b29f420751f733d8d258888361408499669687aa2d9279d6**; `dtc` ok; `model="Xiaomi Redmi Note 10 Pro"`,`compatible="xiaomi,sweet","qcom,sm7150"`; simple-framebuffer; not `qcom,sm7150-xiaomi-sweet` compatible; **separate from kernel sweet DTB on ESP** sha256 `6f7a67ec…`, MAP-ESP-06; not modified). gzip member + raw DTB = `uboot-dtb`. No second-stage payload; ramdisk empty.
- `STAGE-B1` "gzip'd raw U-Boot + sweet DTB" now **byte-confirmed**; not `u-boot.bin` raw; not FIT-alone; not `u-boot.efi`; not Android kernel. Whether Xiaomi ABL specifically expects gzip-decompress + appended DTB on sweet at runtime UNPROVEN, but recipe + bytes + source align.

## 3. Which DTB? + kernel addr/alignment (detail)

- U-Boot-for-ABL DTB appended: `.output/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dtb`, `CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`, `U/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts`. `board_fdt_blob_setup`,`fdtfile=qcom/sm7150-xiaomi-sweet.dtb`. Reference appended DTB `xiaomi,sweet+qcom,sm7150`; **byte-equality vs pinned `f8c04469` build UNPROVEN** (not built); reference `2025-12-02` vs pinned `f8c04469`.
- U-Boot `CONFIG_OF_UPSTREAM=y`,`OF_SEPARATE=y`,`OF_EMBED` not set.
- `kernel_addr=0x8000`, `base=0x0`, `kernel_offset=0x00008000`, `pagesize=4096`, `tags_addr=0x100`,`ramdisk_addr=0x1000000`,`second_addr=0xf00000`, `CONFIG_TEXT_BASE=0x0`,`CONFIG_SYS_LOAD_ADDR=0xA0000000`,`POSITION_INDEPENDENT=y`,`ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR=y`. **Sweet ABL exact `kernel_addr`=`0x8000` measured in reference; but device runtime re-validation UNPROVEN.** `ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR` means U-Boot (reading Android) ignores blob addrs when *it* reads; separate.
- kernel-ESP `vmlinuz.efi` + `initramfs.cpio.gz` + kernel `qcom/sm7150-xiaomi-sweet` dtb + `root=LABEL=UTROOT...` (MAP-ESP/MAP-UBOOT-01; `CONFIG_EFI_STUB` kernel; `bootefi bootmgr`→systemd-boot) are **downstream of U-Boot**, not inside this Android image. Not modified.

## 4. Recipe/source traced (NOT pmOS-only!)

STATUS: PASS-source recipe; `mkbootimg` external; not run; UNPROVEN runtime.

**Actual recipe = pinned U-Boot repo `U/.github/workflows/build-images.yml`** ("Build images", `on:push`, matrix incl **`sm7150-xiaomi-sweet`** + other sm7150 sweet-family; `gcc-aarch64-linux-gnu`,`libgnutls28-dev`; read-only evidence; not executed; NOT in **project** repo `.github/workflows`, NOT in `scripts/build-all.sh`):
```
# Build mkbootimg (Ubuntu mkbootimg broken) : git clone https://github.com/osm0sis/mkbootimg ; CFLAGS=-Wstringop-overflow=0 make mkbootimg
make CROSS_COMPILE=aarch64-linux-gnu- O=.output qcom_defconfig qcom-phone.config tauchgang.config
make CROSS_COMPILE=aarch64-linux-gnu- O=.output -j$(nproc) CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet   # matrix qcom/${device}
gzip .output/u-boot-nodtb.bin -c > .output/u-boot-nodtb.bin.gz
cat .output/u-boot-nodtb.bin.gz .output/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dtb > .output/uboot-dtb
./mkbootimg/mkbootimg --base '0x0' --kernel_offset '0x00008000' --pagesize '4096' --kernel .output/uboot-dtb -o .output/u-boot.img
# upload u-boot-${device}.img ; released as u-boot-sm7150-xiaomi-sweet.img
```
- **`tauchgang` (not `tauchang`)** in `make ... tauchgang.config`; `qcom_defconfig`+`qcom-phone.config`+`tauchgang.config`. (Project `scripts/build-all.sh` instead `make qcom_defconfig`, `cat` append fragments + `scripts/config`, `olddefconfig`, then plain `u-boot.bin`; **does not** package Android image; MAP-UBOOT-02 corrected.) `CONFIG_DEFAULT_DEVICE_TREE=qcom/...` passed as kconfig make var here vs `scripts/config --set-str`.
- mkbootimg = **osm0sis fork** (`github.com/osm0sis/mkbootimg`, C variant); not in repo; `which mkbootimg`=no; not installed; **not run**.
- **postmarketOS trace**: NOT the source of `build-images.yml`. Local `sm7150-mainline/pmaports@7aaf86b4` has `device-qcom-sm7150`,`soc-qcom-sm7150`,`linux-postmarketos-qcom-sm7150`,`firmware-qcom-sm7150`,**no `u-boot-sm7150*` package**; `nura/pmaports` no `u-boot-sm7150`. `STAGE-B1`'s pmOS evidence (`device-qcom-sm7150`,`u-boot-sm7150-xiaomi-sweet.img`,`boot`,`cache` ESP,`systemd-boot`,`u-boot-nodtb.bin.gz+dtb`,`@tauchgang`) read-only; **no local pmOS APKBUILD for this exact image**; pmOS upstream recipe source **UNPROVEN locally** (not cloned new; read-only); U-Boot `build-images.yml` recipe + measured bytes are the concrete proof. `STAGE-B1`. No Native LP.

## 5. Our pinned U-Boot vs reference output target

STATUS: PASS source+byte match recipe; build not run; UNPROVEN-ABL/runtime; no pin change.

- Same pinned `sm7150-mainline/u-boot@f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`.
- Reference recipe == pinned `U/.github/workflows/build-images.yml`; reference measured values == recipe flags (`base0`,`kernel_offset0x8000`,`pagesize4096`,header v0,kernel=gz+dtb,empty ramdisk).
- **Our project target** (`scripts/build-all.sh`, MAP-UBOOT-02): outputs raw `u-boot.bin`, `CONFIG_ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR=y`,`CMD_ABOOTIMG` not set,`BOOTMETH_ANDROID` not set; **project does NOT run `gzip u-boot-nodtb.bin`, `cat ... dtb`, `mkbootimg`, `osm0sis`; does NOT emit `u-boot-sm7150-xiaomi-sweet.img`.** But **U-Boot's own pinned `build-images.yml` does**, independent of `scripts/build-all.sh`.
- **Reproducible read-only?** PASS-source: can reproduce reference recipe with **same pinned `f8c04469`**, same `qcom_defconfig qcom-phone.config tauchgang.config`,`CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`,`O=.output`,aarch64 toolchain, `osm0sis/mkbootimg`, `u-boot-nodtb.bin`,`*.dtb`,`gzip`,`cat`, exact `mkbootimg` flags; output name `u-boot.img` (release rename `u-boot-sm7150-xiaomi-sweet.img`). **Not executed (read-only); no byte-equality claim**; toolchain version, `gzip` mtime/FNAME byte-identicalness, mkbootimg revision, release commit, `CONFIG_*` generated diffs UNPROVEN. **No pin change; no patch; no `tauchang`→`tauchgang` rename of pin; no `sweet_defconfig`.** (MAP-UBOOT-02 `tauchang` literal-mismatch noted; here correct name shown.)

## 6. ABL requirements, AVB, partition, header differences

STATUS: source+reference PASS; **device/sweet ABL UNPROVEN**; no claim runtime.

- **ABL→U-Boot**: proprietary Xiaomi ABL; no sweet ABL source; must load Android-boot-wrapped U-Boot; exact accepted `header_version`(v0 reference),`page_size`,`kernel_addr`,`tags`,`cmdline`,partition; **UNPROVEN device**, but reference+recipe+`CONFIG_ANDROID_BOOT_IMAGE` strong. `CONFIG_ANDROID_BOOT_IMAGE=y`≠ABL contract; raw `u-boot.bin`→ABL UNPROVEN; `u-boot.efi`→ABL UNPROVEN; `CONFIG_EFI*`→ABL UNPROVEN.
- **Header differences**: v0 (reference,recipe; no `header_size`,`dtb`,`recovery_dtbo`,`VNDRBOOT`); v1 (`recovery_dtbo_*`,`header_size`); v2 (`dtb_size`,`dtb_addr`; **old `~/ut-sweet-device-push@d7ec44a` `make_bootimg.py`+mkbootimg header v2**, `STAGE-B1`, not current `build-all.sh`, not reference); v3/v4 (`andr_boot_img_hdr_v3`,`signature_size`,separate `VNDRBOOT` vendor_boot); GKI `VNDRBOOT`,`BOOTCONFIG`. **Sweet uses v0 reference; device re-check UNPROVEN.** `ANDR_BOOT_ARGS_SIZE`512+`EXTRA`1024,page-align; `kernel` size/offset; appended DTB inside `kernel` for v0 recipe (not `dtb_*` v2 field!). `kernel_size=620561`,padded; v0 `dtb` not separate header field.
- **Partition**: `boot` (ABL `boot` partition); reference flash `boot`; **not `cache`/ESP/userdata**; `VNDRBOOT` vendor_boot not used here; `boot` vs `init_boot`/`vendor_boot` UNPROVEN-device. pmOS `cache`=ESP reference separate. **No Native LP/UTROOT change.** `preboot=scsi scan...`,`part start scsi 0 userdata`,`blkmap` qcom-phone.env + `bootcmd=bootefi bootmgr` = **U-Boot runtime AFTER ABL**, not ABL packaging; UTROOT untouched.
- **AVB**: ABL may require `vbmeta`,`dm-verity`,`avbtool`,`vbmeta_*`,`boot` signed,`ANDROID_VERITY`,`fec`,`CONFIG_AVB`,`libavb`; reference `mkbootimg` does NOT sign; `os_version=0`; no `vbmeta` in image; `STAGE-B1` AVB not proven; sweet ABL AVB policy UNPROVEN. `CONFIG_ANDROID_BOOT_IMAGE_IGNORE_BLOB_ADDR`≠AVB. no claim.
- **Possible header diffs**: v2 old project ref vs v0 reference; `header_version`,`page_size`,`kernel_addr`,`kernel_size`,padded vs unpadded, appended-DTB-vs-`dtb_*`,`cmdline` content,`os_version`,`name`,`id`,`ramdisk`,`second`,`recovery_dtbo`,`tags`,`header_size`,`dtb_addr`,AVB. `STAGE-B1`,`MAP-UBOOT-02`,`U/include/android_image.h`.

## 7. Requirement answers
1 byte-level reference `u-boot-sm7150-xiaomi-sweet.img`: PASS (found read-only download; parsed; size 626688 sha256 `56ee9de8…f1`); not originally in repo; release `2025-12-02`.
2 header v0,page4096,kernel_size 620561,kernel_off4096(1 page),kernel_addr0x8000,ramdisk0,second0,tags0x100,appended DTB `d0 0d fe ed` totalsize95440 inside kernel,gzip member525121,page-padded→total626688; exact detail §1-§3; sweet device UNPROVEN-runtime.
3 kernel payload gzip raw U-Boot + appended sweet DTB (`gzip u-boot-nodtb.bin`+`cat ...dtb`; gzip FNAME `u-boot`,CM8; raw U-Boot len1262344; `ARMd`; not raw `u-boot.bin`,not FIT,not Android kernel): PASS byte-level.
4 recipe `U/.github/workflows/build-images.yml`; `mkbootimg` osm0sis; `tauchgang`; `qcom_defconfig qcom-phone.config tauchgang.config`; `CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet`; `O=.output`; `u-boot-nodtb.bin`,`.dtb`,`uboot-dtb`; exact flags; output `u-boot.img`/released `u-boot-sm7150-xiaomi-sweet.img`. pmOS local checkouts lack `u-boot-sm7150*`; pmOS reference cited not proven; `STAGE-B1`.
5 match pinned `f8c04469` output `u-boot-nodtb.bin`+`sm7150-xiaomi-sweet.dtb`→wrapper; our `scripts/build-all.sh` raw `u-boot.bin` only; `CONFIG_ANDROID_BOOT_IMAGE*`; can reproduce source-level without pin change; not built; project doesn't emit `.img`.
6 ABL `ANDROID!`v0 reference; partition `boot`; AVB unproven; `CMD_ABOOTIMG` not set/`BOOTMETH_ANDROID` not set irrelevant ABL→U-Boot; `ANDROID_BOOT_IMAGE` reading separate; header diffs §6; UNPROVEN device.
7 reproducible pinned: PASS-source recipe; not executed; no byte-equality; no pin change.
8 image/source missing → UNPROVEN; nothing guessed.

## Blockers / UNPROVEN (no guessing, read-only)
**PASS:** image found read-only+byte-parsed; header v0/params measured; gzip-U-Boot+DTB proven; recipe in pinned `.github/workflows/build-images.yml`; `mkbootimg` command exact; `tauchgang`; `ANDROID_BOOT_IMAGE*`; reference pin `f8c04469`. **FAIL:** project `scripts/build-all.sh` doesn't emit `.img`; literal `tauchang`≠`tauchgang`; reference not originally local. **UNPROVEN:** no rebuild (forbidden); mkbootimg not installed/run; exact released-image commit; byte-equality reproducible; toolchain/gzip/mkbootimg revision; pmOS local recipe; sweet ABL source; ABL runtime; exact device `kernel_addr/page_size/header_version` (v0 measured in reference); which DTB runtime; AVB; partition `boot` vs others; no device test. **Not touching kernel/initramfs/ESP/UTROOT/Native LP/HALIUM; no `mknod`/`mkfs`.** Read-only; pin `sm7150-mainline/u-boot@f8c04469…@tauchgang` unchanged; no edit/patch/build/workflow/commit/push/device. Stopped after report.
