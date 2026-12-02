# Tahap 5B — Pelengkap Kompatibilitas DTBO Ubuntu Touch `sweet`

Tanggal audit: 2026-11-29  
Baseline repository: `4ff4564cb4556573c8590b2f9a6bd08b7497508c` (`main`)  
Laporan Tahap 3: `docs/audits/AVB_BOOT_AUDIT.md` (sudah di-commit)  
Laporan Tahap 4: `docs/audits/AVB_DTBO_FOLLOWUP.md` (dibuat Tahap 4, sengaja belum di-commit)

## 0. Ruang lingkup

Laporan ini hanya menyelesaikan bagian Tahap 5B yang belum selesai dari Tahap 4:

1. inventarisasi **seluruh 137 label** di `/__fixups__` dan pencocokannya terhadap `/__symbols__` DTB UT;
2. analisis `/__local_fixups__` — keberadaan, struktur, referensi, fungsi, dan dampaknya pada aplikasi overlay;
3. penelusuran mekanisme pemilihan DTB/DTBO Qualcomm `sweet`, hubungan `dtbo_idx=0`, serta apakah bootloader menerapkan atau mengabaikan overlay.

Pemeriksaan digest AVB, digest `dtbo`, struktur tabel DTBO, dan hash partisi **tidak diulang** di sini; semua itu sudah ada di laporan Tahap 3/Tahap 4. Tidak ada flash, penulisan partisi, perubahan source/DTB/DTBO/boot image/ubuntu image, commit, atau push. Satu-satunya perubahan repository adalah pembuatan laporan ini.

Setiap bagian diberi label eksplisit: **FAKTA** (terbaca langsung dari artifact/log/dokumen), **INTERPRETASI** (makna yang ditarik dari fakta), atau **UNKNOWN** (tidak bisa diputuskan dari bukti yang tersedia).

---

## 1. Ringkasan

| # | Temuan | Status | Kategori |
|---|---|---|---|
| 1 | `/__fixups__` DTBO entry 0 berisi 137 label unik dan 382 lokasi referensi | PASS | FAKTA |
| 2 | Dari 382 referensi: 87 adalah `target` fragment dan 295 adalah sel phandle properti | PASS | FAKTA |
| 3 | DTB UT tidak memiliki node `/__symbols__` sama sekali | FAIL untuk resolusi label | FAKTA |
| 4 | Label tersedia di `/__symbols__` DTB UT: **0**; unavailable: **134**; uncertain-token-present: **3** | WARNING | FAKTA + INTERPRETASI |
| 5 | `soc`, `q6core`, `tlmm` hanya muncul sebagai token/node-name/compatible string, bukan entri `/__symbols__` | TIDAK DAPAT DIPAKAI | FAKTA |
| 6 | `/__local_fixups__` ada: 19 fragment, 135 lokasi properti, 206 sel phandle, 35 nama properti unik | PASS | FAKTA |
| 7 | `/__local_fixups__` hanya menyesuaikan phandle lokal di dalam node buatan overlay; tidak menyediakan simbol base DTB | PASS | INTERPRETASI |
| 8 | Mekanisme umum Qualcomm/AOSP: SoC ID memilih DTB, board ID memilih DTBO, bootloader yang menerapkan overlay | PASS (generik) | FAKTA dari dokumen/source |
| 9 | Pada ABL Qualcomm generik, DTB yang sudah *exact match* dapat membuat DTBO tidak diperlukan (`DtboNeed=FALSE`) | PERLU KONFIRMASI untuk `sweet` | FAKTA generik + INTERPRETASI |
| 10 | `ro.boot.dtbo_idx=0` konsisten dengan indeks DTBO entry 0, tetapi berasal dari boot Android saat ini, bukan boot UT | PASS konsistensi / UNKNOWN perilaku UT | FAKTA + INTERPRETASI |
| 11 | Tidak ada source/binary bootloader `sweet`, serial log, atau `fastboot getvar all` yang membuktikan perlakuan bootloader terhadap DTBO UT | UNKNOWN | FAKTA |
| 12 | Kesimpulan akhir tetap **CONDITIONAL GO**, bukan `GO` tanpa syarat | CONDITIONAL | INTERPRETASI |

Tidak ada temuan baru yang membenarkan mengubah `vbmeta`, `boot`, `dtbo`, atau partisi lain.

---

## 2. Artifact dan sumber yang dipakai

### 2.1 Artifact lokal (read-only)

```text
11c94101e436bb68e736f64800357e8ccd488cbb03e612e131bcaa6f47812411  /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dts
595a2d667905c5904f35f1494d3f68e84c692c514d1d3fd7e65d60e85a41b67a  /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dtb
6b6c499551028dbb77dd153ac5f5424c371943f1488693f5b2509ba98073e000  /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/dts/ut.dts
d7a8c4bee2addf4a38caa8ecb4aab7c3073773b9b03edc12e4aaddcb82a5899d  arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dtb (salinan artifact UT)
```

`dtbo-entry0.dts` adalah hasil dekompilasi entry 0 dari tabel DTBO partisi saat ini. `ut.dts` adalah hasil dekompilasi DTB yang disisipkan ke `boot.img` UT. Keduanya berada di direktori sementara, bukan di partisi.

### 2.2 Dokumen dan source eksternal

| Sumber | Pokok yang dipakai |
|---|---|
| `https://source.android.com/docs/core/architecture/dto/syntax` | format `/plugin/`, `fragment@N`, `__overlay__`, label, override/append |
| `https://source.android.com/docs/core/architecture/dto/compile` | `dtc -@` menghasilkan `/__symbols__`; `androidboot.dtbo_idx=x,y,z` adalah indeks zero-based overlay yang diterapkan bootloader; symbol overlay tidak digabung ke symbol base |
| `https://source.android.com/docs/core/architecture/dto/partitions` | `id`, `rev`, `custom` pada `dt_table_entry` adalah identitas hardware opsional yang dapat dipakai bootloader; bootloader juga dapat membaca properti root DTB/DTBO |
| `https://source.android.com/docs/core/architecture/dto/multiple` | bootloader membaca SoC ID untuk memilih main DT dan board ID untuk memilih kumpulan overlay; overlay harus kompatibel dengan main DT |
| `https://source.android.com/docs/core/architecture/dto/implement` | main DT = bagian SoC, overlay = konfigurasi spesifik perangkat; keduanya harus menghasilkan DT lengkap setelah digabung |
| `https://android.googlesource.com/kernel/lk/+/8f097c46eb6fcc6ef873c4e9aad1493885d48d97/platform/msm_shared/dev_tree.c` | LK Qualcomm generik mencocokkan `platform_id`, `variant_id`, `soc_rev` |
| `https://raw.githubusercontent.com/SHIFTPHONES/android_bootable_bootloader_edk2/sos-3.x/QcomModulePkg/Library/BootLib/LocateDeviceTree.c` | ABL EDK2 Qualcomm generik: `GetDtboIdx()`, `GetDtboNeeded()`, `GetSocDtb()`, `GetBoardDtb()` |
| `https://raw.githubusercontent.com/SHIFTPHONES/android_bootable_bootloader_edk2/sos-3.x/QcomModulePkg/Library/BootLib/BootLinux.c` | ABL hanya memanggil `GetBoardDtb()`/`ApplyOverlay()` bila `DtboNeed==TRUE`; overlay diterapkan dengan `ufdt_apply_multi_overlay()` |
| `https://raw.githubusercontent.com/SHIFTPHONES/android_bootable_bootloader_edk2/sos-3.x/QcomModulePkg/Library/BootLib/UpdateCmdLine.c` | ABL menyusun `androidboot.dtbo_idx=<GetDtboIdx()>` |
| `https://lkml.iu.edu/2205.2/09904.html` | pernyataan bahwa application bootloader memilih platform DTBO berdasarkan platform ID (+ kombinasi seperti PMIC) dan mengoverlaykannya ke SoC DTB |

