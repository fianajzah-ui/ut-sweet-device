# MAP-20 — Native UTROOT Storage Placement & Layout Feasibility Audit (READ-ONLY, NO HALIUM)

**MAP-20, bukan MAP-21.** Perangkat sweet M2101K6G SM7150; `fianajzah-ui/ut-sweet-device`; `main`. **no commit/push.** Bahasa Indonesia. **Read-only.** explicit MAP-20 user request (not auto).

## 1. Kondisi awal
`main`; **HEAD `ae144ba…`**; remote `https://github.com/fianajzah-ui/ut-sweet-device.git`; `git status`. MAP-01→19B read (not rewritten). Canonical `ext4`+`UTROOT`,native UT ARM64,`switch_root→/sbin/init`,NO HALIUM,`pmOS_root` legacy. **Not assuming UTROOT inside `super`/userdata/else; no hardcoded.**

**No raw block read/write,`dd`,`parted`/`fdisk`/`sgdisk`-write,`mkfs`/`mke2fs`/`resize2fs`/`tune2fs`/`e2label`,`mount`/`umount`/`losetup`,`dmsetup`/DM ioctl,no GPT/LP/userdata/encryption/partition change,no microSD UTROOT,no boot/recovery/vbmeta/dtbo/firmware-as-rootfs,no rootfs/image build,no download,no kernel/pin change,no outside-scope source,no commit/push.**

**Read-only artifact read allowed:** `.tgz` member **`images/partition.xml`** + `images/gpt_*` docs + `dynamic_partitions_op_list` + MAP-06B. (reading archive member in-memory ≠ raw block read; not modifying; no GPT apply.)

## 2. Baseline pinned
sweet M2101K6G SM7150; MIUI14 Android13 **V14.0.2.0.TKFIDXM**; canonical `UTROOT`,`ext4`,UT24.04.5,**Ubuntu Base24.04.3**,`ROOTFS_CHANNEL=24.04-2.x`,`IMAGE_SIZE_MB=6144`. Kernel v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,U-Boot `f8c04469…`,systemd `db11bab…`,no change. **`boot-current` invalid; `boot.img`/vbmeta stock `VERIFIED`; AVB `UNPROVEN`.** `super`,`userdata`,`metadata` physical `boot`,`dtbo`,`vbmeta`,recovery,firmware. **`UTROOT` not created.**

## 3. Physical partition inventory — **`images/partition.xml` FOUND** (read-only archive member, not block)
`.tgz sweet_id_global_images_V14.0.2.0.TKFIDXM_13.0/images/partition.xml` 18.115. `<parser_instructions>`: `WRITE_PROTECT_BOUNDARY_IN_KB=0`,**`SECTOR_SIZE_IN_BYTES=4096`**,**`GROW_LAST_PARTITION_TO_FILL_DISK=true`.** **6 UFS physical partitions (LUNs `<physical_partition>`, LUN0 HLOS).** Partition `label`,`size_in_kb`,`type GUID`,`bootable`,`readonly`,`filename`. **Physical GPT vs Android logical vs filesystem separated.** Not reading `gpt_*` as block; `gpt_*`+`rawprogram*`+`patch*` present. `metadata` physical. no `UTROOT`. (exact `start_sector`/unique GUID from generated GPT not read kita; only label/size/type from `partition.xml`; actual device `NOT FOUND` kita.)

**LUN0 (native UFS HLOS):** `switch`,`ssd`,`dbg`,`bk01-04`,`keystore`,`frp`,`bk05`,`countrycode`,`misc`,`vm-data`,`bk06`,`logfs`,`bk07`,`ffu`,`oops`,`devinfo`,`oem_misc1`,**`metadata`=16384KB**,`bk08`,`splash`,`bk09`,**`super`=8,912,896KB**,`logdump`,`minidump`,`rawdump`,`imagefv`,**`recovery`=131072KB**,**`cache`**,`exaid`,`cust`,**`userdata`=12,582,912KB**(last;**grow-to-fill-disk**). (`switch`,`ssd`,...; `last_parti` others.)
**LUN1**:`xbl_config`,`xbl`,`last_parti`; **LUN2**:`xbl_configbak`,`xblbak`; **LUN3**:`cdt`,`ddr`,...; **LUN4 (native UFS)**: `xbl`,`abl`,`ablbak`,`tz`,`hyp`,`dtbo`=32768KB,**`vbmeta`**,**`vbmeta_system`**,**`vbmeta_vendor`**,`vbmeta`...,**`boot`=131072KB**,`recovery`? recovery LUN0; `modem`,`dsp`,`keymaster`,`cmnlib`,`bluetooth`,`persist`...,`core_nhlos`,`last_parti`. **`vbmeta_vendor` exists physical per template!** (not artifact kita). **LUN5**:`modemst1/2`,`persist`,`persistbak`,`fsg`,`fsc`. `persist` UFS not rootfs.

