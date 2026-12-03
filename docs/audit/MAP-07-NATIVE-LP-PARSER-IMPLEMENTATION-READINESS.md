# MAP-07 — Native LP Parser Implementation Readiness Audit (READ-ONLY)

**MAP-07, bukan MAP-08.** Perangkat Xiaomi Redmi Note 10 Pro Global sweet M2101K6G SM7150. **NO HALIUM** (tidak fondasi/dependency/fallback/jalur implementasi; `parse-android-dynparts` Halium NOT adopted; `BOOT=halium` no). **READ-ONLY sepenuhnya.** Bahasa Indonesia; nama teknis, identifier, path, kode dipertahankan. Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE**. **Audit kesiapan, BUKAN implementasi.**

## 0. Tujuan & target

Menentukan kesiapan **implementasi native LP Metadata Parser + integrasi Linux Device Mapper** berdasarkan metadata nyata **MAP-06B**. Target: **`ABL→Android boot.img→Mainline Kernel v7.2→Native UT Initramfs→Dynamic Partition Discovery→UTROOT→switch_root→Ubuntu Touch`.**

## 1. Batasan wajib (dipatuhi)

READ-ONLY total. **Tidak** membuat/mengubah source parser; **tidak** membuat binary/library/fixture/test executable; **tidak** mengubah initramfs/rootfs/kernel/DTB/boot image; **tidak** `dmsetup` membuat/mengubah mapping; **tidak** DM ioctl mengubah state; **tidak** membaca/membuka block device/partisi perangkat; **tidak** `dd`/flash/reboot/mount-RW/modifikasi filesystem; **tidak** clone/download; **tidak** mengubah repository/pins/`.config`/workflow; **tidak** commit/push; **tidak memulai MAP-08/tahap lain.** Pemeriksaan source/header/doc/binary existing/config read-only. Laporan di home di luar repo. `git status` bersih. Pin `fd78d179…`,`c260b3af…`,LLVM**18.1.3**,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,**kernel v7.2 not changed**. **`/dev/mapper/control` existence check `ls` read-only, not block read.**

## 2. Referensi wajib & fakta MAP-06B (tidak diulang parsing)

