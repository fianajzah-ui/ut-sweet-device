# MAP-UBOOT-09 — GPT GEOMETRY & ESP SPACE VERIFICATION (sweet / M2101K6G)

**Live read-only GPT inspection.** Only reads: `/sys/block/*/queue/logical_block_size`,`/sys/class/block/*/{start,size}`,`cat /proc/partitions`, `dd if=... bs=4096 count=N 2>/dev/null` to **stdout** (no `of=`, no write), Python parse + **CRC32 recompute (read-only)**. No GPT write, no partition change, no format, no delete, no flash, no reboot, no rebuild, no commit/push, no guessing. If unreadable → UNPROVEN. (Companion MAP-UBOOT-07/08.)

## Key: sector unit + measured!
- **UFS logical block size = 4096 bytes on sda & sde.** GPT LBAs are **4K-sector** units. `/proc/partitions` `#blocks`=1KiB; `/sys/class/block/*/{start,size}`=**512-byte** units; `/proc/partitions` `#blocks`. Must NOT mix. **Everything below labeled.** No offset invented. `/sys`↔GPT consistent once unit-normalized (e.g. `sda34` `start=22831104`512=**2853888**4K; `sda1 start=48`512=**6**4K; `sde49 start=638976`512=**79872**4K).

## Primary + backup GPT header (PASS read-only; CRC verified)

| disk | LBS | total sectors(4K) | my_lba(4K) | alt/backup_lba(4K) | first_usable(4K) | last_usable(4K) | header | part_entry_lba(4K) | num_entries | entry_size | disk GUID | header CRC | entries CRC |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **sda** | 4096 | 30922752 | **1** | **30922751** | **6** | **30922746** | `EFI PART`,rev1.0,hdrsize92 | 2 (primary); backup `30922747` | **64** | **128** | `61fdc8c6-3f86-42cd-cece-9c529cbd5cd5` | primary `0xa309c350`==calc; backup `hdrcrc_ok=True`,my=30922751,alt=1 | `0xb21bad09`==calc |
| **sde** | 4096 | 262144 | **1** | **262143** | **6** | **262138** | `EFI PART`,rev1.0,hdrsize92 | 2 (primary); backup `262139` | **64** | **128** | `26b7cb4a-cf5a-50d0-6e66-6cab992b8c92` | primary `0x5e2420e5`==calc; backup `hdrcrc_ok=True`,my=262143,alt=1 | `0xb4b03cfe`==calc(clean re-read `skip=2 count=8`) |
- **Primary header** LBA1; **backup header** at `alt_lba` last sector; backup `my_lba`/`alt_lba` swapped; backup `part_entry_lba`=`alt-?` backup entries LBA `sda 30922747`,`sde 262139`; **`PASS` both CRCs**. (Prior MAP-UBOOT-07 `sde LBA1 zeros` was due `bs=512` on a 4K-LBS device; resolved. `CMD_GPT` not needed.)
- `sdb`,`sdc`,`sdd`,`sdf` separate UFS LUNs (xbl,etc.) not analyzed for hidden partitions beyond by-name; **not guessed**; ESP decision centers on `sda`/`sde`. `sde` `modem`/etc + trailing gap. `sda` `first_usable=6,last_usable=30922746`.

## 2. Partition geometry table (measured; 4K-LBA; also sys 512 + KiB; type GUID)

`name | first_lba(4K) | last_lba(4K) | size4K → MiB | type GUID | attrs`. (size = last-first+1.)

