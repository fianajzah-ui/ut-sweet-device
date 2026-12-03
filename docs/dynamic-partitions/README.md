# Android Dynamic Partitions & LP Metadata (sweet)

**Sweet Dynamic Partitions `super`; no A/B; no `userdata`-root; no microSD.**

## Stock firmware evidence
- `dynamic_partitions_op_list`: group `qti_dynamic_partitions` max9.122.611.200; `system`,`vendor`,`product`,`odm`,`system_ext`,`mi_ext`; sizes; **not LP metadata.**
- **MAP-06A**: Fastboot `.tgz` `images/super.img`,**8.055.743.804**,**Android sparse 0xed26ff3a**,blk4096,total_blks2.228.224,**total_chunks395 complete**,output9.126.805.504; `metadata.img`,`vbmeta`; no `super.img_sparsechunk.*`; `SUPER IMAGE FOUND`.
- **MAP-06B `LP METADATA FULLY VERIFIED`** (read-only streaming; no extract; no block read; no raw copy; no DM; no `super` modify): LP **10.0**,`gDla`,`0PLA`,hdr128,tables616,`metadata_max_size`=65536,**`metadata_slot_count=2`**,**4 identical checksum-valid copies** (slot0/1 primary+backup),`logical_block_size`=4096,sector512; **`metadata_slot_count=2`≠A/B**,no `_a/_b`,no virtual-A/B,no slot-suffix; group `qti_dynamic_partitions`max9.122.611.200 + `default`; blockdev `super`,firstLS2048,alignment1MiB,align0,size9.126.805.504,`slot_index`n/a; **6 partitions READONLY `LP_PARTITION_ATTR_READONLY=1`,1 LINEAR each,`target_source=0`,no `ZERO`,no overlap,no OOB,no overflow**; `UTROOT` not stock.
- mapping `dm-linear` conceptual (no DM created): `odm 2048,2912; product 6144,8729256; system 8736768,2558936; system_ext 11296768,1575856; vendor 12873728,2922856; mi_ext 15798272,552`.
- Kernel v7.2 `CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`,`dm-ioctl.h`,`DM_DEV_CREATE`,`DM_TABLE_LOAD`,`DM_DEV_SUSPEND`,`DM_DEV_REMOVE`,`/dev/mapper/control`. **Device Mapper executor NOT implemented; no `liblp`/`libdevmapper` local-native; runtime UNPROVEN.**