Semua sumber eksternal dibaca pada 2026-11-29. Sumber ABL/LK adalah **generik Qualcomm**, bukan source bootloader `sweet` yang terverifikasi.

---

## 3. FAKTA — garis besar isi `/__fixups__`

Pemarsingan dilakukan pada blok `__fixups__` di `dtbo-entry0.dts` baris 6369–6508.

```text
Jumlah label unik              : 137
Jumlah lokasi referensi        : 382
  - referensi target fragment  : 87
  - referensi sel phandle      : 295
Jumlah fragment@N di overlay   : 106
Jumlah target = <&label>       : 87
```

Bentuk entri sesuai dokumentasi internal DTC adalah:

```text
<label> = "<local-full-path>:<property-name>:<offset>" [, ...];
```

Contoh langsung dari artifact:

```dts
soc = "/fragment@0:target:0", "/fragment@3:target:0", ..., "/fragment@69:target:0";
lpass_core_hw_vote = "/fragment@0/__overlay__/lpi_pinctrl@62b40000:clocks:0";
bolero = "/fragment@1:target:0", ..., "/fragment@9:target:0";
```

Ini berarti 137 label tersebut adalah **referensi eksternal** yang harus diselesaikan bootloader/runtime overlay loader terhadap simbol di DTB base. Bukan sekadar daftar nama; setiap label memiliki satu atau beberapa lokasi phandle yang akan ditimpa dengan nilai phandle base DTB.

---

## 4. FAKTA + INTERPRETASI — pencocokan 137 label terhadap DTB UT

### 4.1 Metode klasifikasi

DTB UT (`ut.dts`) diperiksa dengan kriteria berikut:

- **AVAILABLE**: label muncul sebagai kunci di dalam node `/__symbols__` DTB UT.
- **UNAVAILABLE**: label tidak muncul sebagai kunci `/__symbols__` dan juga tidak muncul sebagai token yang dapat menyesatkan di tempat lain.
- **UNCERTAIN-TOKEN-PRESENT**: label tidak ada di `/__symbols__`, tetapi token dengan batas kata yang sama muncul di tempat lain (nama node/path atau string `compatible`). Ini **bukan** simbol yang dapat dipakai overlay.

### 4.2 Hasil utama

```text
UT DTB memiliki node /__symbols__ : TIDAK
Jumlah kunci /__symbols__          : 0
AVAILABLE                          : 0
UNAVAILABLE                        : 134
UNCERTAIN-TOKEN-PRESENT            : 3  (soc, q6core, tlmm)
```

Dokumen AOSP `dto/compile` menyatakan `dtc -@` menambahkan `/__symbols__` berisi daftar node ber-label yang dipakai DTO library untuk referensi. Karena DTB UT tidak memiliki node itu, **tidak ada satu pun dari 137 label yang dapat diselesaikan oleh jalur overlay standar** pada DTB UT.

### 4.3 Grup AVAILABLE — 0 label

Tidak ada entri. Tidak ada label dari `/__fixups__` yang cocok dengan kunci `/__symbols__` DTB UT.

### 4.4 Grup UNAVAILABLE — 134 label

Kolom “Baris” adalah nomor baris di `dtbo-entry0.dts`; kolom “Ref” adalah jumlah lokasi yang perlu fixup untuk label itu.

