# MAP-04 — Native Ubuntu Touch Initramfs Architecture (NO HALIUM, READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
**Tujuan proyek:** Ubuntu Touch dengan **kernel mainline tanpa ketergantungan Halium**. Target bootchain: **`ABL → Android boot.img → Mainline Kernel v7.2 → Native Ubuntu Touch Initramfs → Ubuntu Touch Rootfs`.** **HALIUM BUKAN target, bukan fondasi, bukan fallback.** Jalur Halium sebelumnya gagal boot; **tidak diulang**. `ci-rd.cpio` **bukan** initramfs final; hanya **referensi pembanding** mekanisme Dynamic Partitions; **alur boot Halium tidak disalin/disisipkan.** **Android container bukan lapisan wajib.**
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, kode dipertahankan. **Audit arsitektur, BUKAN implementasi.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE**.

## 0. Batasan wajib & keputusan tetap

READ-ONLY. **Tidak** ada perubahan file/repository/permission/metadata; **tidak** ada `init`/`.config`/pins perubahan; **tidak** membuat initramfs/rootfs/boot image; **tidak** build; **tidak** flash/reboot; **tidak** akses block device/partisi; **tidak** `dd`; **tidak** clone/download; **tidak** commit/push; **tidak memulai MAP-05**; **tidak ada implementasi**. Satu-satunya file baru: laporan ini. `git status` bersih.
**Keputusan tidak boleh diubah:** kernel mainline **v7.2** dipin; `KERNEL_COMMIT=fd78d17954a86ea6ceb0c535e618ea129e09f8dd`; `KERNEL_BASE_CONFIG_SHA256=c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`; **LLVM 18.1.3**; `KERNEL_RELEASE=7.1.0-sm7150+`; `DEVICE_DTB=qcom/sm7150-xiaomi-sweet`; `BOOT_HEADER_VERSION=2`,`BOOT_PAGE_SIZE=4096`,`BOOT_KERNEL_ADDR=0x8000`,`BOOT_RAMDISK_ADDR=0x10000000`,`BOOT_SECOND_ADDR=0x0`,`BOOT_TAGS_ADDR=0x100`,`BOOT_DTB_ADDR=0x1f00000`,`BOOT_OS_VERSION=13.0.0-2023-02`,`BOOT_PARTITION_SIZE=100663296`; U-Boot `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`; systemd `db11bab…`(tak ditemukan,tak dibuat); `boot-current` AVB **BLOCKED** (MAP-01E/01F/01G/02; not repeated); DTBO/ABL/AVB runtime **UNPROVEN**. **Tidak diubah.** Sumber diperiksa; **lokasi aktual ditemukan.**

## 1. Sumber utama (lokasi aktual diperiksa)

