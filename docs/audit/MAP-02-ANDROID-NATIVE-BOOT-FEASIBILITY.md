# MAP-02 — Audit Kelayakan Jalur Android-Native Boot (READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Jalur: **`ABL → Android boot.img → Kernel v7.2 → Initramfs → Ubuntu Touch rootfs`.**
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, command, kode dipertahankan. **Audit kelayakan, BUKAN implementasi.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY**. Dasar: MAP-01, MAP-01A…MAP-01G (`~`), `docs/audits/*`. Kernel v7.2 `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`. **Path diperiksa sebelum dikutip.**

## 0. Batasan wajib (dipatuhi)

READ-ONLY. **Tidak** ada perubahan repository/file/permission/metadata/`.config`; **tidak** ada build/pembuatan image/workflow; **tidak** ada flash/reboot/uji boot; **tidak** ada akses block device/partisi; **tidak** `dd`; **tidak** clone/download; **tidak** ekstraksi arsip ke disk (cpio diparsing in-memory; zip stream); **tidak** commit/push; kernel v7.2 & pin **tidak** diubah; **tidak** memulai MAP-03; **jangan menyamakan kecocokan format Android boot dengan bukti ABL menerima kernel v7.2**; **"Jangan mengulang investigasi hash AVB yang sudah selesai"**; batas eksplisit dipertahankan (§E). Satu-satunya file baru: laporan ini di luar repo. `git status` bersih. Bahasa Indonesia.

## 1. Baseline & pin (sama, tak diubah)

**Stock** `/sdcard/KOS-DIAG/boot-current.img` 134.217.728 `480282ad…c522` `ANDROID!`hv2 p4096 hdr1660 kernel18.156.950 ramdisk871.576 dtb3.276.863(16FDT→end22.310.975) `AVBf` orig`voff`22.315.008 vsize896 alg`NONE` Hash`boot` `image_size`22.257.664 `8178fa32…` **mismatch** → **boot-current BLOCKED artifact-level** (MAP-01E/01F/G). Stock zip `/sdcard/Download/miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM_…13.0.zip` `boot.img` 134.217.728 sha`2160126b…` hv2 ramdisk812.101 dtb3.276.863 orig=voff=**22.257.664** `8178fa32…` **boot-digest VERIFIED**; `vbmeta.img`8.192 **SHA256_RSA2048**auth320pk520 chain`vbmeta_system`rloc2 Hash`boot`/`dtbo`; `dtbo` byte-identical `b98c2ed6…`; `vbmeta_system`4.096; `vendor_boot`/`init_boot` **NOT FOUND LOCALLY**; `vbmeta_vendor` NOT FOUND; **ABL sweet NOT FOUND LOCALLY**; **signing pipeline NOT FOUND LOCALLY**; `boot_sweet.img` variant orig15.572.992 dtb344.721 1FDT `__symbols__` **mismatch** (MAP-01B/G). FDT#11 `qcom,sdmmagpie`365/0; DTBO `0xd7b7ab1e`40; **entry34 SWEET** `<365 0>`,`<46 0>`,`qcom,sdmmagpie-qrd,sdmmagpie,qrd`,k6,493frag; **DtboNeed/dtbo_idx/ApplyOverlay generic source PARTIAL; sweet runtime UNPROVEN; pemilihan&penerapan entry34 UNPROVEN** (§E).
**Pin kernel v7.2** `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`; `7.1.0-sm7150+`; config SHA `c260b3af…`; **LLVM 18.1.3** (clang-18.1.3 artifact); `DEVICE_DTB=qcom/sm7150-xiaomi-sweet`; `BOOT_HEADER_VERSION=2`,`BOOT_PAGE_SIZE=4096`,`BOOT_KERNEL_ADDR=0x8000`,`BOOT_RAMDISK_ADDR=0x10000000`,`BOOT_SECOND_ADDR=0x0`,`BOOT_TAGS_ADDR=0x100`,`BOOT_DTB_ADDR=0x1f00000`,`BOOT_OS_VERSION=13.0.0-2023-02`,`BOOT_PARTITION_SIZE=100663296`; U-Boot `f8c04469…`,systemd `db11bab…`(tak ditemukan, tak diubah) sama. **Tidak ada perubahan.**