| No | Label | Ref | Baris | Grup |
|---:|---|---:|---:|---|
| 2 | `lpass_core_hw_vote` | 1 | 6371 | UNAVAILABLE |
| 3 | `bolero` | 10 | 6372 | UNAVAILABLE |
| 4 | `L10A` | 2 | 6373 | UNAVAILABLE |
| 5 | `L15A` | 1 | 6374 | UNAVAILABLE |
| 6 | `BOB` | 5 | 6375 | UNAVAILABLE |
| 7 | `sm6150_snd` | 3 | 6376 | UNAVAILABLE |
| 8 | `stub_codec` | 2 | 6377 | UNAVAILABLE |
| 9 | `ext_disp_audio_codec` | 2 | 6378 | UNAVAILABLE |
| 10 | `audio_apr` | 2 | 6379 | UNAVAILABLE |
| 12 | `wsa_swr_clk_active` | 1 | 6381 | UNAVAILABLE |
| 13 | `wsa_swr_data_active` | 1 | 6382 | UNAVAILABLE |
| 14 | `wsa_swr_clk_sleep` | 1 | 6383 | UNAVAILABLE |
| 15 | `wsa_swr_data_sleep` | 1 | 6384 | UNAVAILABLE |
| 16 | `spkr_1_sd_n_active` | 1 | 6385 | UNAVAILABLE |
| 17 | `spkr_1_sd_n_sleep` | 1 | 6386 | UNAVAILABLE |
| 18 | `spkr_2_sd_n_active` | 1 | 6387 | UNAVAILABLE |
| 19 | `spkr_2_sd_n_sleep` | 1 | 6388 | UNAVAILABLE |
| 21 | `wcd_intr_default` | 1 | 6390 | UNAVAILABLE |
| 22 | `glink_spi_xprt_wdsp` | 1 | 6391 | UNAVAILABLE |
| 23 | `wcd934x_mclk_default` | 2 | 6392 | UNAVAILABLE |
| 24 | `pm6150_gpios` | 2 | 6393 | UNAVAILABLE |
| 25 | `pm6150_clkdiv` | 1 | 6394 | UNAVAILABLE |
| 26 | `slim_aud` | 1 | 6395 | UNAVAILABLE |
| 27 | `dai_mi2s0` | 1 | 6396 | UNAVAILABLE |
| 28 | `qupv3_se4_i2c` | 1 | 6397 | UNAVAILABLE |
| 29 | `pm6150l_gpios` | 11 | 6398 | UNAVAILABLE |
| 30 | `thermal_zones` | 2 | 6399 | UNAVAILABLE |
| 31 | `pm6150_trip0` | 1 | 6400 | UNAVAILABLE |
| 32 | `pm6150_charger` | 3 | 6401 | UNAVAILABLE |
| 33 | `pm6150_trip1` | 1 | 6402 | UNAVAILABLE |
| 34 | `pm6150l_trip0` | 8 | 6403 | UNAVAILABLE |
| 35 | `CPU0` | 1 | 6404 | UNAVAILABLE |
| 36 | `CPU1` | 2 | 6405 | UNAVAILABLE |
| 37 | `CPU2` | 2 | 6406 | UNAVAILABLE |
| 38 | `CPU3` | 2 | 6407 | UNAVAILABLE |
| 39 | `CPU4` | 2 | 6408 | UNAVAILABLE |
| 40 | `CPU5` | 2 | 6409 | UNAVAILABLE |
| 41 | `CPU6` | 6 | 6410 | UNAVAILABLE |
| 42 | `CPU7` | 6 | 6411 | UNAVAILABLE |
| 43 | `pm6150l_trip1` | 7 | 6412 | UNAVAILABLE |
| 44 | `bcl_lvl0` | 2 | 6413 | UNAVAILABLE |
| 45 | `bcl_lvl1` | 2 | 6414 | UNAVAILABLE |
| 46 | `bcl_lvl2` | 2 | 6415 | UNAVAILABLE |
| 47 | `soc_trip` | 2 | 6416 | UNAVAILABLE |
| 48 | `mdss_mdp` | 23 | 6417 | UNAVAILABLE |
| 49 | `mdss_dsi0` | 2 | 6418 | UNAVAILABLE |
| 50 | `mdss_dsi1` | 2 | 6419 | UNAVAILABLE |
| 51 | `mdss_dsi_phy0` | 3 | 6420 | UNAVAILABLE |
| 52 | `mdss_dsi_phy1` | 2 | 6421 | UNAVAILABLE |
| 53 | `mdss_dsi0_pll` | 8 | 6422 | UNAVAILABLE |
| 54 | `mdss_dsi1_pll` | 4 | 6423 | UNAVAILABLE |
| 55 | `sde_te_active` | 1 | 6424 | UNAVAILABLE |
| 56 | `disp_pins_default` | 1 | 6425 | UNAVAILABLE |
| 57 | `sde_te_suspend` | 1 | 6426 | UNAVAILABLE |
| 58 | `pm6150_l13` | 2 | 6427 | UNAVAILABLE |
| 59 | `pm6150_l18` | 2 | 6428 | UNAVAILABLE |
| 60 | `lcdb_ldo_vreg` | 2 | 6429 | UNAVAILABLE |
| 61 | `lcdb_ncp_vreg` | 2 | 6430 | UNAVAILABLE |
| 62 | `sde_te1_active` | 1 | 6431 | UNAVAILABLE |
| 63 | `sde_te1_suspend` | 1 | 6432 | UNAVAILABLE |
| 64 | `sde_dp` | 4 | 6433 | UNAVAILABLE |
| 65 | `pm6150_pdphy` | 4 | 6434 | UNAVAILABLE |
| 66 | `sde_rscc` | 2 | 6435 | UNAVAILABLE |
| 67 | `qupv3_se3_4uart` | 1 | 6436 | UNAVAILABLE |
| 68 | `ufsphy_mem` | 1 | 6437 | UNAVAILABLE |
| 69 | `pm6150_l4` | 1 | 6438 | UNAVAILABLE |
| 70 | `pm6150l_l3` | 2 | 6439 | UNAVAILABLE |
| 71 | `ufshc_mem` | 2 | 6440 | UNAVAILABLE |
| 72 | `ufs_phy_gdsc` | 1 | 6441 | UNAVAILABLE |
| 73 | `pm6150_l19` | 2 | 6442 | UNAVAILABLE |
| 74 | `pm6150_l12` | 2 | 6443 | UNAVAILABLE |
| 75 | `sdhc_1` | 1 | 6444 | UNAVAILABLE |
| 76 | `sdc1_clk_on` | 1 | 6445 | UNAVAILABLE |
| 77 | `sdc1_cmd_on` | 1 | 6446 | UNAVAILABLE |
| 78 | `sdc1_data_on` | 1 | 6447 | UNAVAILABLE |
| 79 | `sdc1_rclk_on` | 1 | 6448 | UNAVAILABLE |
| 80 | `sdc1_clk_off` | 1 | 6449 | UNAVAILABLE |
| 81 | `sdc1_cmd_off` | 1 | 6450 | UNAVAILABLE |
| 82 | `sdc1_data_off` | 1 | 6451 | UNAVAILABLE |
| 83 | `sdc1_rclk_off` | 1 | 6452 | UNAVAILABLE |
| 84 | `sdhc_2` | 2 | 6453 | UNAVAILABLE |
| 85 | `pm6150l_l9` | 1 | 6454 | UNAVAILABLE |
| 86 | `pm6150l_l6` | 1 | 6455 | UNAVAILABLE |
| 87 | `sdc2_clk_on` | 1 | 6456 | UNAVAILABLE |
| 88 | `sdc2_cmd_on` | 1 | 6457 | UNAVAILABLE |
| 89 | `sdc2_data_on` | 1 | 6458 | UNAVAILABLE |
| 90 | `sdc2_cd_on` | 1 | 6459 | UNAVAILABLE |
| 91 | `sdc2_clk_off` | 1 | 6460 | UNAVAILABLE |
| 92 | `sdc2_cmd_off` | 1 | 6461 | UNAVAILABLE |
| 93 | `sdc2_data_off` | 1 | 6462 | UNAVAILABLE |
| 94 | `sdc2_cd_off` | 1 | 6463 | UNAVAILABLE |
| 95 | `qusb_phy0` | 4 | 6464 | UNAVAILABLE |
| 96 | `reserved_memory` | 1 | 6465 | UNAVAILABLE |
| 97 | `pm6150l_flash0` | 3 | 6466 | UNAVAILABLE |
| 98 | `pm6150l_torch0` | 3 | 6467 | UNAVAILABLE |
| 99 | `pm6150l_switch2` | 3 | 6468 | UNAVAILABLE |
| 100 | `S5A` | 3 | 6469 | UNAVAILABLE |
| 101 | `cam_cci0` | 2 | 6470 | UNAVAILABLE |
| 102 | `L16A` | 2 | 6471 | UNAVAILABLE |
| 103 | `L6A` | 4 | 6472 | UNAVAILABLE |
| 104 | `titan_top_gdsc` | 7 | 6473 | UNAVAILABLE |
| 105 | `clock_camcc` | 7 | 6474 | UNAVAILABLE |
| 106 | `cam_cci1` | 1 | 6475 | UNAVAILABLE |
| 107 | `cci2_active` | 1 | 6476 | UNAVAILABLE |
| 108 | `cci2_suspend` | 1 | 6477 | UNAVAILABLE |
| 109 | `L7C` | 3 | 6478 | UNAVAILABLE |
| 110 | `qupv3_se9_i2c` | 1 | 6479 | UNAVAILABLE |
| 111 | `S8C` | 1 | 6480 | UNAVAILABLE |
| 112 | `pm6150_qg` | 1 | 6481 | UNAVAILABLE |
| 113 | `pm6150_vadc` | 11 | 6482 | UNAVAILABLE |
| 114 | `pm6150l_vadc` | 6 | 6483 | UNAVAILABLE |
| 115 | `usb0` | 1 | 6484 | UNAVAILABLE |
| 116 | `usb_nop_phy` | 1 | 6485 | UNAVAILABLE |
| 117 | `usb_qmp_dp_phy` | 1 | 6486 | UNAVAILABLE |
| 118 | `qupv3_se7_i2c` | 1 | 6487 | UNAVAILABLE |
| 119 | `pm6150l_l11` | 2 | 6488 | UNAVAILABLE |
| 120 | `ts_release` | 1 | 6489 | UNAVAILABLE |
| 121 | `qupv3_se8_spi` | 1 | 6490 | UNAVAILABLE |
| 122 | `removed_region` | 1 | 6491 | UNAVAILABLE |
| 123 | `qcom_seecom` | 1 | 6492 | UNAVAILABLE |
| 124 | `qcom_smcinvoke` | 1 | 6493 | UNAVAILABLE |
| 125 | `sde_dp_aux_active` | 1 | 6494 | UNAVAILABLE |
| 126 | `sde_dp_usbplug_cc_active` | 1 | 6495 | UNAVAILABLE |
| 127 | `sde_dp_aux_suspend` | 1 | 6496 | UNAVAILABLE |
| 128 | `sde_dp_usbplug_cc_suspend` | 1 | 6497 | UNAVAILABLE |
| 129 | `pm6150_adc_tm` | 5 | 6498 | UNAVAILABLE |
| 130 | `pm6150l_adc_tm` | 5 | 6499 | UNAVAILABLE |
| 131 | `qupv3_se2_i2c` | 1 | 6500 | UNAVAILABLE |
| 132 | `nfc_int_active` | 1 | 6501 | UNAVAILABLE |
| 133 | `nfc_enable_active` | 2 | 6502 | UNAVAILABLE |
| 134 | `nfc_clk_req_active` | 1 | 6503 | UNAVAILABLE |
| 135 | `nfc_int_suspend` | 1 | 6504 | UNAVAILABLE |
| 136 | `nfc_enable_suspend` | 2 | 6505 | UNAVAILABLE |
| 137 | `nfc_clk_req_suspend` | 1 | 6506 | UNAVAILABLE |