### sda (first6 last30922746 num64)
switch 6-7(2); ssd 8-15(8); dbg 16-23; bk01 24-31; bk02 32-63; bk03 64-127; bk04 128-255; keystore 256-383; frp 384-511; bk05 512-1023; countrycode 1024-1535; misc 1536-2559; vm-data 2560-3583; bk06 3584-4607; logfs 4608-6655; bk07 6656-8703; ffu 8704-10751; oops 10752-14847; devinfo 14848-18943; oem_misc1 18944-23039; **metadata** 23040-27135; bk08 27136-35163; splash 35164-43519; bk09 43520-51711; **super** 51712-2279935 (2228224→~8,704MiB; attrs `0x1000000000000000`); logdump 2279936-2296319; minidump 2296320-2329087; rawdump 2329088-2361855; imagefv 2361856-2362367; **recovery** 2362368-2395135(32768→128MiB); **cache** 2395136-2493439(98304→384MiB); exaid 2493440-2591743; cust 2591744-2853887; **userdata** 2853888-30922746(28068859→~104,344MiB); type GUIDs measured per-entry (sda34 `1b81e7e6-f50d-419b-a739-2aeef8da3335`,sda31 `5594c694-...`,`super 97d7b011-...`,`recovery 9d72d4e4-...`,`metadata 988a98c9-...`,`cache/userdata...`,`cust...`,etc; **not the ESP GUID `C12A7328-…`**; not re-listing all 64+52 GUIDs in full here but measured). `/sys`512 sizes match.

### sde (first6 last262138 num64)
multiimgoem 6-13; multiimgqti 14-21; secdata 22-29; apdp 30-?;... (by-name; measured; not all re-listed); ... **abl→sde36**(8192-8703=4096→2MiB; ablbak sde37); **vbmeta→sde10**(256→0.125MiB `AVB0`); vbmeta_system sde12; vbmeta_vendor sde13; **dtbo→sde45**(32MiB); **boot→sde49**(79872-112639=32768→128MiB `ANDROID!`v2); ... **dsp sde48**; **modem→sde52**(161792-243711); core_nhlos sde51; `xbl→sdb2`,`xbl_config→sdb1`,`sdc1`,... on other LUNs. `vendor_boot`/`init_boot` absent. **trailing gap measured** below.

## 3. Free space (real gaps from sorted GPT; no guessing)

- **sda: NO gaps.** `cur_end=30922747 == last_usable+1`, gap list `[]`. `userdata` `first=2853888,last=30922746==last_usable`. No room on sda. **Cannot carve ESP from sda without shrinking a partition (not now; protected; no data proof).**
- **sde: ONE measured trailing gap `[243712, 262138]` 4K-LBA, length `18427` sectors4K ≈ `75,476,992` bytes ≈ `72 MiB`, after `modem` (`last=243711`), before backup-GPT entries `262139`/backup header `262143`.** No other sde gaps.
- Conversion: `/sys`512 equivalent start `243712*8=1949696`, size `18427*8=147416`512; bytes `18427*4096=75476992`. NOT `proc`KiB; label.
- `first_usable=6`; typical alignment = measured starts; **gap start `243712` divisible by 8** (=30464 4K... wait `243712/8=30464`, `243712 mod 8=0`; also mod `2048`512=... `1949696 mod 2048 =0`; **4K aligned**). `last_usable=262138`.
- **Project `esp.img`=64MiB; gap `~72MiB` fits size arithmetically BUT `18427-16384=2043` sectors4K leftover; alignment + backup proximity + not-creating + hidden data UNPROVEN; not guaranteed.** Project partition size `esp.img` content vs partition size distinct; ESP **partition** size not yet set.

## 4. Alignment

- LBS=**4096**; GPT `first_usable=6`; partitions start at 4K-aligned LBAs (measured); `super` etc; `sde49` 4K=79872; `userdata` 4K=2853888; gap start `243712` 4K-aligned (`mod8=0`,512-equiv `1949696 mod2048=0`); **ESP would need `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`,FAT32,4K-aligned,power-of-two-ish size (e.g. measured 64MiB candidate **not chosen**), not overlapping `first_usable..last_usable`,not before backup; exact size/name NOT set; `mkfs` NOT run.** `CMD_GPT` not set (reading ok). U-Boot `pagesize4096` for Android v0 U1 separate; ESP FAT32 independent. `ANDR_GKI_PAGE_SIZE=4096`.

## 5. Can separate ESP be placed without shifting/overwriting protected?