## A. Android boot image compatibility

**Stock hv2 VERIFIED.** `boot_img_hdr_v2`: `ANDROID!`,ver2,p4096,hdr1660→pad; **kernel@4.096 (kernel_size→aligned)**; **ramdisk@kernel_end (ramdisk_size→aligned)**; second=0; no recovery_dtbo; **hv2 `dtb_size`,`dtb_addr=0x1f00000`,DTB appended after ramdisk**; `cmdline`+`extra_cmdline`; `os13/2023-02`; `tags0x100`,`kernel0x8000`,`ramdisk0x10000000`; no vendor_boot/init_boot in image; appended vbmeta/`AVBf`. Source local `unpack_bootimg`,`scripts/make_bootimg.py`,pins; **mkbootimg biner NOT FOUND**; format diketahui; **tidak membuat image.**
**Kernel v7.2 format.** `…/arch/arm64/boot/`:
- **`Image`** **31.947.264** sha`8f5bad2eb92f99258ded48f3a4eb54799e00f4a0b814df9d42dc02f5cd759c2d`; `file: Linux kernel ARM64 boot executable Image, little-endian, 4K pages`; **raw arm64 kernel.**
- **`vmlinuz`** **12.981.297** sha`2be64ec4c0db4d6bf653959be6bf5c30c0a30ccdc3ae37e346294f576454d1a3`; gzip `1f8b`; **gzip-compressed raw arm64 Image** kandidat payload.
- **`vmlinuz.efi`** **13.038.080** sha`f082cca2722b170485756dfd97f9f09dddea76f43fd0ea3e4a890a675a3cade3`; `file: Linux kernel ARM64 EFI executable gzip compressed zboot Image`; **PE/COFF ARM64 EFI stub**; CONFIG_EFI_STUB=y; **untuk systemd-boot/EFI**, **bukan raw ARM64 kernel payload Android**; **`vmlinuz.efi`≠`Image`.** `vmlinuz.efi.elf`,`vmlinuz.o`,`zboot-header.o`,`vmlinux.bin` ada. `Image.gz` terpisah tak ada (vmlinuz gzip setara kandidat; **tidak dikonversi**).
- `vmlinux.bin`,`dts/`,`dts/qcom/`,modul `7.1.0-sm7150+`,`SHA256SUMS`,`config-used.config`,`config-after-build.raw`,`compiler-version.txt`,`efi-check.txt`,`build.log`,`manifest.json`. **Kernel biner v7.2 ada; tidak rebuild.**
**Batas ukuran.** hv2 u32 fields; no kernel max di header; kernel ~32MB/13MB ≪; **stock boot partition image 134.217.728; pinned UT `BOOT_PARTITION_SIZE=100.663.296`** (variant; bukan partisi device terbaca); actual partition size **UNPROVEN** (no GPT; no block read); total `hdr+kernel+ramdisk+DTB+pad+vbmeta+footer+pad` harus ≤ partition; **kernel/ramdisk/DTB sizes terukur; fit runtime UNPROVEN; jangan asumsi partisi.** Ramdisk & DTB size kecil vs partisi.
**Kompatibilitas format vs boot.** **Format payload dapat digunakan secara teknis (raw `Image`/gzip `Image`) VERIFIED**; **ABL sweet menerima kernel v7.2 runtime UNPROVEN**; **`vmlinuz.efi` tidak**; hv2 `CONFIG_EFI_STUB` irrelevan utk Android; `CONFIG_ARM64_APPENDED_DTB*` **tak ada**; **no** `CONFIG_BUILD_ARM64_DT_OVERLAY`. **"Support"≠"proven runtime."**

## B. Kernel v7.2 & DTB

