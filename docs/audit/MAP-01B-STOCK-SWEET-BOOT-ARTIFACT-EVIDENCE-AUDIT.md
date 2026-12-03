# MAP-01B — Stock Sweet Boot Artifact Evidence Audit

Device: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model M2101K6G, Qualcomm SM7150 (SDMMAGPIE, msm-id 365 / 0x16d).
Scope: strictly READ-ONLY. No flashing, no reboot, no block-device reads, no dd, no partition writes, no image/DTB/DTBO/AVB/kernel/initramfs modification, no new builds, no clones, no downloads, no git commits/pushes, no repository file changes. Only tool outputs were written to a scratch dir outside the repository; this report is the only new file. MAP-02 and STAGE B.3 not started.

Evidence classifications: **VERIFIED** (direct byte-level or source-level evidence), **PARTIAL** (evidence exists but does not establish the whole claim), **UNPROVEN** (required evidence missing), **BLOCKED** (concrete incompatibility established).

## 1. Executive summary

- One stock Android boot image is available and byte-verified: `/sdcard/KOS-DIAG/boot-current.img`, size 134,217,728 bytes, SHA256 `480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`. It is a valid Android boot image **header version 2**, page size 4096, kernel **gzip-compressed Linux 4.14.190-perf** (downstream Qualcomm), gzip ramdisk, **no second stage**, and a **3,276,863-byte appended DTB** (16 concatenated FDTs) plus an **appended, UNSIGNED vbmeta** (`AVBf` footer v1.0, Algorithm `NONE`).
- A byte-identical copy exists at `/sdcard/KOS-DIAG/boot-miui-backup.img` (same SHA256).
- Stock DTBO partition image available: `/sdcard/KOS-DIAG/dtbo-current.img`, size 33,554,432 bytes, SHA256 `b98c2ed6cc1a0fd0e6e2885d87f0dd7814a3d76fb822904b8f23619963d0e7b8`. Valid big-endian Android DT table `0xd7b7ab1e`, **40 entries**, total 7,078,877 bytes, no board-id/revision (all zero), appended vbmeta `Algorithm NONE`, **dtbo hash digest VERIFIES** against sha256(salt‖image[0:total_size]). Entry **34** is sweet-specific (`model="SWEET"`, `qcom,msm-id=<365 0>`, `qcom,board-id=<46 0>`, compatible `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`, Xiaomi k6 panel `qcom,mdss_dsi_k6_38_0c_0a_fhd_dsc_video`).
- `/sdcard/KOS-DIAG/interstellar-dtbo.img` (214,706 bytes, SHA256 `41702988c10c8766b4f43f84b5e008faabce658bd0536d8db43812eb1af45dca`) is a separate third-party DTBO, not stock sweet evidence.
- A repository-generated dry-run `work/dryrun/boot.img` (16,384 bytes) exists; it is **not** a stock artifact.
- **vendor_boot.img: UNPROVEN. init_boot.img: UNPROVEN. standalone vbmeta.img / vbmeta_system.img: UNPROVEN.** No such files exist in the repo, `/sdcard/KOS-DIAG`, or known diagnostic dirs; nothing was downloaded or dumped from block devices. (Prior in-repo audit docs quote read-only partition reads of `vbmeta`/`vbmeta_system`/`vbmeta_vendor` performed in earlier sessions; under this audit's scope those are cited documents, not re-verified artifacts — classified PARTIAL.)
- sweet's native stock chain proven by artifacts: **ABL → boot (Android v2, 4.14.190-perf kernel + gzip ramdisk + appended DTB) with applied DTBO partition overlays, AVB appended/embedded vbmeta**; **no vendor_boot, no init_boot** components are evidenced. Direct ABL behavior itself is **UNPROVEN** (no sweet-specific ABL source, no bootloader logs).
- Proposed Ubuntu Touch kernel (mainline sm7150-mainline, kernel v7.2 `fd78d179…`, release `7.1.0-sm7150+`, LLVM 18.1.3) + UT initramfs in stock header-v2 `boot.img`: repo-level **PARTIAL** (format/size/pins match; prior repo audit `docs/audits/AVB_BOOT_AUDIT.md` says structurally ready but AVB/DTBO risks), but **acceptance by the stock sweet boot chain: UNPROVEN**. Nothing here is BLOCKED.

## 2. Artifact inventory

| Artifact | Path | Size | SHA256 | Status |
|---|---|---|---|---|
| stock boot.img | /sdcard/KOS-DIAG/boot-current.img | 134,217,728 | 480282ad…c522 | VERIFIED |
| stock boot backup | /sdcard/KOS-DIAG/boot-miui-backup.img | 134,217,728 | 480282ad…c522 | VERIFIED (identical) |
| stock dtbo.img | /sdcard/KOS-DIAG/dtbo-current.img | 33,554,432 | b98c2ed6…0e7b8 | VERIFIED |
| third-party dtbo | /sdcard/KOS-DIAG/interstellar-dtbo.img | 214,706 | 41702988…ca…45dca | VERIFIED file; not stock |
| dry-run boot.img | ut-sweet-device-push/work/dryrun/boot.img | 16,384 | aabbec7e…443 | VERIFIED file; not stock |
| dry-run DTB | ut-sweet-device-push/work/dryrun/dtb | — | — | repo material, not stock |
| extracted DTBs (scratch) | unpack_bootimg output + split FDTs | 3,276,863 total / 16 FDTs | — | derived read-only, outside repo |
| vendor_boot.img | — | — | — | UNPROVEN |
| init_boot.img | — | — | — | UNPROVEN |
| vbmeta.img | — | — | — | UNPROVEN (only embedded vbmeta in boot/dtbo) |
| vbmeta_system.img | — | — | — | UNPROVEN (cited only in prior audit docs) |
| GPT partition map | — | — | — | UNPROVEN (no local map; block devices not read) |

## 3. Byte-level boot.img analysis (boot-current.img)

Verified with a Python byte parser **and** `unpack_bootimg` (already installed); original file unmodified.

- Magic: `ANDROID!` (`41 4e 44 52 4f 49 44 21`). Header **version 2** (offset 40 = 2; not merely inferred from prior reports). header_size=1660. page_size=4096.
- kernel_size=18,156,950; kernel_addr=0x8000; kernel offset=4096 (page 1); kernel end 18,161,664; kernel blob is gzip (`1f 8b 08`), decompresses to 44,435,472 bytes, `Linux version 4.14.190-perf-g019d15b3d168`, clang-built; **not** the proposed 7.x kernel.
- ramdisk_size=871,576; ramdisk_addr=0x10000000; ramdisk offset=18,161,664; gzip-compressed; ends 19,034,112.
- second_size=0; second_addr=0x0; second-stage absent; second_off N/A.
- tags_addr=0x100. os_version=0x1a000172 → Android 13.0.0, patch level 2023-02; name=""; recovery_dtbo_size=0; recovery_dtbo_offset=0.
- DTB (header v2 field): dtb_size=3,276,863; dtb_addr=0x1f00000; dtb offset=19,034,112; first FDT magic `d0 0d fe ed`; **16 concatenated FDTs**; base DTBs are Qualcomm reference variants, notably `SDMMAGPIE SoC` msm-id=365 rev 0 board-id=0; **no `sweet`/`k6` strings and no root `qcom,msm-id`=sweet/board-id=46 in base DTB** — sweet identity arrives via DTBO overlay (see §6). Stock base DTB `compatible` roots include `qcom,sdmmagpie`, `qcom,apq8016-sbc`, etc.
- cmdline (header): `androidboot.hardware=qcom androidboot.memcg=1 lpm_levels.sleep_disabled=1 video=vfb:640x400,bpp=32,memsize=3072000 msm_rtb.filter=0x237 service_locator.enable=1 swiotlb=1 androidboot.usbcontroller=a600000.dwc3 loop.max_part=7 buildvariant=user`; extra_cmdline empty.
- File occupies a 128 MiB partition image; used bytes ~19.03 MiB + DTB + AVB; AVB footer at len-64.
- Tools used read-only: `unpack_bootimg`, `dtc`, `fdtget`, `avbtool info_image`, Python. Extraction went to scratch `/data/data/com.termux/files/usr/tmp/opencode/map01b`, not into the repo; original untouched.

## 4. vendor_boot analysis

**UNPROVEN.** No vendor_boot.img in repo, `/sdcard/KOS-DIAG`, known diagnostic dirs, or scratch. No header version, ramdisk fragments, DTB storage, or bootconfig can be inspected. Since stock `boot.img` itself carries ramdisk + DTB and no artifact references vendor_boot, evidence indicates sweet's stock chain does not require a separate vendor_boot, but that is inference, not byte proof. sweet vendor_boot architecture: UNPROVEN.

## 5. init_boot analysis

**UNPROVEN.** No init_boot.img anywhere local. Stock ramdisk (871,576 bytes gzip, inside boot.img) plays the initramfs role; nothing suggests a separate init_boot partition component. Whether stock sweet has an init_boot partition at all: UNPROVEN (no GPT).

## 6. DTBO analysis (dtbo-current.img)

- Android DT table: magic `0xd7b7ab1e`, **big-endian** fields; total_size=7,078,877; header_size=32; dt_entry_size=32; **dt_entry_count=40**; dt_entries_offset=32; page_size=4096; version=0; partition image 32 MiB padded; appended vbmeta (`AVBf`, hash descriptor `dtbo`, sha256, salt e720fdba…, digest 1cc3dfe2…, fingerprint `Redmi/sweet_id/sweet:13/RKQ1.210614.002/V14.0.2.0.TKFIDXM`).
- **DTBO digest VERIFIED**: sha256(salt‖image[0:7078877]) == claimed digest.
- Board ID / revision: **all 40 entries have id=0, rev=0, custom=0**. No per-entry board matching data in the table itself.
- Compatibles: reference Qualcomm boards (sdmmagpie atp/idp/qrd etc.) + Xiaomi k6 variants; sweet-specific **entry 34**: `model="SWEET"`, `qcom,msm-id=<365 0>`, `qcom,board-id=<46 0>`, compatible `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`, Xiaomi k6 38 0c 0a fhd dsc video panel. Panel overlays include Xiaomi f4/k6 panels.
- Selection relationship: DTBO overlays are applied on top of the base DTB (here SDMMAGPIE reference) whose `qcom,msm-id`/`qcom,board-id` match; overlay targets are label/fixup-based; actual selection index at runtime (`dtbo_idx`) cannot be verified here. In-repo audit `docs/audits/AVB_DTBO_FOLLOWUP.md` (citing earlier read-only sessions) reports `ro.boot.dtbo_idx=0` on the running device, but note **this stock sweet DTBO has 40 entries**; that citation likely refers to a different (1-entry) DTBO image; inconsistency flagged, classified PARTIAL. Also cited there: overlay targets `qcom,sdmmagpie`/`__symbols__`, `fdtoverlay` `FDT_ERR_BADOVERLAY` against a mainline UT DTB — relevant to UT, not stock.
- Whether evidence identifies actual sweet board config: **PARTIAL/VERIFIED for DTBO contents** (entry 34 = SWEET, board-id 46, msm-id 365, k6 panel); **UNPROVEN that stock ABL actually applied entry 34 to this device's base DTB** (no bootloader log; runtime dtbo_idx not re-checked under this audit's no-block-device rule).