`~/MAP-06B-NATIVE-SUPER-LP-METADATA-FORENSIC.md`,`~/MAP-05-NATIVE-LP-PARSER-DEVICE-MAPPER-SPECIFICATION.md`,`~/MAP-04-NATIVE-UBUNTU-TOUCH-INITRAMFS-ARCHITECTURE.md`,`~/MAP-03-UBUNTU-TOUCH-INITRAMFS-ROOTFS-INTEGRATION-AUDIT.md`. Kernel `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`+`v7.2-src`.
**Sweet facts (MAP-06B `LP METADATA FULLY VERIFIED`):** LP **10.0** (`major10 minor0`,hdr128,`0PLA`,`gDla`,tables616,flags0); **`metadata_slot_count=2`** (not A/B); **4 valid copies** (slot0 primary+backup,slot1 primary+backup,identical,checksums ok); **`metadata_max_size=65536`**;**`logical_block_size=4096`**;blockdev **`super`,size9.126.805.504,`first_logical_sector=2048`,`alignment=1048576`,`alignment_offset=0`,`slot_index=0`,num=1,tsrc0**;group `default` max0 + **`qti_dynamic_partitions` max9.122.611.200**;**6 partitions `odm,product,system,system_ext,vendor,mi_ext`,attr `LP_PARTITION_ATTR_READONLY=1`,1 `LINEAR` extent each,target_source0,sector512; no `ZERO`,no overlap,no OOB**; sizes (odm1.490.944,product4.469.379.072,system1.310.175.232,system_ext806.838.272,vendor1.496.502.272,mi_ext282.624);sparse `super` (Android `0xed26ff3a`,blk4096,total_blks2.228.224,chunks395→9.126.805.504);**no `_a/_b`,no virtual-A/B,no A/B; `UTROOT` NOT PRESENT IN STOCK; target separate; no metadata modify.** `dynamic_partitions_op_list` not LP.
**Kernel v7.2 preserved:** `CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,**`dm-linear.o` compiled** (no `CONFIG_DM_LINEAR` symbol mainline always-on),**`CONFIG_DM_VERITY` not set**,`CONFIG_BLK_DEV_LOOP` not set,`CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS*`,`CONFIG_EXT4_FS`,`CONFIG_SCSI_UFSHCD`,`CONFIG_SCSI_UFS_QCOM`. not changed.

## 3. Audit ketersediaan native LP parser (source/binary lokal; no Halium; no invented)

**Android `liblp` NOT FOUND LOCALLY; `metadata_format.h` NOT FOUND LOCALLY; `LpMetadataGeometry`/`LpMetadataHeader`/`LpMetadataPartition`/`LpMetadataExtent`/`LpMetadataPartitionGroup`/`LpMetadataBlockDevice` source NOT FOUND; `ReadMetadata`,`ParseMetadata`,metadata checksum/version validation source NOT FOUND; LP10 support implementation NOT FOUND.** (MAP-06B artifact self-verification ≠ source `liblp`.)
**Kernel NOT LP parser** `drivers/md/dm-*` takes dm-ioctl, doesn't read Android `super` LP itself.
**Native LP parser source/binary NOT FOUND LOCALLY.** Other LP impl `parse-android-dynparts` (klibc **Halium** `sbin/parse-android-dynparts`,also `ut-sweet-build/rd-prebuilt/sbin/parse-android-dynparts`,`rd-clean`) **reference comparison only; NOT APPLICABLE; not adopted; no Halium.** `mkinitfs`/`mkinitcpio`/`dracut` not native LP source here; `ci-rd.cpio` Halium not final. `liblp` source absent; **no Android runtime dependency offered as evidence; no library by name.**
**Kandidat status:** nothing passes; **native LP parser must be implemented later (not MAP-07), no source in repo, no built artifact; no license verification needed since none; no ARM64 native LP binary; no Android-specific-free proof.** **Native LP parser source: NOT FOUND LOCALLY.**

## 4. Rancangan parser (tidak menulis kode; urutan validasi sebelum mapping)

1. **Read-only `super`** + provider; no block read kita.
2. **`LpMetadataGeometry` primary @4096 + backup @8192** read; **magic `0x616c4467`;`struct_size=52`;`checksum` SHA-256; bounds.**
3. **Validasi `metadata_max_size=65536`,`metadata_slot_count=2`,`logical_block_size=4096`,alignment;** no A/B infer; slot handling; no assume `_a/_b`.
4. **Locate 4 copies** slot0 primary@12288/backup@77824,slot1 primary@143360/backup@208896 (from geometry, not hardcode blindly); find valid.
5. **`LpMetadataHeader`** magic `0x414c5030`,`major=10 minor=0`,**`header_size=128`,`header_checksum` zeroed-field SHA-256,`tables_size`,`tables_checksum` SHA-256,`flags`.**
6. **Version** require **10.0**; reject unsupported.
7. **`LpMetadataTableDescriptor`** `offset,num_entries,entry_size`; known sizes (P52/E24/G48/B64; here 616); tables bounds vs `tables_size`/`metadata_max_size`; **`tables` checksum before parse.**
8. **Partitions** name36,attr,`first_extent_index`,`num_extents`,`group_index`;**`first+num`,group,no overflow.**
9. **Extents** `num_sectors`,**`target_type LINEAR`**,`target_data`,`target_source`;**target_source<num_block_devices**; bounds `target_data+num_sectors` vs blockdev; **no overlap; no OOB; ordering; logical size; no `ZERO` here but handle `ZERO` safely; reject others.**
10. **Groups** name,flags,`maximum_size`; membership; capacity;**blockdev** `first_logical_sector`,`alignment`,`alignment_offset`,`size`,`partition_name`,`flags`,`slot_index`; tsrc refs.
11. **Primary vs backup:** identical→use; differ→only **format-valid + checksum-valid** copy; both valid-but-different→**no silent pick; fail closed** (or documented newer rule from liblp when source available; **not assume; no writes; no consistency edit**); invalid→reject copy; no valid→fail.
12. **Integer overflow/bounds/`memset`/size; fail closed before any mapping.**
**Output** mapping spec; no real mapping.

## 5. Rancangan Device Mapper (kernel v7.2; separate layers; no operation)

- **Kernel support VERIFIED config.** `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,**`dm-linear.o`**; **dm-linear target**.
- **UAPI header VERIFIED** `include/uapi/linux/dm-ioctl.h`; `struct dm_ioctl`,`dm_target_spec`,`dm_name_list`,`dm_version`,**`DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`DM_TABLE_CLEAR`,`DM_TABLE_STATUS`,`DM_DEV_RESUME`**,`DM_VERSION`.
- **`/dev/mapper/control`** runtime node check read-only `ls`; output empty here `ls /dev/mapper`→no; **runtime UNPROVEN; permission root/`CAP_SYS_ADMIN`; no test ioctl kita; no mapping.**
- **Userspace library** `libdevmapper.so.1.02.1` **ARM64 dynamically-linked FOUND** `~/ut-sweet-build/rd-prebuilt/lib/aarch64-linux-gnu/`,`rd-clean`,`ci-rd-check`; **`dmsetup` ARM64 PIE FOUND** `~/ut-sweet-build/rd-prebuilt/sbin/dmsetup` NEEDED `libdevmapper.so.1.02.1`,`librt`,`libc`,`ld-linux-aarch64`; not in PATH `command -v dmsetup` empty; **origin `rd-prebuilt` Halium staging; runtime no-Halium-initramfs inclusion NOT proven; not verified function; not adopted Halium flow;** kernel+UAPI+userspace layers separated.
- **`libdevmapper` availability VERIFIED local artifact; not runtime.** `dmsetup` availability VERIFIED local artifact; not runtime. **Native `libdm` NOT separate; not source `libdevmapper`.** no `libdm` assume.
- **Lifecycle no-op:** create→load→resume→status→(optional `dm-linear`); on failure no partial; `DM_DEV_REMOVE` cleanup future; read-only stock.

## 6. Specifikasi `dm-linear` stock (konseptual; dari MAP-06B; NO command; NO mapping created)

Format `start_sector length_sectors linear <blockdev> <offset_sectors>`. Kernel dm-linear `target_data="<dev> <offset>"`. **`blockdev=super`; sector=512** (dm sectors 512; `logical_block_size=4096` LP; `blk_sz=4096`; `first_logical_sector=2048`; `target_data` LP sectors512; size/512 = sectors). Source `super` block device **runtime path UNPROVEN** (not assume `/dev/...`; no GPT read kita).

| partition | bytes | sectors(512) | logical start | source blockdev | target offset(512s) | phys range(512s) | notes |
|---|---|---|---|---|---|---|---|
| `odm` | 1.490.944 | **2.912** | 0 | `super` | **2.048** | 2.048→4.960 | LP LINEAR tsrc0; `tdata=2048` |
| `product` | 4.469.379.072 | **8.729.256** | 0 | `super` | **6.144** | 6.144→8.735.400 | `tdata=6144` |
| `system` | 1.310.175.232 | **2.558.936** | 0 | `super` | **8.736.768** | 8.736.768→11.295.704 | `tdata=8736768` |
| `system_ext` | 806.838.272 | **1.575.856** | 0 | `super` | **11.296.768** | 11.296.768→12.872.624 | `tdata=11296768` |
| `vendor` | 1.496.502.272 | **2.922.856** | 0 | `super` | **12.873.728** | 12.873.728→15.796.584 | `tdata=12873728` |
| `mi_ext` | 282.624 | **552** | 0 | `super` | **15.798.272** | 15.798.272→15.798.824 | `tdata=15798272`; end<super; `first_logical_sector=2048`; alignment1MiB; no overlap |
**1 LINEAR extent each; no `ZERO`; no `dm-verity` (CONFIG off); read-only stock; no loop; output names NOT runtime `/dev/mapper` yet; source `super` runtime path UNPROVEN; mapping NOT created.** Numbers MAP-06B; no invented. If device sector unit assumption needed → flagged; LP extent sector512 + dm-linear sector512; `logical_block_size=4096` not change.

## 7. Keamanan & validasi (fail-closed before DM)

Reject: **invalid magic; `gDla`/`0PLA` no; `struct_size`/`header_size` wrong; `metadata_max_size`; slot; geometry checksum; header checksum; tables checksum; `tables_size`/offset/count/`num_entries`/`entry_size` OOB; unsupported version≠10.0; invalid partition/extent/group/blockdev references; `first+num` overflow; `num_sectors`; `target_data`+`num_sectors` OOB vs `super`; `target_source` invalid; integer overflow (offset+size, `num_entries*entry_size`, sector conversion); non-`LINEAR` (here; reject others; handle `ZERO`); disabled attr; overlap not allowed; `target_data`+; invalid `flags`; partition name overflow; primary+backup inconsistent; no valid metadata copy; no `metadata_max_size`; table not fully inside.** **`metadata read-only; no repair/write; no `fsck`; no `mkfs`; no `dm-verity`; no AVB bypass; no partial mapping; no silent fallback; no `userdata`/microSD/loop/Halium; no A/B slot fallback; no runtime source `super` assumption.** `metadata_slot_count=2` handled; no A/B.