**Config relevan** (`config-used.config`, recomputed `sm7150-ut-v7.2.config`=`c260b3af…`; `config-after-build.raw`;`config-build.diff`; **read-only**; tak diubah):
- **`CONFIG_OF=y`**, **`CONFIG_OF_FLATTREE=y`**, **`CONFIG_OF_OVERLAY=y`**, **`CONFIG_BLK_DEV_INITRD=y`**,`CONFIG_RD_GZIP=y`,`CONFIG_ARM64=y`,`CONFIG_EFI_STUB=y`,**`CONFIG_CMDLINE=""`**, no `CONFIG_CMDLINE_FORCE`,no `CONFIG_CMDLINE_EXTEND`,no `CONFIG_CMDLINE_FROM_BOOTLOADER` set,no `CONFIG_ARM64_APPENDED_DTB`,no `CONFIG_ARM64_APPENDED_DTB_IMAGE`,**`CONFIG_ARM64_APPENDED_DTB` tidak ada mainline v7.2**,no `CONFIG_BUILD_ARM64_DT_OVERLAY`. (`CONFIG_RD_*`,UFS,ext4 di source/config; **driver support≠sweet runtime**.) **Source-level; bukan runtime.**
**Kernel mengharapkan DTB dari bootloader.** arm64 `of` FDT; **bukan** appended-DTB mainline; **DTB external hv2 field atau bootloader-provided;** kernel tak menerapkan DTBO stock pada source ini; **ABL apply-overlay before kernel UNPROVEN;** `CONFIG_OF_OVERLAY` hanya kemampuan, bukti bootloader memakainya sweet tak ada.
**`sm7150-xiaomi-sweet.dtb` v7.2** **93.591** sha`6f7a67ec7542b04b61663c39f318fe4e2c4990703635d16ffe06eef9e11226cb`; `…/dts/qcom/sm7150-xiaomi-sweet.dtb`; **`xiaomi,sweet`**,**`qcom,sm7150`**,msm-id**`<365 0>`**,board-id**`<46 0>`**,model`Xiaomi Redmi Note 10 Pro`; **`__symbols__` absent**; **`CONFIG_BUILD_ARM64_DT_OVERLAY` unset.** **Kesesuaian identitas VERIFIED** (sweet,SM7150,365/46); **`qcom,sm7150` name vs stock `qcom,sdmmagpie`** stock lacks sweet/sm7150 (MAP-01C/E); **v7.2 mainline DTB vs stock FDT#11+DTBO34 runtime compatible UNPROVEN;** stock base board0 vs DTBO34 board46 (MAP-01D); **DTBO `__fixups__` vs no `__symbols__`;** repo local notes `FDT_ERR_BADOVERLAY` vs mainline (PARTIAL for UT; **not** proof stock runtime); **not `fdtoverlay` applied; no repack.** **`CONFIG_OF*` support + identity match ≠ boot success.**
**Periksa stock DTB.** stock16FDT sdmmagpie365/0 no sweet/sm7150; FDT#11; **stock-format support untuk mainline v7.2 sweet DTB + runtime UNPROVEN.**

## C. Initramfs