## 7. VBMeta and AVB analysis

Three distinct layers, do not conflate:

1. **Source-level AVB support**: repo `docs/audits/AVB_BOOT_AUDIT.md`, `AVB_DTBO_FOLLOWUP.md`, `AVB_FOOTER_TERMUX_WRITE.md`, `AVB_BOOT_AUDIT` cite AOSP libavb/AVB, `avbtool`, `vbmeta`, chained `vbmeta_system`, `veritymode=enforcing`, `verifiedbootstate=orange`, `flash.locked=0`, `Flags=0`. No sweet-specific ABL/AVB source in this repo. `avbtool 1.1.0/1.2.0` installed locally. Source support: VERIFIED for tooling; sweet-ABL behavior: UNPROVEN.
2. **Artifact-level AVB metadata** (byte-verified here):
   - boot-current.img: `AVBf` footer v1.0 at offset len-64; original_image_size=22,315,008; vbmeta_offset=22,315,008; vbmeta_size=896; min libavb 1.0; header 256 + auth 0 + aux 640; **Algorithm NONE** (unsigned); **rollback_index=0**; rollback_index_location=0; **Flags=0**; release `avbtool 1.1.0`; Hash descriptor `boot`, sha256, image_size=22,257,664, salt a31734c3…, digest 8178fa32…; props fingerprint `Redmi/sweet_id/sweet:13/RKQ1.210614.002/V14.0.2.0.TKFIDXM`, os_version 13, security_patch 2023-02-01.
   - **boot digest NOT reproducible**: sha256(salt‖boot[0:22257664])=f491a9a7…, salt‖[0:22315008]=c43410ad…, salt‖[0:134217664]=964d3adc… ≠ 8178fa32… (matches independent prior audit finding). Structure VERIFIED; digest match **BLOCKED/mismatch** at artifact level.
   - dtbo-current.img: `AVBf` v1.0; vbmeta_size=640; auth 0; **Algorithm NONE**; rollback_index=0; Flags=0; hash `dtbo` sha256; **digest VERIFIED**; fingerprint same stock ROM.
   - **No chain-partition descriptors** in either artifact (only Hash + Prop). No authentication descriptors (auth block = 0; algorithm NONE ⇒ no signature/public key). No standalone vbmeta.img; **public key metadata: UNPROVEN** at artifact level; in-repo docs cite chaining to `vbmeta_system` from the vbmeta partition (not re-verified): PARTIAL.
   - **Rollback index**: fields exist and are 0; no rollback policy data; actual device rollback state UNPROVEN.