Repo `~/ut-sweet-device-push`; `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`; `~/ut-mainline-sweet`. `pins=configs/pins.env`. (MAP-01..03 `~`.)
- **`scripts/initramfs/init`** **886 baris**, `#!/bin/sh`, **Native UT direct-ext4 sweet init**; **no Halium/`BOOT=`**; `PATH`,`LABEL_WANTED=UTROOT`,`FSTYPE_WANTED=ext4`,`MAX_RETRY=30`,`NEWROOT=/newroot`,`rootmnt`,`ROOT`,`ROOTDELAY`,`ROOTFSTYPE`,`init=/sbin/init`,`/proc`,`/sys`,`/dev`,devtmpfs/devpts/tmpfs,**`blkid -c /dev/null`,`stat -L`,`/proc/self/mountinfo`,`/proc/mounts`,major/minor dedup,**`mount -o ro`,`remount,rw`,`switch_root -c /dev/console /newroot /sbin/init`,**no ubuntu.img,no loop,no exFAT,no fsck**; **failure paths**; `read-only` until verified; `/newroot/sbin/init` check; console. **VERIFIED source; NOT FOUND built CPIO; runtime NOT TESTED.**
- **`scripts/build-initramfs.sh`** **36 baris** (source, NOT run): `set -euo pipefail`,`source env.sh`,requires `$ROOTFS_DIR/bin/busybox`,**busybox-static**; applets `sh losetup mount umount switch_root echo cat mkdir sleep stat ls tr`; `sbin/blkid`;`ld-linux-aarch64.so.1`,`libc.so.6`,`libblkid.so.1.1.0`,`libblkid.so.1`;**`cp scripts/initramfs/init`→`init`;** output `initramfs.cpio.gz` cpio **newc**; **NOT built locally; no Halium;** `losetup` symlink present **but** init no-loop/no-ubuntu.img. **`busybox` static ARM64 required from rootfs; not added manually; NOT FOUND built initramfs.**
- **`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`** **1511 baris**; status **IMPLEMENTED/READY FOR RE-AUDIT; CPIO/rootfs/QEMU/boot sweet BLOCKED/NOT TESTED**; native **`/init` PID1 BusyBox sh**; root=**`LABEL=UTROOT`+`TYPE=ext4`**; **`LABEL=UTROOT`+`TYPE=ext4` source-of-truth; not device name; major/minor `stat -L`;** replace `ubuntu.img`+loop; no fsck; read-only until verified;`exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`,`mount --move`,`chroot`,**`exec /sbin/init`→`systemd` UT24.04.5→modules/firmware→Ubuntu Touch**; **mount namespace & pseudo-fs remount**; **mount prep.** **Also separate UEFI/systemd-boot section** `vmlinuz.efi`+LoadFile2/bootefi DTB/initrd + **DESIGNED/NOT TESTED**, **not required for Android target**. (`kernel 7.1.0-sm7150+`,`v7.2 fd78d179…`.) **source VERIFIED; runtime NOT TESTED.**
- **UTROOT:** no ubuntu.img/loop/exFAT; no fsck; `read-only→remount,rw`; `switch_root`.
- **Rootfs builder:** repo `scripts/build-rootfs.sh` (**UT 24.04 mainline** from **Ubuntu Base 24.04.3**+`ubuntu-touch-mainline`,`ubuntu-touch-core-mainline`,`ubuntu-minimal`,Lomiri/HFD/GPS/NFC/sensor,`IMAGE_SIZE_MB=6144`,**arm64**; not run; no local built image); `docs/03-STRATEGI-IMAGE`,`docs/01-ARSITEKTUR`,`docs/00`,`rootfs-overlay`. **`~/ut-mainline-sweet/rootfs-builder-2404`,`rootfs-builder-debos`** (debos; **arm64**; downloads UT rootfs **Xenial** `ut-rootfs.tar.gz` from `ci.ubports.com`;**not local;not run;no download**; conflict noted vs UT24.04; not UT-readiness proof); `scripts/copy-rootfs-mke2fs.sh`. Pins `UBUNTU_BASE_*`,`UBPORTS_*`,`ROOTFS_CHANNEL=24.04-2.x` (not local artifacts).
- **Halium scan sweet source:** **no** `scripts/initramfs` Halium; no `BOOT=halium` in `scripts/initramfs/init`; no `liblp`/`parse-android-dynparts` in repo; repo docs **`docs/01-ARSITEKTUR.md` "Halium vs mainline"** (old **Halium** kernel-Android+**LXC Android container** path; `deviceinfo_halium_version`,etc.; **mainline target rejects**; `docs/00` "jangan memasang kembali rootfs lama Halium"). **Only `ci-rd.cpio` (ut-sweet-build) is Halium**; MAP-03; **not final.**
- **Kernel v7.2 source** `~/ut-sweet-kernel/v7.2-src`@`fd78d179…` + artifacts `…/artifacts/` (`Image`,`vmlinuz`,`vmlinuz.efi`,`sm7150-xiaomi-sweet.dtb`,`config-used.config`,`config-after-build.raw`,`SHA256SUMS`,`modules/7.1.0-sm7150+` `.ko.zst`). Pinned `sm7150-ut-v7.2.config`. **not changed; not rebuild.**