**Artefak.** **`/data/data/com.termux/files/home/ut-sweet-build/ci-rd.cpio`** **11.842.560** (user `ut-sweet-build`); **`070701` cpio newc; 357 entries; `init` ada** (`init` entry; `export PATH=/sbin:/usr/sbin:/bin:/usr/bin`,klibc dash); conf;`scripts/*`; `usr/lib`;**tidak diparse-extract-disk; in-memory; sha tidak dihitung kali ini (read-only available).** **Diparsing `/init`.**
**Bukti `ci-rd.cpio`.** **generic initramfs-tools/klibc** style; **bukan** UT-spesifik! `init`: mount sysfs/proc/devtmpfs/devpts/tmpfs; source `/conf/initramfs.conf`+`conf.d/*`; `. /scripts/functions`; parse `/proc/cmdline`: `init=`,**`root=`**(**`ROOT=`**,`/dev/nfs`,UUID/LABEL downstream scripts),`rootflags`,**`rootfstype=`**(**`ROOTFSTYPE`**),**`rootdelay`**(`ROOTDELAY`,`rootwait` generic di `scripts/local` tak tampil di `init` head; **rootwait tidak ditemukan di `/init`** kita; source tak semua diparse kali ini; **UNPROVEN**),`ip`,`boot=`,`ubi.mtd`,`resume`,`noresume`,`blacklist`,`break`,`ro/rw`,`init=`; `BOOT=local` default; `rootmnt=/root`; `init=/sbin/init`. **root= parsing VERIFIED `init`; rootwait UNPROVEN di potongan; switch_root `scripts/functions` tak scan penuh kali ini (`scripts/local`,`run-init`);** generic; **tidak ada `super`,`dm-`,`utroot`,`pmos_root`,`userdata` hardcode di `/init`.**
**Menemukan rootfs.** **`scripts/local`** (existing) via root= UUID/LABEL/PARTUUID/devname; **device `/dev`**; **no GPT read kita;** **UNPROVEN sweet partitions.** `root=`,`rootfstype=`,`rootwait` relevan; `switch_root` ke `/sbin/init`; **`mount -t`** fs; driver UFS/ext4/vfat kernel config source; **`CONFIG_BLK_DEV_INITRD`**; ramdisk contains `/init`.
**Built UT initramfs.** Repo `scripts/build-initramfs.sh`,`scripts/initramfs/init`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`. **Repo UT initramfs source:** `#!/bin/sh`,`PATH`,**`LABEL_WANTED=UTROOT`**,**`FSTYPE_WANTED=ext4`**,`MAX_RETRY=30`,`NEWROOT=/newroot`,**busybox `/bin/busybox`,`sh`,`stat`,`ls`,`mount`,`umount`,`mkdir`,`sleep`,`cat`,`switch_root`,`tr`,`blkid`**,`blkid` paths,mountinfo,`ROOT=`,`ROOTDELAY`,`ROOTFSTYPE`,**no ubuntu.img,no loop,no exFAT,no fsck**, `/sbin/init` check `NEWROOT/sbin/init`,**busybox `switch_root -c /dev/console`**,`/dev/console`. **UT direct-ext4 initramfs design** `LABEL=UTROOT`. **BUT built UT initramfs artifact NOT FOUND LOCALLY** (only repo source + `scripts/build-initramfs.sh`; MAP-01A rebuilt tmp gone; `ci-rd.cpio` is generic not UT build). **`ci-rd` "siap"?** `/init` yes; generic root; **UT root selection & UT rootfs UNPROVEN;** **"initramfs siap menjalankan UT rootfs" PARTIAL source / UNPROVEN artifact runtime.**
**Kesimpulan C: PARTIAL.** Arsip cpio valid; `/init`; root=/fstype parsing; `switch_root` path; **UT-specific ready-built initramfs NOT FOUND LOCALLY; rootfs discovery runtime UNPROVEN.**

## D. Rootfs & storage mapping

**Kernel → Initramfs → UT rootfs.** root=/`ROOT`/`LABEL=UTROOT`(repo UT)/`UUID`/`PARTUUID`/`PARTLABEL`/dev; **rootfstype**; `rootwait`; `switch_root`→`/sbin/init`.
**Sweet Dynamic Partitions.** sweet memakai **Dynamic Partitions `super`**; logical partitions (system/vendor/product/odm/system_ext...) di `super`; **jangan asumsi A/B**; **jangan asumsi `userdata` rootfs**; **jangan microSD rootfs/dependensi sistem**; **no block read kita;** GPT **UNPROVEN**; partition sizes **UNPROVEN**; **logical mapping super UNPROVEN**; rootfs actual `UTROOT` ext4 partisi **UNPROVEN**; `root=` string final **UNPROVEN**; `metadata`,`userdata`,`super` relationship **UNPROVEN** (MAP-01C/01A). Stock sweet `super`/`userdata`/`metadata` tidak dibuktikan read-only kali ini. `docs/00-KEBIJAKAN-TIDAK-FLASH` (read-only) noted partitions `super`,`userdata`,`metadata`,`boot`,`dtbo`,`vbmeta`,**tidak flash**; bukan bukti layout.
**Hasil D:** **format chain partial; rootfs discovery source PARTIAL; actual rootfs device & partition UNPROVEN; no A/B assumption; no userdata assumption; no microSD.**

