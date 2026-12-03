# DEVICE-STORAGE

**Physical GPT partition vs Android logical partition vs filesystem separated.** sweet M2101K6G SM7150 UFS.

## Physical (MAP-20; read-only `images/partition.xml`, not block)
`SECTOR_SIZE_IN_BYTES=4096`,**`GROW_LAST_PARTITION_TO_FILL_DISK=true`,** **6 UFS LUNs**; `metadata`,`super`,`userdata`,`recovery`,`boot`,`dtbo`,`vbmeta`,`vbmeta_system`,`vbmeta_vendor`,`abl`,`ablbak`,`hyp`,`tz`,`keymaster`,`xbl`,`xblbak`,`modem`,`dsp`,`persist`,`cust`,`cache`,...; `boot`131072KB,`dtbo`32768KB,`super`,`userdata`,`metadata`16384KB. no `UTROOT`.

- **`super` physical 8,912,896KB=9.126.805.504B.**
- `userdata` template12,582,912KB + **grow**; **actual free/FBE/FDE `UNPROVEN`; userdata-root not.**
- no raw block read kita; no GPT apply. `vbmeta_vendor` physical per template not artifact kita.

## Dynamic Partitions `super` (MAP-06B verified)
LP10.0;`gDla`/`0PLA`;**`metadata_slot_count=2`≠A/B**;`metadata_max_size`65536;lbs4096;sector512;blockdev `super`size9.126.805.504;firstLS2048;align1MiB;group `qti_dynamic_partitions`max**9.122.611.200**; six readonly `LINEAR` `odm,product,system,system_ext,vendor,mi_ext`; no `UTROOT`; no `ZERO`;no overlap;4 copies. no LP edit.

## MAP-20 status
**`PARTIALLY READY`; `NO SAFE LOCATION PROVEN`.** no safe `UTROOT` physical/logical location; no `mke2fs`; no partition change; no `userdata` change; no microSD; `UTROOT` not created; **no `super` slack proven**; no runtime.

## No
`userdata`-root,microSD,loop,`ubuntu.img`,fallback,`KUNKUN`,`fallback mmcblk0p1`,`pmOS_root`,boot/recovery/vbmeta-as-rootfs,no `UTROOT` inside assumption. no A/B (`metadata_slot_count=2` not A/B).