3. **Actual device verification behavior**: UNPROVEN. No sweet ABL source, no bootloader logs, no getvar output in this audit. Prior in-repo docs report orange/unlocked (`verifiedbootstate=orange`, `flash.locked=0`) from earlier read-only sessions — cited, not re-proven; even then `veritymode=enforcing`/`Flags=0` ≠ proof bootloader rejects bad images. Do not infer bypass; no AVB modification attempted.

AVB-authenticated components: `boot` (hash descriptor, digest mismatch on this image) and `dtbo` (hash descriptor, digest verified); other partitions per earlier docs only (PARTIAL). Whether ABL enforces any of it on this device: UNPROVEN.

## 8. Partition relationship

No local GPT/partition map, no `fstab`, no `lpmake` output, no block-device access. From artifact bytes + in-repo docs (`docs/00-KEBIJAKAN-TIDAK-FLASH.md`, `docs/audits/*` citing read-only listings):

| Partition | Type | Evidence here | Status |
|---|---|---|---|
| boot | physical GPT | 128 MiB image byte-read; Android v2 + AVB; pins say UT build target BOOT_PARTITION_SIZE=100,663,296 (≠ stock 134,217,728 image) | PARTIAL |
| vendor_boot | physical GPT | none | UNPROVEN |
| init_boot | physical GPT | none | UNPROVEN |
| dtbo | physical GPT | 32 MiB image byte-read | PARTIAL |
| vbmeta | physical GPT | no standalone image; embedded vbmeta only; prior docs cite a vbmeta partition | UNPROVEN/PARTIAL |
| super | physical GPT container | no map; logical partitions inside not enumerable | UNPROVEN |
| userdata | physical GPT | none | UNPROVEN |
| metadata | physical GPT | none | UNPROVEN |
| system/vendor/product/odm etc. (logical, dynamic, inside super) | logical dynamic | not enumerable without reading super | UNPROVEN |