## 4. Dynamic partitions & `super` (MAP-06B retained; not re-done)
**`super` physical size 8,912,896KB=9.126.805.504B**==LP blockdev `super` size; LP `first_logical_sector=2048`; `alignment1MiB`; `logical_block_size=4096`; `metadata_slot_count=2`;**not A/B**; `metadata_max_size65536`. **LP group `qti_dynamic_partitions` max9.122.611.200 (+`default`0);** six readonly `LINEAR` logical `odm1.490.944,product4.469.379.072,system1.310.175.232,system_ext806.838.272,vendor1.496.502.272,mi_ext282.624`. **`dynamic_partitions_op_list`.** **no `UTROOT`.**

**Free space analysis:** `qti_dynamic_partitions` group max **9.122.611.200 < super 9.126.805.504**; ~4.19MB inside super reserved `firstLS2048`+LP metadata+backups+alignment; **group has no unallocated `UTROOT` slack proven; `GROW_LAST...` applies userdata not super; `super` partition not shrink; no reserve assumption.** `metadata_slot_count=2`≠A/B. no LP edit.

## 5. Userdata & internal capacity
**userdata physical `LUN0 last`,`size_in_kb=12,582,912`=12,884,901,888B template; `GROW_LAST_PARTITION_TO_FILL_DISK=true`;** `metadata` separate. **Actual device userdata size/free/FBE/FDE/encryption `NOT FOUND LOCALLY`/`UNPROVEN`; no read kita; no `blkid` device; no mount.** Android `userdata` not auto UTROOT; **Android userdata-root prohibited; no native rootfs created; no encryption change.** **storage variant 64GB/128GB UNPROVEN; not invent.**

**Separate:** physical partition capacity (`partition.xml`/`super`/`userdata`); **logical `super` allocation; filesystem capacity (`mke2fs` image `IMAGE_SIZE_MB`); free space (not read); allowed allocation (no);** userdata-arch-reserve. no `mke2fs`.

## 6. Kandidat lokasi UTROOT A–E

| Kandidat | Bukti kapasitas | Kompatibilitas boot | Risiko MIUI | Kebutuhan perubahan partisi | Status |
|---|---|---|---|---|---|
| **A Physical dedicated** | no existing free physical `UTROOT` partition in `partition.xml`; `cache/exaid/bk*`... `bk` reserved; `microSD` excluded; `userdata` separate not dedicated `UTROOT`; **no `UTROOT`.** | possible conceptually IF safe empty physical region proven | MIUI relies all; no proof | **would require GPT change (not allowed/not proven); `GROW...`; no shrink/delete** | `NOT FOUND LOCALLY`/`UNPROVEN`; no safe; no create |
| **B Logical `super`** | `super`9.126.805.504; group9.122.611.200; no `UTROOT`; readonly stock; free~4MB not rootfs; no slack; no `metadata_slot_count=2`=A/B | `native/lp-*`+DM (MAP-14 mock only; no real DM); no actual mapping; `LABEL=UTROOT`; ext4 logical inside `super` **not assumed**; `DtboNeed` no | MIUI logical `system/vendor/...` must preserve; `qti_dynamic` | **LP metadata change to add `UTROOT`; NOT allowed kita; not proven** | `PARTIAL`; not safe; no proof; not `VERIFIED`; no edit |
| **C Userdata** | template12.884.901.888; `GROW`; actual free `UNPROVEN`; not android-partition root; | conceptual `LABEL=UTROOT`+`/sbin/init`, but **Android userdata vs UTROOT separate; can't assume access w/o Android encryption unlock; `UTROOT` inside userdata NOT proven;** `userdata`-root **prohibited**; no `mount`; no Android userspace; no loop; no created | Android userdata data loss risk; no proof not overwriting | **no partition change but filesystem coexistence not proven; no dir/file created kita** | `PARTIAL`/`UNPROVEN`; no safe; can't assume; no `microSD`; no `ubuntu.img`. **not canonical.** |
| **D microSD** | removable; `docs` backup/transfer only; **microSD NOT UTROOT canonical; prohibited; no read** | no | — | no | **`NOT APPLICABLE`.** |
| **E boot/recovery/vbmeta/dtbo/firmware** | boot131072KB; dtbo32768KB; recovery; vbmeta; `vbmeta_system`; `abl`...; `metadata`; **must not store rootfs**; AVB integrity; boot `hv2` | no | destroys boot/chain; AVB | no | **`BLOCKED`; not recommend.** |