### 4.5 Grup UNCERTAIN-TOKEN-PRESENT — 3 label

| Label | Ref | Bukti token di `ut.dts` | Status sebenarnya |
|---|---:|---|---|
| `soc` | 10 | alias/path `/soc@0/...` dan node `soc@0` (baris 14 dst., 897) | Bukan kunci `/__symbols__`; tetap tidak tersedia untuk fixup |
| `q6core` | 1 | `compatible = "qcom,q6core"` (baris 2273) | Hanya string compatible; bukan kunci `/__symbols__` |
| `tlmm` | 1 | `compatible = "qcom,sm7150-tlmm"` (baris 1662) | Hanya bagian string compatible; bukan kunci `/__symbols__` |

**Interpretasi:** ketiga token ini sengaja dipisahkan agar tidak dianggap “tersedia”. Overlay membutuhkan entri symbol table yang memetakan label ke path/node beserta phandle; kemunculan tekstual dalam alias, path, atau `compatible` tidak memenuhi syarat tersebut.

### 4.6 Dampak pada aplikasi overlay

Fakta pendukung dari Tahap 4 yang masih berlaku (tanpa mengulang digest):

```text
$ fdtoverlay -i unpack-ut/dtb -o ut-plus-stock-overlay.dtb -v dtbo-entry0.dtb
Failed to apply 'dtbo-entry0.dtb': FDT_ERR_BADOVERLAY
base blob does not have a '/__symbols__' node, make sure you have compiled the base blob with '-@' option
```

Kontrol dengan DTB base stok juga gagal `FDT_ERR_BADOVERLAY`, sehingga kegagalan ini **tidak boleh** dibaca sebagai bukti bahwa DTB stok pasti kompatibel. Kesimpulan amannya: overlay ini tidak terverifikasi dapat diterapkan oleh `fdtoverlay` offline ke DTB UT.

AOSP juga mencatat bahwa overlay tidak boleh merujuk node yang ditambahkan overlay sebelumnya karena overlay symbol table tidak digabung ke symbol table base. Ini memperkuat bahwa keberadaan `/__symbols__` di dalam DTBO sendiri tidak menyelamatkan resolusi 137 label eksternal di DTB UT.

---

## 5. FAKTA + INTERPRETASI — `/__local_fixups__`

### 5.1 Keberadaan dan ukuran

Blok `__local_fixups__` ada di `dtbo-entry0.dts` baris 6509–6952.

```text
Fragment dengan local fixup       : 19
Lokasi properti dengan fixup       : 135
Total sel phandle yang disebut     : 206
Nama properti unik                 : 35
```

Daftar fragment: `fragment@1`, `fragment@2`, `fragment@3`, `fragment@4`, `fragment@6`, `fragment@7`, `fragment@10`, `fragment@35`, `fragment@36`, `fragment@38`, `fragment@47`, `fragment@54`, `fragment@55`, `fragment@56`, `fragment@60`, `fragment@61`, `fragment@62`, `fragment@67`, `fragment@75`.

Prop dengan jumlah lokasi terbanyak: `pinctrl-0`=23, `qcom,dsi-panel`=23, `pinctrl-1`=21, `cam_vio-supply`=10, `clocks`=5, `eeprom-src`=5.

### 5.2 Inventaris lengkap 135 lokasi

“Cells” adalah nilai indeks/offset dalam properti hasil dekompilasi; jumlahnya sama dengan jumlah sel phandle yang perlu disesuaikan pada lokasi itu.