Physical GPT vs logical dynamic distinction: **cannot be established from local evidence alone**; `super` logical membership UNPROVEN. No partition sizes assumed beyond image file sizes.

## 9. ABL handoff evidence

No sweet-specific ABL/bootloader source or binary in repo or diagnostic dirs; no ABL logs; no fastboot transcripts captured in this audit. Therefore **direct ABL behavior on sweet is UNPROVEN**; classify every specific below as source-level/inference unless marked VERIFIED:

- Expected boot image format: Android boot image **v2**, page 4096, magic `ANDROID!`; kernel/ramdisk/DTB field layout per header; **VERIFIED from stock artifact bytes**; that ABL *requires* v2 on sweet: inference/PARTIAL. Pinned `BOOT_HEADER_VERSION=2`, addrs matching stock (`BOOT_KERNEL_ADDR=0x8000`, `BOOT_RAMDISK_ADDR=0x10000000`, `BOOT_SECOND_ADDR=0x0`, `BOOT_TAGS_ADDR=0x100`, `BOOT_DTB_ADDR=0x1f00000`, `BOOT_OS_VERSION=13.0.0-2023-02`) in `configs/pins.env`, aligned with stock bytes: VERIFIED config + stock bytes; actual ABL consumption: UNPROVEN.
- Components loaded: kernel, ramdisk, appended DTB; no second-stage; no separate vendor_boot/init_boot evidence; no ABL source to confirm loader sequence.
- DTB/DTBO selection: base DTB (SDMMAGPIE reference, `qcom,msm-id`=365/`qcom,board-id`=0) + DTBO partition applied on `qcom,msm-id`/`qcom,board-id` match; sweet-specific overlay = DTBO entry 34 (board-id 46); runtime `dtbo_idx` selection mechanism UNPROVEN; stock overlay symbol matching against stock base DTB not re-tested (and prior repo notes show `__symbols__` concerns for *mainline* DTB, PARTIAL).
- Boot arguments: header `cmdline` + `extra_cmdline`; stock cmdline listed in §3; ABL may append its own `androidboot.*` args at runtime — UNPROVEN.
- AVB verification applies: artifact-level vbmeta present (`boot`, `dtbo`, unsigned `NONE`, rollback 0); enforcement on sweet UNPROVEN; no AVB bypass attempted.
- In-repo `docs/audits/PMOS_UBOOT_BOOTCHAIN_AUDIT.md` / `PMOS_SWEET_BASELINE_MIGRATION.md` discuss a postmarketOS `ABL → U-Boot → systemd-boot` design pinned U-Boot `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`; explicitly **not proof sweet's stock ABL runs U-Boot**. Stock artifact here boots a 4.14.190-perf Android kernel directly. U-Boot chain: UNPROVEN for stock sweet.

