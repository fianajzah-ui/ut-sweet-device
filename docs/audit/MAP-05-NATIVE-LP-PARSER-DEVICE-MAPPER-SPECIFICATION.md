# MAP-05 — Spesifikasi Native Android LP Metadata Parser & Device-Mapper (READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Target: **`ABL → Android boot.img → Mainline Kernel v7.2 → Native Ubuntu Touch Initramfs → Dynamic Partition Discovery → UTROOT → switch_root → Ubuntu Touch`.**
**NO HALIUM**; no Halium initramfs; no Halium root discovery; no Android container wajib; **no microSD**; no `userdata`-root; **no A/B**; kernel v7.2 + pins sama. MAP-04 `ARCHITECTURE PARTIALLY READY`. **MAP-05 = spesifikasi teknis, BUKAN implementasi.**
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, kode dipertahankan. Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE**.

## 0. Batasan wajib (dipatuhi)

READ-ONLY. **Tidak** mengubah file/repository/permission/metadata; **tidak** membuat parser; **tidak** menulis kode implementasi; **tidak** membuat initramfs/rootfs/boot image; **tidak** membuat/mengubah partition; **tidak** membuat device-mapper mapping; **tidak** membaca block device; **tidak** akses partisi `super` perangkat; **tidak** flash/reboot; **tidak** `dd`; **tidak** clone/download; **tidak** commit/push; **tidak** mengubah kernel v7.2/pins; **tidak** Halium; **tidak memulai MAP-06**; **tidak** AVB bypass/metadata firmware modify. Satu-satunya file baru: laporan ini. `git status` bersih. **`parse-android-dynparts` Halium hanya referensi pembanding; NOT APPLICABLE final.** Bahasa Indonesia.
**Pin** `fd78d17954a86ea6ceb0c535e618ea129e09f8dd`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,`BOOT_HEADER_VERSION=2`,hv2; `boot-current` AVB **BLOCKED** (MAP-01E/01F/01G/02/03/04 not repeated); `UTROOT` `LABEL=UTROOT`,`TYPE=ext4`. **tidak diubah.** Basis MAP-01G/02/03/04 `~`. Kernel `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/` & `v7.2-src`. **path diperiksa.**

## 1. Bukti acuan & lokasi

Kernel source `~/ut-sweet-kernel/v7.2-src`@`fd78d179…`; artifacts `…/artifacts/config-used.config`,`config-after-build.raw`,`SHA256SUMS`,`modules/7.1.0-sm7150+`,`Image`,`vmlinuz`,`vmlinuz.efi`,`sm7150-xiaomi-sweet.dtb`; config pinned `configs/kernel/sm7150-ut-v7.2.config`. Native UT `scripts/initramfs/init`,`scripts/build-initramfs.sh`,`docs/boot/INITRAMFS_DIRECT_EXT4_DESIGN.md`,`scripts/build-rootfs.sh`,`rootfs-builder-*`. Stock firmware `/sdcard/Download/miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM_…13.0.zip`. pmOS local docs `/sdcard/Download/MAP-06.1-PARTITION-MAPPING-REPORT.md` (existing read-only; not pmOS source proof).

## 2. A. Format Android LP Metadata (spesifikasi; sumber lokal diperiksa)

