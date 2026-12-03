# MAP-01D — Audit Lanjutan Bootchain Sweet (READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150 (`qcom,sdmmagpie`, msm-id 365, board-id 46 pada hardware/docs).
Semua laporan dalam **bahasa Indonesia**; nama teknis/path/identifier/kode dipertahankan. Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED**. **Sumber source-level tidak pernah disebut bukti runtime.**

## 1. Ringkasan eksekutif

- **Investigasi A (FDT #11 ↔ DTBO entry 34): PARTIAL.** FDT #11 stock = `qcom,sdmmagpie`, msm-id `<365 0>`, board-id `<0 0>`, dtc-valid; entry34 DTBO = `SWEET`, msm-id `<365 0>`, board-id `<46 0>`, kompatibel `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`, 493 `fragment@`, `__fixups__`+`__local_fixups__`. Kecocokan **metadata + kandidat overlay** secara struktural ada; **pemilihan & penerapan oleh ABL sweet runtime UNPROVEN**. Terpisah: artefak kernel v7.2 `sm7150-xiaomi-sweet.dtb` memiliki `xiaomi,sweet`,`qcom,sm7150`,msm-id 365,board-id 46, tetapi **tidak `__symbols__`**, dan ini bukan bukti stok ABL memilihnya.
- **Investigasi B (`DtboNeed`, `dtbo_idx`): PARTIAL.** Arti fungsi dipastikan dari implementasi **generic Qualcomm EDK2 ABL** yang dikutip di dokumen lokal (`docs/audits/DTBO_COMPATIBILITY_COMPLETION.md`), **bukan** source ABL `sweet`. `DtboNeed=TRUE` default; `DtboNeed=FALSE` hanya saat `CheckAllBitsSet(CurDtbInfo.DtMatchVal)` "exact DTB match" → `ApplyOverlay` dilewati; `GetDtboIdx()` mengembalikan `DtboIdx`; `DtboIdx=DtboCount` bila `DtboNeed=FALSE`; `androidboot.dtbo_idx=<GetDtboIdx()>`; `androidboot.dtbo_idx=x,y,z` zero-based indeks DTO yang **benar-benar diterapkan**; `dtbo_idx=0` bukan bukti entry34; **sweet ABL memakai implementasi ini: UNPROVEN**.
- **Investigasi C (AVB boot hash mismatch): BLOCKED.** Fakta byte-level konsisten; penyebab **tidak dapat dibuktikan**; **tidak** menebak, **tidak** mengubah metadata, **tidak** memaksakan kecocokan. Algorithm `NONE` **bukan** bukti AVB valid; **tidak** menyatakan AVB device-level valid.
- **Investigasi D (Android boot image v2 + kernel v7.2): PARTIAL, runtime UNPROVEN.** Format v2 & payload kernel raw `Image`/gzip + external DTB + ramdisk dikenal; artefak v7.2 **ada**: `Image`,`vmlinuz`,`vmlinuz.efi`,`sm7150-xiaomi-sweet.dtb`,`Image` ARM64, `7.1.0-sm7150+`, clang 18.1.3; `vmlinuz.efi` PE/EFI **bukan** payload Android langsung; UT ramdisk `ci-rd.cpio`/rebuilt initramfs PARTIAL; **jalur `ABL→Android boot.img→Kernel→Initramfs→Rootfs` kernel v7.2: UNPROVEN, tidak BLOCKED konkret** (kecuali blocker AVB artifact-level §9). Tidak melakukan konversi/build/repack.

## 2. Ruang lingkup & batasan audit

READ-ONLY. Dilarang & dipatuhi: mengubah file repository; kernel/`.config`/pin/toolchain; build/workflow; flash/reboot/uji boot; baca/tulis block partition; `dd`; mengubah `boot.img`/`dtbo.img`/AVB/DTB/DTBO; image repack/konversi; clone/download; commit/push; MAP-02/MAP-01E/B.3. Sumber: baseline MAP-01B & MAP-01C (`~/MAP-01B…`,`~/MAP-01C…`), MAP-01A (`~/MAP-01A…`, catatan runtime tetap diperlakukan UNPROVEN), artefak read-only, source lokal. Scratch tidak dipakai menulis repo. `git status` clean. Satu-satunya file baru: laporan ini di luar repo.

## 3. Baseline & pin (diperiksa ulang, tak diubah)

- Kernel v7.2 commit `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` (`configs/pins.env KERNEL_REF`; `~/ut-sweet-kernel/v7.2-src` @ commit; Makefile `VERSION=7 PATCHLEVEL=1 SUBLEVEL=0`, release `7.1.0-sm7150+`, dir `modules/7.1.0-sm7150+`). VERIFIED.
- Kernel config SHA256 `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527` (`KERNEL_BASE_CONFIG_SHA256`; recomputed `sha256sum configs/kernel/sm7150-ut-v7.2.config`; artefak `config-used.config`/`config-hash.txt`). VERIFIED. Tidak diubah.
- LLVM `18.1.3` (`KERNEL_COMPILER_VERSION`; `clang version 18.1.3` workflow & `artifacts/compiler-version.txt` `Ubuntu clang version 18.1.3`; suffix `-18`). VERIFIED. Tidak diganti.
- Kernel localversion `7.1.0-sm7150+`. VERIFIED.
- U-Boot `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd` (`docs/audits/PMOS_SWEET_BASELINE_MIGRATION.md`, `PMOS_UBOOT_BOOTCHAIN_AUDIT.md`, branch `tauchgang`; **bukan** dibuktikan dipakai stock sweet ABL). VERIFIED source-level. Tidak diubah.
- systemd `db11bab…`: **tidak ditemukan** di repo snapshot (sama MAP-01A/01B/01C); UNPROVEN; tidak dibuat. Tidak diubah.
- Stock boot `/sdcard/KOS-DIAG/boot-current.img` 134.217.728 B SHA256 `480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`. Stock DTBO `/sdcard/KOS-DIAG/dtbo-current.img` 33.554.432 B SHA256 `b98c2ed6cc1a0fd0e6e2885d87f0dd7814a3d76fb822904b8f23619963d0e7b8`. Konsisten MAP-01B/01C; tersedia; **tidak dimodifikasi**.

## 4. Investigasi A — FDT #11 dan DTBO entry 34

**Fakta (MAP-01C + re-cek read-only).** boot hv2 page 4096 DTB region 3.276.863 B @19.034.112 → 16 FDT. FDT#11 idx11 off20.724.488 size397.929 magic`d0 0d fe ed` dtc-ok; `/compatible="qcom,sdmmagpie"`; `/model="Qualcomm Technologies, Inc. SDMMAGPIE SoC"`; `/qcom,msm-id=<365 0>`; `/qcom,board-id=<0 0>`; `+chosen +aliases +reserved-memory +memory +display +ufs +pmic +regulator`; **tidak** `xiaomi,sweet`/`qcom,sm7150`/`SWEET`/`k6`. Struktur FDT#11 = base DT SoC reference **wajar** untuk sweet; sweet-specific dari DTBO. (Perbedaan dengan artefak UT mainline `sm7150-xiaomi-sweet.dtb`.)
Entry34 DTBO idx34 off5.849.923 size285.614 id/rev/custom=0; `/model="SWEET"`; `/qcom,msm-id=<365 0>`; `/qcom,board-id=<46 0>`; `/compatible="qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd"`; panel k6 `qcom,mdss_dsi_k6_38_0c_0a_fhd_dsc_video`,`qcom,mdss_dsi_k6_38_0e_0b_fhd_dsc_video`,Xiaomi f4; `493 fragment@`; `target=<&soc>,<&bolero>,<&sm6150_snd>,...`; `__fixups__`,`__local_fixups__`; `__overlay__`. Saudara: COURBET5 DAVINCI14/22/35 PHOENIX18 TOCO19 TUCANA33 SWEET34.

**Pemisahan (wajib).**
- **Identitas perangkat**: `SWEET`, msm-id365, board-id46 (entry34 + `docs/02-PARAMETER-SWEET.md <46 0>` + hardware docs); FDT#11 SoC identitas sdmmagpie. VERIFIED artifact; hardware board-id sumber runtime tidak dibaca.
- **Kecocokan metadata**: msm-id365↔365; kompatibel `qcom,sdmmagpie`↔`qcom,sdmmagpie-qrd`→`qcom,sdmmagpie`; board-id 46↔entry34 board-id46. PARTIAL.
- **Kandidat overlay**: entry34 kandidat kuat. PARTIAL.
- **Overlay dipilih bootloader**: UNPROVEN.
- **Overlay diterapkan runtime**: UNPROVEN.

**Relasi `compatible`/`msm-id`/`board-id` ↔ DTBO.** Generic Qualcomm: `GetSocDtb` cocok `qcom,msm-id`; `GetBoardDtb` cocok `qcom,board-id`; `dt_table_entry.id/rev/custom`; `DtMatchVal`. **board-id 0 base vs 46 overlay**: **tidak** otomatis invalid bila sumber board-id matching bukan field DTB (hardware); **tidak** otomatis cocok bila matching memakai field DTB itu; stock berfungsi di luar bukti ini; **kondisi valid tergantung implementasi ABL** (§5), di sweet **UNPROVEN**. Ketidaksamaan dicatat, tidak disimpulkan kontradiksi keras. **Jangan menyimpulkan entry34 pasti dipilih hanya karena msm-id cocok** (dipatuhi).

**Source bootloader lokal.** **Tidak ada** source ABL `sweet`/EDK2 bootloader lokal. Hanya dokumen lokal `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md` (§6.3) yang **mengutip source generic Qualcomm EDK2** `LocateDeviceTree.c`/`BootLinux.c`/`UpdateCmdLine.c` (URL fork SHIFTPHONES) + source AOSP `source.android.com/docs/core/architecture/dto`. Downstream `kernel-sm7150` 4.14.254 `scripts/Makefile.dtbo` + `mkdtboimg.py` = **build-time** pembuat DTBO, bukan runtime selection; mainline v7.2 `CONFIG_OF_OVERLAY=y` memungkinkan overlay tetapi tidak membuktikan bootloader menerapkan DTBO. **Sumber generic ≠ bootloader sweet.**

**Status Investigasi A: PARTIAL.**

## 5. Investigasi B — `DtboNeed` dan `dtbo_idx`

Berdasarkan snippet generic Qualcomm di dokumen lokal (bukan source sweet):
1. `STATIC BOOLEAN DtboNeed = TRUE;` default; `GetDtboNeeded()` → `DtboCheckNeeded`; `DtboNeed` di-set `FALSE` bila `CheckAllBitsSet(CurDtbInfo.DtMatchVal)` (exact match: "Exact DTB match found. DTBO search is not required"). **`DtboNeed=FALSE` = DTBO pada jalur itu tidak diperlukan/dilewati**, **bukan** "DTBO tidak diterapkan pada semua kondisi"; bila `TRUE`, `GetBoardDtb()` + `ApplyOverlay`. **tidak menunjukkan sweet memakai `DtboNeed=FALSE`.**
2. `GetDtboIdx() { return DtboIdx; }`; `DtboIdx=DtboCount` bila `DtboNeed=FALSE`; di `BootLinux.c` `DtboIdx=GetDtboIdx()`; `UpdateCmdLine.c` menambah `androidboot.dtbo_idx=<n>`. **`dtbo_idx` = indeks overlay yang diterapkan (zero-based, urutan aplikasi; `x,y,z` daftar multi-overlay), bukan indeks perangkat & bukan default universal.** `dtbo_idx=0` **tidak** membuktikan entry34 (di stock DTBO 40-entry, indeks0=ATP; entry34=SWEET). Prior `dtbo_idx=0` (MAP-01A/01C, PARTIAL dari dokumen lain/1-entry image) **tidak direkonsiliasi** dengan sweet ini.
3. `GetSocDtb`/`GetBoardDtb` memilih base & board DT; `GetDtboIdx` melaporkan hasil, **bukan** pemilih manual; `ApplyOverlay` + `ufdt_apply_multi_overlay()` penerapan; `AppendToDtList`.
4. **Hubungan dengan bootloader sweet:** **tidak ada source ABL sweet lokal**; source generic bukan bukti sweet; **runtime `DtboNeed`/`dtbo_idx` UNPROVEN**; `dtbo_idx` aktual di `/chosen` tak dapat dibaca read-only di sini.

**Status Investigasi B: PARTIAL** (arti fungsi VERIFIED dari source generic; penerapan sweet UNPROVEN).

## 6. Investigasi C — AVB boot hash mismatch

**Fakta byte-level (MAP-01B/01C + re-cek read-only `avbtool`).** Boot 134.217.728 B; `AVBf` footer v1.0 @134.217.664 (len-64); `original_image_size`=22.315.008; `vbmeta_offset`=22.315.008; `vbmeta_size`=896; vbmeta `AVBf`; min libavb1.0; header256+auth**0**+aux640; **Algorithm `NONE`**; rollback0; rollback_index_location0; Flags0; `avbtool 1.1.0`; Hash `boot` sha256; **`image_size`=22.257.664**; salt `a31734c37a986862adff8701566d8f50428aadb0d4200cf3e66b6392b01c1e1f`; digest `8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632`; props fingerprint `Redmi/sweet_id/sweet:13/RKQ1.210614.002/V14.0.2.0.TKFIDXM`,os13,patch2023-02-01; **no chain partition**; **no public key**. File SHA256 `480282ad…c522`. avbtool: footer+NONE vbmeta **OK**; `sha256 digest of boot.img does not match digest in descriptor`.

**Batas byte descriptor.** Hash dihitung `salt‖image[0:image_size]` (sumber `avbtool` lokal); `image_size`=22.257.664 < `original_image_size`=22.315.008=`vbmeta_offset`. Region **22.257.664→22.315.008 (57.344 B tidak kosong**; trailing __fixups__ strings dari FDT15 + pad; FDT region end22.310.975→pad→vbmeta_offset; `original_image_size`&`vbmeta_offset` aligned4096; `vbmeta_offset+vbmeta_size`=22.315.904→padded→footer→134.217.728; "Repeat"/zeros setelah vbmeta). Android boot v2 actual kernel end18.161.664 + ramdisk end19.034.112 + DTB end22.310.975 (hv2 dtb_size=3.276.863,@0x1f00000). **Tidak ada satu pun `image_size` rekonstruksi yang cocok.**

**Pemeriksaan percobaan read-only (tidak menebak):** sha256 `salt‖d[:22257664]`=f491a9a7…; `salt‖d[:22315008]`=c43410ad…; `d[:n]` tanpa salt; `n`={22.257.664,22.310.975,22.315.008,134.217.664}; padded-zeros to `vbmeta_offset`; tanpa memaksakan → **semua ≠8178fa32…**; `avbtool verify_image` reproduksi kegagalan (scratch copy; asli tak disentuh). **DTBO berbeda**: `avbtool dtbo: Successfully verified sha256 hash of dtbo.img for image of 7078877 bytes`; dtbo digest `1cc3dfe2…` konsisten. Perbedaan `image_size` vs `original_image_size`, trailing-fixups, padding/footer **tidak menjelaskan**; tidak ada byte ekstra yang menutup gap. **Tidak mengubah AVB; tidak membuat vbmeta; tidak bypass.**

**Pisahkan:** *Fakta byte-level*: nilai di atas. *Interpretasi format*: `image_size`≠`original_image_size` normal karena vbmeta/footer/padding di luar rentang hash; gap tidak kosong; hv2 batas DTB. *Hipotesis belum terbukti*: penyebab mismatch (mis. image diubah setelah signing; `image_size` salah; salt/digest versi tool; partition content berbeda; dst.) — **tidak ada yang dibuktikan**. *Penyebab ditemukan/belum*: **tidak ditemukan; BLOCKED**. `Algorithm NONE` hanya tak ada kunci/signature; **≠ AVB valid**; dampak enforcement device UNPROVEN.

**Status Investigasi C: BLOCKED.**

## 7. Investigasi D — Android boot image v2 & kernel v7.2

**Bukti format v2 (read-only + source lokal + MAP-01A/01B/01C).** Magic`ANDROID!`; header_version=2; page_size4096; header_size1660; offsets: kernel@4096(k18.156.950→18.161.664); ramdisk@18.161.664(r871.576→19.034.112); second=0; tags0x100; dtb_size3.276.863@0x1f00000(off19.034.112); no recovery_dtbo; `kernel_addr0x8000`,`ramdisk_addr0x10000000`,`dtb_addr0x1f00000`,`second0x0`; os13/2023-02; cmdline header + extra; appended vbmeta. Source `unpack_bootimg` (AOSP python), repo `scripts/make_bootimg.py`/`mkbootimg`, `configs/pins.env BOOT_*`, `BOOT_HEADER_VERSION=2`. **mkbootimg biner tidak lokal.** Stock kernel payload = gzip raw `Image`(4.14.190-perf); ramdisk gzip.
Format kode lokal tambahan: downstream stok tree; mainline v7.2 `arch/arm64`. MAP-01A **konsisten** utamanya; catatan MAP-01A "stock vendor_boot exists"/"vmlinuz.efi output"/"not byte-verified" diselaraskan MAP-01C/01D: **vendor_boot artifact tak ada**; vmlinuz.efi ada di build artifacts §7; byte stok §1 VERIFIED.

**Kernel payload Android v2.** Butuh **raw `Image` (arm64) atau compressed raw image (gzip `Image.gz`/`vmlinuz`-style)**, bukan wajib EFI; DTB terpisah field hv2 atau external. **Format payload diketahui VERIFIED**; **kompatibilitas payload v7.2+ABL runtime UNPROVEN.** `CONFIG_EFI_STUB=y` **≠** payload Android; `vmlinuz.efi` PE/COFF ARM64 EFI (gzip zboot; `objdump coff-arm64` MAP-01A) **tidak** langsung payload Android; untuk sistemd-boot/EFI (PMOS chain B / MAP-01A). `CONFIG_ARM64_APPENDED_DTB*` tidak ada & unset mainline v7.2; `CONFIG_BUILD_ARM64_DT_OVERLAY` tidak ada; no `CMDLINE_FORCE/EXTEND`; `CONFIG_CMDLINE=""`; `CONFIG_OF=y`,`OF_FLATTREE=y`,`ARM64=y`,`OF_OVERLAY=y`,`EFI_STUB=y`,`CONFIG_BLK_DEV_INITRD`,`CONFIG_RD_*`,`CONFIG_CMDLINE_FROM_BOOTLOADER`(lihat artefak). **CONFIG support ≠ runtime.**

**Artefak kernel v7.2 (ADA, read-only; tidak rebuild).** `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`; `artifacts/modules/lib/modules/7.1.0-sm7150+/build/arch/arm64/boot/`: **`Image`** (ARM64 raw,`file: Linux kernel ARM64 boot executable Image`,4K pages; SHA256 `8f5bad2e…` short; lihat `SHA256SUMS`), **`vmlinuz`**(gzip raw,magic1f8b),**`vmlinuz.efi`**(EFI gzip zboot PE),`vmlinuz.efi.elf`,`vmlinux.bin`,`dts/qcom/sm7150-xiaomi-sweet.dtb`. `artifacts/`: `SHA256SUMS`,`config-used.config`,`config-after-build.raw`,`compiler-version.txt`(18.1.3),`efi-check.txt`,`manifest.json`,`modules`. `vmlinuz.efi` output ada; **Image.gz terpisah tidak di folder ini** (vmlinuz gzip setara kandidat; **tidak dikonversi**). **source tree `v7.2-src` juga ada.**
**Koreksi terhadap asumsi:** artefak v7.2 sebelumnya **tak dianggap hilang**; namun **tidak** diklaim kompatibel runtime.

**Answers:** (1) Payload Android v2 diketahui raw/terkompresi raw; **VERIFIED format**. (2) Artefak kernel v7.2 untuk membuktikan kompatibilitas **ada** (`Image`,`vmlinuz`,`vmlinuz.efi`,DTB,config,clang) **VERIFIED ada**; kompatibilitas boot runtime **UNPROVEN**; `vmlinuz.efi`≠payload Android langsung. (3) **DTB:** hv2 field terpisah + external; stok base+DTBO; v7.2 `sm7150-xiaomi-sweet.dtb`; **tidak dapat dibuktikan ABL memasok/mempertahankan DTB benar**; bukti DTB tertanam di kernel stok tidak sama v7.2. (4) **Ramdisk UT:** `~/ut-sweet-build/ci-rd.cpio`(11.842.560 B,newc`070701`) + MAP-01A-cited rebuilt `initramfs.cpio.gz` (temp, tak ada); `scripts/build-initramfs.sh`,`scripts/initramfs/init`; **PARTIAL**; belum dibuktikan pasangan payload+cmdline runtime. (5) **`ABL→Android boot.img→Kernel→Initramfs→Rootfs` v7.2:** **UNPROVEN**; **tidak BLOCKED konkret** dari format; blocker AVB boot digest **BLOCKED** §9; vendor_boot/init_boot/DTBO/AVB-enforcement/rootfs runtime tak terbukti.

**Status Investigasi D: PARTIAL.**

## 8. Matriks bukti

| Klaim | Status | Sumber |
|---|---|---|
| Artefak stock + pin konsisten, tak diubah | VERIFIED | §3 hashes/pins; `git status` clean |
| FDT#11 `qcom,sdmmagpie`365/board0 dtc-ok | VERIFIED | MAP-01C §2/§3; dtc |
| FDT#11 base wajar sweet | PARTIAL | hardware docs; no `xiaomi,sweet` |
| Tidak ada `xiaomi,sweet`/`qcom,sm7150`/SWEET/k6/board46 di stock FDT | VERIFIED(absen) | byte scan; dtc |
| Entry34 SWEET 365/46 kompatibel k6 493-frag fixups | VERIFIED | DTBO byte; dtc entry34 |
| FDT#11↔entry34 metadata match | PARTIAL | §4; board0↔46 caveat |
| board-id0 vs46 valid menurut matching | UNPROVEN | generic source; sweet ABL absent |
| Source bootloader lokal sweet | UNPROVEN | tidak ada ABL; hanya doc-quote generic EDK2 |
| Entry34 dipilih ABL sweet | UNPROVEN | §4/§5 |
| Overlay diterapkan runtime | UNPROVEN | no runtime |
| `DtboNeed` arti + default + exact-match→FALSE | VERIFIED(source generic) | DTBO_COMPATIBILITY_COMPLETION §6.3 |
| `DtboNeed=FALSE` sweet | UNPROVEN | generic≠sweet |
| `dtbo_idx` zero-based applied indeks + `androidboot.dtbo_idx` | VERIFIED(source generic)+AOSP | §5 |
| `dtbo_idx=0`=entry34 / sweet | UNPROVEN | stock 40-entry; indeks0=ATP |
| `GetDtboIdx/Needed/GetSocDtb/GetBoardDtb/ApplyOverlay/ufdt_apply_multi_overlay` arti | VERIFIED(source generic) | snippet |
| Relevansi mekanisme ke ABL sweet | UNPROVEN | no sweet source |
| AVB `AVBf`1.0 NONE auth0 rollback0 Flags0 offsets sizes | VERIFIED | byte |
| Hash `boot` descriptor sha256 image_size22.257.664 salt digest | VERIFIED descriptor | `avbtool` |
| `original_image_size`=`vbmeta_offset`=22.315.008 | VERIFIED | footer |
| `image_size`≠`original_image_size` normal | PARTIAL interpretation | format |
| trailing fixups/padding/footer menjelaskan | UNPROVEN | gap non-kosong; percobaan gagal |
| boot digest direproduksi | **BLOCKED** | sha256 + `avbtool verify_image` |
| Penyebab mismatch diketahui | UNPROVEN + BLOCKED | tak ada yang terbukti |
| dtbo digest verified | VERIFIED | `avbtool`; MAP-01B/01C |
| Algorithm NONE→AVB valid | **tidak** | §6 |
| AVB device enforcement | UNPROVEN | no ABL/log; orange/unlocked hanya doc |
| Android v2 format; hv2 field; page align; cmdline | VERIFIED | byte+`unpack_bootimg`+source |
| Payload Android raw `Image`/gzip | VERIFIED format | `file`; stok; MAP-01A |
| `CONFIG_EFI_STUB=y`=Android payload | **tidak** | §7 |
| `vmlinuz.efi` langsung Android payload | **tidak** | PE/EFI; MAP-01A |
| `CONFIG_ARM64_APPENDED_DTB*` v7.2 | tidak ada/unset | Kconfig |
| `CONFIG_OF*`/`OF_OVERLAY`/`BLK_DEV_INITRD`/`CMDLINE` | VERIFIED config | `sm7150-ut-v7.2.config` |
| Artefak v7.2 `Image`/`vmlinuz`/`vmlinuz.efi`/DTB/config/clang | VERIFIED ada | out-v7.2-gh-run-46276478812 |
| v7.2 sweet DTB `xiaomi,sweet`,`qcom,sm7150`,365/46,no `__symbols__` | VERIFIED artifact | fdtget |
| DTB source/placement runtime | UNPROVEN | §7 |
| UT ramdisk `ci-rd.cpio`/rebuilt | PARTIAL | `~/ut-sweet-build`;MAP-01A |
| vendor_boot role | UNPROVEN | no artifact; MAP-01A-cited partition tak dibuktikan di sini |
| Jalur native Android boot v7.2 | UNPROVEN (not BLOCKED konkret; BLOCKED AVB separate) | §7;§9 |
| Source-level=runtime | **tidak** | global |

## 9. Daftar blocker yang benar-benar terbukti

1. **BLOCKED AVB boot hash mismatch**: hash `boot` `8178fa32…` tidak direproduksi; penyebab tak terbukti; metadata tak diubah; effect enforcement UNPROVEN. (dtbo tidak terblocker.)
Tidak ada **concrete incompatibility keras** lain yang terbukti untuk jalur Android v2 v7.2; hal lain = **UNPROVEN**, bukan BLOCKED.

## 10. Hal yang masih UNPROVEN

- Pemilihan & penerapan DTBO entry34; `DtboNeed` aktual; `dtbo_idx` aktual; `androidboot.dtbo_idx`; exact-match sweet; `dtbo_idx=0`; base board-id0 vs46 sumber matching; `__symbols__`/`fdtoverlay` runtime stock; merge runtime; DTB final ke kernel.
- Source ABL sweet; versi ABL; generic Qualcomm relevansi sweet; sweet handoff.
- Runtime DTB/kernel; no runtime evidence; no boot test.
- AVB enforcement; orange/unlocked implikasi; rollback policy; chain `vbmeta_system`; standalone vbmeta artifact; public key.
- Android v2 + v7.2 + initramfs + rootfs + cmdline + vendor_boot + DTBO + AVB kompatibilitas runtime; `vmlinuz.efi`→Android (tidak); `Image`→ABL runtime; `Image.gz` terpisah tidak ada.
- vendor_boot/init_boot artifact; GPT map; super/userdata/metadata (MAP-01C; di luar scope ini).
- UT ramdisk verified pairing; systemd `db11bab…` pin (tidak ditemukan).
- Stock kernel payload actual gzip vs raw ABL handling runtime.

## 11. Kesimpulan & rekomendasi langkah berikutnya (tanpa memulai tahap lain)

- **Format & artefak:** Android v2 stock + DTBO 40 + v7.2 `Image`+sweet DTB+ramdisk-candidate **PARTIAL**; **pemilihan DTBO & ABL sweet UNPROVEN**; **AVB boot mismatch BLOCKED**; **jalur native Android boot v7.2 UNPROVEN (tidak hard-BLOCKED konkret)**. Tidak ada implementasi; tidak mengubah apa pun.
- **Rekomendasi (butuh persetujuan eksplisit pengguna; bukan eksekusi):** (a) dapatkan **read-only** bukti runtime/log bootloader `dtbo_idx`,`DtboNeed`,`androidboot.dtbo_idx`,`/proc/device-tree`,`/sys/firmware/fdt`,`vbmeta` partisi **dari backup file**; (b) lokalkan **source ABL `sweet`** read-only; (c) selidiki penyebab AVB mismatch secara read-only (tanpa mengubah AVB); (d) cocokkan artefak v7.2 `Image`+`sm7150-xiaomi-sweet.dtb`+`__symbols__`/fixups + UT ramdisk + cmdline + AVB dalam **audit berikutnya**; (e) **jangan** flash/build/modifikasi.

## 12. Pertanyaan penutup (jawaban eksplisit)

1. **FDT#11 + entry34 cocok secara struktural untuk sweet?** **PARTIAL** (metadata+kompatibel+kandidat; base sdmmagpie; board0↔46 caveat; bukan bukti runtime).
2. **Pemilihan entry34 oleh ABL sweet terbukti?** **UNPROVEN.**
3. **Arti `DtboNeed` & `dtbo_idx` dipastikan dari implementasi relevan?** **PARTIAL** — arti **VERIFIED dari source generic Qualcomm**; relevansi implementasi **sweet UNPROVEN**; `DtboNeed=FALSE` exact-match≠selalu no-DTBO; `dtbo_idx` zero-based applied indeks≠default; `=0`≠entry34.
4. **Penyebab AVB boot hash mismatch terbukti?** **UNPROVEN + BLOCKED** (mismatch VERIFIED; penyebab tak ditemukan; tak diubah).
5. **Kernel v7.2 artefak cukup membuktikan kompatibilitas Android v2?** **PARTIAL** — artefak `Image`+`vmlinuz`+`vmlinuz.efi`+DTB+config+clang+source **ada VERIFIED**; format payload **dikenal**; kompatibilitas runtime **UNPROVEN**; `vmlinuz.efi`≠Android payload langsung.
6. **Jalur Android boot image native terbukti / mungkin tetapi belum / incompatibility konkret?** **Masih mungkin tetapi belum terbukti = UNPROVEN.** Tidak VERIFIED runtime; **tidak BLOCKED konkret** dari format; terpisah **BLOCKED AVB boot digest** artifact-level.
7. **Satu blocker paling penting sebelum audit berikutnya?** **Pembuktian pemilihan & penerapan DTBO/runtime + sumber board-id + source ABL sweet read-only**, bersamaan memverifikasi jalur kernel v7.2; **dan** terpisah menyelesaikan **AVB boot hash mismatch (BLOCKED)** karena menghalangi klaim integritas boot. (Prioritas utama audit berikutnya dipilih oleh pengguna; tidak memulai.)

## 13. Penutup

Ringkasan Indonesia + status per investigasi (§1, §4–7, §8–12). File laporan: `~/MAP-01D-BOOTCHAIN-RECONCILIATION.md`. **Tidak ada file repository berubah** (`git status --porcelain` kosong). **Semua pin sama** (kernel `fd78d179…`, config `c260b3af…`, LLVM 18.1.3, `7.1.0-sm7150+`, U-Boot `f8c04469…`; systemd `db11bab…` tak ditemukan, tak dibuat). **Tidak ada build/flash/reboot/akses partisi/perubahan AVB/DTB/DTBO/kernel/initramfs.** **Tidak memulai MAP-02, MAP-01E, B.3, atau tahap lain. BERHENTI menunggu instruksi pengguna.**
