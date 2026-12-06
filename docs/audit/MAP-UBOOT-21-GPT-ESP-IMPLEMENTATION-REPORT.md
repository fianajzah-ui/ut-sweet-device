# MAP-UBOOT-21 — GPT ESP IMPLEMENTATION & OFFLINE VALIDATION

**Offline image-copy only.** No device GPT read/write experiment, no partition create/delete, no userdata/microSD format, no INSTALL/flash/erase/boot/reboot, no pin/payload change, no commit/push, no `mknod`, no `mkfs`, pre-existing preserved. `docs/00`.

## 1 Utility

- **`sgdisk` search**: Termux `which sgdisk/gdisk` no; no static ARM64 `sgdisk` found in Termux.
- **OrangeFox `fox_sweet` ramdisk**: `/system/bin/sgdisk` (**ARM64 PIE dynamic**,interp `/system/bin/linker64`,Android32,181520,not static; not claiming version); `mkfs.fat`,`mformat`,`mkfs.ext4`-style `mke2fs`,`e2fsck`,`tune2fs`,`resize2fs`,`unzip`,`sha256sum`,`mknod`-not. **Real `sgdisk --print` on a synthetic regular file**: `Error 13 determining sector size; setting 512`,no `--sector-size`,no `-p/-V`; on real `sde` 4K could detect,**not runtime tested**.
- **Implemented `scripts/gpt-esp-create.py`** (read-only repo addition; not `U-Boot`/kernel change; no commit). `gpt-esp-create` own **Python reference**; **not a statically linked ARM64 binary**; OrangeFox runtime not proven.
- **`docs/00`.**

## 2 GPT ESP 64 MiB geometry

- `sde`,**LBS=4096**,`EFI PART`,rev1,hdr92,`num_entries=64`,`entry_size=128`,`first_usable=6`,`last_usable=262138`,`my_lba=1`,`alt_lba=262143`,backup-entries `262139`,`sde total=262144`4K,**no invented partition number**.
- `sde` gap **`[243712,262138]`**,`modem last=243711`,`last_usable`,backup `262139/262143`,`boot sde49 [79872,112639]`,`modem`,`abl`,`vbmeta`,`dtbo`,`recovery`,`super`,`metadata`,`cache`,`userdata`,`cust`,protected.
- **ESP 64MiB = 16384 sectors4K = 67108864 bytes.** first=**243712**,**last=first+16384-1=260095**; leftover `[260096,262138]` inside gap (but not added); **not `[259455]`**. `first≥first_usable`,`last≤last_usable`,not overlap,not backup,not protected,not shift. `sda` no-space.
- **EFI System Partition type GUID `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`** (`PARTITION_SYSTEM_GUID`),`attrs=0`,**name `ESP`,uniqueGUID=`uuid4`**,`num` unchanged,`first/last`,my/alt. `FAT32`. `C12A7328` not on device.
- **4K alignment** LBS4K + contiguous 16384; no invented production number; slot assigned **first unused GPT entry** in offline test `slot=4` (and reported; real number live-check).

## `gpt-esp-create.py` implementation
`create IMAGE FIRST NUM NAME BACKUP_DIR [--dry-run]`,`verify`,`restore`. **refuses `/dev`**,`STOP`,`set...`. Verify GPT primary+backup `EFI PART`,CRC hdr+entries,`num*es`,`first_usable/last_usable`,`my/alt`,`num`; no overlap; `last-first+1==16384`,`num==16384`,`first/last`,not backup,not protected; **`num !=16384 STOP`; `outside usable LBA STOP`; `overlap STOP`; `no free GPT entry STOP`; `primary/backup entries differ STOP`; `other partition changed STOP`**.
Writes **primary+backup entries** same slot; updates **`entries_crc32`**; recalculates **`hdr_crc32`** with field zeroed; **my/alt swap backup**; writes `num`,`entry_size` unchanged; **backup before modify** `primary-header.bin`,`backup-header.bin`,`primary-entries.bin`,`backup-entries.bin`,`full-image-before.bin`.
**restore** offline full-image-before (tested). **FAT32 ESP format + EFI install NOT inside `gpt-esp-create.py`; use `mkfs.fat -F32`/`mformat -F` + `mcopy`/`mdir` later on explicit target,not run.**