## 2. A. Alur native initramfs (didesain; bukti per tahap; TIDAK diasumsikan berjalan)

**`Kernel v7.2 → /init → Early Userspace → Device Discovery → Root Discovery → Mount Rootfs → switch_root → Ubuntu Touch /sbin/init`.**
**No Halium; no Android container; no microSD; no `userdata` root; no A/B.**

| Tahap | Kebutuhan | Bukti source/config | Status |
|---|---|---|---|
| Kernel→`/init` | `CONFIG_BLK_DEV_INITRD`,`initrd`,hv2 ramdisk,`/init` PID1 | `CONFIG_BLK_DEV_INITRD=y`;hv2;design;`scripts/initramfs/init` | **VERIFIED config+format; runtime UNPROVEN** |
| 1 `/proc`,`/sys`,`/dev` | mount sysfs/proc;devtmpfs;devpts;tmpfs;`CONFIG_DEVTMPFS`,`CONFIG_DEVTMPFS_MOUNT` | `init`;`CONFIG_DEVTMPFS=y`,`CONFIG_DEVTMPFS_MOUNT=y`;doc | **PARTIAL;runtime UNPROVEN** |
| Early userspace preflight | busybox applets;`PATH`;`sh`;`stat`;`ls`;`mkdir`;`sleep`;`cat`;`tr`;`mount`;`umount`;`switch_root`;`blkid`;libs `libc`,`libblkid`,`ld-linux-aarch64`;no `.ko` need if builtin;`CONFIG_*` modules separate | `scripts/build-initramfs.sh`;`init`;busybox-static req;**not built** | **PARTIAL; NOT FOUND built; runtime UNPROVEN** |
| 2 Menunggu storage | `MAX_RETRY=30`;`ROOTDELAY`;`sleep`;scan `/dev`;storage driver;not `rootwait` proof | `init`;`ROOTDELAY`;doc;no block read;runtime no | **PARTIAL; UNPROVEN** |
| 3 Menemukan perangkat memuat logical partition | **`super` logical**;**native LP metadata parser**;not `dmsetup` alone;**no `liblp` in repo UT**;no A/B;no userdata;no microSD;sweet `super` actual node **UNPROVEN**;**Halium `parse-android-dynparts` NOT copied; NOT APPLICABLE final** | kernel DM + no UT userspace;§3;ci-rd reference only | **PARTIAL kernel; userspace NOT FOUND LOCALLY; UNPROVEN** |
| 4 Menemukan rootfs UT | `LABEL=UTROOT`,`TYPE=ext4`,`blkid`,`stat -L`,major/minor dedup,uniqueness recheck;**not device name**;no `userdata`;no microSD;**actual UTROOT on sweet logical part UNPROVEN**;**built rootfs NOT FOUND** | `init`;doc;§4 | **PARTIAL design; UNPROVEN actual** |
| 5 Verifikasi filesystem | `TYPE=ext4`,`FSTYPE_WANTED=ext4`,`mount` check;`blkid`;no fsck;**no dm-verity requirement;**no AVB re-proof;**`CONFIG_DM_VERITY` not set; actual verification UNPROVEN** | `init`;doc;`CONFIG_EXT4_FS=y`;no `CONFIG_DM_VERITY` | **PARTIAL; UNPROVEN** |
| 6 Mount rootfs | `mount -o ro`;verify mountpoint+dev_t mountinfo;`remount,rw`;`NEWROOT=/newroot`;**ext4;actual mount runtime UNPROVEN** | `init`;doc;`CONFIG_EXT4_FS`;no block read kita | **PARTIAL;UNPROVEN** |
| 7 Mount namespace & dirs | `mount --move`,`chroot`,prepare `/newroot`,pseudo-fs,`/dev`,`/proc`,`/sys`,console,`/run`,`rootmnt`,`mountinfo`,`mounts`,**`mount --make-*` namespace if needed UNPROVEN**;source doc `mount --move`+`chroot` | doc;`init` | **PARTIAL;UNPROVEN** |
| 8 `switch_root` | `exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`;`switch_root` applet+busybox;`/dev/console`;**`sbin/switch_root` ci-rd reference**;not runtime | `init`;`build-initramfs.sh`;doc;MAP-03 | **PARTIAL; runtime UNPROVEN** |
| 9 `/sbin/init` | `NEWROOT/sbin/init` exists executable;`init=/sbin/init`;**systemd UT24.04.5**;arm64;no built rootfs;no actual `/sbin/init` inspected;**not `CONFIG_EFI_STUB`; Android-boot `init` then UT** | `init`;doc;rootfs builder;**no image** | **PARTIAL; rootfs NOT FOUND; UNPROVEN** |

