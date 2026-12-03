# MAP-01C — Rekonsiliasi Boot Image, DTB, DTBO & AVB (sweet / SM7150)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model M2101K6G, Qualcomm SM7150 (`qcom,sdmmagpie`, msm-id 365/0x16d).
Batas: **READ-ONLY**. Tidak ada flash/reboot/akses partisi/`dd`, perubahan boot.img/DTB/DTBO/vbmeta/kernel/initramfs/`.config`, tidak ada build, clone, download, commit, push, atau perubahan file repository. Satu-satunya file baru: laporan ini di luar repo. Salinan kerja hanya di scratch `/data/data/com.termux/files/usr/tmp/opencode/map01c`. Tidak memulai MAP-02 / STAGE B.3. Heredoc yang dipakai untuk shell memakai quote `'EOF'`.
Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED**.

## 1. Ringkasan eksekutif

- Sumber terverifikasi ulang: `/sdcard/KOS-DIAG/boot-current.img` (134.217.728 B, SHA256 `480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`, `ANDROID!`, hv2, page 4096) dan `/sdcard/KOS-DIAG/dtbo-current.img` (33.554.432 B, SHA256 `b98c2ed6cc1a0fd0e6e2885d87f0dd7814a3d76fb822904b8f23619963d0e7b8`, `0xd7b7ab1e` BE, 40 entries, total 7.078.877 B); konsisten dengan MAP-01B; file tetap tersedia & terbaca. Laporan acuan `~/MAP-01B-STOCK-SWEET-BOOT-ARTIFACT-EVIDENCE-AUDIT.md` ada.
- **16 FDT** tervalidasi struktur (`dtc` bersih); **tidak ada satu pun** memuat `xiaomi,sweet`, `qcom,sm7150`, `SWEET`, `k6`, `qcom,board-id`=46; hanya FDT #11 yang benar-benar SoC `qcom,sdmmagpie` (msm-id 365, board-id 0); string `sweet` di boot image hanya pada prop AVB `com.android.build.boot.fingerprint` (`Redmi/sweet_id/sweet:13/...`). Paling kuat teridentifikasi sebagai sweet: **FDT #11 + DTBO entry 34 digabung**, bukan FDT tunggal. Runtime active DTB tetap **UNPROVEN**.
- Entry34 DTBO = overlay sweet (`SWEET`, board-id 46, msm-id 365, kompatibel `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`, panel k6 `qcom,mdss_dsi_k6_38_0c_0a_fhd_dsc_video`, 493 `fragment@`, `__fixups__`+`__local_fixups__`); kesesuaian **struktural** dengan FDT #11 VERIFIED; **pemilihan & penerapan oleh ABL pada sweet ini UNPROVEN** (tidak ada source ABL sweet lokal; hanya generic Qualcomm EDK2 di dokumen lokal; `DtboNeed`, `dtbo_idx` runtime tidak dapat dibuktikan).
- AVB: footer `AVBf` v1.0; **hash `boot` mismatch dipertahankan BLOCKED**; `avbtool verify_image` (read-only, di scratch) sendiri mencetak `sha256 digest of boot.img does not match digest in descriptor` setelah `Successfully verified footer and NONE vbmeta struct`; `dtbo` `Successfully verified sha256 hash`. Penyebab mismatch tidak dapat dibuktikan dari artefak; tidak ada perubahan AVB.
- Kernel v7.2 source lokal `~/ut-sweet-kernel/v7.2-src` @ `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`; konfigurasi `configs/kernel/sm7150-ut-v7.2.config`, SHA256 recomputed `c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`, LLVM 18.1.3 pin, release `7.1.0-sm7150+`. `CONFIG_OF=y`, `CONFIG_OF_FLATTREE=y`, `CONFIG_ARM64=y`, `CONFIG_OF_OVERLAY=y`, `CONFIG_EFI_STUB=y`, `CONFIG_CMDLINE=""`, `CONFIG_CMDLINE_FORCE` unset, `CONFIG_CMDLINE_EXTEND` unset; **`CONFIG_ARM64_APPENDED_DTB`/`CONFIG_ARM64_APPENDED_DTB_IMAGE` tidak ada** di mainline arm64 v7.2 & unset; `CONFIG_BUILD_ARM64_DT_OVERLAY` tidak ada & unset. Kernel menerima DTB dari bootloader; **kernel itself tidak menerapkan DTBO stok** pada jalur ini. Keberhasilan boot runtime UNPROVEN. Artefak kernel biner (Image) **tidak tersedia** lokal → analisis ini **source/config-level**. (Tree `kernel-sm7150` 4.14.254 downstream terpisah hanya bukti stok.)