**Format-level dapat dispesifikasikan; implementasi AOSP `liblp` NOT FOUND LOCALLY.** Kernel mainline **tidak** memuat `LpMetadata*`,`LP_METADATA_MAGIC`,`LP_GEOMETRY`,`liblp`; `drivers/md/dm-linear.c`+`dm-ioctl.h` kernel DM terpisah. Android LP Metadata hidup di **userspace `system/core/fs_mgr/liblp` (`metadata_format.h`)**, **NOT FOUND LOCALLY**; no `metadata_format.h`. **Tidak ada `super.img`.** Magic/version exact local: **UNPROVEN/NOT FOUND LOCALLY.** (Nama struktur & semantik spesifikasi di bawah dari kontrak format Android yang harus diverifikasi terhadap `liblp` saat implementasi; **tidak memprogram kode; tidak mengarang konstanta numerik**; **Jangan klaim sweet versi tertentu tanpa bukti artefak**.)
**Struktur yang harus dibaca/divalidasi:**
- **`LpMetadataGeometry`**: `magic`,`version`,`metadata_max_size`,`metadata_slot_count`,`logical_block_size`,`alignment`,`alignment_offset`,`block_size`; geometry location + **geometry backup**; checksum; disk region `first_logical_sector`/`super` size context (input physical `super`, not assumed path). `metadata_slot_count` **1 vs >1 tidak sama A/B**; **no `_a`/`_b` assumption.**
- **`LpMetadataHeader`**: `magic`,`major_version`,`minor_version`,`header_size`,`header_checksum`,**`tables_size`,`tables_checksum`,`partitions`,`extents`,`groups`,`block_devices`** as **`LpMetadataTableDescriptor`**;**`flags`,`update_tag`,`partition_table`,`extent_table`,`group_table`,`block_device_table` offsets+num_entries+entry_size**; `LpMetadataTableDescriptor` **`offset`,`num_entries`,`entry_size`**; reserved; **metadata copies primary + backups**;**`metadata_max_size`; slots; alignment**; `header_checksum`+`tables_checksum`. **`LpMetadataTableDescriptor` validation**; **table bounds**; `entry_size` ≥ minimum struct; `num_entries`; no overflow.
- **`LpMetadataPartition`**: `name`,`attributes`,`first_extent_index`,`num_extents`,`group_index`; `attributes` (readonly/disabled/updated;**no `_a/_b` slot assumption**); `num_extents=0`; valid extent range; valid group index.
- **`LpMetadataExtent`**: `num_sectors`,**`target_type` `LINEAR`/`ZERO`**,**`target_data`**,`target_source` (block device index for `LINEAR`;**`ZERO` no block data**); sector units `logical_block_size`/`block_size`; `LINEAR` `target_data` physical sector on `LpMetadataBlockDevice`; `ZERO`; ordering/contiguous output; **extent type others reject.**
- **`LpMetadataPartitionGroup`**: `name`,`maximum_size`,`flags`; group capacity; logical partition group (`qti_dynamic_partitions` example §3); not A/B.
- **`LpMetadataBlockDevice`**: `first_logical_sector`,`alignment`,`alignment_offset`,`size`,`partition_name`,`flags`,`slot_index`; `target_source` refs; `slot_suffix`/`block_device slot attributes`; physical block device mapping **runtime `/dev` node UNPROVEN; no read kita.**
**Magic/version:** names exact in Android `liblp`, values NOT FOUND LOCALLY; `metadata_max_size`,`metadata_slot_count`,`logical_block_size`,`alignment`,`alignment_offset`,`block_size`,**checksums sha** exact values per artifact **UNPROVEN**; version from source vs sweet **unproven**.

## 3. B. Metadata sweet tersedia lokal?

**super metadata image: NOT FOUND LOCALLY.** no `super.img`,no `super_empty.img`,no extracted LP metadata,no `liblp` source; stock zip **`dynamic_partitions_op_list`** (1.149 B read-only stream) + no block read. `boot-current` etc not super. pmOS MAP-06.1 existing report **UNPROVEN exact `super`**. **Tidak baca partisi perangkat.**
**Bukti partisi logis lokal (PARTIAL, NOT metadata byte-level):** stock zip **`dynamic_partitions_op_list`**: `remove_all_groups`; **`add_group qti_dynamic_partitions 9122611200`**; `add system/vendor/product/odm/system_ext/mi_ext qti_dynamic_partitions`; `resize system 1310175232`,`vendor 1496502272`,`product 4469379072`,`odm 1490944`,`system_ext 806838272`,`mi_ext 282624`. **Logical names `system`,`vendor`,`product`,`odm`,`system_ext`,`mi_ext` + group `qti_dynamic_partitions`; group max; sizes; OTA semantics; NOT actual LP metadata slots/extents/checksums; NOT reading `super`.** pmOS doc `system`,`vendor`,`product`,`odm`,`system_ext`,`metadata`,`userdata`,`system_a/b`,`pmOS_*`,`deviceinfo_super_partitions=/dev/sda25` **pmOS snapshot not sweet-stock proof.**
**10 LP checks if metadata were available (not done):** magic; version; geometry; metadata copies; header checksum; tables checksum; partition table; extent table; block-device table; attributes; names. **→ NOT FOUND LOCALLY; no writes.** **sweet actual metadata version: UNPROVEN.** **Stock logical partition list vs planned `UTROOT` separated** (§6): stock UTROOT not proven.

