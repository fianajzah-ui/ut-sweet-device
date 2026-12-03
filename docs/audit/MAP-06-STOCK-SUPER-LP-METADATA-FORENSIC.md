# MAP-06 — Stock Super Image & LP Metadata Forensic Verification (READ-ONLY)

Perangkat: Xiaomi Redmi Note 10 Pro Global, codename `sweet`, model `M2101K6G`, platform Qualcomm SM7150.
Konteks MAP-01…MAP-05; MAP-05 `SPECIFICATION PARTIALLY READY`; target **`ABL→Android boot.img→Mainline Kernel v7.2→Native Ubuntu Touch Initramfs→Dynamic Partition Discovery→UTROOT→switch_root→Ubuntu Touch`.** **NO HALIUM.**
Semua laporan dalam **bahasa Indonesia**; nama teknis, identifier, path, kode dipertahankan. **Audit forensik, BUKAN implementasi.** Klasifikasi: **VERIFIED / PARTIAL / UNPROVEN / BLOCKED / NOT FOUND LOCALLY / NOT APPLICABLE**.
Pin `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,kernel v7.2 `~/ut-sweet-kernel/out-v7.2-gh-run-46276478812/`+`v7.2-src`,**tidak diubah.**

## 0. Batasan (dipatuhi)

READ-ONLY. **No Halium.** **Tidak** mengubah kernel v7.2/pins; **tidak** mengubah arsip firmware asli; **tidak** mengubah repository; **tidak** membuat parser/kode; **tidak** membuat initramfs/rootfs; **tidak** membuat/mengubah partition; **tidak** membaca block device; **tidak** mengakses `super` perangkat; **tidak** membuat device-mapper mapping; **tidak** flash/reboot; **tidak** `dd`; **tidak** clone/download; **tidak** commit/push; **tidak memulai MAP-07**; **tidak ada implementasi.** `parse-android-dynparts` Halium NOT APPLICABLE. **No mount RW. No salinan kerja dibuat (tidak diperlukan; `super` tak ada).** Satu-satunya file baru: laporan ini. `git status` bersih.

## 1. Tujuan & bukti

Buktikan struktur Android Dynamic Partitions dari firmware stock sweet via artefak **lokal**; prioritas **`super.img`/sparse** dalam arsip firmware **`/sdcard/Download/miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM_df828d33c5_13.0.zip`.** Dasar MAP-01G/02/03/04/05 + MAP-06.1 PARTIAL. Kernel `dm-linear`,`dm-ioctl`,DM (MAP-05).

## 2. Audit arsip (READ-ONLY; inventory; tidak ekstrak membabi-buta)

**Arsip**: `miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM_df828d33c5_13.0.zip`, **46 entries**, read-only listing + **zip stream in-memory; tidak ekstraksi ke disk; sumber tak diubah.** Checksum sumber zip di MAP-01G; **`super.img` tak ada sha karena tak ada file.** Stock sweet `V14.0.2.0.TKFIDXM`,Android13.
**Pemeriksaan `super`/sparse:** no `super.img`; no `super.img_sparsechunk.*`; no `super_*`; no `super_empty.img`; no sparse chunk; no separate LP metadata; `find ~ -iname super.img* / super_empty*` kosong; no `super.img` lokal lain; **no `liblp`.**
**`dynamic_partitions_op_list`** hit! (1.149 B; read-only stream §3) **bukan LP metadata** & **bukan pengganti**. Other entries `boot.img`,`firmware-update/dtbo`,`vbmeta`,`vbmeta_system`,super logical contents stock? zip listing no logical separate super inner; `META-INF`,`dynamic_partitions_op_list`,`recovery`,etc; **dynamic partition configuration PARTIAL**; **partition groups/block devices metadata NOT FOUND.** `META-INF` OTA not LP. **no `super.img`.** no checksum computed on nonexistent. no extraction.

## 3. **SUPER IMAGE NOT FOUND LOCALLY**

**Result:** **`SUPER IMAGE NOT FOUND LOCALLY`.** no `super.img`/sparse/LP metadata in zip or workspace; **no block-device read; no perangkat `super`.** Cannot inspect LP geometry/magic/version/checksum/offsets/table descriptors/partitions/extents/groups/block-devices/metadata copies/slot count/slot suffix **as byte-level facts;** cannot name logical partitions from actual metadata; **`dynamic_partitions_op_list` not pengganti LP metadata.** **Bagian forensic memerlukan metadata asli dihentikan** (no download; no synthetic).
**Bukti kurang:** `super.img` (raw/sparse) stock; extracted LP geometry+metadata copies; `liblp` reference for constants; sweet runtime `super` (forbidden read); no `super.img` produced (no build).
**Hanya `dynamic_partitions_op_list` PARTIAL** + pmOS MAP-06.1 PARTIAL:
- `remove_all_groups`; `add_group qti_dynamic_partitions 9122611200`; `add system vendor product odm system_ext mi_ext qti_dynamic_partitions`; `resize system 1310175232`,`vendor 1496502272`,`product 4469379072`,`odm 1490944`,`system_ext 806838272`,`mi_ext 282624`. **OTA instruction format, NOT LP metadata; group max & sizes are OTA-list, not extents/checksums/slots.**
- pmOS `system`,`vendor`,`product`,`odm`,`system_ext`,`system_a/b`,`metadata`,`userdata`,`pmOS_*`,`deviceinfo_super_partitions=/dev/sda25`,`make-dynpart-mappings`,`setup_dynamic_partitions`,`mount_subpartitions`,`kpartx`,`device-mapper`,`fastbootd`,`mkinitfs`: **pmOS source report, not sweet LP byte proof; `/dev/sda25` pmOS not sweet; `system_a/b` pmOS not sweet no-A/B; `metadata`/`userdata` not root; NOT FOUND/PARTIAL.**
**Dynamic Partitions ≠ A/B; no A/B; no `_a/_b`; no microSD; no userdata root.**

## 4. LP format audit (fallback to MAP-05 spec; not sweet-verified)

**Format-level schema known/PARTIAL; sweet-level VERIFIED impossible.** No byte-level `LP_METADATA_*` parse here. Struktur yang harus divalidasi (source `liblp` saat ada): **`LpMetadataGeometry`,`LpMetadataHeader`,`LpMetadataTableDescriptor`,`LpMetadataPartition`,`LpMetadataExtent`,`LpMetadataPartitionGroup`,`LpMetadataBlockDevice`**; magic; version major/minor; header_size; `metadata_max_size`; `metadata_slot_count`; `logical_block_size`; `block_size`; `alignment`,`alignment_offset`,`first_logical_sector`,`super` size; **geometry backup**; **metadata copies primary+backup**; **`header_checksum`,`tables_checksum`,`tables_size`**; table `offset`,`num_entries`,`entry_size`; partition `name`,`attributes`,`first_extent_index`,`num_extents`,`group_index`; **extent `num_sectors`,`target_type` `LINEAR`/`ZERO`,`target_data`,`target_source`**; group `name`,`maximum_size`,`flags`; blockdev `first_logical_sector`,`alignment`,`alignment_offset`,`size`,`partition_name`,`flags`,`slot_index`,`slot_suffix`; **slot suffix/`_a/_b`,Virtual A/B**. **sweet `metadata_slot_count`,slots,version,checksums,actual extents,names = UNPROVEN; no invented numbers.** 10 checks (magic,version,geometry,metadata copies,header checksum,tables checksum,partition table,extent table,block-device table,attributes,names) **not performed (no metadata).** no write/repair.

## 5. Audit parser native (READ-ONLY; NOT APPLICABLE Halium)

**`liblp` NOT FOUND LOCALLY; `metadata_format.h` NOT FOUND LOCALLY; `LpMetadata*` NOT FOUND in kernel; `ReadMetadata`/`ParseMetadata` NOT FOUND; no parser source; no native parser binary.** `parse-android-dynparts` (ci-rd Halium) **reference only; NOT APPLICABLE; not adopted.** `dmsetup` (ci-rd reference) + `dm-ioctl` separate; **not** LP parser. `scripts/initramfs/init` no-Halium but no LP parser. `MAP-06.1` pmOS mentions `make-dynpart-mappings`,`setup_dynamic_partitions`,`mount_subpartitions`,`kpartx`,`device-mapper`,`fastbootd`,`mkinitfs` **pmOS source report; no local pmOS source proof; no `liblp`; no sweet LP; `mkinitfs` pmOS not UT native; no implementation.**
**Per finding:** source vs binary; kelengkapan fungsi; dependency; **ARM64 kompatibilitas NOT proven;** kelayakan native initramfs NOT proven; **no-Halium requirement; NOT FOUND.** No `mkinitfs`-Halium; no Android container. **no parser written MAP-06.**

## 6. Evaluasi kesiapan implementasi (fakta vs desain vs asumsi)

1. **Format LP sweet sudah terbukti? NO.** PARTIAL schema (MAP-05); sweet metadata **NOT FOUND/UNPROVEN**; no `super`. `dynamic_partitions_op_list` not LP.
2. **Parser source tersedia? NO.** `liblp`/`metadata_format.h`/native NOT FOUND; no Halium.
3. **Dependency native dapat dipenuhi? NOT proven.** native ARM64 LP parser **must be supplied**; `libdm`/`dmsetup` not native; `dm-ioctl` UAPI exists; busybox/blkid etc MAP-04; no Halium; `CONFIG_DM_*` not enough.
4. **Interface device-mapper kernel v7.2 memadai?** **kernel support VERIFIED/PARTIAL; runtime UNPROVEN; no proof end-to-end.** `CONFIG_BLK_DEV_DM=y`,`CONFIG_BLK_DEV_DM_BUILTIN=y`,**`dm-linear.o`**,no `CONFIG_DM_LINEAR` symbol,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,`CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS*`,`CONFIG_EXT4_FS`,`CONFIG_SCSI_UFSHCD`,`CONFIG_SCSI_UFS_QCOM`; `DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`DM_TABLE_CLEAR`,`DM_TABLE_STATUS`,`dm-ioctl.h`,`/dev/mapper/control` UAPI; **no op kita; no runtime.**
5. **Mapping dispesifikasikan dari metadata asli?** **partial generic schema only; sweet actual extents NOT FOUND/UNPROVEN.** No mapping created.
6. **`UTROOT` target terpisah tanpa mengubah metadata stock?** **PARTIAL design.** `LABEL=UTROOT`,`TYPE=ext4`,MAP-04; planned logical target **distinct** stock `system/vendor/product/odm/system_ext/mi_ext`; **no partition creation kita; no metadata modify; no `UTROOT` stock proof; no implementation.** (User asks design evaluation, not creating.)
7. **Pengujian wajib sebelum implementasi?** §8.