## E. ABL, DTB, DTBO & AVB (dasar MAP-01G; tidak diulang; status dipertahankan)

- **ABL handoff** generic source PARTIAL + stock artifact; **ABL sweet NOT FOUND LOCALLY; sweet-specific ABL UNPROVEN; ABL akan menerima kernel v7.2 NOT proven;** Android-format≠ABL acceptance. **Cmdline** hv2 + `CONFIG_CMDLINE=""` + no force/extend + ABL extra **UNPROVEN.** **Kernel payload** raw/gzip vs EFI.
- **DTB/DTBO**: stock hv2 DTB + DTBO partition; generic Qualcomm `GetSocDtb/GetBoardDtb/DtboNeed/dtbo_idx/ApplyOverlay/ufdt_apply_multi_overlay` PARTIAL; **DTBO entry34 dipilih oleh ABL sweet UNPROVEN; overlay diterapkan saat boot UNPROVEN;** `DtboNeed`/`dtbo_idx` sweet UNPROVEN; v7.2 sweet DTB vs stock DTBO `__symbols__`/`__fixups__` PARTIAL; `DtboNeed=FALSE` not proven; **`NOT FOUND LOCALLY` ABL sweet.**
- **AVB (tidak diulang MAP-01E/01F/01G)**: `boot-current` appended `NONE` mismatch `8178fa32` vs `f491a9a7` → **`boot-current` BLOCKED artifact-level;** penyebab diagnosis PARTIAL→VERIFIED (varian re-packed; vbmeta not re-signed; orig+14p; mid-FDT14); **stock zip `boot.img` `boot`-digest VERIFIED**; `dtbo` `1cc3dfe2` VERIFIED; **standalone `vbmeta` `SHA256_RSA2048`+chain `vbmeta_system`; `NONE` appended ≠ signed partition;** **enforcement pada perangkat UNPROVEN;** **tidak ada AVB modify/bypass;** **kernel v7.2 + new boot artifact AVB consistency UNPROVEN** (would need signing but **no** build/sign; not proven; `boot-current` not used).
**Dependensi ABL/DTBO/AVB blocker?** **Ya partial-blocker untuk VERIFIED end-to-end**, **tidak concrete-format hard-block**; **ketergantungan ABL `sweet` (DTB/DTBO apply + AVB enforce + accept payload) UNPROVEN.**

## 2. Matriks bukti