## 4. C. Kebutuhan native ARM64 LP parser

**Minimum parser userspace native ARM64. NOT FOUND LOCALLY; no implementation.** No Halium. Not relying `dmsetup` only.
1. **Menemukan `super` physical device read-only** (from `/dev`, partlabel, kernel discovery; **no hardcoded `/dev/sda25`/`/dev/disk/...` sweet proof; no block read kita; no microSD; no userdata-root; no A/B**) + read metadata region.
2. **Validasi geometry** (`logical_block_size`,`block_size`,`alignment`,`alignment_offset`,`metadata_max_size`,`metadata_slot_count`,`first_logical_sector`,`super` bounds; integer overflow; sector conversion).
3. **Pilih metadata copy valid** per format rules (primary vs **geometry backup + metadata backup**; highest/valid; no write; fail closed).
4. **Validasi magic + versi**; reject unsupported `major/minor`; header_size≥; **`metadata_max_size`; no fabricated.**
5. **Validasi `header_checksum`,`tables_checksum`** (exact algorithm from `liblp`, not invented); no repair.
6. **Validasi table descriptors** `offset/num_entries/entry_size`; `tables_size`; bounds vs `metadata_max_size`; alignment; `num_entries==0`; no integer overflow; no trailing malicious.
7. **Validasi partition/extent/group/block-device references**: `first_extent_index+num_extents`,`group_index`,`target_source`,`first_logical_sector`,`size`,`num_sectors`,`target_data`, no invalid refs; **overlapping extents**; **out-of-range extents**; output ordering; disabled attributes; reject `num_extents` overflow.
8. **Extent `LINEAR`** produce `(logical_start,length,physical_start,blockdev)`; **`ZERO`** produce zero-filled `(logical_start,length)`; multi-extent; sector math; **no hidden halium.**
9. **Partition attributes** readonly/disabled/updated; no A/B inference; choose logical; no unsafe.
10. **Fail closed**: error → no mapping; no partial `dm-linear`; no metadata modification.
**Output** mapping model §5.
**Component check:** `liblp`/`LpMetadata*`/`metadata_format.h`/`parse-android-dynparts`/`dmsetup`+`libdm`: **`liblp` NOT FOUND LOCALLY; parser NOT FOUND LOCALLY; `parse-android-dynparts` Halium reference NOT adopted; `dmsetup` in `ci-rd` reference only; `dmsetup` not native UT source; NOT APPLICABLE Halium.** **Source parser vs binary parser vs library dependency vs ARM64 binary vs in-initramfs-ready binary** all **not proven**; no Halium.
**Native `switch_root`/busybox** separate (MAP-04) needs busybox-static ARM64; `scripts/build-initramfs.sh` source req; not part LP parser.

## 5. D. Device-mapper (kernel v7.2 + interface; no operation performed)