**Facts vs design vs assumption:** facts=46 zip,`dynamic_partitions_op_list`,no `super`,no `liblp`,kernel config; **design=`UTROOT`,`switch_root`,native LP→DM; assumption=`metadata_slot_count`,A/B,slot,`UTROOT`,`super` node,checksums etc NOT claimed.**

## 7. Integrasi kernel v7.2 & UTROOT

Kernel MAP-05 DM/ext4/UFS; no change. `switch_root→/sbin/init`,`LABEL=UTROOT`,`TYPE=ext4`,`LABEL=UTROOT` source MAP-04; `CONFIG_DM_VERITY=n`; AVB separate (`boot-current` BLOCKED MAP-01E/01F/01G/02/03/04/05 not repeated); **`UTROOT` not stock; no partition creation; no microSD; no `userdata`; no A/B.**

## 8. Pengujian wajib kelak (not run; no implementation)

- Offline synthetic LP unit tests valid/invalid magic,version,header size,`metadata_max_size`,`metadata_slot_count`,alignment,sector math,integer overflow,`tables_size`,table offset/num_entries/entry_size,`header_checksum`,`tables_checksum`,**primary+backup selection**,`LpMetadata*` bounds,partition/group/extent/blockdev refs,**`LINEAR`**,**`ZERO`**,multiextent,order,no overlap,no OOB,attributes disabled/readonly/no-A/B,**fail-closed**.
- **Real sweet `super.img` test (future read-only offline file, not now):** LP parse byte-level vs `dynamic_partitions_op_list`,version/slots/names,checksums,extents,blockdev,no metadata repair.
- Kernel/future integration (not now): `/dev/mapper/control`,DM lifecycle,`/dev/mapper`,`blkid`,`CONFIG_EXT4_FS`,`LABEL=UTROOT`,mount ro→rw,no fsck,no verity,no loop,`switch_root`,`/sbin/init`,`boot-current` AVB resolution,ABL/DTBO/AVB runtime,sweet `super` read-only node (future, not kita),**no flash/no block kita.**