## 3. B. Native Dynamic Partition Discovery (`super`, NO Halium; not implementing)

**Dikaji terpisah.** No `dmsetup`-only. No Halium `parse-android-dynparts` adoption. No `liblp` assumption. No CONFIG_DM_*⇒discovery. No A/B/userdata-root/microSD.

| Komponen | Kernel v7.2 | Userspace native UT | Status |
|---|---|---|---|
| **Device-mapper** | `CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,`CONFIG_BLK_DEV_DM_BUILTIN`,**`dm-linear.o` compiled**; **no `CONFIG_DM_LINEAR` symbol mainline always-on**;`CONFIG_DM_CRYPT=y`,`CONFIG_DM_THIN_PROVISIONING=m`,`CONFIG_DM_*.ko.zst`;**`CONFIG_DM_VERITY` not set**;`CONFIG_BLK_DEV_LOOP` not set | **dmsetup NOT in native source UT**;`switch_root`...;**not enough** | **kernel VERIFIED; userspace UNPROVEN** |
| **dm-linear** | compiled builtin;`dm-linear` needed **logical→physical `super` extents**;**dm-verity not required UT direct-ext4** | **not proven native load/use; no module in initramfs native source; builtin kernel still needs metadata→`dmsetup`** | **kernel PARTIAL/VERIFIED; mapping UNPROVEN** |
| **`liblp` or LP metadata parser** | kernel reads DM mappings once created;**doesn't parse Android LP metadata itself for native flow** | **`liblp` NOT FOUND in repo UT; `parse-android-dynparts` NOT FOUND native; ci-rd Halium reference NOT adopted;** **native requirement** | **NOT FOUND LOCALLY; interface needed; NOT APPLICABLE Halium; no implementation** |
| **Reading metadata** | block device `super` in kernel at runtime;**not read kita; no GPT read** | read `super` LP metadata from correct block device **read-only**; `super` partlabel node **UNPROVEN**;**no block access in audit** | **UNPROVEN** |
| **Creating mapping** | `CONFIG_BLK_DEV_DM`,`dm-linear`,`dmsetup ioctls` | **userspace parser → `dmsetup create/load`/`libdm`** to create logical mapping;**not proven available native; not copied Halium** | **UNPROVEN** |
| **Filesystem & mount** | `CONFIG_EXT4_FS=y`,`CONFIG_BLK_DEV_DM`;no `CONFIG_BLK_DEV_LOOP`;no `CONFIG_DM_VERITY` | mount ext4 `LABEL=UTROOT` on logical device;no verity needed;`blkid` sees logical after mapping;**actual UNPROVEN** | **kernel PARTIAL; runtime UNPROVEN** |
| **Dynamic `super`** | dm-linear;**super logical**;no A/B | **sweet `super` actual `/dev/disk/by-partlabel/super` runtime node & logical map UNPROVEN; no partition read kita** | **PARTIAL;UNPROVEN** |

**Keputusan teknis:** **native initramfs MEMBUTUHKAN kemampuan membaca LP metadata `super` (liblp-equivalent) + membuat device-mapper mapping**, **yang saat ini NOT FOUND LOCALLY di source UT; harus menjadi spesifikasi userspace; jangan menulis implementasi.** Kernel dm-linear **not sufficient**; Halium `parse-android-dynparts` **not** fallback/final. **Antarmuka yang harus tersedia:** `super` block device (read-only); LP metadata reader → logical list `(name,extents,sector size,alignment,groups,slots)`; **no A/B assumption;** mapping creator (`dmsetup`/`libdm`) → `/dev/mapper/...`; ext4 probe `blkid`; mount; optional `libdm`; runtime verify; **no microSD.** Status **PARTIAL kernel / NOT FOUND LOCALLY userspace.**

## 4. C. Rootfs Ubuntu Touch native

**Rootfs NOT FOUND LOCALLY.** builder source only.
- **Format/Filesystem:** UT rootfs **ext4 `LABEL=UTROOT`** for this design; not loop/ubuntu.img; not exFAT; `TYPE=ext4`;**stock sweet DTBO≠rootfs; no A/B/userdata/microSD**; `LABEL=UTROOT`;**actual built image UNPROVEN.** Other debos Xenial note **not** UT24.04 readiness.
- **Minimum structure:** `/sbin/init` (executable;systemd UT24.04.5);`/bin`,`/sbin`,`/usr`,`/lib`,`/lib/aarch64-linux-gnu`,`/etc`,`/var`,`/run`,`/dev`,`/proc`,`/sys`,`/tmp`,`/root`,`/home`,`/mnt`,`/media`; UT dirs `/userdata`,`/custom`,`/var/lib`,`/data`? **only `/sbin/init` checked by initramfs; rest UT rootfs requirements UNPROVEN;** no `userdata` root assumption (UT app data separate UNPROVEN).
- **ARM64:** `arm64` builder;`aarch64-linux-gnu`;kernel ARM64;**actual rootfs binaries UNPROVEN no image.** **Android components:** no Android container required; no `/system`+LXC; sweet mainline UT; **UT Android compatibility layers unproven;** no `vendor_boot` requirement proven; no microSD.
- **Initramfs↔rootfs:** initramfs finds/mounts `LABEL=UTROOT` ext4 logical;`switch_root`→`/sbin/init`;rootfs systemd starts;**rootfs NOT FOUND; mount runtime UNPROVEN;** can be placed on **appropriate logical partition inside `super` IF `super` mapping + label verified**; **actual placement UNPROVEN;** no partition read/write. **`UTROOT` on sweet UNPROVEN.**
- **Builders not artifacts:** `scripts/build-rootfs.sh`,`rootfs-builder-*`,pins. **PARTIAL.**

## 5. D. Kesesuaian kernel v7.2 (read-only `config-used`,not changed;not rebuild;not assumed runtime)

`~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/artifacts/`; `config-used.config`,`config-after-build.raw`,`SHA256SUMS`; `modules/7.1.0-sm7150+`. `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`. `CONFIG_BLK_DEV_INITRD=y`,`CONFIG_DEVTMPFS=y`,`CONFIG_DEVTMPFS_MOUNT=y`,`CONFIG_EXT4_FS=y`,`CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,`CONFIG_SCSI_UFSHCD=y`,`CONFIG_SCSI_UFS_QCOM=y`,`CONFIG_RD_GZIP=y`,`CONFIG_ARM64=y`,`CONFIG_OF=y`,`CONFIG_OF_FLATTREE=y`,`CONFIG_OF_OVERLAY=y`,`CONFIG_EFI_STUB=y`,`CONFIG_CMDLINE=""`,`CONFIG_CMDLINE`…;**`dm-linear.o`**; no `CONFIG_DM_LINEAR` symbol; `CONFIG_DM_VERITY` **not set**;`CONFIG_BLK_DEV_LOOP` **not set**; **storage `.ko.zst` separate; initramfs-native no auto-load proof;** **`CONFIG_EFI_STUB`≠Android payload;`CONFIG_OF_OVERLAY`≠ABL DTBO apply;** raw `Image` preferred Android payload; `vmlinuz.efi` separate UEFI note; **not proven sweet boot.**