**Kernel v7.2 `config-used` read-only:**
- `CONFIG_BLK_DEV_DM=y`; **`CONFIG_BLK_DEV_DM_BUILTIN=y`**; DM builtin; **`dm-linear` compiled `drivers/md/dm-linear.c`→`dm-linear.o`**; **no `CONFIG_DM_LINEAR` symbol mainline always-on; not `m`**; target `linear`.
- `CONFIG_DM_CRYPT=y`; `CONFIG_DM_THIN_PROVISIONING=m`; `CONFIG_DM_*.ko.zst` separate; **`CONFIG_DM_VERITY` not set**; `CONFIG_BLK_DEV_LOOP` not set; `CONFIG_BLK_DEV_INITRD=y`,`CONFIG_DEVTMPFS=y`,`CONFIG_DEVTMPFS_MOUNT=y`,`CONFIG_EXT4_FS=y`,`CONFIG_SCSI_UFSHCD=y`,`CONFIG_SCSI_UFS_QCOM=y`. **not changed; not rebuild; no `dm-linear.o`-only proof runtime.**
**Userspace control interface** kernel UAPI **`<linux/dm-ioctl.h>`** present; `/dev/mapper/control` runtime node **UNPROVEN**; DM `/dev/mapper/...` node runtime **UNPROVEN**; `dmsetup`/`libdm` native availability **NOT FOUND**. `DM_*` ioctls read source: `DM_DEV_CREATE_CMD`,**`DM_DEV_CREATE`**,`DM_DEV_REMOVE_CMD`,**`DM_DEV_REMOVE`**,`DM_DEV_SUSPEND_CMD`,**`DM_DEV_SUSPEND`/resume**,`DM_DEV_RENAME`,`DM_DEV_STATUS`,`DM_DEV_WAIT`,**`DM_TABLE_LOAD_CMD`,`DM_TABLE_LOAD`**,`DM_TABLE_CLEAR`,`DM_TABLE_STATUS`,`DM_TABLE_DEPS`,`DM_TABLE_STATUS_CMD`; `struct dm_ioctl`,`dm_target_spec`,`dm_name_list`,`dm_version`,`DM_VERSION`,`DM_IOCTL`. **Need native ioctl userspace OR `dmsetup`/`libdm`; no assumption; `DM_DEV_CREATE`+`DM_TABLE_LOAD`+`DM_DEV_SUSPEND`(resume)+`DM_DEV_REMOVE` lifecycle; no operation kita.**
**dm-linear table:** `start` sector;`length`;`target=linear`;`target_data="<blockdev> <offset_sectors>"`; **ZERO** → `target=zero`,`target_data` empty (dm-zero not required but `zero` target; no verity); **multi-extent** → contiguous `dm-linear` segments in logical order; read-only `ro` when required; no `dm-verity` required UT direct-ext4; no `loop`; **`CONFIG_DM_VERITY` off.** physical `super` device & blockdev names runtime UNPROVEN.
**Distinction** kernel target support VERIFIED / userspace API UAPI VERIFIED / parser NOT FOUND / mapping creation UNPROVEN / device node UNPROVEN. **DM kernel support ≠ logical discovery.**

## 6. E. Alur native LP discovery (`/init`…; spesifikasi; not implemented)

```text
/init
 → [Wait for storage device]           not rootwait proof; MAX_RETRY/ROOTDELAY; no hardcoded path; storage driver ready
 → [Identify physical super device]    read-only; partlabel/runtime /dev; NOT A/B; NOT microSD; NOT userdata; no block read kita
 → [Read LP metadata]                  read-only read metadata region + backups; no write
 → [Validate geometry and metadata]    magic/version/checksums/bounds/refs; no integer overflow; no AVB reproof
 → [Select valid metadata copy]        primary vs backup rules; fail closed; no slot=A/B assumption
 → [Parse logical partition]           name/attrs; stock vs planned UTROOT; NOT assume UTROOT stock
 → [Resolve extents]                   LINEAR/ZERO; order; physical blockdev; no overlap; no out-of-range
 → [Build dm-linear table]             segments; target=linear/zero; sectors; ro; no verity; no loop
 → [Create logical block device]       dm-ioctl DM_DEV_CREATE→DM_TABLE_LOAD→DM_DEV_SUSPEND(resume); /dev/mapper; no kita
 → [Probe filesystem]                  blkid LABEL=UTROOT TYPE=ext4; major/minor; no assumption
 → [Mount UTROOT]                      ext4 ro→remount,rw; no fsck; /newroot; no microSD; no userdata-root
 → [switch_root]                       exec busybox switch_root -c /dev/console /newroot /sbin/init → UT /sbin/init (MAP-04)
```
**Per tahap:**
- `/init→Wait`: in kernel initrd+DTB+cmdline;out storage ready;dep proc/sys/dev/UFS;fail timeout;**no source runtime proof.** `/dev/sda25` pmOS not sweet.
- `Wait→super`: in `/dev`;out read-only `super`;dep partlabel;fail not found;**UNPROVEN.** `super` **not `userdata`.**
- `super→Read LP`: in blockdev read-only;out raw metadata;dep parser+read;fail IO;**no kita.**
- `Read→Validate`: in raw;out ok;dep checksums;fail closed.
- `→Select copy`: in copies;out canonical;fail no valid;**no write.**
- `→Parse logical`: in tables;out name/attrs;fail invalid;**no assume names.**
- `→Resolve extents`: in extents+blockdev;out linear list/zero;fail overlap/OOB;**no partial.**
- `→Build dm-linear`: in list;out table;fail unsupported.
- `→Create logical device`: in `/dev/mapper/control`;out `/dev/mapper/X`;dep DM ioctls;fail;**not performed.**
- `→Probe filesystem`: in logical;out ext4;dep `blkid`,`CONFIG_EXT4_FS`;fail no ext4/`UTROOT`. `UTROOT` separate §7.
- `→Mount UTROOT`→`switch_root`: MAP-04; `/sbin/init`.
**Stock logical (§3) vs planned `UTROOT`:** `qti_dynamic_partitions`,`system`,`vendor`,`product`,`odm`,`system_ext`,`mi_ext`,...; **`UTROOT` NOT stock-proven; planned native target UNPROVEN; no partition creation kita.**