## 3 Offline tests on `/tmp` image copy (executed; no device)

Synthetic **1GiB 4K `/tmp/gpt-test.img`**,GPT64/128,dummy `modem`,`boot`,`abl`,`vbmeta`,`last_usable=262140`(synthetic; not sweet values). Copy `gpt-test-work.img`.
1 **`verify` before**: PASS parts4 CRC `0x34bdf7ad`.
2 **`create ... FIRST=243712 NUM=16384 NAME=ESP`**: PASS slot4 first243712 **last260095**,entriesCRC `0xb232bd46`. (Note `last_usable` synthetic.)
3 **`verify` after**: PASS parts5,CRC,no overlap.
4 **CRC32** primary+backup hdr==stored,entries==stored,primary==backup entries; recompute `zlib.crc32`.
5 **geometry/no overlap**: PASS.
6 **other partitions identical**: **non-GPT-identical True**; other GPT entries unchanged byte-for-byte; original partition data not touched; protected check; non-GPT bytes same.
7 **backup/restore**: saved files; **`restore`→full image `sha256`==original `d8ac324bf5e9ba66e2ea2a520ee13bc57b802295714ca8d8c601852a65445ac8`,identical.**
8 **failure/STOP**: `num!=16384 STOP`; `first outside usable LBA STOP`; overlap/backup/`num`/CRC/`EFI PART`/primary≠backup/no-free-entry `STOP`. No modification on STOP.
**Original synthetic original intact.** No device.

## OrangeFox integration (NOT enabled real)

If all offline PASS → OrangeFox later only w/ explicit permission+`docs/00`+backup+recovery: `su`; verify `sweet`,`fox_sweet`,recovery; `sgdisk` ARM64 (OFOX `/system/bin/sgdisk`,not static; or package our `gpt-esp-create`+python not OFOX; or static `sgdisk` verified) on **`sde`**,`sde` LBS4K,`sde` gap recheck live,not protected; `--print`,`--verify`,`--backup`,`--load-backup`,`C12A7328`,4K,`num`,CRC,backup primary+backup+readback; `mkfs.fat -F32`,`mdir`,`mcopy`; `EFI/...`; **no device GPT here.** `CMD_GPT` U-Boot not set not relevant; no U-Boot/kernel change.

## Matrix PASS/FAIL/UNPROVEN

**PASS-static+offline**: geometry `sde`,`C12A7328`,4K,`sde` gap `[243712,262138]`,ESP16384 first243712 **last260095**,`num/es`,CRC,`gpt-esp-create`,**create/read/CRC/backup/restore PASS on synthetic copy**,other-partitions identical,STOP tests,`sgdisk` ARM64 presence (not static).
**FAIL**: no static ARM64 `sgdisk`,no `sgdisk` full on 4K image w/o detect,no device,no FAT32 ESP integration executed,no real `sde` `sgdisk` readback,no `mkfs.fat`.
**UNPROVEN**: real `sde` runtime,OFOX `sgdisk` exec+linker,sector-size real,real partition number,real backup restore on `sde`,ABL/AVB,`C12A7328` device,`mkfs.fat` ESP runtime,`boot sde49`,`userdata`,`SYSTEMD`.

## READY / NOT READY
**NOT READY.** Offline GPT create/read/CRC/backup/restore PASS on synthetic 4K copy; **no static sgdisk; no real `sde`/OrangeFox runtime; no `C12A7328`; no device action.** OrangeFox integration designed,not enabled. No pin/payload change,no commit/push,no `mknod`,`mkfs`. `docs/00`. **Stopped.**