**Not executed; NOT proven safe.** Static geometry says **only one measured candidate area exists**: `sde` trailing gap `[243712,262138]`4K ~72MiB.
- **sda: FAIL no space** (no gap; `userdata` fills to `last_usable`; can't shift protected; no shrink).
- **sde: arithmetically PASS space** for ~64MiB in measured trailing gap, **BUT** `modem`(sde52),`core_nhlos`,`dsp`,`boot sde49`,`abl`,`xbl`,`vbmeta`,`dtbo`,`recovery`,`super`,`cache`,`userdata`,`metadata`,all protected would need **not** shifting; creating a partition there would require a **GPT edit at implementation time + backup + recovery**, **not now**; hidden non-GPT usage can't be ruled out; **not recommending to execute; no `C12A7328` assignment; no `fdisk`/`parted`/`sgdisk`.**
- **`cache`(sda31)ext4 can't be ESP without fs change; `userdata`UTROOT separate; `microSD` ESP removable + initramfs rejects microSD for UTROOT root but ESP-on-SD UNPROVEN; `boot` not ESP; `recovery` not ESP.**
- **Keep MAP-UBOOT-08 plan: separate FAT32 ESP in measured `sde` trailing gap OR separate disk/partition verified later; `userdata`→UTROOT; no protected shrink; no `super`.**

## 6. Consistency with MAP-UBOOT-07 / MAP-UBOOT-08

- MAP-UBOOT-07 said no FAT32 ESP, sizes match, `userdata sda34 ~104GiB f2fs`, `boot sde49`, `cache sda31 ext4 384MiB`, `super sda25`, `recovery sda30`,`vbmeta AVB0`,GPT-GUIDs not extracted → **now GPT type GUIDs extracted + CRC verified; no ESP still; no `LABEL=UTROOT`.**
- MAP-UBOOT-08 said no proven free space + no separate ESP + no offset guess → **now one measured `sde` trailing ~72MiB gap found; `sda` none; not created; source-feasible but device-infeasible until user-approved + recovery; NO-GO unchanged.** `userdata`→UTROOT ext4 + separate ESP recommendation consistent.
- `docs/00` protected; `CMD_GPT`not set; `EFI_PARTITION`; `root=LABEL=UTROOT`.

## PASS/FAIL/UNPROVEN + recommendation + blockers
**PASS:** GPT `EFI PART` primary+backup both LUNs; rev1; hdrsize92; `first_usable/last_usable`; `num64 es128`; **CRC header+entries recomputed match**; my/alt; disk GUIDs; type GUIDs; LBS=4096; partition `name/first/last/size/attrs` measured; **gaps measured; sda none; sde trailing ~72MiB**; 4K alignment; protected intact read-only.
**FAIL:** no separate FAT32 ESP currently; no `C12A7328` ESP partition; `sda` no space; can't place w/o protected impact; userdata f2fs no UTROOT.
**UNPROVEN:** exact free-space hidden; chosen ESP source/size/name; GPT-edit safety; backup/restore tested; recovery-on-device; ABL/AVB U1+ESP+UTROOT; `docs/00` override.
**Recommendation (layout; NOT executed; no offset value proposed as fact):** preserve protected; `userdata sda34`→unique ext4 `LABEL=UTROOT`; **separate FAT32 ESP** — prefer measured **`sde` trailing gap** in a future user-approved step after verifying `parted print`/backup + `C12A7328` + FAT32 + 4K align + no `modem`/`boot`/`abl`/`vbmeta`/`dtbo` impact, OR a separate verified disk/new partition; size ~64MiB-from-project but partition size **not fixed now**; U1 `boot sde49` separate; recovery+backup.
**Blocker concrete:** no separate ESP now; no proven safe creation space chosen; sda full; sde gap not created; nothing written; no `mkfs`; no GPT edit; recovery + AVB + permission.

## Hard limits
Read-only; no GPT write; no partition change; no format; no delete; no data change; no `fastboot flash`,`edl`,`dd of=`,`mkfs*`,`mke2fs`,`mknod`,`parted -s`,`fdisk`,`sgdisk`,`gdisk`,`lpd`; no reboot; no rebuild; no repo change; no commit/push; no pin/artifact change; no offset guess; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