## 6. E. Pemisahan Halium — komponen TIDAK boleh menjadi dependency (target no-Halium)

Eksplisit **tidak ada** dalam rancangan native (dan di source sweet tak ditemukan selain docs lama/`ci-rd`):
1. **`BOOT=halium`** — **`ci-rd.cpio` conf `BOOT=halium`; NOT APPLICABLE/not final; native uses no `BOOT=halium`.**
2. **Halium init scripts** (`scripts/halium`,klibc halium `/scripts/halium`,`local-top`,`init-bottom` halium) — **not adopted; NOT APPLICABLE.**
3. **Halium-specific boot flow** (klibc initramfs-tools + `halium` + `MODULES=list`;`boot=halium`;`androidboot.mode`;`BOOT_MODE=halium/android`;`halium_panic`;`identify_boot_mode`;charger Android;**`androidboot.mode=` not needed native; runtime ABL `androidboot.*` separate UNPROVEN**) — **not final.**
4. **Android container sebagai lapisan wajib** (`docs/01-ARSITEKTUR` old **Halium + LXC Android container**;`deviceinfo_halium_version`,`deviceinfo_kernel_cmdline`,`container`,`lxc`,`anbox`,`android`,`waydroid`,`system.img`;**not required native; not BLOCKED proof UT itself; no implementation**) — **rejected.**
5. **Halium-specific root discovery** (`scripts/local`+`halium`,**halium `systempart`,`datapart`,`userdata`,`/data`,root=,`mountroot`,`Couldn't find a system partition`,`swapon userdata/SWAP.img`,`custom`,`userdata/user-data`,`super` literal `[ -n ]`,`halium_panic`**;**`userdata` root**;**halium `sbin/switch_root`**) — **not adopted; root=`LABEL=UTROOT`; no `userdata`; no swap-root; no microSD.**
6. **`ci-rd.cpio` sebagai initramfs final** — **explicitly not; reference only `parse-android-dynparts` mechanism; `dmsetup`/`dm-linear` source inspiration only; not copied.** `scripts/halium` **not** reused; klibc `sbin/switch_root` **not** required (native busybox `switch_root` source). `docs/00` no re-install old Halium rootfs; `docs/01` rejects Halium target.
**Dependency Halium ditemukan di repo?** only legacy docs + `ci-rd` reference; **`scripts/initramfs` sweet-native no Halium;`scripts/build-initramfs.sh` no Halium;** **no `liblp`;no `parse-android-dynparts` in repo UT source;** old Halium **not mandatory**;**cannot verify no Halium at runtime (no build);** `docs/01` says old path vs mainline target.

