# MAP-19A — Boot Image & AVB Evidence Reconciliation (READ-ONLY, NO HALIUM)

**MAP-19A, bukan MAP-20.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia. **Read-only forensic; not rewriting MAP-01..MAP-19.**

## 1. Kondisi awal & artefak yang benar-benar ditemukan
`main`; HEAD `ae144ba…`; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; `git status` before clean + uncommitted `native/*` + MAP-18 source changes (not touched kita); MAP-01→19 read. **No `/dev/block`,`dd`,block read/write,no flash,no reboot,no patched vbmeta/boot,no AVB disable/bypass,no extraction rewrite,no fs/rootfs change,no pin/kernel change,no download,no commit/push.** no MAP-20.

**Artefak (located, not assumed old path; sizes+SHA256 re-verified read-only):**
- `/sdcard/KOS-DIAG/boot-current.img` **134.217.728** sha **`480282ad6207b5c625c091743a1260fa4bc22cead002d98000d23f104cb0c522`**. `ANDROID!`hv2. **AVB `boot-current` BLOCKED.**
- `/sdcard/KOS-DIAG/boot-miui-backup.img` same sha (identical).
- **`/sdcard/Download/miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM_df828d33c5_13.0.zip`** `boot.img`, vbmeta etc.
- **`/sdcard/Download/sweet_id_global_images_V14.0.2.0.TKFIDXM_20230321.0000.00_13.0_id_8e9aac828d.tgz`** (6.192.054.823 sha `1f57945a…ac40`) member **`sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0/images/boot.img`** **134.217.728 sha `2160126b00462780e6779b3bc605b25041d80c9269809c3072ab565db189aa00`** + **`images/vbmeta.img`**8.192 sha `e9a1889eaba9aedd395ed603b032ac1b9f666de04a99bf297c95394013237980` + `images/dtbo.img`.
- **`.tgz images/boot.img` == MIUI-zip `boot.img` (byte-identical, sha `2160126b…`); `.tgz vbmeta.img` == zip `vbmeta.img`.** `/sdcard/Download/boot_sweet.img` variant `11c19be5…` (not same; not `boot-current`; not stock-zip `boot.img`).
- `/sdcard/KOS-DIAG/dtbo-current.img`==`.tgz images/dtbo.img`==zip `firmware-update/dtbo.img` `b98c2ed6…`.
- `vbmeta_system.img`;`vbmeta.img`; etc. MAP-01G/19A. **stock reference `images/boot.img` NOT automatically = currently installed `boot-current`.**

## 2. Boot image parsing (read-only)

**`.tgz images/boot.img` (and identical zip `boot.img`):** `ANDROID!`,**hv2**,p4096,hdr1660,**kernel 18.156.950**,**ramdisk 812.101**,**dtb 3.276.863→end22.310.975(16FDT→kernel+ramdisk 19.034.112; total…)**,no second,tags0x100,k0x8000,r0x10000000,dtb0x1f00000,os13/2023-02; `AVBf`;**`original_image_size`=`vbmeta_offset`=`image_size`=22.257.664**;vsize896;orig+vbmeta→pad→footer→134.217.728; **no truncation; aligned;** appended `Algorithm NONE`.
**`boot-current.img`:** `ANDROID!`hv2 p4096 hdr1660 **kernel18.156.950**,**ramdisk 871.576**,**dtb3.276.863**; everything after ramdisk shifted; `AVBf` **`original_image_size`=`vbmeta_offset`=22.315.008**;`image_size`=22.257.664; orig=image+14p; `vsize`896; appended **same `8178fa32` vbmeta blob**;padded→134.217.728;no truncation file complete;**mismatch.** `padding/alignment` consistent but **content differs**; 3.338.877 diff bytes. no change kita.

## 3. AVB audit
**appended footer vbmeta:** `AVBf`1.0;**`AVB0`;**`alg=NONE` appended `0`;**auth0**;pk0;rollback0;rloc0;Flags0;`avbtool1.1.0`. **`AVBf`≠`AVB0`; appended `NONE`≠seluruh AVB off; separate `vbmeta` partition.**
**hash descriptor `boot`:** `tag2`,`partition_name=b'boot'`,**sha256**,`image_size`=22.257.664,**salt `a31734c37a98…1f`**,**digest `8178fa32a59af6dbc891072a122cb3d9d9325cd85267a765a810751cf0f26632`**,flags0; props fingerprint `Redmi/sweet_id/sweet:13/RKQ1.210614.002/V14.0.2.0.TKFIDXM`,os13,patch2023-02-01. **no truncation; `image_size`; `original`.**
**`vbmeta.img` (`.tgz`==zip; `AVB0`,`SHA256_RSA2048` alg1,auth320,aux3904,pk_len520,rollback0,rloc0,Flags0,`avbtool1.2.0`,no `AVBf`):** **chain `vbmeta_system` rloc2 pk520;** hash `boot` `8178fa32…` size22.257.664 salt`a31734c3…`;**hash `dtbo` `1cc3dfe2…` size7.078.877 salt`e720fdba…`;**hashtree tag1 ×3; props. **`vbmeta_system`.** hmm two-layer.

## 4. Hash recompute (read-only; no invented; no re-extract raw `super`; `dtbo` retained not redo unless…)
**`.tgz images/boot.img` `SHA256(salt‖boot[0:22.257.664])` == `8178fa32…` MATCH.** `image_size==original==voff`. dtbo `1cc3dfe2…` (MAP-01B; retained).
**`boot-current.img` `SHA256(salt‖[0:22.257.664])` = `f491a9a7…` ≠ `8178fa32…`; `salt‖[0:original22.315.008]`=`c43410ad…`; gap57.344 sisaFDT14/15+pad;** appended vbmeta unchanged but content+layout changed; no re-sign; **digest mismatch.** `avbtool verify_image` reproduces. Not re-doing `native/lp-*`.