## 2. Tabel 16 FDT

Kolom: idx / offset / size / magic / dtc-ok / root-compatible / model / msm-id / board-id / chosen / aliases / reserved-memory / memory / display / UFS / PMIC / regulator. `+`=ada, `−`=tidak. Semua offset = basis DTB (19.034.112) + kumulatif; semua `d0 0d fe ed`; semua `+dtc`; semua `xiaomi,sweet`/`qcom,sm7150`/`SWEET`/`k6`/board-id46/msm-id365 tidak ditemukan kecuali ditandai. `+memory` pada FDT0-3 partial. PMIC node: FDT11/12 `pmic-name`,`pmic-revid`,`pmic5-*`,`pm8009-*`; FDT4 `pmic-id`; FDT0-3 `pmic-arb`,`pmic@n`; FDT13/14 `pmic@*`. Regulator node: `regulators`,`regulator*`,`*-supply`; `/regulator` `regulator@ff1000` hanya FDT11/12; UFS node `ufshc@1d84000`,`ufsphy`,`ufs-mem`,`ufsice`,`ufsphy_mem`,`ufs_*` pada FDT7-14.

| idx | offset | size | compatible (root) | model | msm-id | board-id | chosen | aliases | resmem | mem | disp | UFS | PMIC | reg |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 19,034,112 | 54,818 | qcom,apq8016-sbc,qcom,apq8016,qcom,sbc | APQ 8016 SBC | − | − | + | + | + | + | + | + | + | + |
| 1 | 19,088,930 | 33,416 | (per DT) DB820c | Qualcomm DB820c | − | − | + | + | + | + | − | − | + | + |
| 2 | 19,122,346 | 4,065 | qcom,ipq8074-hk01 | IPQ8074-HK01 | − | − | + | + | − | + | − | − | − | − |
| 3 | 19,126,411 | 46,749 | qcom,msm8916-mtp | MSM 8916 MTP | − | − | + | + | + | + | + | − | + | + |
| 4 | 19,173,160 | 5,306 | (per DT) bullhead | LG Nexus 5X | 251 0 252 0 | 2916 0 | + | + | + | + | − | − | + | + |
| 5 | 19,178,466 | 4,753 | (per DT) angler | Huawei Nexus 6P | 207 131072 | 8026 0 | + | + | + | + | − | − | + | − |
| 6 | 19,183,219 | 27,476 | qcom,msm8996-mtp | MSM 8996 MTP | − | − | + | + | + | + | − | − | + | + |
| 7 | 19,210,695 | 388,947 | qcom,qcs410,qcom,sm6150 | QCS410 SoC | 406 0 | 0 0 | + | + | + | + | + | + | + | + |
| 8 | 19,599,642 | 395,167 | qcom,qcs610,qcom,sm6150 | QCS610 SoC | 401 0 | 0 0 | + | + | + | + | + | + | + | + |
| 9 | 19,994,809 | 357,832 | qcom,sa6155,qcom,sm6150 | SA6155 SoC | 384 65536 | 0 0 | + | + | + | + | + | + | + | + |
| 10 | 20,352,641 | 371,847 | qcom,sa6155p,qcom,sm6150 | SA6155P SoC | 377 0 380 0 | 0 0 | + | + | + | + | + | + | + | + |
| **11** | **20,724,488** | **397,929** | **qcom,sdmmagpie** | **Qualcomm SDMMAGPIE SoC** | **365 0** | **0 0** | + | + | + | + | + | + | + | + |
| 12 | 21,122,417 | 397,977 | qcom,sdmmagpiep | SDMMAGPIEP SoC | 366 0 | 0 0 | + | + | + | + | + | + | + | + |
| 13 | 21,520,394 | 395,202 | qcom,sm6150 | SM6150 SoC | 355 0 | 0 0 | + | + | + | + | + | + | + | + |
| 14 | 21,915,596 | 395,206 | qcom,sm6150p | SM6150P SoC | 369 0 | 0 0 | + | + | + | + | + | + | + | + |
| 15 | 22,310,802 | 173 | − (stub) | − | − | − | − | − | − | − | − | − | − | − (`qcom,rtic-id`,`MP_DATA`) |