## 7. F. Arsitektur native — diagram & antarmuka

```text
Mainline Kernel v7.2 (fd78d179…, 7.1.0-sm7150+, CONFIG_BLK_DEV_INITRD, devtmpfs,
 CONFIG_EXT4_FS, CONFIG_BLK_DEV_DM+CONFIG_BLK_DEV_DM_BUILTIN+dm-linear,
 CONFIG_SCSI_UFSHCD+CONFIG_SCSI_UFS_QCOM, CONFIG_DM_VERITY=n, CONFIG_BLK_DEV_LOOP=n)
   │ (Android hv2: raw Image/gzip Image; DTB bootloader; ramdisk; cmdline UNPROVEN runtime)
   ▼ kernel→initrd→/init PID1 (BusyBox sh; Native UT; NO Halium; NO Android container)
/init [Kernel→/init]
   │ mount /proc /sys /dev; devtmpfs; preflight busybox; wait storage (MAX_RETRY/ROOTDELAY; not rootwait-proof)
   ▼ [/init → Device Discovery]
Device Discovery  (blkid -c /dev/null; UUID/LABEL/PARTUUID; major/minor stat -L; /dev/disk/by-partlabel/super; UFS/DM node; NOT device name; NOT microSD; NOT userdata-root; NOT A/B)
   ▼ [Device Discovery → LP Metadata Parser]   input: super blockdev(read-only) + LP metadata
LP metadata parser (liblp / LP-parser; **NOT FOUND LOCALLY**; read logical partitions; not dmsetup-only; not Halium parse-android-dynparts)
   │ output: logical partitions (name,extents,sector size,alignment,groups,slots; not A/B)
   ▼ [LP Parser → Device-Mapper]  input: mapping; output: /dev/mapper/...
Device-mapper (CONFIG_BLK_DEV_DM,CONFIG_BLK_DEV_DM_BUILTIN,dm-linear builtin; dmsetup/libdm mapping; no dm-verity; no verity; no loop)
   ▼ [Device-Mapper → Rootfs Device]  logical partition for UTROOT
Rootfs device  (LABEL=UTROOT TYPE=ext4; major/minor; uniqueness; logical-in-super if mapped; NOT userdata; NOT microSD; actual UNPROVEN)
   ▼ [Rootfs Device → Filesystem Mount]  ext4 ro→verify→remount,rw; no fsck; no loop
initramfs→mount (CONFIG_EXT4_FS; /newroot; verify; pseudo-fs; namespace prep)
   ▼ [Initramfs → switch_root]
exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init   (mount --move; chroot; console; rootfs lama hapus)
   ▼ [switch_root → UT /sbin/init]
Ubuntu Touch /sbin/init (systemd UT24.04.5; /sbin/init exec; **rootfs NOT FOUND LOCALLY; runtime UNPROVEN**)
```