## 10. Pin preservation (read-only verification; no changes)

- Kernel v7.2: `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` — VERIFIED `KERNEL_REF`/`KERNEL_COMMIT` in `configs/pins.env`. Pin `fd78d179…` preserved.
- Config SHA256: `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` — VERIFIED `KERNEL_BASE_CONFIG_SHA256`, file `configs/kernel/sm7150-ut-v7.2.config`. (Not recomputed against external source; repo-pinned value confirmed.)
- LLVM 18.1.3 — VERIFIED `KERNEL_COMPILER_VERSION=18.1.3` in `configs/pins.env`, `LLVM_TARGET_VERSION: 18.1.3` + clang/lld 18.1.3 checks in `.github/workflows/build-mainline.yml`. (`KERNEL_COMPILER_SUFFIX=-18`.)
- Localversion `7.1.0-sm7150+` — VERIFIED `KERNEL_RELEASE` in `configs/pins.env`, `EXPECTED_KERNEL_RELEASE`/`KERNEL_RELEASE` in workflows. Note stock artifact kernel is 4.14.190-perf; this pin concerns the proposed UT kernel, not stock.
- U-Boot `f8c04469…` — VERIFIED full `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`, branch `tauchgang`, in `docs/audits/PMOS_SWEET_BASELINE_MIGRATION.md` / `PMOS_UBOOT_BOOTCHAIN_AUDIT.md`; `configs/pins.env` has no U-Boot pin.
- systemd `db11bab…` — **not found** in this repo snapshot (`configs/pins.env`, docs, `git grep`); classified UNPROVEN here; **no pin created or changed**.
- No pin changes made; repo untouched (git status clean apart from nothing; no writes).

## 11. Evidence references

- Byte analysis: `/sdcard/KOS-DIAG/boot-current.img`, `/sdcard/KOS-DIAG/boot-miui-backup.img`, `/sdcard/KOS-DIAG/dtbo-current.img`, `/sdcard/KOS-DIAG/interstellar-dtbo.img`.
- Tools (read-only): `unpack_bootimg`, `dtc`, `fdtget`, `avbtool info_image`, `sha256sum`, `stat`, Python `struct`/`gzip`/`hashlib`; scratch outputs in `/data/data/com.termux/files/usr/tmp/opencode/map01b` (outside repo).
- Repo docs cited as source-level evidence (not re-run): `docs/audits/AVB_BOOT_AUDIT.md`, `AVB_DTBO_FOLLOWUP.md`, `AVB_FOOTER_TERMUX_WRITE.md`, `DTBO_COMPATIBILITY_COMPLETION.md`, `DTBO_FDTOOLVERLAY_CLARIFICATION.md`, `PMOS_UBOOT_BOOTCHAIN_AUDIT.md`, `PMOS_SWEET_BASELINE_MIGRATION.md`, `FASTBOOT_BOOT_SUPPORT.md`, `docs/00-KEBIJAKAN-TIDAK-FLASH.md`, `configs/pins.env`, `.github/workflows/build-mainline.yml`, `.github/workflows/build-kernel-v7.2.yml`. Note: those docs include earlier read-only block-device reads by other sessions; this audit did not repeat them.
- Caveat: repo docs reference other paths (e.g. `/storage/emulated/0/Download/boot_sweet.img`, `/dev/block/by-name/...`, other repo dirs `~/ut-sweet-device`, scratch artifact dirs) not present in this environment; those claims are cited as documentation, classified PARTIAL, and not re-verified.
- Missing (UNPROVEN): vendor_boot, init_boot, standalone vbmeta/vbmeta_system artifacts, sweet ABL source, GPT map, runtime logs.

