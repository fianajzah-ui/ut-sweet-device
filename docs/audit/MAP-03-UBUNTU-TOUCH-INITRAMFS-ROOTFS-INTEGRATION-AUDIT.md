# MAP-03 — Ubuntu Touch Initramfs & Rootfs Integration Audit (READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Konteks MAP-02: **FEASIBLE WITH BLOCKERS**; jalur `ABL→Android boot.img→Kernel v7.2→Initramfs→Ubuntu Touch rootfs`. Kernel v7.2 `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`, `7.1.0-sm7150+`, `fd78d179…`, `c260b3af…`, LLVM18.1.3. **Pins tak diubah.**
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, kode dipertahankan. **Audit kelayakan, BUKAN implementasi.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY**.

## 0. Batasan wajib (dipatuhi)

READ-ONLY. **Tidak** ada perubahan file/repository/permission/metadata; **tidak** ada build; **tidak** pembuatan initramfs/rootfs; **tidak** ekstraksi arsip ke disk (CPIO diparsing in-memory; zip stream); **tidak** flash/reboot; **tidak** akses block device/partisi; **tidak** `dd`; **tidak** clone/download; **tidak** commit/push; kernel v7.2 & **semua pins** sama; **tidak** microSD rootfs; **tidak memulai MAP-04**; **tidak ada implementasi**. Satu-satunya file baru: laporan ini. `git status` bersih. Bahasa Indonesia. `LABEL_WANTED=UTROOT` vs Halium dibedakan.

## 1. Inventaris artefak lokal