**Per-antarmuka:** Kernel→`/init`: in=kernel initrd+DTB+cmdline; out=PID1; dep `CONFIG_BLK_DEV_INITRD`,`initrd`,busybox,hv2; **PARTIAL.** `/init`→device discovery: in=proc/sys/dev;out=candidates;dep proc,sysfs,devtmpfs,blkid,`stat`,`mountinfo`,`mounts`,`MAX_RETRY`,`ROOTDELAY`;**PARTIAL.** discovery→LP parser: in=`super`,proc;out=metadata;dep `CONFIG_BLK_DEV_DM`,read-only block;**UNPROVEN/NOT FOUND.** LP→DM: in=extents;out=`/dev/mapper/*`;dep `dm-linear`,`CONFIG_BLK_DEV_DM*`,**`dmsetup`/`libdm` native NOT FOUND**,kernel mods;**PARTIAL kernel/UNPROVEN userspace.** DM→rootfs device: in=mapping;out=logical;**PARTIAL.** rootfs→mount: in=ext4 `UTROOT`;out=`/newroot`;`CONFIG_EXT4_FS`,ro→rw,no fsck,no verity;**PARTIAL.** initramfs→`switch_root`: in=`/newroot`,`/dev/console`,`/sbin/init`;`switch_root`,`mount --move`,`chroot`;**PARTIAL.** `switch_root`→UT `/sbin/init`: in=rootfs;out=systemd;`/sbin/init`,arm64,UT rootfs;**rootfs NOT FOUND;UNPROVEN.**

## 8. Kesimpulan wajib (1–9)