## 5. Tabel perbandingan

| Bukti | boot-current.img | Fastboot ROM boot.img (`.tgz images/boot.img`==zip) |
|---|---|---|
| Ukuran | 134.217.728 | 134.217.728 |
| SHA256 | `480282ad…c522` | `2160126b…a00` |
| Boot header | `ANDROID!`hv2 p4096 hdr1660 k18.156.950 | `ANDROID!`hv2 p4096 hdr1660 k18.156.950 |
| Kernel | 18.156.950 | 18.156.950 |
| Ramdisk | **871.576** | **812.101** |
| DTB | 3.276.863→end22.310.975 16FDT | 3.276.863→end22.310.975 16FDT |
| Padding/alignment | 4096; gap57.344 sisaDTB+pad;→footer→pad→128MiB | 4096; `image+14p`→orig+vbmeta→pad→128MiB; `orig=voff=image_size` |
| AVB footer | `AVBf`1.0 orig22.315.008 voff22.315.008 vsize896 | `AVBf`1.0 orig22.257.664 voff22.257.664 vsize896 |
| AVB descriptor | appended `NONE` Hash `boot` `image_size`22.257.664 `8178fa32…` (unchanged blob) | appended `NONE` Hash `boot` `image_size`22.257.664 `8178fa32…`; `vbmeta` `SHA256_RSA2048`... |
| Hash match | **mismatch `f491a9a7…`** | **match `8178fa32…`** |
| Kesimpulan | **INVALID BASELINE** artifact-level; not original stock; content+orig shifted; appended vbmeta not updated; `boot-current` blocked | **VERIFIED artifact + AVB hash** stock reference (not auto currently installed) |

## 6. Rekonsiliasi penyebab
**boot-current** not byte-identical to stock `.tgz`/zip `boot.img`. Facts: kernel same; **ramdisk differs** (+59,475); shifted; orig+57.344; appended vbmeta `8178fa32`/`image_size`22.257.664 not adjusted; footer `original`=22.315.008≠`vbmeta_offset`... `original==voff`.
**Klasifikasi penyebab:** (a) **backup berubah/kemudian di-repack?** current differs vs stock; **not proven exactly "backup corruption";** (b) **stale footer/descriptor:** appended vbmeta not re-signed for `boot-current` **VERIFIED**; (c) **firmware version different?** `boot-current` not `V14.0.2.0.TKFIDXM` stock reference proven; **not proven which ROM `boot-current` originally from;** no installed-image compare kita (no block read); `orange` docs; (d) **backup source error?** not proven; (e) **evidence insufficient root-cause:** not collapse; `PARTIAL→VERIFIED diagnosis` (re-packed/variant + vbmeta not re-signed + `image_size`/`original` shift, MAP-01E/F/G retained) **but not "backup not full"** since file complete no truncation. Not "fastboot auto currently installed".

## 7. AVB enforcement — batas kesimpulan (separate)
**artifact integrity vs device enforcement separate.** Available: `docs/audits/AVB_DTBO_FOLLOWUP.md` `AVB_BOOT_AUDIT.md` (existing read-only docs; not re-run kita): **`androidboot.verifiedbootstate=orange`,`ro.boot.flash.locked=0`,`veritymode=enforcing`,`Flags=0`,`androidboot.dtbo_idx`,`ro.boot.vbmeta.device_state`,`ro.boot.avb_version`,`verifiedbootstate orange↔unlocked`; `docs/02-PARAMETER-SWEET` bootloader unlocked; `docs/architecture/STANDALONE...` orange.**
**`ro.boot.verifiedbootstate=orange`,`ro.boot.flash.locked=0`,`ro.boot.vbmeta.device_state`,`ro.boot.avb_version`: NOT re-read kita; not runtime; no `getvar`; no block.** `orange`/unlocked **≠ AVB disabled; `veritymode=enforcing`/`Flags=0`≠ boot.img verified;** no AVB test; no boot. **Device AVB enforcement: `UNPROVEN`.** not `VERIFIED ENABLED`,not `VERIFIED DISABLED`. `Algorithm NONE` appended≠AVB off; signed `vbmeta` partition separate. no disable/bypass.

## 8. Kategori status akhir
**Artifact integrity** per artefak. `boot-current` **INVALID BASELINE** (not original stock; mismatch; not AVB-disabled). stock `.tgz`/zip `images/boot.img` **VERIFIED** artifact+`boot` digest. vbmeta `VERIFIED` structure + `SHA256_RSA2048`. **Device AVB enforcement `UNPROVEN`.** `boot-current` retained unchanged. `PARTIAL`.

## 9. Temuan, keterbatasan, kesimpulan
`boot-current` not valid AVB baseline; stock Fastboot `images/boot.img` + vbmeta reference; **not say `boot-current` currently installed; not say orange→AVB disabled; not say runtime boot; not change `boot-current`; `pmOS_root` unrelated; `UTROOT` unrelated; no AVB bypass.** `boot-current` `BOOT_*` pins unaffected. no `pmOS_root`.

## 10. Pin & integritas
kernel v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,**no change.** `git status`; no repo write kita (not counting preexisting native/MAP-18 uncommitted); no block; no flash; no fs write; no DM; no `dd`; no `mke2fs`; no MAP-01..19 rewrite; no commit/push.

## 11. Status akhir
**Artifact integrity `boot-current`: `INVALID BASELINE`. Stock `images/boot.img`: `VERIFIED`. `vbmeta`: `VERIFIED` (+enforcement `UNPROVEN`).** **Device AVB enforcement: `UNPROVEN`.** **MAP-19A `PARTIALLY READY`.**

STOP setelah MAP-19A. **no MAP-20.**