## 7. Kebutuhan kapasitas rootfs
**`scripts/build-rootfs.sh` `IMAGE_SIZE_MB=6144`** (configured image size, NOT measured); UT 24.04.5 ARM64; **Ubuntu Base24.04.3**,`ROOTFS_CHANNEL=24.04-2.x`,UBPORTS pinned; packages `ubuntu-touch-mainline`,`ubuntu-touch-core-mainline`,`ubuntu-minimal`,`lomiri-system-settings`,`hfd-service`,`libqt5*`,`gpsd`,`nfcd`,`sensorfw-qt5`,`mesa`,...;`apt`;**package actual sizes `NOT FOUND LOCALLY` kita; no download;** **ext4 block4096 + metadata + `mkfs` overhead; `mke2fs -d`;** no actual `mke2fs` run; **measured rootfs size `UNPROVEN`.**
**Separate:** configured 6144MB image; calculated min `UNPROVEN`; measured `UNPROVEN`; **recommended operational capacity `UNPROVEN`** (growth/log/cache/update `UNPROVEN`). **Does `IMAGE_SIZE_MB=6144` fit candidate?** no `super` safe; userdata conceptual only; not proven; no `mke2fs`. Compare `super`9.12GB but fully allocated readonly; `qti_dynamic`max9.1226 not free; userdata unproven.

## 8. Risiko terhadap MIUI
Don't repartition; MIUI stock `system/vendor/product/odm/system_ext/mi_ext` readonly + super; `userdata` Android + encryption risk; `metadata`; boot/AVB `boot-current` invalid; no AVB change; `orange` not AVB off; no `pmOS_root`. no `microSD`. `docs/00`.

## 9. Rekomendasi arsitektur & lokasi UTROOT
**`NO SAFE LOCATION PROVEN`.** Not pick A/B/C; not `microSD`; no `UTROOT` stock; no `UTROOT` artifact. No concrete `BLOCKED` incompatibility proven; **not `VERIFIED`.**

**`PARTIALLY READY`:** physical layout now found (`partition.xml`) + `super` LP verified; **but no `UTROOT`; no proven safe space; no actual userdata capacity/encryption; no real DM runtime; no `UTROOT` ext4 actual; no runtime.** no `NO SAFE`→`PASS`.

## 10. Blocker & data kurang
no actual device GPT read kita (template `partition.xml` source); no `gpt_*` applied; no `super` block read kita; no `userdata` read; no encryption; no `blkid`; no actual `UTROOT`; no runtime `super` node; no safe partition; no `mke2fs`; `super` slack not proven; `GROW_LAST...` actual; storage variant; no `liblp`-runtime; no `dm-*` real; no `UTROOT` image; no runtime. `NOT FOUND LOCALLY`.

## 11. Kelayakan
**Canonical contract `UTROOT`+`ext4` source ready MAP-18/19; storage placement `UNPROVEN`; no safe location proven; `PARTIALLY READY`.** not `mke2fs`; no partition change; no runtime.

## 12. Penutupan
`git status`; `git diff --check`; no raw block; no partition; no `mke2fs`; no `mount`; no DM; no MAP-01→19B rewrite; kernel v7.2+pins same; no commit/push; **no MAP-21.** STOP.