## 12. VERIFIED / PARTIAL / UNPROVEN / BLOCKED matrix

| Claim | Status |
|---|---|
| boot-current.img exists; size 134,217,728; SHA256 480282ad…c522 | VERIFIED |
| boot magic ANDROID!; header v2; page 4096; header_size 1660 | VERIFIED (bytes + unpack_bootimg) |
| kernel 18,156,950 @0x8000 off 4096; gzip; Linux 4.14.190-perf; ramdisk 871,576 gzip @0x10000000 off 18,161,664; second=0; tags 0x100; dtb 3,276,863 @0x1f00000 off 19,034,112; recovery_dtbo=0; Android 13.0.0 / 2023-02; stock cmdline | VERIFIED |
| boot vbmeta appended; AVBf 1.0; auth 0; Algorithm NONE; rollback 0; Flags 0; hash `boot` sha256; digest 8178fa32… | VERIFIED structure |
| boot hash digest reproducible | BLOCKED (mismatch: f491a9a7…/c43410ad…/964d3adc… ≠ 8178fa32…) |
| DTBO format `0xd7b7ab1e` BE; 40 entries; ids/revs 0; total 7,078,877; 32MiB padded; SHA256 b98c2ed6…0e7b8 | VERIFIED |
| DTBO appended vbmeta; Algorithm NONE; auth 0; hash `dtbo` sha256; digest 1cc3dfe2…; rollback 0 | VERIFIED |
| DTBO digest reproducible | VERIFIED |
| sweet-specific overlay entry 34 `SWEET`, board-id 46, msm-id 365, k6 panel | VERIFIED (byte strings + dtc) |
| ABL applies DTBO entry to base DTB on stock sweet; dtbo_idx selection | UNPROVEN (partly cited PARTIAL from repo docs) |
| base DTB contains no sweet; sweet comes from DTBO; base = SDMMAGPIE ref msm-id 365 board-id 0 | VERIFIED bytes + inference; runtime merge UNPROVEN |
| stock kernel 4.14.190-perf Android downstream | VERIFIED (decompressed `Linux version` string) |
| proposed UT kernel 7.1.0-sm7150+/v7.2 fd78d179, LLVM 18.1.3, config c260b3af | VERIFIED repo pins (stock artifact is NOT this kernel) |
| stock native chain = ABL→boot(v2,4.14.190,ramdisk,DTB)+DTBO, AVB appended | PARTIAL (artifacts prove components; ABL sequencing UNPROVEN) |
| vendor_boot / init_boot parts | UNPROVEN |
| standalone vbmeta artifact; public key; chain descriptors (artifact level); systemd pin db11bab… | UNPROVEN |
| vbmeta chaining to vbmeta_system; orange/unlocked; veritymode enforcing; dtbo_idx=0 | PARTIAL (cited docs; not re-proven) |
| actual device AVB enforcement; rollback policy | UNPROVEN |
| partition sizes/types for super/userdata/metadata/vbmeta; physical-vs-logical map | UNPROVEN |
| sweet-specific ABL source; direct ABL behavior VERIFIED | UNPROVEN (never claimed) |
| any BLOCKED incompatibility (other than boot digest mismatch) | none established |

## 13. Remaining blockers