## 7. F. Slot & Dynamic Partition topology (Dynamic Partitions ≠ A/B)

**Sweet Dynamic Partitions `super`; NO A/B.** Separate fields (not inferred):
- **`metadata_slot_count`** (number of metadata copies/slots in LP format) **NOT FOUND LOCALLY; UNPROVEN; does NOT imply `_a/_b`.**
- **partition slot suffix attributes** `_a`/`_b`,`slot_suffix`,`LP_PARTITION_ATTR_*`,`DO_NOT_USE_AB`, **not assume; no A/B.**
- **block-device slot suffix attributes** `slot_index`,`LP_BLOCK_DEVICE_*`,`slot_suffix`,**not assume; no A/B.**
- **Virtual A/B flags** `virtual_ab`,`LP_METADATA_FLAGS_*`,`LP_PARTITION_ATTR_*`,**not proven sweet; no A/B;** `docs`/`MAP-06.1` system_a/b pmOS **not** sweet; stock `dynamic_partitions_op_list` no `_a/_b`.
- **Logical partition naming** stock list §3;`UTROOT` not stock;**no `_a/_b`.**
- **Sweet metadata slot single vs multiple?** **UNPROVEN;** metadata_slot_count **not read; no block; NOT FOUND.** **Dynamic Partitions topology UNPROVEN;** only PARTIAL OTA group/names. **Dynamic Partitions ≠ A/B.**

## 8. G. Integrasi `UTROOT` (MAP-04)

`LABEL=UTROOT`,`TYPE=ext4`. `scripts/initramfs/init`.
- **Logical device recognized:** after LP→DM `/dev/mapper/...`, probe `blkid -c /dev/null`, `LABEL=UTROOT`,`TYPE=ext4`,`stat -L` major/minor dedup/uniqueness, **not device name**; **not `userdata`; not microSD; logical-inside-`super` if mapping built.**
- **Filesystem label check:** `LABEL=UTROOT`,`FSTYPE_WANTED=ext4`,`TYPE=ext4`; recheck before mount; **actual UTROOT label on sweet UNPROVEN.**
- **ext4 verified:** `CONFIG_EXT4_FS=y`,`blkid`,mount `ext4`,**no fsck,no verity,no loop,no ubuntu.img,no exFAT,no loop**; read-only→verify→`remount,rw`. `CONFIG_DM_VERITY=n`; **AVB not re-run; `boot-current` BLOCKED; ABL/DTBO/AVB runtime UNPROVEN.**
- **Mount:** `mount -o ro`,`/newroot`,verify mountpoint+dev_t `/proc/self/mountinfo`,`/sbin/init` exec,pseudo-fs,console,**`remount,rw`.**
- **Failure handling:** `MAX_RETRY=30`,`ROOTDELAY`,no `rootwait` proof,fail closed no `switch_root`,no `mkfs`,no `fsck`,no write/metadata repair,**no microSD fallback,no A/B slot fallback,no userdata fallback.**
- **`switch_root`:** `exec /bin/busybox switch_root -c /dev/console /newroot /sbin/init`,`mount --move`,`chroot`,`/dev/console`,`exec /sbin/init`,**UT /sbin/init systemd UT24.04.5; not rootfs-proof.**
- **Stock `UTROOT` not created; `UTROOT` placement UNPROVEN; no partition creation.** planned target distinct from stock `system`/`vendor`/etc.