1. **Source UT lokal dapat menjadi dasar initramfs native tanpa Halium?** **PARTIAL.** `scripts/initramfs/init` native sweet no-Halium + `scripts/build-initramfs.sh` + design; no Halium dep in sweet source; old Halium docs/ci-rd not used; **not VERIFIED built/runtime; no implementation.**
2. **Desain `UTROOT` dapat dipakai sebagai dasar?** **PARTIAL→YES design.** `LABEL=UTROOT`,`TYPE=ext4`,native,no ubuntu.img/loop/exFAT/fsck,no `userdata`-root,no A/B,no microSD,`switch_root`,`/sbin/init`,**not actual rootfs on sweet**,doc says `DESIGNED`/`NOT TESTED`.
3. **Mekanisme native membaca metadata Dynamic Partitions?** **PARTIAL kernel + NOT FOUND LOCALLY userspace.** `super`,`dm-linear`,`CONFIG_BLK_DEV_DM*`,**`liblp`/LP-parser NOT FOUND**,need read-only `super`,LP→**device-mapper mapping**,ext4 probe,mount;**not `dmsetup` alone;not Halium;no `CONFIG_DM_*`=discovery;no A/B.**
4. **Kernel v7.2 mendukung kebutuhan device-mapper?** **PARTIAL/VERIFIED config.** `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear`,`CONFIG_DM_CRYPT`,`CONFIG_DM_THIN_PROVISIONING=m`,`.ko.zst`; **no `CONFIG_DM_VERITY`;** no `CONFIG_BLK_DEV_LOOP`; no `CONFIG_DM_LINEAR` symbol; runtime UNPROVEN.
5. **Kebutuhan userspace belum tersedia?** **NOT FOUND LOCALLY / PARTIAL.** native LP parser/liblp/LP-metadata→DM creator; built native initramfs (`initramfs.cpio.gz`); busybox-static ARM64 staging (script req); `blkid`,`libblkid`,`libc`,`ld-linux`,`switch_root`; UT rootfs `/sbin/init`,systemd; modules staged if not builtin; **Halium NOT allowed;** no implementation.
6. **Rootfs UT ditemukan & di-mount?** **rootfs NOT FOUND LOCALLY; mount design PARTIAL; runtime UNPROVEN.** `LABEL=UTROOT` ext4 logical `/newroot`,ro→rw,`/sbin/init`,`switch_root`; placement UNPROVEN; no partition read kita; no microSD; no `userdata`.
7. **Dependency Halium masih ditemukan?** only legacy docs `docs/01-ARSITEKTUR` (old Halium+LXC rejected),`docs/00`, `ci-rd.cpio` reference; **`scripts/initramfs` no Halium; no `BOOT=halium`; no `scripts/halium` in sweet native; no Android container req; `ci-rd` not final; not runtime.** §6.
8. **Blocker sebelum implementasi?** `boot-current` AVB **BLOCKED** (use stock zip; not modify; MAP-01E/01F/01G/02 not repeated); ABL sweet **NOT FOUND**; DTBO entry34/AVB/enforcement **UNPROVEN** (MAP-01G/02;not repeated); **no built native UT initramfs; no local UT rootfs; native LP userspace NOT FOUND; actual `super`→`UTROOT` mapping UNPROVEN; runtime `/sbin/init`/`switch_root` UNPROVEN; no sweet boot test; no MAP-05; no implementation.**
9. **Arsitektur native cukup jelas untuk tahap spesifikasi implementasi?** **PARTIAL.** diagram+interfaces+source+config+blockers; **not VERIFIED runtime; not start implementation.**

## 9. Keputusan akhir

**`ARCHITECTURE PARTIALLY READY`.**
Native no-Halium architecture + `UTROOT` + `scripts/initramfs/init` + `scripts/build-initramfs.sh` + kernel v7.2 DM/ext4/UFS + native LP→DM requirement + `switch_root→/sbin/init` are clear PARTIAL; **no Halium; no Android container; no microSD; no A/B/userdata-root; pins unchanged; `ci-rd` reference-only; `boot-current` BLOCKED; ABL/DTBO/AVB runtime UNPROVEN; native LP userspace NOT FOUND; no built UT initramfs; no UT rootfs local; no runtime.** Not ARCHITECTURE READY (VERIFIED), not ARCHITECTURE BLOCKED hard, not INSUFFICIENT EVIDENCE global. **STOP; no MAP-05; no implementation without explicit user approval.**

## 10. Penutup

`git status` clean; pins `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,U-Boot `f8c04469…`,systemd `db11bab…`,kernel not changed; artefak not modified; READ-ONLY; no build/flash/reboot/`dd`/partition/ekstraksi-disk/clone/download/AVB; no Halium target; no Android container; no microSD; no A/B/userdata-root; `ci-rd` reference-only; `boot-current` BLOCKED; **ARCHITECTURE PARTIALLY READY.** File `~/MAP-04-NATIVE-UBUNTU-TOUCH-INITRAMFS-ARCHITECTURE.md`. BERHENTI.