| No | Fragment | Path di dalam overlay | Properti | Cells | Jumlah | Baris |
|---:|---|---|---|---|---:|---:|
| 1 | `fragment@1` | `__overlay__/tx-macro@62ec0000` | `clocks` | 0x00 0x08 | 2 | 6516 |
| 2 | `fragment@1` | `__overlay__/tx-macro@62ec0000` | `qcom,tx-swr-gpios` | 0x00 | 1 | 6517 |
| 3 | `fragment@1` | `__overlay__/rx-macro@62ee0000` | `clocks` | 0x00 0x08 | 2 | 6521 |
| 4 | `fragment@1` | `__overlay__/rx-macro@62ee0000` | `qcom,rx-swr-gpios` | 0x00 | 1 | 6522 |
| 5 | `fragment@1` | `__overlay__/wsa-macro@62f00000` | `clocks` | 0x00 0x08 | 2 | 6526 |
| 6 | `fragment@1` | `__overlay__/wsa-macro@62f00000` | `qcom,wsa-swr-gpios` | 0x00 | 1 | 6527 |
| 7 | `fragment@1` | `__overlay__/wsa-macro@62f00000/wsa_swr_master/wsa881x@20170211` | `qcom,spkr-sd-n-node` | 0x00 | 1 | 6532 |
| 8 | `fragment@1` | `__overlay__/wsa-macro@62f00000/wsa_swr_master/wsa881x@20170212` | `qcom,spkr-sd-n-node` | 0x00 | 1 | 6536 |
| 9 | `fragment@1` | `__overlay__/wsa-macro@62f00000/wsa_swr_master/wsa881x@21170213` | `qcom,spkr-sd-n-node` | 0x00 | 1 | 6540 |
| 10 | `fragment@1` | `__overlay__/wsa-macro@62f00000/wsa_swr_master/wsa881x@21170214` | `qcom,spkr-sd-n-node` | 0x00 | 1 | 6544 |
| 11 | `fragment@1` | `__overlay__/va-macro@62f20000` | `clocks` | 0x00 | 1 | 6550 |
| 12 | `fragment@1` | `__overlay__/wcd937x-codec` | `qcom,wcd-rst-gpio-node` | 0x00 | 1 | 6554 |
| 13 | `fragment@1` | `__overlay__/wcd937x-codec` | `qcom,rx-slave` | 0x00 | 1 | 6555 |
| 14 | `fragment@1` | `__overlay__/wcd937x-codec` | `qcom,tx-slave` | 0x00 | 1 | 6556 |
| 15 | `fragment@2` | `__overlay__` | `qcom,cdc-dmic01-gpios` | 0x00 | 1 | 6564 |
| 16 | `fragment@2` | `__overlay__` | `qcom,cdc-dmic23-gpios` | 0x00 | 1 | 6565 |
| 17 | `fragment@2` | `__overlay__` | `qcom,wsa-devs` | 0x00 0x04 0x08 0x0c | 4 | 6566 |
| 18 | `fragment@2` | `__overlay__` | `qcom,codec-aux-devs` | 0x00 | 1 | 6567 |
| 19 | `fragment@2` | `__overlay__` | `qcom,msm_audio_ssr_devs` | 0x08 | 1 | 6568 |
| 20 | `fragment@3` | `__overlay__/cdc_dmic01_pinctrl` | `pinctrl-0` | 0x00 0x04 | 2 | 6577 |
| 21 | `fragment@3` | `__overlay__/cdc_dmic01_pinctrl` | `pinctrl-1` | 0x00 0x04 | 2 | 6578 |
| 22 | `fragment@3` | `__overlay__/cdc_dmic23_pinctrl` | `pinctrl-0` | 0x00 0x04 | 2 | 6582 |
| 23 | `fragment@3` | `__overlay__/cdc_dmic23_pinctrl` | `pinctrl-1` | 0x00 0x04 | 2 | 6583 |
| 24 | `fragment@3` | `__overlay__/rx_swr_clk_data_pinctrl` | `pinctrl-0` | 0x00 0x04 | 2 | 6587 |
| 25 | `fragment@3` | `__overlay__/rx_swr_clk_data_pinctrl` | `pinctrl-1` | 0x00 0x04 | 2 | 6588 |
| 26 | `fragment@3` | `__overlay__/tx_swr_clk_data_pinctrl` | `pinctrl-0` | 0x00 0x04 0x08 | 3 | 6592 |
| 27 | `fragment@3` | `__overlay__/tx_swr_clk_data_pinctrl` | `pinctrl-1` | 0x00 0x04 0x08 | 3 | 6593 |
| 28 | `fragment@3` | `__overlay__/msm_cdc_pinctrl@29` | `pinctrl-0` | 0x00 | 1 | 6597 |
| 29 | `fragment@3` | `__overlay__/msm_cdc_pinctrl@29` | `pinctrl-1` | 0x00 | 1 | 6598 |
| 30 | `fragment@3` | `__overlay__/msm_cdc_pinctrl@24` | `pinctrl-0` | 0x00 | 1 | 6602 |
| 31 | `fragment@3` | `__overlay__/msm_cdc_pinctrl@24` | `pinctrl-1` | 0x00 | 1 | 6603 |
| 32 | `fragment@3` | `__overlay__/wcd-dsp-mgr@2` | `qcom,wdsp-components` | 0x00 0x08 | 2 | 6607 |
| 33 | `fragment@4` | `__overlay__/tavil_codec` | `interrupt-parent` | 0x00 | 1 | 6617 |
| 34 | `fragment@4` | `__overlay__/tavil_codec` | `qcom,wcd-rst-gpio-node` | 0x00 | 1 | 6618 |
| 35 | `fragment@4` | `__overlay__/tavil_codec` | `clocks` | 0x00 | 1 | 6619 |
| 36 | `fragment@4` | `__overlay__/tavil_codec` | `cdc-vdd-buck-supply` | 0x00 | 1 | 6620 |
| 37 | `fragment@4` | `__overlay__/tavil_codec` | `cdc-buck-sido-supply` | 0x00 | 1 | 6621 |
| 38 | `fragment@4` | `__overlay__/tavil_codec` | `cdc-vdd-tx-h-supply` | 0x00 | 1 | 6622 |
| 39 | `fragment@4` | `__overlay__/tavil_codec` | `cdc-vdd-rx-h-supply` | 0x00 | 1 | 6623 |
| 40 | `fragment@4` | `__overlay__/tavil_codec` | `cdc-vddpx-1-supply` | 0x00 | 1 | 6624 |
| 41 | `fragment@6` | `__overlay__` | `qcom,cdc-dmic01-gpios` | 0x00 | 1 | 6632 |
| 42 | `fragment@6` | `__overlay__` | `qcom,cdc-dmic23-gpios` | 0x00 | 1 | 6633 |
| 43 | `fragment@6` | `__overlay__` | `qcom,pri-mi2s-gpios` | 0x00 | 1 | 6634 |
| 44 | `fragment@6` | `__overlay__` | `qcom,codec-aux-devs` | 0x00 | 1 | 6635 |
| 45 | `fragment@6` | `__overlay__` | `qcom,msm_audio_ssr_devs` | 0x08 | 1 | 6636 |
| 46 | `fragment@7` | `__overlay__/msm_cdc_pinctrl_pri` | `pinctrl-0` | 0x00 0x04 0x08 0x0c | 4 | 6645 |
| 47 | `fragment@7` | `__overlay__/msm_cdc_pinctrl_pri` | `pinctrl-1` | 0x00 0x04 0x08 0x0c | 4 | 6646 |
| 48 | `fragment@10` | `__overlay__/aw882xx_smartpa@34` | `pinctrl-0` | 0x00 | 1 | 6656 |
| 49 | `fragment@10` | `__overlay__/aw882xx_smartpa@34` | `pinctrl-1` | 0x00 | 1 | 6657 |
| 50 | `fragment@10` | `__overlay__/aw882xx_smartpa@35` | `pinctrl-0` | 0x00 | 1 | 6661 |
| 51 | `fragment@10` | `__overlay__/aw882xx_smartpa@35` | `pinctrl-1` | 0x00 | 1 | 6662 |
| 52 | `fragment@35` | `__overlay__/qcom,mdss_dsi_k6_38_0c_0a_fhd_dsc_video` | `qcom,panel-supply-entries` | 0x00 | 1 | 6672 |
| 53 | `fragment@36` | `__overlay__/qcom,dsi-display@0` | `qcom,dsi-panel` | 0x00 | 1 | 6682 |
| 54 | `fragment@36` | `__overlay__/qcom,dsi-display@1` | `qcom,dsi-panel` | 0x00 | 1 | 6686 |
| 55 | `fragment@36` | `__overlay__/qcom,dsi-display@2` | `qcom,dsi-panel` | 0x00 | 1 | 6690 |
| 56 | `fragment@36` | `__overlay__/qcom,dsi-display@3` | `qcom,dsi-panel` | 0x00 | 1 | 6694 |
| 57 | `fragment@36` | `__overlay__/qcom,dsi-display@4` | `qcom,dsi-panel` | 0x00 | 1 | 6698 |
| 58 | `fragment@36` | `__overlay__/qcom,dsi-display@5` | `qcom,dsi-panel` | 0x00 | 1 | 6702 |
| 59 | `fragment@36` | `__overlay__/qcom,dsi-display@6` | `qcom,dsi-panel` | 0x00 | 1 | 6706 |
| 60 | `fragment@36` | `__overlay__/qcom,dsi-display@7` | `qcom,dsi-panel` | 0x00 | 1 | 6710 |
| 61 | `fragment@36` | `__overlay__/qcom,dsi-display@8` | `qcom,dsi-panel` | 0x00 | 1 | 6714 |
| 62 | `fragment@36` | `__overlay__/qcom,dsi-display@9` | `qcom,dsi-panel` | 0x00 | 1 | 6718 |
| 63 | `fragment@36` | `__overlay__/qcom,dsi-display@10` | `qcom,dsi-panel` | 0x00 | 1 | 6722 |
| 64 | `fragment@36` | `__overlay__/qcom,dsi-display@11` | `qcom,dsi-panel` | 0x00 | 1 | 6726 |
| 65 | `fragment@36` | `__overlay__/qcom,dsi-display@12` | `qcom,dsi-panel` | 0x00 | 1 | 6730 |
| 66 | `fragment@36` | `__overlay__/qcom,dsi-display@13` | `qcom,dsi-panel` | 0x00 | 1 | 6734 |
| 67 | `fragment@36` | `__overlay__/qcom,dsi-display@14` | `qcom,dsi-panel` | 0x00 | 1 | 6738 |
| 68 | `fragment@36` | `__overlay__/qcom,dsi-display@15` | `qcom,dsi-panel` | 0x00 | 1 | 6742 |
| 69 | `fragment@36` | `__overlay__/qcom,dsi-display@16` | `qcom,dsi-panel` | 0x00 | 1 | 6746 |
| 70 | `fragment@36` | `__overlay__/qcom,dsi-display@17` | `qcom,dsi-panel` | 0x00 | 1 | 6750 |
| 71 | `fragment@36` | `__overlay__/qcom,dsi-display@18` | `qcom,dsi-panel` | 0x00 | 1 | 6754 |
| 72 | `fragment@36` | `__overlay__/qcom,dsi-display@19` | `qcom,dsi-panel` | 0x00 | 1 | 6758 |
| 73 | `fragment@36` | `__overlay__/qcom,dsi-display@20` | `qcom,dsi-panel` | 0x00 | 1 | 6762 |
| 74 | `fragment@36` | `__overlay__/qcom,dsi-display@21` | `qcom,dsi-panel` | 0x00 | 1 | 6766 |
| 75 | `fragment@36` | `__overlay__/qcom,dsi-display@22` | `qcom,dsi-panel` | 0x00 | 1 | 6770 |
| 76 | `fragment@36` | `__overlay__/qcom,dsi-display` | `qcom,dsi-display-list` | 0x00 0x04 0x08 0x0c 0x10 0x14 0x18 0x1c 0x20 0x24 0x28 0x2c 0x30 0x34 0x38 0x3c 0x40 0x44 0x48 0x4c 0x50 | 21 | 6774 |
| 77 | `fragment@36` | `__overlay__/qcom,dsi-display-secondary` | `qcom,dsi-display-list` | 0x00 0x04 | 2 | 6778 |
| 78 | `fragment@38` | `__overlay__` | `connectors` | 0x04 0x08 0x10 | 3 | 6786 |
| 79 | `fragment@47` | `__overlay__/gpio_keys` | `pinctrl-0` | 0x00 | 1 | 6795 |
| 80 | `fragment@54` | `__overlay__/qcom,eeprom@0` | `cam_vio-supply` | 0x00 | 1 | 6805 |
| 81 | `fragment@54` | `__overlay__/qcom,eeprom@0` | `pinctrl-0` | 0x00 0x04 | 2 | 6806 |
| 82 | `fragment@54` | `__overlay__/qcom,eeprom@0` | `pinctrl-1` | 0x00 0x04 | 2 | 6807 |
| 83 | `fragment@54` | `__overlay__/qcom,eeprom@2` | `cam_vio-supply` | 0x00 | 1 | 6811 |
| 84 | `fragment@54` | `__overlay__/qcom,eeprom@3` | `cam_vio-supply` | 0x00 | 1 | 6815 |
| 85 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `led-flash-src` | 0x00 | 1 | 6819 |
| 86 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `actuator-src` | 0x00 | 1 | 6820 |
| 87 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `eeprom-src` | 0x00 | 1 | 6821 |
| 88 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `cam_vio-supply` | 0x00 | 1 | 6822 |
| 89 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `pinctrl-0` | 0x00 0x04 | 2 | 6823 |
| 90 | `fragment@54` | `__overlay__/qcom,cam-sensor@0` | `pinctrl-1` | 0x00 0x04 | 2 | 6824 |
| 91 | `fragment@54` | `__overlay__/qcom,cam-sensor@2` | `eeprom-src` | 0x00 | 1 | 6828 |
| 92 | `fragment@54` | `__overlay__/qcom,cam-sensor@2` | `cam_vio-supply` | 0x00 | 1 | 6829 |
| 93 | `fragment@54` | `__overlay__/qcom,cam-sensor@2` | `cam_vana-supply` | 0x00 | 1 | 6830 |
| 94 | `fragment@54` | `__overlay__/qcom,cam-sensor@2` | `pinctrl-0` | 0x00 0x04 | 2 | 6831 |
| 95 | `fragment@54` | `__overlay__/qcom,cam-sensor@2` | `pinctrl-1` | 0x00 0x04 | 2 | 6832 |
| 96 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `led-flash-src` | 0x00 | 1 | 6836 |
| 97 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `eeprom-src` | 0x00 | 1 | 6837 |
| 98 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `actuator-src` | 0x00 | 1 | 6838 |
| 99 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `cam_vio-supply` | 0x00 | 1 | 6839 |
| 100 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `cam_vana-supply` | 0x00 | 1 | 6840 |
| 101 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `pinctrl-0` | 0x00 0x04 0x08 | 3 | 6841 |
| 102 | `fragment@54` | `__overlay__/qcom,cam-sensor@3` | `pinctrl-1` | 0x00 0x04 0x08 | 3 | 6842 |
| 103 | `fragment@55` | `__overlay__/qcom,eeprom@1` | `cam_vio-supply` | 0x00 | 1 | 6852 |
| 104 | `fragment@55` | `__overlay__/qcom,eeprom@1` | `cam_vana-supply` | 0x00 | 1 | 6853 |
| 105 | `fragment@55` | `__overlay__/qcom,eeprom@1` | `cam_v_custom1-supply` | 0x00 | 1 | 6854 |
| 106 | `fragment@55` | `__overlay__/qcom,eeprom@1` | `pinctrl-0` | 0x00 0x04 0x08 | 3 | 6855 |
| 107 | `fragment@55` | `__overlay__/qcom,eeprom@1` | `pinctrl-1` | 0x00 0x04 0x08 | 3 | 6856 |
| 108 | `fragment@55` | `__overlay__/qcom,eeprom@4` | `cam_vio-supply` | 0x00 | 1 | 6860 |
| 109 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `eeprom-src` | 0x00 | 1 | 6864 |
| 110 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `cam_vio-supply` | 0x00 | 1 | 6865 |
| 111 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `cam_vana-supply` | 0x00 | 1 | 6866 |
| 112 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `cam_v_custom1-supply` | 0x00 | 1 | 6867 |
| 113 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `pinctrl-0` | 0x00 0x04 0x08 | 3 | 6868 |
| 114 | `fragment@55` | `__overlay__/qcom,cam-sensor@1` | `pinctrl-1` | 0x00 0x04 0x08 | 3 | 6869 |
| 115 | `fragment@55` | `__overlay__/qcom,cam-sensor@4` | `led-flash-src` | 0x00 | 1 | 6873 |
| 116 | `fragment@55` | `__overlay__/qcom,cam-sensor@4` | `eeprom-src` | 0x00 | 1 | 6874 |
| 117 | `fragment@55` | `__overlay__/qcom,cam-sensor@4` | `cam_vio-supply` | 0x00 | 1 | 6875 |
| 118 | `fragment@55` | `__overlay__/qcom,cam-sensor@4` | `pinctrl-0` | 0x00 0x04 | 2 | 6876 |
| 119 | `fragment@55` | `__overlay__/qcom,cam-sensor@4` | `pinctrl-1` | 0x00 0x04 | 2 | 6877 |
| 120 | `fragment@56` | `__overlay__/fingerprint_fpc` | `pinctrl-0` | 0x00 | 1 | 6887 |
| 121 | `fragment@56` | `__overlay__/fingerprint_fpc` | `pinctrl-1` | 0x00 | 1 | 6888 |
| 122 | `fragment@56` | `__overlay__/fingerprint_fpc` | `pinctrl-2` | 0x00 | 1 | 6889 |
| 123 | `fragment@56` | `__overlay__/onewire_gpio` | `pinctrl-0` | 0x00 | 1 | 6893 |
| 124 | `fragment@56` | `__overlay__/onewire_gpio` | `pinctrl-1` | 0x00 | 1 | 6894 |
| 125 | `fragment@60` | `__overlay__/bq25970-standalone@66` | `pinctrl-0` | 0x00 0x04 | 2 | 6904 |
| 126 | `fragment@60` | `__overlay__/aw8624_haptic@5A` | `pinctrl-0` | 0x00 | 1 | 6908 |
| 127 | `fragment@60` | `__overlay__/aw8624_haptic@5A` | `pinctrl-1` | 0x00 | 1 | 6909 |
| 128 | `fragment@60` | `__overlay__/aw8624_haptic@5A` | `pinctrl-2` | 0x00 | 1 | 6910 |
| 129 | `fragment@61` | `__overlay__` | `qcom,battery-data` | 0x00 | 1 | 6918 |
| 130 | `fragment@62` | `__overlay__` | `qcom,battery-data` | 0x00 | 1 | 6925 |
| 131 | `fragment@67` | `__overlay__/gt9896@5d` | `pinctrl-0` | 0x00 | 1 | 6934 |
| 132 | `fragment@67` | `__overlay__/gt9896@5d` | `pinctrl-1` | 0x00 0x04 | 2 | 6935 |
| 133 | `fragment@67` | `__overlay__/focaltech@38` | `pinctrl-0` | 0x00 | 1 | 6939 |
| 134 | `fragment@67` | `__overlay__/focaltech@38` | `pinctrl-1` | 0x00 0x04 | 2 | 6940 |
| 135 | `fragment@75` | `__overlay__` | `connectors` | 0x04 0x08 0x0c | 3 | 6948 |