## 9. H. Keamanan & integritas (fail-closed)

Metadata read-only; **no `dd`;no block read kita;no write;no repair;no AVB bypass;no firmware modify.** **Checksum** header+tables exact (no invent); **bounds** tables/partitions/extents/groups/blockdevs/names/alignment; **integer overflow** sector/offset/size/`num_entries*entry_size`; **invalid extent refs**; **invalid blockdev refs**; **overlapping extents**; **out-of-range extents**; unsupported `LINEAR`/`ZERO` others reject; **unsupported metadata version**; **disabled partition attributes**; **read-only mapping `ro` when needed**; atomic create→load→resume; on any error **fail closed no mapping no partial**; no `dm-verity` claim (not built; UT direct-ext4); **AVB separate UNPROVEN**; no device runtime.

## 10. I. Hasil spesifikasi

1. **Diagram** §6.
2. **Daftar struktur data** `LpMetadataGeometry`,`LpMetadataHeader`,`LpMetadataTableDescriptor`,`LpMetadataPartition`,`LpMetadataExtent`,`LpMetadataPartitionGroup`,`LpMetadataBlockDevice`,`Extent.target_type LINEAR/ZERO`,attrs,checksums,slots,`super`,blockdev; **DM** `struct dm_ioctl`,`dm_target_spec`,`dm_name_list`,`dm_version`,`linear`/`zero`,`/dev/mapper/control`.
3. **Validasi metadata** §4 + §9.
4. **Spesifikasi parser userspace native ARM64** §4 read→validate→select→parse→output mapping; no code.
5. **Device-mapper interface** §5 DM ioctl lifecycle; no op.
6. **`UTROOT` integrasi** §8.
7. **Dependency ARM64** kernel builtin DM+dm-linear+ext4+UFS+initrd+devtmpfs; native parser **NOT FOUND**; `liblp` NOT FOUND; `libdm`/`dmsetup` NOT FOUND native; `dm-ioctl.h` UAPI; busybox-static+`blkid`+`libblkid`+`libc`+`ld-linux-aarch64`;`switch_root`;**ARM64 statically-linked native parser requirement; no Halium.**
8. **Blocker** §11.
9. **Tests kelak (not run; no implementation)** unit synthetic metadata valid/invalid checksum/version/bounds/overflow/refs/overlap/OOB/LINEAR/ZERO/multiextent/attrs/slots/backup; `dmsetup` info; `/dev/mapper/control`; create→load→resume→status→`blkid`→mount ro; sweet `super` metadata read-only offline file; `UTROOT`; fail-closed; **future; not performed.**

## 11. Blocker tersisa & status

**NOT FOUND LOCALLY**: `liblp`/`metadata_format.h`, native LP parser ARM64, `super.img`/LP metadata, `libdm`/`dmsetup` native, sweet metadata version, actual `super` runtime node, `/dev/mapper/control`, `UTROOT` sweet, built native initramfs, UT rootfs. **UNPROVEN**: `metadata_slot_count`,A/B/slots/VirtualAB,`__`names,checksums values,actual extents,overlap data,`DtboNeed`/DTBO runtime,ABL sweet,AVB enforcement,`switch_root` runtime. **PARTIAL**: format names/spec;kernel DM;`dynamic_partitions_op_list`;MAP-06.1. **BLOCKED**: `boot-current` AVB. `pmOS /dev/sda25` not sweet proof; `Halium` rejected. **no MAP-06; no implementation.**