## 9. Blocker & status

**`SUPER IMAGE NOT FOUND LOCALLY`; no `liblp`; no `metadata_format.h`; no `super.img`/sparse/LP metadata; `dynamic_partitions_op_list` PARTIAL not LP; sweet LP version/topology/checksums/extents/slots UNPROVEN; native LP parser NOT FOUND; ARM64 NOT proven; dependency native unproven; no actual mapping spec; `UTROOT` unproven; `boot-current` AVB BLOCKED; ABL sweet NOT FOUND; DTBO/AVB runtime UNPROVEN; no runtime; no built UT initramfs/rootfs; no MAP-07.** Kernel DM **PARTIAL/VERIFIED config**; not concrete format hard-block for future once evidence appears.

## 10. Keputusan akhir

**`SUPER IMAGE NOT FOUND LOCALLY`.**
Prioritas tidak terpenuhi; tidak ada `super.img`/sparse di arsip `V14.0.2.0.TKFIDXM`; **hanya `dynamic_partitions_op_list` + pmOS PARTIAL; sweet LP metadata byte-level tidak dapat diverifikasi; `LpMetadata*` `liblp` NOT FOUND; native LP parser NOT FOUND; kernel v7.2 DM PARTIAL; `UTROOT` desain terpisah PARTIAL; blocker tersisa.** Not LP METADATA VERIFIED; not implementation ready; not insufficient-evidence-only (format schema known) but evidence sweet missing. **Repo bersih; pin sama; artefak/arsip tak diubah; no build/implementasi/flash/reboot/`dd`/partisi/block-read/DM-op/ekstraksi-disk/clone/download/Halium/AVB-modify; no MAP-07.** STOP menunggu persetujuan.

## 11. Penutup

File `~/MAP-06-STOCK-SUPER-LP-METADATA-FORENSIC.md`. No MAP-07. BERHENTI.