### 5.3 Fungsi

**FAKTA (dokumentasi internal DTC):** `/__fixups__` mencatat referensi ke label di luar DTBO, sedangkan `/__local_fixups__` mencatat lokasi referensi antar-node di dalam DTBO itu sendiri yang phandle-nya harus di-offset saat runtime loader menempatkan overlay.

**INTERPRETASI:** dalam artifact ini, 135 lokasi/206 sel lokal adalah phandle antar fragmen overlay — misalnya `pinctrl-0`, `qcom,dsi-panel`, `cam_vio-supply`, `clocks`, dan `eeprom-src`. Ini menunjukkan overlay sangat bergantung pada node yang dibuatnya sendiri. Namun ini adalah masalah **internal overlay**, bukan solusi untuk ketiadaan `/__symbols__` di DTB UT.

### 5.4 Dampak pada aplikasi overlay

- `/__local_fixups__` dapat diproses hanya setelah fragment overlay berada di tree; ia tidak mencari label di base DTB.
- Karena 137 label eksternal tetap memerlukan `/__symbols__` base DTB, keberadaan `/__local_fixups__` tidak mengubah status WARNING pada kompatibilitas struktural.
- Jika bootloader mengabaikan DTBO, 135 local fixup tidak pernah diproses dan DTB UT tetap mandiri.
- Jika bootloader menerapkan DTBO, local fixup akan diproses bersama overlay, tetapi resolusi label eksternal tetap menjadi titik kegagalan yang belum teratasi pada DTB UT.