1. **boot hash digest mismatch** (BLOCKED at artifact level): claimed `boot` digest not reproducible from this image; actual device impact UNPROVEN (unsigned `NONE` algorithm + unknown enforcement).
2. **No sweet-specific ABL source/binary or bootloader logs**: cannot verify DTB/DTBO selection, cmdline additions, AVB enforcement, or U-Boot-vs-direct-kernel handoff (all UNPROVEN).
3. **Missing artifacts**: vendor_boot, init_boot, standalone vbmeta/vbmeta_system, GPT map, super logical map, runtime dtbo_idx (UNPROVEN).
4. **AVB layer confusion risk**: Algorithm `NONE`, auth block 0, rollback 0 on this image ≠ device unlocked/orange ≠ enforcement state; orange/unlocked citations are from other sessions' docs.
5. **UT vs stock kernel**: proposed mainline 7.2/7.1.0-sm7150+ vs stock 4.14.190-perf; DTBO overlay targeting (`__symbols__`, label fixups) vs mainline DTB compatibility is not established for stock chain (prior repo notes PARTIAL for mainline case).
6. **systemd pin** `db11bab…` not present in repo snapshot (UNPROVEN); no pin verification possible, no change made.
7. **DTBO dtbo_idx conflict**: repo docs cite `dtbo_idx=0` for a 1-entry DTBO; stock sweet DTBO here has 40 entries; not reconciled (PARTIAL).

## A. What exact boot artifacts are available and verified?

- `/sdcard/KOS-DIAG/boot-current.img` — stock Android v2 boot image, 134,217,728 B, SHA256 `480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`, `ANDROID!`, hv2, page 4096, kernel 18,156,950 gzip Linux 4.14.190-perf, ramdisk 871,576 gzip, no second, DTB 3,276,863 (16 FDTs) @0x1f00000, appended unsigned vbmeta; plus identical copy `/sdcard/KOS-DIAG/boot-miui-backup.img`. **VERIFIED.**
- `/sdcard/KOS-DIAG/dtbo-current.img` — stock DTBO, 33,554,432 B, SHA256 `b98c2ed6cc1a0fd0e6e2885d87f0dd7814a3d76fb822904b8f23619963d0e7b8`, `0xd7b7ab1e`, 40 entries, sweet entry 34, appended unsigned vbmeta with **verified** dtbo hash; **VERIFIED.**
- NOT available: vendor_boot, init_boot, standalone vbmeta/vbmeta_system artifacts (UNPROVEN). `interstellar-dtbo.img` and `work/dryrun/boot.img` verified as files but are not stock.

## B. What does the available evidence prove about sweet's native Android boot chain?

**PARTIAL.** Byte-verified: stock boot is Android **v2**, page 4096, downstream **4.14.190-perf** kernel + gzip ramdisk + appended DTB, Android 13.0.0/2023-02, stock Qualcomm cmdline; stock DTBO 40-entry sweet-capable overlay set with sweet entry 34; appended **unsigned** AVB vbmeta on boot and dtbo (`boot` digest mismatching; `dtbo` digest verified); no vendor_boot/init_boot artifacts. **UNPROVEN:** actual ABL sequencing/logs, DTBO apply selection at runtime, device AVB enforcement/key, physical partition layout, sweet-specific ABL source. Nothing BLOCKED for stock itself.

## C. Can we establish that the stock boot chain accepts the proposed Ubuntu Touch kernel and initramfs?

**UNPROVEN.** Not VERIFIED and not BLOCKED. Facts going in the "possible" direction: proposed UT artifacts use the same Android v2 header, page 4096, identical load addresses (pinned in `configs/pins.env`), kernel/ramdisk/DTB sizes far below stock partition size, and a repo-level prior audit (`docs/audits/AVB_BOOT_AUDIT.md`, not re-run here) calls a UT `boot.img` structurally ready. Against: proposed kernel is mainline 7.x vs stock 4.14.190-perf; UT DTB differs from stock; stock DTBO overlays target `qcom,sdmmagpie`/`__symbols__` labels not present in mainline DTB (FDT_ERR_BADOVERLAY in cited docs); AVB `boot` digest would not match stock vbmeta for a modified image; actual ABL/AVB enforcement and DTBO application on sweet are unproven; nothing in this read-only audit can test booting. Answer: **UNPROVEN** (partial structural compatibility at repo level; acceptance not established). Not BLOCKED, since no concrete incompatibility against the proposed artifacts was established in this audit; not VERIFIED, since no sweet-ABL evidence or boot test exists.

STOP. No MAP-02, no STAGE B.3, no modifications.