Total DTB region = 3.276.863 B ending 22.310.975; then ~4.033 B trailing __fixups__ string data to vbmeta_offset 22.315.008. FDT#1-3 msm-id/board-id kosong (downstream/per-source). FDT#15 `qcom,rtic-id=1` + `MP_DATA`, no FDT-magic-valid content beyond stub. Nomor 11 bukan bukti runtime.

## 3. Identifikasi sweet DTB

- **FDT#11 (`qcom,sdmmagpie`, msm-id 365, board-id 0)** = base SoC DTB sweet; tidak ada `xiaomi,sweet`. SoC `SM7150` nama belum dibuktikan; hardware sweet = SM7150 (dokumen perangkat), DTB memakai nama sdmmagpie. **VERIFIED** untuk identitas FDT; **UNPROVEN** yang benar-benar dipilih runtime.
- Konsistensi dengan **entry34 DTBO**: `qcom,msm-id=<365 0>`, `qcom,board-id=<46 0>`, kompatibel `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`, panel k6. `qcom,board-id=46` cocok `docs/02-PARAMETER-SWEET.md` (`<46 0>`) dan catatan MAP-01B. **PARTIAL**: identitas cocok; pemilihan & merge runtime tak terbukti; base FDT#11 sendiri board-id=0 sehingga board-id 46 bergantung hardware-reading bootloader, bukan field DTB.
- Tiga tingkat dibedakan: (a) DTB yang **cocok identitas** (FDT#11 + hardware board-id 46 → entry34), **PARTIAL**; (b) DTB yang **dipilih bootloader**, **UNPROVEN**; (c) DTB yang **diberikan kernel runtime** (setelah overlay; `/chosen`, `androidboot.dtbo_idx`), **UNPROVEN**. Ketiganya tidak disamakan.

## 4. Analisis DTBO entry 34

Semua 40 entry: id=0, rev=0, custom=0; offset/size tabel §5. Saudara Xiaomi pada DTBO sdmmagpie-qrd: **COURBET(5), DAVINCI(14/22/35), PHOENIX(18), TOCO(19), TUCANA(33), SWEET(34)**.
Entry34: offset 5.849.923, size 285.614, id/rev/custom 0; model `SWEET`; board-id 46 (0x2e); msm-id 365 (0x16d); kompatibel `qcom,sdmmagpie-qrd,qcom,sdmmagpie,qcom,qrd`; **493 `fragment@`**; target label `&soc`,`&bolero`,`&sm6150_snd`,`&slim_aud`,...; `__fixups__` (label→path) + `__local_fixups__`; panel `qcom,mdss_dsi_k6_38_0c_0a_fhd_dsc_video`, `qcom,mdss_dsi_k6_38_0e_0b_fhd_dsc_video`, Xiaomi f4 panels; `__overlay__` node overlay. Struktural match dengan FDT#11 VERIFIED; **tidak diterapkan** pada salinan kerja (dilarang; tidak diverifikasi `fdtoverlay` sukses untuk stok base + entry34 sebagai bukti bootloader). Relasi DTB↔DTBO terhadap kernel UT mainline tidak sama (repo lokal mencatat `FDT_ERR_BADOVERLAY`, `__symbols__` absent; PARTIAL).

## 5. Tabel 40 DTBO entries

Tabel DT header BE: magic `0xd7b7ab1e`, total 7.078.877, hdr 32, esz 32, count 40, off 32, page 4096, ver 0. Kolom: idx/off/size/id/rev/custom/kompatibel. Semua id=rev=custom=0.

|i|off|size|compatible|
|---|---|---|---|
|0|1,312|268,205|qcom,sdmmagpie-atp,sdmmagpie,atp ATP|
|1|269,517|272,576|qcom,sdmmagpie-idp,sdmmagpie,idp|
|2|542,093|33,450|qcom,sa6155-adp-star,sa6155,adp-star|
|3|575,543|157,871|qcom,sm6150p-idp,sm6150p,idp|
|4|733,414|157,871|qcom,sm6150-idp,sm6150,idp|
|5|891,285|301,809|COURBET qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|6|1,193,094|158,423|qcom,qcs610-idp,qcs610,idp|
|7|1,351,517|158,224|qcom,sm6150-idp,sm6150,idp USBC mini DP|
|8|1,509,741|33,466|qcom,sa6155p-adp-star-v2,sa6155p,adp-star|
|9|1,543,207|260,668|qcom,sdmmagpie-idp Dual Display|
|10|1,803,875|158,605|qcom,qcs610-idp USBC mini DP|
|11|1,962,480|231,161|qcom,sdmmagpiep-atp,sdmmagpiep,atp|
|12|2,193,641|260,456|qcom,sdmmagpiep-idp,sdmmagpiep,idp|
|13|2,454,097|143,871|qcom,sm6150-qrd,sm6150,qrd|
|14|2,597,968|270,833|DAVINCI qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|15|2,868,801|169,881|qcom,sm6150-idp|
|16|3,038,682|158,042|qcom,sm6150-idp USBC Audio|
|17|3,196,724|14,892|qcom,sm6150-rumi,sm6150,rumi|
|18|3,211,616|312,183|PHOENIX qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|19|3,523,799|264,855|TOCO qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|20|3,788,654|245,593|QRD qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|21|4,034,247|33,466|qcom,sa6155p-adp-star,sa6155p,adp-star|
|22|4,067,713|270,393|DAVINCI qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|23|4,338,106|148,790|qcom,qcs610-iot,qcs610,iot|
|24|4,486,896|260,488|qcom,sdmmagpie-idp,sdmmagpie,idp|
|25|4,747,384|33,217|qcom,sa6155-adp-air,sa6155,adp-air|
|26|4,780,601|14,749|qcom,sdmmagpie-rumi,sdmmagpie,rumi|
|27|4,795,350|151,053|qcom,qcs610-iot IPC,qcs610,iot|
|28|4,946,403|158,276|qcom,qcs610-idp Internal Audio|
|29|5,104,679|170,262|qcom,qcs610-idp External Audio|
|30|5,274,941|33,589|qcom,sa6155p-adp-air-v2,sa6155p,adp-air|
|31|5,308,530|148,790|qcom,qcs410-iot,qcs410,iot|
|32|5,457,320|118,280|qcom,sm6150p-qrd,sm6150p,qrd|
|33|5,575,600|274,323|TUCANA qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|**34**|**5,849,923**|**285,614**|**SWEET qcom,sdmmagpie-qrd,sdmmagpie,qrd**|
|35|6,135,537|270,393|DAVINCI qcom,sdmmagpie-qrd,sdmmagpie,qrd|
|36|6,405,930|33,225|qcom,sa6155p-adp-air,sa6155p,adp-air|
|37|6,439,155|219,813|QRD qcom,sdmmagpiep-qrd,sdmmagpiep,qrd|
|38|6,658,968|260,627|qcom,sdmmagpie-idp USBC Audio|
|39|6,919,595|159,282|qcom,sm6150-idp CMD mode display|

(appended vbmeta @7.081.984, size 640; `AVBf` footer @len-64.)

## 6. Hubungan DTB dan DTBO

- boot.img hv2 membawa base DTB (FDT#11 SoC reference + 15 lainnya); DTBO partition terpisah (entry34 sweet); model sweet **tidak** di base DTB; sweet-specific data di DTBO. Hubungan **struktural VERIFIED**; pemilihan & merge runtime **UNPROVEN**.
- Identitas matching: `qcom,msm-id=<365 0>`, `qcom,board-id=<46 0>` entry34 ↔ base msm-id 365 + hardware board-id 46 (dokumen lokal `docs/02-PARAMETER-SWEET.md`), kompatibel `qcom,sdmmagpie-qrd`; PARTIAL.
- Overlay applied pada salinan in-memory oleh bootloader (generic); dilarang mengubah sumber; tidak diuji sukses pada artefak stok.

## 7. Analisis mekanisme pemilihan (DTB/DTBO selection)

A. **Mekanisme yang dibuktikan oleh artefak**: tabel DTBO 40-entry; entry34 identitas sweet; base DTB msm-id/board-id; hv2 DTB field; cmdline `androidboot.hardware=qcom`; kompatibel strings. (VERIFIED/PARTIAL)
B. **Mekanisme yang dibuktikan oleh source code lokal**: `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md` mengutip **generic Qualcomm EDK2 ABL** `LocateDeviceTree.c`/`BootLinux.c`/`UpdateCmdLine.c`: `GetDtboIdx()`, `GetDtboNeeded()`, `GetSocDtb()`, `GetBoardDtb()`, `DtboNeed`, `ApplyOverlay()`/`ufdt_apply_multi_overlay()`, `androidboot.dtbo_idx=<GetDtboIdx()>`; `GetSocDtb` pencocokan `qcom,msm-id`, `GetBoardDtb` pencocokan `qcom,board-id`, `dt_table_entry.id/rev/custom`; `DtboNeed=FALSE` jika exact match. Kernel stok downstream 4.14.254 punya `mkdtboimg.py`, `Makefile.dtbo` (build-time, bukan runtime selection); mainline v7.2 `CONFIG_OF_OVERLAY` memungkinkan overlay tapi tidak membuktikan bootloader menerapkan DTBO. **Tidak ada source ABL `sweet` lokal.** (PARTIAL: generic source; sweet-specific UNPROVEN.)
C. **Mekanisme yang hanya diduga**: exact-match base DTB meniadakan DTBO (`DtboNeed=FALSE`); panel matching; revision matching (semua rev=0); `androidboot.dtbo_idx=0` pada sweet ini (prior docs mencatat `dtbo_idx=0` pada image 1-entry lain; MAP-01B menandai PARTIAL; di DTBO 40-entry ini tidak diverifikasi). UNPROVEN.
D. **Runtime tak terbukti**: `dtbo_idx` aktual; `DtboNeed` aktual; merge sukses; DTB final ke kernel; `androidboot.dtbo_idx` di `/chosen`. UNPROVEN.
Jangan mengklaim ABL memilih entry34 tanpa bukti ABL/runtime: **tidak diklaim**.

## 8. Rekonsiliasi AVB (mismatch boot)

Footer `AVBf` v1.0 @offset 134.217.664; `original_image_size`=22.315.008; `vbmeta_offset`=22.315.008; `vbmeta_size`=896; footer+vbmeta vs padded partition 134.217.728. Appended vbmeta (min libavb 1.0; header 256; auth 0; aux 640; **Algorithm NONE**; rollback 0; rollback_index_location 0; Flags 0; `avbtool 1.1.0`; salt `a31734c37a98…`; Hash `boot` sha256 **image_size=22.257.664** ≠ original_image_size=22.315.008; digest `8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632`; props fingerprint os_version 13 security_patch 2023-02-01; **no chain partition descriptors; no public key; no authentication**).
Cek: alignment 4096 kedua offset; region 22.257.664→22.315.008 (57.344 B) **tidak kosong** (trailing __fixups__ strings dari FDT15 + pad; FDT region end 22.310.975); percobaan rekonstruksi sha256(salt‖…) atas ukuran {22.257.664, 22.310.975, 22.315.008, 134.217.664, padded}, dengan/tanpa salt, padded-zeros — **semua ≠ digest**; `avbtool verify_image` (read-only, scratch): footer + NONE vbmeta struct **OK**, `sha256 digest of boot.img does not match digest in descriptor`; bandingkan dtbo: `dtbo: Successfully verified sha256 hash`; metode verifikasi MAP-01B digunakan ulang. Pencocokan hash dihitung `salt‖image[0:image_size]` (avbtool source lokal), tetapi hasil tidak cocok → **penyebab mismatch tidak terbukti; status BLOCKED dipertahankan**. Hash dihitung pada image sebelum appended vbmeta & padded footer area (image_size < original_image_size < vbmeta_offset), tetapi byte tambahan membuat rekonstruksi gagal. Ketidaksesuaian **tidak** otomatis berarti boot gagal (algorithm NONE + enforcement tak terbukti) tetapi secara artifact-level **BLOCKED**. Tidak ada perubahan AVB; tidak ada vbmeta baru.

## 9. Kompatibilitas kernel v7.2 (source/config-level; kernel binary UNPROVEN)

Pin: kernel `fd78d17954a86ea6ceb0c535e618ea129e09f8dd` (v7.2; Makefile `7.1.0`, release `7.1.0-sm7150+`); config SHA recomputed `c260b3af…`; LLVM 18.1.3. Source `v7.2-src` tersedia; **kernel Image biner tidak tersedia** → hanya source/config-level.
- `CONFIG_OF=y`, `CONFIG_OF_FLATTREE=y`, `CONFIG_ARM64=y`, `CONFIG_OF_OVERLAY=y`: kemampuan menerima & memproses FDT; **VERIFIED config**; bukan bukti DTB sweet benar.
- `CONFIG_ARM64_APPENDED_DTB*`: **tidak ada** mainline v7.2; jalur hv2 DTB-appended-ke-kernel tidak dipakai; kernel menerima DTB dari bootloader/EFI; PARTIAL.
- `CONFIG_EFI_STUB=y`: ada EFI stub; **tidak** bukti kompatibel Android boot image; PARTIAL.
- `CONFIG_CMDLINE=""`, `CMDLINE_FORCE`/`CMDLINE_EXTEND` unset: cmdline berasal bootloader/header; PARTIAL.
- `CONFIG_BUILD_ARM64_DT_OVERLAY` tidak ada; kernel tidak menerapkan DTBO stok di source ini; pemilihan overlay = bootloader. UNPROVEN runtime.
- Kemampuan kernel menerima DTB (VERIFIED config) ≠ DTB sweet benar ≠ DTBO diterapkan ≠ boot runtime sukses. Jalur stock 4.14.190-perf tidak = kernel v7.2; kompatibilitas hardware v7.2 (firmware etc.) di luar scope.

## 10. Bukti source & byte-level

Byte-level: hashes/ukuran §1; header parse + `unpack_bootimg`; `dtc` 16-FDT + entry34; tabel DTBO byte parse; footer/vbmeta byte parse + `avbtool verify_image` outputs; SHA256 recompute config.
Source: `configs/pins.env`, `.github/workflows/build-kernel-v7.2.yml`, `configs/kernel/sm7150-ut-v7.2.config`; `v7.2-src/arch/arm64/Kconfig`, `drivers/of/Kconfig`, `scripts/Makefile.dtbo`, `scripts/dtc/libfdt/mkdtboimg.py`; `kernel-sm7150` 4.14.254 (stok tree); repo docs `docs/audits/DTBO_COMPATIBILITY_COMPLETION.md`, `DTBO_FDTOOLVERLAY_CLARIFICATION.md`, `DTBO...`, `AVB_*`, `docs/02-PARAMETER-SWEET.md`, MAP-01B. Catatan MAP-01B bahwa `kernel-sm7150`=4.14.254 vs stok kernel 4.14.190-perf konsisten.
Dokumen repo yang mengutip URL ABL generic (SHIFTPHONES EDK2 fork) adalah **dokumen**, bukan source ABL lokal; tidak dianggap sweet-specific.

## 11. Matriks VERIFIED / PARTIAL / UNPROVEN / BLOCKED

| Klaim | Status |
|---|---|
| Artefak sumber konsisten MAP-01B; ukuran; SHA256; tersedia terbaca | VERIFIED |
| 16 FDT struktur valid; offset/size; identitas per tabel | VERIFIED |
| Tidak ada `xiaomi,sweet`/`qcom,sm7150`/`SWEET`/`k6`/board-id46 di FDT | VERIFIED (absen) |
| FDT#11 `qcom,sdmmagpie` msm-id365 board-id0 = base sweet | PARTIAL |
| FDT#11 + entry34 = sweet lengkap | PARTIAL |
| DTB dipilih bootloader; runtime DTB ke kernel | UNPROVEN |
| DTBO `0xd7b7ab1e` BE; 40; ids/revs/custom 0; total; offset/size | VERIFIED |
| Entry34 sweet; board46; msm365; kompatibel; panel; 493 fragments; fixups | VERIFIED |
| Entry34 match FDT#11 struktural | PARTIAL/VERIFIED structural |
| ABL memilih & menerapkan entry34 pada sweet | UNPROVEN |
| Generic Qualcomm EDK2 `GetDtboIdx/GetDtboNeeded/GetSocDtb/GetBoardDtb/DtboNeed/ApplyOverlay/dtbo_idx` | PARTIAL (source generic; sweet UNPROVEN) |
| `DtboNeed=FALSE` exact-match; `dtbo_idx=0`; panel/revision match | UNPROVEN/PARTIAL |
| AVB `AVBf`1.0; NONE; auth0; rollback0; Flags0; field offset/size; props | VERIFIED |
| boot hash `boot` sha256 image_size 22.257.664 salt digest | VERIFIED descriptor |
| boot hash digest dapat direproduksi | **BLOCKED** (mismatch; penyebab tak terbukti) |
| dtbo hash digest | VERIFIED (`avbtool`) |
| chain partition; public key; enforcement device; rollback policy | UNPROVEN |
| Penyebab boot mismatch diketahui | UNPROVEN + BLOCKED artifact |
| kernel v7.2 source @fd78d179; config sha; LLVM; release | VERIFIED |
| `CONFIG_OF*`/`OF_OVERLAY`/`EFI_STUB`/`CMDLINE*`/`APPENDED_DTB*` sesuai | VERIFIED config; aplikasi runtime UNPROVEN |
| kernel biner lokal; runtime boot | UNPROVEN |
| Jalur Android boot.img UT layak VERIFIED | UNPROVEN (lihat §13 p7) |

## 12. Blocker tersisa

1. **Boot AVB hash mismatch BLOCKED** (digest 8178fa32… tak direproduksi; struktur NONE ok); penyebab tak terbukti; dampak device enforcement UNPROVEN.
2. Tidak ada **source/binary ABL `sweet`** lokal; pemilihan DTB/DTBO runtime & `DtboNeed` & `dtbo_idx` tak terbukti; hanya generic EDK2 di dokumen.
3. Tidak ada **standalone vbmeta** artifact; chain `vbmeta_system`; public key; enforcement; rollback (PARTIAL hanya dari dokumen prior).
4. **Runtime DTB** ke kernel & merge entry34↔FDT#11 sukses tidak dapat diverifikasi read-only; stock base board-id=0 vs entry34 board-id=46 perlu hardware reading bootloader.
5. Kernel **source/config-level only**; kernel biner v7.2 tidak tersedia; kompatibilitas DTB/DTBO kernel UT mainline vs stok base DTB tidak terbukti (prior `__symbols__`/`FDT_ERR_BADOVERLAY` PARTIAL untuk UT, bukan stok).
6. `dtbo_idx` konflik (`0` pada dokumen prior vs DTBO 40-entry stok) tidak direkonsiliasi; `docs/02-PARAMETER-SWEET.md` `<46 0>` vs base FDT board-id 0.
7. `qcom,sm7150` tidak ditemukan di DTB stok (nama `sdmmagpie`); model sweet hanya `SWEET` di DTBO34 + AVB fingerprint.
8. Pin systemd `db11bab…` tetap tak ditemukan (MAP-01B); tidak ada perubahan.

## 13. Rekomendasi tahap berikutnya (tanpa memulai MAP-02/STAGE B.3)

1. **Jangan** mempertahankan klaim boot AVB sukses sampai mismatch dijelaskan; jika diperlukan, minta **read-only** pemeriksaan `avbtool` pada partisi `boot` asli dan log bootloader — **di luar scope audit ini**, bukan perubahan AVB.
2. Kumpulkan bukti runtime **read-only** (boot logs/`/proc/device-tree`, `androidboot.dtbo_idx`, `ro.boot.dtboardid`, `vbmeta` partition images dari backup file) sebelum klaim pemilihan DTBO.
3. Bandingkan DTB final kernel (`/sys/firmware/fdt`, `/proc/device-tree`) dengan FDT#11+entry34 untuk membuktikan merge, tanpa memodifikasi.
4. Lokalkan source ABL `sweet` atau versi ABL (read-only) untuk memverifikasi `GetDtboNeeded`/`GetDtboIdx`/`DtboNeed`.
5. Bangun analisis kernel UT v7.2 **hanya setelah** disetujui; gunakan DTB `qcom,sm7150-xiaomi-sweet` mainline + cek `__symbols__`/fixups (PARTIAL saat ini); **tidak ada perubahan file di audit ini**.
6. **Jalur Android boot.img sudah terbukti layak untuk Ubuntu Touch?** **UNPROVEN.** Format hv2 & kompatibilitas repo-level **PARTIAL**; tidak ada runtime; **tidak BLOCKED**, tetapi tidak VERIFIED. Artefak boot AVB `boot` mismatch = BLOCKED di layer artifact-level.

**STOP.** Tidak ada implementasi; MAP-02 & STAGE B.3 tidak dimulai.