---

## 6. FAKTA — mekanisme pemilihan DTB/DTBO

### 6.1 AOSP: apa yang seharusnya dilakukan bootloader

Dari dokumentasi AOSP:

- Android 9 mensyaratkan partisi DTBO; bootloader harus secara dinamis mengoverlay DT spesifik perangkat ke DT SoC.
- `androidboot.dtbo_idx=x,y,z` adalah indeks **zero-based** dari DTO yang **diterapkan bootloader** ke base DT, dalam urutan aplikasi.
- Bootloader harus mengidentifikasi board dan memilih overlay yang sesuai; untuk beberapa DT, bootloader membaca SoC ID untuk memilih main DT dan board ID untuk memilih kumpulan overlay.
- Field `id`, `rev`, dan `custom` pada `dt_table_entry` bersifat opsional dan dapat dipakai bootloader sebagai identitas hardware; bila tidak cukup, bootloader dapat membaca properti di root DTB/DTBO.

Ini menjelaskan arti umum `dtbo_idx=0`: indeks 0 dari tabel DTBO yang diterapkan. Ini **bukan** bukti bahwa DTBO diterapkan ke DTB UT pada boot berikutnya.

### 6.2 Qualcomm LK generik

Source LK Qualcomm yang dibaca menunjukkan `dev_tree_get_entry_ptr()` mencocokkan entri dengan:

```c
if ((dt_entry_ptr->platform_id == board_platform_id()) &&
    (dt_entry_ptr->variant_id == board_hardware_id()) &&
    (dt_entry_ptr->soc_rev == board_soc_version()))
```

Ada pula cabang pencocokan dengan `soc_rev <= board_soc_version()` untuk memilih entri terbaik. Ini adalah bukti generik bahwa bootloader Qualcomm dapat memakai identitas hardware untuk memilih DTB/DTBO, bukan bukti implementasi `sweet`.

### 6.3 Qualcomm ABL/EDK2 generik

Source ABL EDK2 yang dibaca menunjukkan alur berikut:

```c
/* LocateDeviceTree.c */
STATIC BOOLEAN DtboNeed = TRUE;
INT32 GetDtboIdx (VOID) { return DtboIdx; }
...
if (CheckAllBitsSet (CurDtbInfo.DtMatchVal)) {
  DEBUG ((EFI_D_VERBOSE, "Exact DTB match found. DTBO search is not required\n"));
  DtboNeed = FALSE;
}
...
DtboIdx = DtboCount;   /* di GetBoardDtb() */

/* BootLinux.c */
DtboCheckNeeded = GetDtboNeeded ();
if (DtboCheckNeeded == TRUE) {
  BoardDtb = GetBoardDtb (Info, BootParamlistPtr->DtboImgBuffer);
  AppendToDtList (&DtsList, BoardDtb, fdt_totalsize (BoardDtb));
}
Status = ApplyOverlay (..., SocDtb, DtsList);  /* ufdt_apply_multi_overlay() */

/* UpdateCmdLine.c */
DtboIdx = GetDtboIdx ();
AsciiSPrint (DtboIdxStr, sizeof (DtboIdxStr), "%a%d", AndroidBootDtboIdx, DtboIdx);
```