| Aspek | Status | Bukti |
|---|---|---|
| stock hv2 layout + fields + stock variants | VERIFIED/PARTIAL | §1;A;MAP-01B/E/G;`make_bootimg.py`;`unpack_bootimg` |
| v7.2 `Image` raw; `vmlinuz` gzip-raw; `vmlinuz.efi` EFI≠Android | **VERIFIED format; ABL UNPROVEN** | paths,size,sha,`file`,magic;CONFIG_EFI_STUB |
| kernel payload Android v2 raw/gzip | VERIFIED format; runtime UNPROVEN | A;MAP-01A/D |
| sizes kernel/ramdisk/DTB vs partition | measured; **fit runtime UNPROVEN**; `BOOT_PARTITION_SIZE` pin vs stock128MB | §1;A; no GPT |
| `CONFIG_OF/OF_FLATTREE/OF_OVERLAY/BLK_DEV_INITRD/RD_GZIP/ARM64/EFI_STUB/CMDLINE` | VERIFIED config; runtime UNPROVEN | `config-used.config`;no `APPENDED_DTB*`;no `BUILD_ARM64_DT_OVERLAY`;no `CMDLINE_FORCE/EXTEND`;`CMDLINE=""` |
| kernel expects DTB from bootloader; no runtime DTBO apply | PARTIAL source; UNPROVEN runtime | B;§E |
| `sm7150-xiaomi-sweet.dtb` 93.591 sha identity `xiaomi,sweet`,`qcom,sm7150`,365/46; no `__symbols__` | VERIFIED artifact; **stock-DTBO compat UNPROVEN** | `fdtget`;scan;B |
| `ci-rd.cpio` newc 357 `/init` root=/rootfstype `switch_root` generic | VERIFIED; **UT ready built NOT FOUND; runtime UNPROVEN** | in-memory;klibc;`scripts/local` |
| UT initramfs source `LABEL=UTROOT`ext4 busybox `switch_root` `/sbin/init`,no ubuntu.img/loop/exFAT/fsck | **VERIFIED source; built artifact NOT FOUND; runtime UNPROVEN** | `scripts/initramfs/init`;`build-initramfs.sh`;docs |
| root=/rootfstype/rootwait/`ROOT`/UUID/LABEL | PARTIAL source; actual `root=` UNPROVEN | C;D |
| Dynamic `super`; logical; **no A/B; no `userdata` root; no microSD**; GPT UNPROVEN | PARTIAL source; UNPROVEN actual | D;MAP-01C/01A |
| ABL/DTBO/AVB dependencies | **PARTIAL blocker; runtime UNPROVEN; `boot-current` BLOCKED** | §E |
| `boot-current` artifact | **BLOCKED** | MAP-01E/01F/G |
| stock zip `boot.img` `boot` hash | **VERIFIED**; enforcement UNPROVEN | MAP-01G |
| `vbmeta` signed `SHA256_RSA2048` chain | VERIFIED byte; device UNPROVEN | MAP-01G |

## 3. Kesimpulan wajib (jawaban terpisah)

1. **Kernel v7.2 format dapat digunakan sebagai payload Android boot image?** **PARTIAL.** Raw `Image`/gzip `Image` payload + hv2 layout + sizes **format OK VERIFIED**; `vmlinuz.efi` **tidak**; **tidak membuat image; ABL sweet acceptance & runtime UNPROVEN.** (Jawaban format-level ya PARTIAL, bukti end-to-end tidak.)
2. **DTB v7.2 dapat dipasangkan secara teknis?** **PARTIAL.** `sm7150-xiaomi-sweet.dtb` identitas `xiaomi,sweet`,`qcom,sm7150`,365/46 + kernel `CONFIG_OF*` + hv2 DTB/bootloader-provided; **stock sdmmagpie FDT/DTBO compat + apply + no `__symbols__` + `DtboNeed` + final runtime DTB UNPROVEN.**
3. **Initramfs tersedia sudah siap menemukan & menjalankan UT rootfs?** **PARTIAL.** `ci-rd.cpio` valid + `/init` + root parsing + `switch_root`; **repo UT direct-ext4 source `LABEL=UTROOT`;** **built UT initramfs NOT FOUND LOCALLY; rootfs discovery & `/sbin/init` runtime UNPROVEN.**
4. **Rootfs dapat ditemukan tanpa asumsi lokasi partisi yang belum terbukti?** **PARTIAL source / UNPROVEN actual.** root=/`LABEL`/`UUID`/`PARTUUID` parsing + `UTROOT`; **sweet super/logical & actual device mapping & `root=` string UNPROVEN; no A/B; no `userdata` assumption; no microSD; no block read.**
5. **Ketergantungan ABL/DTBO masih blocker?** **Ya.** **ABL sweet NOT FOUND LOCALLY;** DTBO entry34 selection & overlay **UNPROVEN;** **AVB enforcement UNPROVEN;** `boot-current` **BLOCKED**; not necessarily format-hard but **end-to-end blocker.**
6. **Jalur Android-native lebih layak daripada U-Boot/EFI berdasarkan bukti tersedia?** **PARTIAL.** Native hv2 + stock proven + raw `Image`+sweet DTB+initramfs + stock zip `boot`-digest-valid + **fewer components**; **vs U-Boot/EFI** `vmlinuz.efi`,PMOS,`f8c04469`,systemd-boot (MAP-01A/D) separate; **native sweet runtime & blockers UNPROVEN; "lebih layak" PARTIAL, bukan VERIFIED; tidak ada implementasi.**
7. **Blocker benar-benar mencegah implementasi?** `boot-current` AVB artifact mismatch **BLOCKED** (gunakan stock zip `boot.img` reference; not modify); **ABL sweet NOT FOUND LOCALLY**; DTBO/AVB runtime UNPROVEN; **no built UT initramfs**; **actual rootfs/super mapping & `root=` UNPROVEN**; **no sweet DTB-DTBO `__symbols__` runtime proof**; **no runtime**; **pin preservation**. (Tidak ada concrete-format hard-blocker payload; tidak ada MAP-03.)
8. **Bukti cukup untuk merancang tahap implementasi berikutnya?** **PARTIAL** (format + artefak + pins + rootfs design sumber; blockers jelas §3/§4). **Bukan VERIFIED**; **jangan implementasi sekarang;** butuh persetujuan eksplisit; **tidak memulai MAP-03.**