## 12. Kesimpulan wajib (1–11)

1. **Format LP Metadata dipahami & dispesifikasikan?** **PARTIAL.** names/semantics/validation spelled; exact magic/version NOT FOUND LOCALLY; liblp not local; no fabricated numbers. `LpMetadataGeometry/Header/TableDescriptor/Partition/Extent/PartitionGroup/BlockDevice`.
2. **Metadata LP khusus sweet ditemukan?** **NOT FOUND LOCALLY.** no `super.img`/LP metadata; no block read kita; only `dynamic_partitions_op_list` PARTIAL + pmOS report PARTIAL.
3. **Versi metadata sweet dapat dibuktikan?** **UNPROVEN/NOT FOUND.** no artifact; no `liblp`; source version ≠ sweet version.
4. **Native LP parser tersedia lokal?** **NOT FOUND LOCALLY.** source/binary/library/ARM64/in-initramfs-ready all no; `parse-android-dynparts` Halium ref NOT adopted.
5. **Parser ARM64 tanpa Halium?** **PARTIAL spec / NOT FOUND binary.** requirement native ARM64 no-Halium; not proven; no implementation.
6. **Kernel v7.2 dukungan device-mapper diperlukan?** **VERIFIED config/PARTIAL runtime.** `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear`,`dm-ioctl.h`,no `CONFIG_DM_VERITY`,no loop; runtime UNPROVEN; not only `dm-linear.o`.
7. **Interface userspace membuat mapping tersedia?** **UAPI VERIFIED; userspace NOT FOUND; mapping UNPROVEN.** `DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`DM_TABLE_CLEAR`,`DM_TABLE_STATUS`,`DM_DEV_RESUME` semantics; `dm-ioctl.h`; `dmsetup`/`libdm` not native; no operation kita.
8. **Logical partition ditemukan berdasarkan bukti nyata?** **PARTIAL stock names + source generic; UTROOT UNPROVEN; runtime UNPROVEN.** stock `system`,`vendor`,`product`,`odm`,`system_ext`,`mi_ext`,`qti_dynamic_partitions`,sizes; not actual LP; `UTROOT` not stock; no device read.
9. **Integrasi `UTROOT` dapat dispesifikasikan?** **PARTIAL.** `LABEL=UTROOT`,`TYPE=ext4`,logical DM,`blkid`,`mount ro→rw`,no fsck/verity/loop/microSD,`switch_root→/sbin/init`,MAP-04; actual UNPROVEN.
10. **Blocker sebelum implementasi?** §11 + `boot-current` BLOCKED + ABL/DTBO/AVB + no LP source/`liblp` + no `super` artifact + no runtime + no `UTROOT` + no built UT initramfs/rootfs + no native LP userspace + no AVB proof + no MAP-06.
11. **Spesifikasi cukup lengkap masuk implementasi parser?** **PARTIAL.** requirements/structures/validation/DM/interfaces/blockers/tests; **not VERIFIED; no source `liblp`; no super metadata; no implementation; user approval.**

## 13. Keputusan akhir

**`SPECIFICATION PARTIALLY READY`.**
LP format structure + validation + native LP→dm-linear→`UTROOT` + kernel DM support + separation Halium/no-Halium/A/B/Dynamic are clear; **but LP source `liblp`, `super` metadata, native ARM64 parser/`libdm`, sweet metadata version/topology, runtime mapping/`UTROOT`, ABL/DTBO/AVB & `boot-current` BLOCKED remain.** Not SPECIFICATION READY (VERIFIED), not SPECIFICATION BLOCKED hard, not INSUFFICIENT EVIDENCE global. **Repository bersih; pins sama; artefak tak diubah; no build/implementation/flash/reboot/`dd`/partition/block-read/DM-op/ekstraksi-disk/clone/download/Halium; no MAP-06.** STOP menunggu persetujuan eksplisit pengguna.

## 14. Penutup

File `~/MAP-05-NATIVE-LP-PARSER-DEVICE-MAPPER-SPECIFICATION.md`. No code. No MAP-06. BERHENTI.