## 8. Hubungan `UTROOT`

`UTROOT`+`LABEL=UTROOT`,`TYPE=ext4`,MAP-04. **Six stock Android partitions `odm/product/system/system_ext/vendor/mi_ext` distinct;** additional logical partitions may exist (not here); **`UTROOT` NOT present in stock metadata; not created; not modified; no metadata change;** stock `READONLY` not `UTROOT`. `UTROOT` target **separate**; no `userdata`,no microSD,no loop,no Halium; no runtime `UTROOT` proof; mount `LABEL=UTROOT`+`TYPE=ext4`,`switch_root→/sbin/init`,`boot-current` AVB BLOCKED separate.

## 9. Penilaian kesiapan (status terpisah)

- **Native LP parser source:** **NOT FOUND LOCALLY** (not VERIFIED/PARTIAL impl; schema PARTIAL+artifact-proven).
- **LP Metadata 10.0 compatibility:** **VERIFIED** artifact-level; `liblp` source NOT FOUND; no implementation; runtime UNPROVEN.
- **Backup metadata handling:** **VERIFIED** 4 copies identical/checksum-ok; selection rule §4; runtime UNPROVEN. **`metadata_slot_count=2`.**
- **Metadata validation design:** **VERIFIED/PARTIAL** (design complete §4/§7; no code).
- **Native ARM64 build readiness:** **PARTIAL/BLOCKED for parser** (no source; no built parser; toolchain pinned but no parser build kita; runtime UNPROVEN).
- **Device Mapper kernel support:** **VERIFIED config / PARTIAL runtime** (`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no verity/loop; `dm-ioctl`; `/dev/mapper/control` runtime UNPROVEN).
- **Native libdevmapper availability:** **VERIFIED local ARM64 artifact** `rd-prebuilt/.../libdevmapper.so.1.02.1`; runtime NOT proven; Halium-origin not no-Halium-proof.
- **`dmsetup` availability:** **VERIFIED local ARM64 artifact** `rd-prebuilt/sbin/dmsetup`; runtime NOT proven; not in PATH; not used kita.
- **Six stock partition mapping specification:** **VERIFIED** conceptual (numbers MAP-06B); **runtime mapping UNPROVEN; source `super` device path UNPROVEN; no mapping created.**
- **UTROOT discovery:** **UNPROVEN** (not stock; separate; no runtime).
- **Runtime mapping:** **UNPROVEN.**
**Bukti MAP-06B + source scan; design≠implementation≠runtime.**

## 10. Blocker & dependency

**No native LP parser source; `liblp`/`metadata_format.h` NOT FOUND; no parser binary; no runtime; no `liblp` local;** libdevmapper local VERIFIED but not no-Halium-runtime + no native-parser; `dmsetup` local VERIFIED not runtime + not adopted; `/dev/mapper/control` runtime UNPROVEN; `super` runtime source path UNPROVEN; **`boot-current` AVB BLOCKED;** ABL sweet NOT FOUND; DTBO/AVB runtime UNPROVEN; no built UT initramfs/rootfs; **`UTROOT` UNPROVEN; no MAP-08; no implementation.** `LP METADATA FULLY VERIFIED` MAP-06B doesn't imply runtime/no-Halium readiness.

## 11. Keputusan akhir

**MAP-07: PARTIALLY READY.**
LP10 sweet metadata fully verified + 4-copy validation + schema + parser validation design + dm-linear conceptual 6-partition spec + kernel DM + **local ARM64 `libdevmapper`/`dmsetup` artifacts**; **but native LP parser source NOT FOUND; no `liblp`; no parser implementation; no runtime `/dev/mapper/control`; no no-Halium runtime proof; no `UTROOT`; no runtime mapping; `boot-current` BLOCKED; not MAP-07 READY FOR IMPLEMENTATION; not BLOCKED hard.**

**Before MAP-08:** implement & test native LP parser separately (user approval; not MAP-07) vs real read-only `super` + synthetic edge cases + checksums/bounds/overlap + 4-copy selection + `liblp` reference + ARM64 native initramfs no-Halium inclusion; verify `libdevmapper`/`dmsetup` runtime future; `/dev/mapper/control`; actual `super` node; `UTROOT`; AVB `boot-current`; ABL/DTBO; **no auto start; no implementation kita.**

## 12. Verifikasi akhir

**Repo `git status` clean; no repo change; kernel v7.2 & pins same; no source code/binary new; no config change; no DM state-change op; no block device/partition read kita; no build/flash/reboot/commit/push; no `dd`; no download/clone; `MAP-08` not started.** STOP menunggu persetujuan eksplisit.

File `~/MAP-07-NATIVE-LP-PARSER-IMPLEMENTATION-READINESS.md`. **MAP-07: PARTIALLY READY.**