### Initramfs (read-only; path diperiksa)
| Path | Size | SHA256 | Format | `/init` | `/sbin/init` | Userspace | `.ko` | switch_root | discovery |
|---|---|---|---|---|---|---|---|---|---|
| `/data/data/com.termux/files/home/ut-sweet-build/ci-rd.cpio` | **11.842.560** | `d607e8152b7532301dc91365e3b4ac26d2aac977743270f259640f06d8e781bb` | **cpio newc `070701`; 357 entries; TRAILER!!!**; in-memory | **yes `init`** (klibc dash `#!/bin/sh`,PATH) | **yes `sbin/init`** (0-size/symlink) | **klibc `lib/klibc-….so` + `bin/busybox`; NOT UT busybox-build; no UTROOT** | **0 modules** | `sbin/switch_root` mode0755 (klibc; 0-size) | **`scripts/local`,`scripts/halium`,`scripts/init-bottom`,`scripts/local-top`,`local-bottom`,`panic`,klibc-loader; `conf/initramfs.conf`,`conf/arch.conf`,`conf/conf.d/halium`** |
| `conf/initramfs.conf`+`conf/conf.d/halium` | in-archive | — | `MODULES=list`; **`BOOT=halium`**; `mkinitramfs`-style | — | — | halium | — | — | **halium** |
| `scripts/halium` | 23.144 (in-archive) | — | shell | — | — | halium | — | uses `/scripts/init-bottom`,`mountroot`,**`dmsetup`,`parse-android-dynparts`,`blkid`** | **halium + dynamic parts; NOT UTROOT** |
| **`scripts/init-bottom`** klibc `run-init`? | in-archive `scripts/init-bottom/*`,`ORDER`,`udev` | — | shell | — | — | klibc/busybox | — | `init-bottom` pre `switch_root` via klibc `sbin/switch_root` (not dumped fully; **artifact evidence `sbin/switch_root` present**; `init switch_root` not in `init` head) | `scripts/init-bottom` |
| **`sbin/parse-android-dynparts`** | in-archive | — | **present** | — | — | userspace parser | — | — | **Android Dynamic Partitions parser PRESENT** |
| **`sbin/dmsetup`** | in-archive | — | **present** | — | — | device-mapper userspace | — | — | **dmsetup PRESENT** |
| repo `scripts/initramfs/init` | file | (repo; not hashed kali ini) | **shell source; NOT in `ci-rd.cpio`** | **yes `#!/bin/sh` source** | checks `NEWROOT/sbin/init` | **busybox `/bin/busybox`,sh,stat,ls,mount,umount,mkdir,sleep,cat,switch_root,tr,blkid** | no `.ko` added | **busybox `switch_root -c /dev/console`,`/dev/console` check; source VERIFIED; not in ci-rd** | **`LABEL_WANTED=UTROOT`,`FSTYPE_WANTED=ext4`,`MAX_RETRY=30`,`NEWROOT=/newroot`, no ubuntu.img,no loop,no exFAT,no fsck, `ROOT`,`ROOTDELAY`,`ROOTFSTYPE`,`blkid`,mountinfo; `switch_root→/sbin/init`; `/sbin/init` existence; source repo `scripts/initramfs/`,`scripts/build-initramfs.sh`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`** |
| other repo initramfs | `scripts/build-initramfs.sh`,`scripts/initramfs/` | — | source | — | — | — | no `.ko` added by script (kernel modules separate `modules` artifact; initramfs `MODULES`...) | — | — |
| built UT initramfs `initramfs.cpio.gz`/`UTROOT` artifact | **NOT FOUND LOCALLY** | — | — | — | — | — | — | — | only `ci-rd.cpio` + repo source |

**Ci-rd vs UT built.** `ci-rd.cpio` MAP-01D-called UT-ramdisk-candidate **koreksi MAP-03**: bukti nyata = **Halium initramfs-tools/klibc + halium + dynamic parts + no `.ko` + not `UTROOT` sweet UT direct-ext4**; **tidak** sama dengan repo `scripts/initramfs/init`. **`ci-rd.cpio` benar-benar initramfs, tapi BUKAN Ubuntu-Touch-specific sweet `UTROOT` siap pakai**; **PARTIAL.** UT sweet **source** initramfs ada (`UTROOT`); **built artifact NOT FOUND LOCALLY**; runtime **UNPROVEN**.

### Kernel v7.2 artefak
`…/artifacts/` `config-used.config`,`config-after-build.raw`,`SHA256SUMS`,`compiler-version.txt`,`build.log`,`manifest.json`,`modules/lib/modules/7.1.0-sm7150+` (+`.ko.zst`,`build`,`source`); kernel `Image`,`vmlinuz`,`vmlinuz.efi`,`sm7150-xiaomi-sweet.dtb`; **modul kernel `.ko.zst` ADA** (e.g. `dm-*.ko.zst`,UFS…); **tidak di-load by initramfs kali ini.** config-used `c260b3af…`.

### Rootfs Ubuntu Touch lokal
**NOT FOUND LOCALLY.** Tidak ada rootfs image built (`.ext4`/`.img`/`ubuntu.img`/`UTROOT` partition image) local; ada **`ut-mainline-sweet/rootfs-builder-debos/*.yaml`,`rootfs-builder-2404/*.yaml`,`copy-rootfs-mke2fs.sh`**; repo `scripts/build-rootfs.sh`,`docs/03-STRATEGI-IMAGE`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN`; pin `UBUNTU_BASE_URL`,`UBUNTU_BASE_VERSION=24.04.3`,`UBUNTU_BASE_SHA256`,`ROOTFS_CHANNEL`,UBPORTS pinned **download-not-local**; `docs/00` no-flash. **Tidak mengunduh; tidak mengekstrak.** Struktur `/sbin/init`,systemd,ARM64 **UNPROVEN lokal** (hanya source/builder + design expects `/sbin/init`; no actual image inspected). Stock MIUI zip **bukan** UT rootfs.

## 2. A. Audit mekanisme boot initramfs (alur `/init`→rootfs)

**`ci-rd.cpio` klibc `init`.** mount sysfs/proc, devtmpfs `/dev`, devpts, tmpfs `/run`, `mkdir /run/initramfs`,`PATH`,`DPKG_ARCH`, source `/conf/arch.conf`,`/conf/initramfs.conf`,`conf.d/*` (incl `halium`→`BOOT=halium`,`MODULES=list`),`. /scripts/functions`, parse `/proc/cmdline`, `ROOT=`,`root=`,`rootfstype`,`ROOTFSTYPE`,**`rootdelay`/`ROOTDELAY`**,`rootflags`,`init=`,`init=/sbin/init`,`boot=`,`BOOT=local`, then halium; `mountroot`,`scripts/local*`,`init-bottom`,klibc **`sbin/switch_root`**; `rootmnt=/root`,`NEWROOT`. **`rootwait` string not found in `init`/scan; generic `rootdelay`; rootwait runtime UNPROVEN.** `scripts/local` discovers root; `scripts/halium` **halium**; **`scripts/local-top`,`local-bottom`,`init-bottom`,`panic`,`run-init`-name not confirmed in artifact; `switch_root` bin present.**
**Discovery/mount.** `scripts/local`+`halium`; `blkid`; UUID/LABEL/PARTUUID/devname; `/dev/disk/by-partlabel/super`; `mount -t` ext4 (+`data=journal`); halium `systempart`,`datapart`,**`userdata`**,`/data`,root=; **no explicit `UTROOT` in ci-rd;** repo UT source `LABEL=UTROOT`; **actual device mapping UNPROVEN.** **`mount proc/sys/dev`,devtmpfs; `switch_root`; `/sbin/init` check** repo source; ci-rd `sbin/switch_root` + `sbin/init`. **Failure handling** `panic`,`halium_panic`,"Couldn't find a system partition",retry loop `MAX_RETRY=30`(repo source); generic klibc panic; **full artifact-failure branch not exhaustively dumped; PARTIAL.**
**Source vs artifact.** **VERIFIED in source-only** repo `scripts/initramfs/init`; **VERIFIED in ci-rd artifact** klibc+halium+`scripts/*`+`switch_root`+`dmsetup`+`parse-android-dynparts`; **not claim mekanisme berjalan**; **no runtime.**

## 3. C. Storage sweet & Dynamic Partitions

**Sweet Dynamic Partitions `super`; logical di `super`; no A/B; no `userdata` root; no microSD; no block read.** Kernel v7.2 (§E): `CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,**`dm-linear` compiled `drivers/md/dm-linear.o`** (mainline no `CONFIG_DM_LINEAR` symbol; `CONFIG_DM_LINEAR` not set/not present; **`CONFIG_DM_VERITY` not set**), `CONFIG_DM_CRYPT=y`,`CONFIG_DM_THIN_PROVISIONING=m`,`CONFIG_DM_*` modules `.ko.zst`, `CONFIG_BLK_DEV_LOOP` not set. **Kernel support ≠ runtime discovery.**
**Userspace initramfs:** **`sbin/parse-android-dynparts` + `sbin/dmsetup` PRESENT in `ci-rd.cpio`;** `scripts/halium` "setup super partition if exists",`/dev/disk/by-partlabel/super`,`parse-android-dynparts /dev/disk/by-partl…`,`dmsetup`,`mountroot`. `MODULES=list`,**no `.ko` in initramfs**,kernel `CONFIG_DM_*` builtin+module separate,**initramfs doesn't `modprobe` dm-linear in scanned head; not required if builtin; PARTIAL.** **No `liblp`/`lpdump` name found**; parser is `parse-android-dynparts`; `dmsetup`; **Android `liblp` name NOT FOUND**; `dm-verity` kernel not set & not required UT direct-ext4; `dm-verity` AVB separate (MAP-01) UNPROVEN runtime. **`if [ -n "/dev/disk/by-partlabel/super" ]` always-true literal (doesn't test existence); `parse-android-dynparts` on `/dev/disk/by-partlabel/super`; actual `super` device node runtime UNPROVEN; `halium_panic` if no system partition.**
**Dukungan Dynamic Partitions lengkap?** **PARTIAL.** kernel dm-linear + userspace `parse-android-dynparts`+`dmsetup` + halium + `CONFIG_*`; **NOT proven full logical mapping `super`→system/vendor/UTROOT on sweet runtime; no GPT read kita; no block; no runtime.** **`CONFIG_DM_*`≠logical discovery; binary≠runtime.** Rootfs partition mapping **UNPROVEN.** A/B not assumed. **microSD not used.**

## 4. D. Rootfs Ubuntu Touch lokal

**NOT FOUND LOCALLY.** no image; no `/sbin/init` on actual rootfs to inspect; no filesystem format actual; no structure; no arm64 verification of actual rootfs; no Android-specific component check; no ubuntu.img. **Pinned `UBUNTU_BASE` download not local.** **PARTIAL** only: design + builder + `LABEL=UTROOT` + `/sbin/init` requirement + Halium `/sbin/init` check; **no built UT rootfs; no runtime.** Kernel ext4 + initramfs needs `/sbin/init` executable; **actual UNPROVEN.**

## 5. E. Kernel v7.2 ↔ initramfs (`config-used`,read-only,not diubah; not rebuild)

| Fitur | Status `config-used` | built-in/module | `.ko` artefak | load by initramfs |
|---|---|---|---|---|
| `CONFIG_BLK_DEV_INITRD` | **y** | builtin | n/a | yes kernel loads initrd |
| `CONFIG_DEVTMPFS` | **y** | builtin | n/a | `mount devtmpfs` |
| `CONFIG_DEVTMPFS_MOUNT` | **y** | builtin | n/a | auto `/dev`; scripts re-mount |
| `CONFIG_EXT4_FS` | **y** | builtin | n/a | `rootfstype=ext4`,UT `FSTYPE_WANTED=ext4` |
| `CONFIG_BLK_DEV_DM` / `CONFIG_DM` | **y** (`CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`; no separate `CONFIG_DM=` line) | builtin | `dm-*.ko.zst` some m; **no `dm-mod.ko` (DM builtin)** | **dmsetup present; runtime UNPROVEN** |
| `CONFIG_DM_LINEAR` | **not present / not set** (mainline always-on with DM; **`dm-linear.o` compiled**) | builtin | no `dm-linear.ko.zst` | **dm-linear builtin; not via initramfs module** |
| `CONFIG_DM_VERITY` | **`# CONFIG_DM_VERITY is not set`** | not built | no `dm-verity.ko.zst` | **no; UT direct-ext4 no verity; AVB device UNPROVEN; DM_VERITY not relying** |
| `CONFIG_BLK_DEV_LOOP` | **not set** | not built | — | no loop (UT no ubuntu.img/loop) |
| **UFS storage** `CONFIG_SCSI_UFSHCD=y`,`CONFIG_SCSI_UFS_QCOM=y`,`CONFIG_SCSI_UFS_*`,`CONFIG_SCSI_UFS_BSG`,`CONFIG_PHY_QCOM_QMP`,`CONFIG_UFS_*`,`CONFIG_SCSI_MOD=y`,`CONFIG_BLK_DEV` | **y/builtin+modules** | builtin + `.ko.zst` `ufs*`,`phy*`,`scsi*` separate `modules` | modules **not added to ci-rd** (0 `.ko`); builtin sweet UFS source; runtime UNPROVEN | sweet SM7150 UFS needs these; **not all builtin; module-availability vs initramfs-loading UNPROVEN** |

**Source `scripts/initramfs/init`** doesn't add `.ko`; kernel `modules` artifact separate; **module yang diperlukan belum di-load = risk; PARTIAL.** `CONFIG_DEVTMPFS_MOUNT`,ext4,dm-linear builtin good; `CONFIG_DM_VERITY` off good UT; **UFS driver builtin/module + no runtime UNPROVEN.** No `.config` change; no build.

## 6. F. Matriks integrasi

**`Kernel v7.2 → Initramfs → Device Discovery → Logical Partition → Rootfs → switch_root`.**

| Hubungan | Status | Bukti |
|---|---|---|
| Kernel→Initramfs `CONFIG_BLK_DEV_INITRD` + hv2 ramdisk + `initrd` + `/init` | **VERIFIED config+format; runtime UNPROVEN** | §1/§5;MAP-01A/02 |
| Initramfs proc/sys/dev + devtmpfs | **VERIFIED source; artifact PARTIAL; runtime UNPROVEN** | klibc `init`;repo source;`CONFIG_DEVTMPFS*` |
| Device Discovery (`/dev`,blkid,UUID/LABEL/PARTUUID/devname,`scripts/local`,`scripts/halium`,`local-top`,`rootdelay`,root=/rootfstype) | **PARTIAL** | artifact+source; actual device **UNPROVEN**; rootwait UNPROVEN |
| `root=`/`rootfstype` concrete | **PARTIAL source; actual UNPROVEN**; repo `LABEL=UTROOT`,ext4 vs ci-rd halium `systempart`/`super` | §2;§4;MAP-01A/02 |
| `rootwait` | **UNPROVEN/PARTIAL** (rootdelay; no rootwait string `init`; repo no; runtime) | §2 |
| Logical Partition (`super`,Dynamic,noA/B,no userdata-root,no microSD) | **PARTIAL** | §3;MAP-02 |
| Kernel DM `CONFIG_BLK_DEV_DM`,`dm-linear`,builtin; `CONFIG_DM_VERITY` off | **VERIFIED config; runtime UNPROVEN** | §5 |
| Userspace `parse-android-dynparts`,`dmsetup` in initramfs | **VERIFIED artifact; runtime UNPROVEN** | §3 |
| **Android Dynamic Partitions full** | **PARTIAL** (kernel+userspace; not proven complete sweet runtime; `CONFIG_DM_LINEAR` symbol absent but `dm-linear.o` built) | §3/§5 |
| Kernel drivers storage ext4 UFS sweet | **PARTIAL** (ext4 builtin; UFS builtin/module; no runtime; modules not in ci-rd) | §5;MAP-01D |
| Rootfs availability `/sbin/init` + `/sbin/init` exec check | **PARTIAL source; rootfs NOT FOUND LOCALLY** | §1/§4;repo;halium |
| `switch_root`→`/sbin/init` | **PARTIAL** (ci-rd `sbin/switch_root`+`sbin/init`; repo source; **not runtime**; busybox repo source variant separate) | §1/§2;MAP-02 |
| Failure path panic/retry | **PARTIAL** | `panic`,`halium_panic`,`MAX_RETRY`; not full runtime |
| modules required in initramfs | **PARTIAL/UNPROVEN** (no `.ko` ci-rd; kernel `modules` separate; `MODULES=list`; no modprobe proof) | §1/§5 |
| `UTROOT` sweet vs Halium `ci-rd` conflict | **PARTIAL** (two inits; not merged; not proven which shipped) | §1 |

**Overall:** hubungan **source+artifact PARTIAL**; **end-to-end runtime UNPROVEN**; **no concrete-format hard-BLOCK**; **NOT FOUND LOCALLY** built UT initramfs + rootfs; **`boot-current` AVB BLOCKED** (MAP-01E/01F/02; not repeated) remains separate integration blocker.

## 7. Kesimpulan wajib (jawaban terpisah)

1. **`ci-rd.cpio` merupakan initramfs UT siap digunakan?** **PARTIAL/NOT.** valid CPIO+`/init`+klibc+busybox+halium+dm tools; **Halium/initramfs-tools, NOT sweet-UT `UTROOT` build; NOT FOUND ready-built UT; runtime UNPROVEN.**
2. **Initramfs khusus sweet tersedia?** **PARTIAL.** repo sweet `scripts/initramfs/init` `UTROOT` source + `scripts/build-initramfs.sh` + DIRECT_EXT4; **built sweet UT initramfs artifact NOT FOUND LOCALLY; `ci-rd` halium not sweet-UT; runtime UNPROVEN.**
3. **Initramfs dapat menemukan rootfs tanpa asumsi partisi?** **PARTIAL.** root=/`LABEL=UTROOT`/`UUID`/`PARTUUID`/`rootfstype`/`rootdelay`/`scripts/local`+`halium` + `super`/`parse-android-dynparts`; **actual `root=` & device node & `super` mapping UNPROVEN; no blanket no-partition proof; no A/B/userdata/microSD.**
4. **Dukungan Dynamic Partitions lengkap terbukti?** **PARTIAL.** `super`+kernel dm-linear+`parse-android-dynparts`+`dmsetup`+`CONFIG_BLK_DEV_DM_BUILTIN`; **not full runtime; no liblp name; no GPT read kita; no block; `CONFIG_DM_LINEAR` symbol absent but `dm-linear.o` built; `CONFIG_DM_VERITY` off; `super` literal check; actual UNPROVEN.**
5. **Rootfs Ubuntu Touch ditemukan lokal?** **NOT FOUND LOCALLY.** no image; `/sbin/init`,filesystem,arm64,UT layout **UNPROVEN**; builder/source/pinned download not local artifact. (MAP-02 PARTIAL source vs MAP-03 corrected.)
6. **Kernel v7.2 driver yang diperlukan?** **PARTIAL.** `CONFIG_BLK_DEV_INITRD`,`DEVTMPFS*`,`EXT4_FS`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,dm-linear,UFS SM7150; `CONFIG_DM_VERITY` off; `CONFIG_BLK_DEV_LOOP` off; no change; runtime UNPROVEN.
7. **Semua module diperlukan tersedia di initramfs?** **PARTIAL/UNPROVEN.** kernel `modules` `.ko.zst` exists separate; **ci-rd 0 `.ko`; `MODULES=list`; no proof modules loaded; builtin required ones noted; UFS/others UNPROVEN.**
8. **Alur `switch_root` dapat dibuktikan?** **PARTIAL.** `sbin/switch_root` artifact + repo source `switch_root -c /dev/console` + `scripts/init-bottom`+`sbin/init` check + `/sbin/init`; **not runtime; not full artifact chain dump; no boot test.**
9. **Blocker utama integrasi?** `boot-current` AVB **BLOCKED** (use stock zip reference; not repeated); **no built UT initramfs**; **rootfs NOT FOUND LOCALLY**; **`super`/Dynamic full + actual `root=`/`UTROOT` device mapping UNPROVEN**; **ABL/DTBO/AVB runtime + no ABL sweet (MAP-01G/02)**; **`ci-rd` Halium vs repo `UTROOT` initramfs selection**; **modules not staged in initramfs**; **`CONFIG_DM_VERITY` off/`AVB` separate**; **runtime `switch_root`/`/sbin/init` UNPROVEN.**
10. **Bukti cukup merancang tahap integrasi berikutnya?** **PARTIAL.** struktur + artifacts + config + blockers; **not VERIFIED runtime; no implementation; no MAP-04.**

## 8. Keputusan akhir

**`PARTIALLY READY`.**
Initramfs `ci-rd.cpio` valid Halium; repo sweet UT `UTROOT` source; kernel v7.2 ready source/config + DTB + modules; **dm-linear + `parse-android-dynparts` + `dmsetup`** PARTIAL; `switch_root` PARTIAL; **but no built UT initramfs, no local UT rootfs, no proven sweet `super`→rootfs mapping, no runtime, AVB `boot-current` BLOCKED.** Not READY FOR INTEGRATION DESIGN (VERIFIED), not NOT READY hard, not INSUFFICIENT EVIDENCE global. **Siap untuk merancang tahap integrasi berikutnya hanya PARTIAL; tidak memulai MAP-04/implementasi tanpa persetujuan.**

## 9. Penutup

Inventaris (path,size,SHA256,format,`/init`,`/sbin/init`,klibc/busybox,modules,switch_root,discovery); mekanisme `/init`→`switch_root`; storage sweet Dynamic `super`,noA/B,no userdata-root,no microSD; rootfs local; kernel config matrix; integrasi matrix `Kernel→Initramfs→Device Discovery→Logical Partition→Rootfs→switch_root`; blocker; **PARTIALLY READY.** File `~/MAP-03-UBUNTU-TOUCH-INITRAMFS-ROOTFS-INTEGRATION-AUDIT.md`. **Repo bersih; pin sama; artefak tak diubah; no build/flash/reboot/`dd`/partisi/ekstraksi-disk/clone/download/AVB-modify; no MAP-04.** **BERHENTI tunggu persetujuan eksplisit pengguna.**