## 4. Keputusan

**`FEASIBLE WITH BLOCKERS`.**
Jalur `ABL→Android boot.img→Kernel v7.2→Initramfs→Ubuntu Touch rootfs` secara **format & artefak PARTIAL**, **tidak ada concrete incompatibility payload terbukti**, **tidak ada bukti runtime**; **blocker konkret** `boot-current` AVB **BLOCKED**, **ABL sweet NOT FOUND**, **DTBO/AVB/runtime UNPROVEN**, **built UT initramfs NOT FOUND LOCALLY**, **rootfs mapping UNPROVEN**. **Bukan FEASIBLE(VERIFIED), bukan NOT FEASIBLE, bukan INSUFFICIENT EVIDENCE global** (bukti cukup untuk merancang langkah berikutnya PARTIAL; end-to-end tak terbukti). **Tidak ada implementasi; tidak memulai MAP-03; BERHENTI tunggu persetujuan pengguna.**

## 5. Rekomendasi langkah implementasi-berikutnya (DRAFT; butuh persetujuan; tidak dieksekusi)

1. Gunakan artefak stock zip `boot.img` (AVB `boot`-valid) sebagai referensi; **jangan** `boot-current` re-packed; **jangan** mengubah AVB.
2. Pasangkan raw `Image`/gzip `Image` v7.2 + `sm7150-xiaomi-sweet.dtb` + verified initramfs + cmdline **setelah** menyelesaikan ABL/DTBO/AVB & root mapping; **no `vmlinuz.efi`**; **no build/sign kali ini.**
3. Siapkan **read-only** bukti runtime sebelum implementasi: source ABL sweet; `/proc/device-tree`,`androidboot.dtbo_idx`,`DtboNeed`,`__symbols__`,`vbmeta`; **`super` logical map dari source/backup file**; actual `root=`/`UTROOT`; enforcement; **no block read now.**
4. Siapkan **built UT initramfs** + rootfs design; `LABEL=UTROOT` ext4; `switch_root /sbin/init`; dynamic `super`; **no A/B/userdata/microSD assumption.**

## 6. Penutup

MAP-02 READ-ONLY; bahasa Indonesia; path/size/sha/config; matriks; kesimpulan 1-8; **keputusan FEASIBLE WITH BLOCKERS.** File `~/MAP-02-ANDROID-NATIVE-BOOT-FEASIBILITY.md`. **Repo bersih; pin sama; artefak tak diubah; tidak ada build/flash/reboot/`dd`/akses partisi/clone/download/ekstraksi-disk/AVB-modify/commit/push; tidak memulai MAP-03.** **BERHENTI menunggu persetujuan pengguna.**