**FAKTA:** pada source generik ini, DTB yang sudah *exact match* dapat membuat ABL menandai DTBO tidak diperlukan, dan overlay hanya diproses bila `DtboNeed==TRUE`.

**INTERPRETASI:** karena DTB UT memiliki `qcom,msm-id = <0x16d 0x00>` dan `qcom,board-id = <0x2e 0x00>`, ada mekanisme generik yang mungkin membuat bootloader mengabaikan DTBO. Namun apakah `sweet` memakai ABL versi dengan logika ini, apakah kriteria *exact match*-nya terpenuhi oleh DTB UT, dan apakah ia benar-benar mengabaikan DTBO — semuanya belum terbukti.

### 6.4 LKML

LKML mengutip penjelasan bahwa application bootloader memilih platform DTBO berdasarkan platform ID plus kombinasi seperti PMIC, lalu mengoverlaykan platform DTBO tersebut ke SoC DTB. Ini mendukung model umum AOSP/Qualcomm, tetapi tetap bukan log dari perangkat ini.

### 6.5 Apa yang ditemukan secara lokal

Pencarian di repository dan artifact sementara tidak menemukan:

- source bootloader `sweet`, binary `aboot`/`abl`, atau firmware bootloader lain yang dapat dibaca;
- serial/UART log bootloader;
- `fastboot getvar all`;
- log boot UT pertama atau `/proc/cmdline` dari boot UT.

`docs/02-PARAMETER-SWEET.md` mencatat bootloader unlocked dan `qcom,board-id = <46 0>` (`0x2e 0x00`), tetapi itu adalah dokumentasi parameter perangkat, bukan bukti kebijakan bootloader.

### 6.6 Hubungan `dtbo_idx=0` dengan DTBO entry 0

Fakta yang sudah ada di Tahap 4 (tidak dihitung ulang di sini):

```text
DTBO partition : 1 entry
entry[0]       : dt_size=214242, dt_offset=64, id=0, rev=0
DTBO root      : qcom,msm-id=<0x16d 0x00>, qcom,board-id=<0x2e 0x00>
UT DTB root    : qcom,msm-id=<0x16d 0x00>, qcom,board-id=<0x2e 0x00>
Properti Android : ro.boot.dtbo_idx=0, ro.boot.dtb_idx=0
```

**FAKTA:** angka `0` konsisten dengan satu-satunya entry DTBO dan dengan semantik zero-based AOSP.

**INTERPRETASI:** properti itu diamati pada sistem Android yang sedang berjalan, bukan pada UT. Ia menunjukkan bootloader pernah melaporkan indeks 0 untuk konfigurasi stok; ia tidak membuktikan bahwa bootloader akan memilih, menerapkan, atau bahkan memerlukan entry 0 saat DTB UT dipakai.

**UNKNOWN:** apakah `androidboot.dtbo_idx` akan muncul pada cmdline UT, dan jika muncul apakah nilainya tetap `0`, berubah, atau dihilangkan.

---

## 7. UNKNOWN — batas yang tidak boleh dilampaui

Berikut tetap **UNKNOWN** setelah Tahap 5B:

1. Varian bootloader `sweet` yang sebenarnya dipakai (LK, ABL/EDK2, atau varian vendor lain) dan versinya.
2. Kriteria nyata pemilihan DTBO pada `sweet`: `msm-id`, `board-id`, `dt_table_entry.id/rev/custom`, `compatible`, atau kombinasi lain.
3. Apakah bootloader `sweet` menerapkan `DtboNeed=FALSE` untuk DTB UT yang dianggap exact match.
4. Apakah bootloader mencoba overlay dan gagal, mengabaikan DTBO dengan sengaja, atau menerapkan DTBO dengan library yang lebih toleran terhadap ketiadaan `/__symbols__`.
5. Apakah kegagalan overlay bersifat fatal, diabaikan, atau menghasilkan DT yang tetap dipakai kernel.
6. Isi `cmdline` UT saat boot pertama, terutama `androidboot.dtbo_idx` dan `androidboot.dtb_idx`.
7. Perilaku AVB/enforcement bootloader — ini bukan objek Tahap 5B dan tetap UNKNOWN seperti Tahap 3/4.

Karena itu, **jangan** menyimpulkan “bootloader pasti menerapkan DTBO”, “bootloader pasti mengabaikan DTBO”, atau “boot aman karena `dtbo_idx=0`”.

---

## 8. Kesimpulan Tahap 5B

**FAKTA:** seluruh 137 label `/__fixups__` telah diinventarisasi. DTB UT tidak memiliki `/__symbols__`, sehingga 0 label tersedia, 134 unavailable, dan 3 hanya berupa token tekstual yang tidak dapat dipakai. `/__local_fixups__` juga lengkap dan konsisten secara internal (19 fragment, 135 properti, 206 sel), tetapi tidak menyelesaikan referensi eksternal.

**INTERPRETASI:** secara struktural, DTBO stok tidak siap diterapkan ke DTB UT melalui jalur overlay standar. Namun mekanisme Qualcomm/AOSP generik memberi kemungkinan bahwa bootloader dapat mengabaikan DTBO bila DTB dianggap sudah exact match; `msm-id`/`board-id` yang cocok mendukung kemungkinan ini, bukan membuktikannya.

**UNKNOWN:** perilaku bootloader `sweet` terhadap DTBO UT tidak terbukti tanpa log bootloader, `fastboot getvar all`, source/firmware bootloader, atau boot UT pertama.

Status keseluruhan tetap **CONDITIONAL GO**, sama seperti Tahap 3 dan Tahap 4. Tahap 5B tidak menambah blocker baru yang terbukti, tetapi juga tidak mengubah dua ketidakpastian utama menjadi `GO`.

Tidak ada rekomendasi untuk menonaktifkan AVB, menulis `vbmeta`, menulis `dtbo`, atau flashing berdasarkan laporan ini.

Data yang masih paling berguna: serial log bootloader, `fastboot getvar all`, dokumentasi bootloader `sweet`, dan `/proc/cmdline`/`dmesg` dari boot UT pertama jika diizinkan.

---

## 9. Reproduksi singkat

```sh
# parse blok __fixups__ dan __local_fixups__ (script ada di /tmp, bukan di repo)
python3 /data/data/com.termux/files/usr/tmp/opencode/audit-stage5b/parse_fixups.py \
  /data/data/com.termux/files/usr/tmp/opencode/audit-stage4/dtbo-entry0.dts

# Cek simbol DTB UT
grep -n '__symbols__' /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/dts/ut.dts

# Cek token yang tidak dianggap simbol
grep -nE '(^|[^A-Za-z0-9_])soc([^A-Za-z0-9_]|$)|(^|[^A-Za-z0-9_])q6core([^A-Za-z0-9_]|$)|(^|[^A-Za-z0-9_])tlmm([^A-Za-z0-9_]|$)' \
  /data/data/com.termux/files/usr/tmp/opencode/audit-stage3/dts/ut.dts
```

Laporan ini sengaja dibiarkan **untracked / belum di-commit / belum di-push**.
