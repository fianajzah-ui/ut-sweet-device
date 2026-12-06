# MAP-UBOOT-10 — ESP CANDIDATE VALIDATION (`sde` trailing GPT gap)

Read-only validation of the `sde` gap found in MAP-UBOOT-09. No GPT write, no partition create, no format, no delete, no flash, no reboot, no rebuild, no commit/push; no offset invented; **candidate ≠ implemented; design ≠ device permission.** PASS/FAIL/UNPROVEN. Builds on MAP-UBOOT-07/08/09 + pinned U-Boot `sm7150-mainline/u-boot@f8c04469…@tauchgang` `U/include/part_efi.h`,`U/include/configs/...`,`U/lib/efi_loader`,`U/disk`, MAP-ESP `scripts/make-esp.sh`, `docs/00`.

Candidate region (measured MAP-UBOOT-09 + re-read here): `sde`, LBS=4096, **4K-LBA `[first=243712, last=262138]`, length `18427`, bytes `75476992` ≈ 72 MiB**, byte range `[998244352, 1073721344)`, after `modem sde52` `last=243711`, before backup GPT entries `LBA262139`, backup header `LBA262143`, `last_usable=262138`. Not `sda`, not `super`, not `cache`, not `userdata`, not `boot`, not `recovery`.

## 1. Candidate truly between last partition & backup GPT? — PASS measured

- sorted GPT `sde` partitions; no overlap; `modem` ends `243711`; **next `first=243712`**; `cur_end=243712`; gap `[243712,262138]`; `last_usable=262138`; backup `part_entry_lba=262139`,backup `my_lba=262143`, total `262144`. Primary GPT `EFI PART`,`first_usable=6`,`last_usable=262138`,`num64`,`es128`,`num64`,CRC ok; backup ok. **Candidate `[243712,262138]` is inside `first_usable..last_usable`, not inside any partition, not overlapping backup.**
- **Content scan read-only `dd if=/dev/block/sde bs=4096 skip=243712 count=18427`→`od -v`, no non-zero byte; `first/last` 4K both all-zero.** **No hidden non-GPT data observed; not proving runtime absence on all cases, but measured currently zero-filled.** No partition written.
- Not guessed number; partition number for a future ESP **not assigned** (would need free GPT entry; **52 used on sde measured; num64; `CMD_GPT`not set; no edit; no `sgdisk`).** PASS-geometry; device mutation UNPROVEN.

## 2. Effective capacity after alignment + GPT metadata

- `sde` LBS=**4096**; gap len **18427** 4K; raw **75,476,992 bytes**; **gap start `243712` 4K-aligned** (`mod8=0`,512-equiv `1949696`,`mod2048=0`); typical 4K/8/2048 alignment safe; `first_usable=6`.
- Backup GPT is **outside** gap (`262139`,`262143`); no need to shrink/move `modem`; backup entries not overwritten; **protected partitions before gap unaffected.** No GPT growth needed (`num64`, entries space LBA2..5/`262139`...; `CONFIG_EFI_PARTITION_ENTRIES_NUMBERS=128` U-Boot supports; sde has unused entries; no entry-size change).
- **ESP FAT32 64 MiB = 16384 4K sectors = 67,108,864 bytes.** Fits arithmetically in 18427: **leftover `18427-16384=2043` sectors4K ≈ 8,364,032 bytes (~7.98 MiB)** after taking 64MiB from gap start, **but recommend re-check exact final `first/last`, alignment, FAT32 min, FAT structure + leave trailing space + not creating.** Project `esp.img`=64MiB **content image** ≠ partition size; partition `size` not fixed now.
- FAT32 itself has reserved sectors/FAT/root overhead inside the partition; `mformat`/`mkfs.vfat -F 32` would run later (NOT now); 64MiB FAT32 capacity inside partition <64MiB for files but project `esp.img`=64MiB formatted; **actual free-for-files UNPROVEN not measured (not created); project esp content ~15MiB**. Required files `systemd-bootaa64.efi`163328+`BOOTAA64.EFI`163328+`vmlinuz.efi`13038080+`initramfs.cpio.gz`2023281+kernelDTB93591+loader ≈15MiB << 64MiB.

## 3. ESP FAT32 64 MiB feasibility without overwriting backup GPT — PASS-static; NOT executed

**Arithmetic PASS**: `[243712,262138]` 18427 ≥ `16384`+alignment+leftover; `243712+16384=260096 ≤262138`; not touching `262139/262143`; not overwriting `modem`; no protected shift; gap zero-filled measured.
**NOT executed**: no `C12A7328` assigned; no GPT entry added; no `mformat`/`mkfs.vfat`; no `parted`/`fdisk`/`sgdisk`; no `fastboot flash`; no recovery tested; hidden data + restore not proven; **feasible for a future user-approved implementation, not "done".** FAT32 ESP must be a real **partition** + `PARTITION_SYSTEM_GUID`, `FS_FAT`,`EFI_PARTITION`; standalone `esp.img` no-GPT not enough. `esp.img` content `EFI/boot/BOOTAA64.EFI` etc would be copied later; not now.

## 4. ESP GUID `C12A7328` + new GPT entry

STATUS: PASS-source; not created; UNPROVEN implementation.
- **`PARTITION_SYSTEM_GUID` = `EFI_GUID(0xC12A7328,0xF81F,0x11d2,0xBA,0x4B,0x00,0xA0,0xC9,0x3E,0xC9,0x3B)` = `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`, `U/include/part_efi.h:32-36`; `UUID_GPT_ESP` same; `GPT_ENTRY_SIZE=128`; `GPT_ENTRY_NUMBERS=CONFIG_EFI_PARTITION_ENTRIES_NUMBERS`; `CONFIG_EFI_PARTITION_ENTRIES_NUMBERS=128`.** ESP type GUID **not** `C12A7328`-substring guess; standard `C12A7328-F81F-11D2-BA4B-00A0C93EC93B`.
- **New GPT entry required at implementation**: type `C12A7328…`, unique partition GUID, `first_lba/last_lba`, name, attrs=0, correct `first/last_usable`, `num/es`, recompute `ent_crc32`,`hdr_crc32`, update `alt`; **write backup entries + backup header + primary header + primary entries safely (order/recovery; `docs/00`; user-approved + backup; NOT now).** `CMD_GPT` **not set in pinned U-Boot** (reading ok; no GPT-edit command; not needed for read); no `sgdisk`/`gdisk`/`parted`/`fdisk` here. sde currently no ESP-GUID partition (measured; no `C12A7328` in entries). New partition number NOT assigned.

## 5. U-Boot finds ESP via UFS/SCSI + EFI boot manager? — PASS-static; UNPROVEN-runtime

- Pinned `f8c04469` `CONFIG_ARCH_SNAPDRAGON=y`,`CLK_QCOM_SM7150=y`,`PINCTRL_QCOM_SM7150=y`,`QCOM_RPMH=y`,`SPMI(_MSM)=y`,`PMIC_QCOM=y`, **`CONFIG_UFS=y`,`CONFIG_QCOM_UFS=y`,`CONFIG_PHY_QCOM_QMP_UFS=y`,`CONFIG_SCSI=y`,`CONFIG_BLK=y`,`CONFIG_MMC_SDHCI_MSM=y`**,`ufs-qcom.c qcom,ufshc`,sweet `qcom,sm7150-ufshc→qcom,ufshc`,`qcom,sm7150-qmp-ufs-phy`,sweet DTB. **UFS LUN `sde` scanned** `preboot=scsi scan`,`qcom-phone.env`.
- **`CONFIG_PARTITIONS=y`,`CONFIG_CMD_PART=y`,`CONFIG_EFI_PARTITION=y`,`CONFIG_FS_FAT=y`,`FAT32`,`CONFIG_CMD_FAT=y`,`CMD_FS_GENERIC=y`,`CONFIG_EFI=y`,`CONFIG_EFI_LOADER=y`,`CONFIG_EFI_BOOTMGR=y`,`CONFIG_CMD_BOOTEFI`,`CMD_BOOTEFI_BINARY`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFILOADER`,`BOOTMETH_EFI_BOOTMGR`,`BOOTSTD_FULL`,`FIT`,`BLKMAP`,`CMD_BLKMAP`,`OF_*`,`CONFIG_ANDROID_BOOT_IMAGE*`,`CONFIG_OF_UPSTREAM`,`CONFIG_EFI_PARTITION_ENTRIES_NUMBERS=128`,`CONFIG_CMD_GPT`not set,`EFI_ESP`not set,no `=m`.** `EFI_PARTITION` reads `PARTITION_SYSTEM_GUID`; `efi_bootmgr` scans; fallback **`EFI/BOOT/BOOTAA64.EFI`**; `BOOTAA64.EFI`; `EFI/systemd/systemd-bootaa64.efi`; `bootefi bootmgr`→systemd-boot255.
- **`efi_install_fdt`→`EFI_DEVICE_TREE`,`fdtfile`,systemd-boot `devicetree`; `vmlinuz.efi`+`initrd`+`root=LABEL=UTROOT`.** `efi_bootmgr` runtime scan **UNPROVEN**; `C12A7328` partition not created; `esp.img` not placed; real on-device ESP read not run. No `Native LP`. No microSD reliance (microSD exfat currently; not proven).

## 6. `boot sde49` stays separate + unaffected

PASS-static. `boot→/dev/block/sde49`, 4K `[79872,112639]`, size32768→128MiB, `ANDROID!`,`header_version=2`,`page_size4096`,`kernel_addr0x8000`,stock currently,`ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR`,`boot` separate LUN/partition. **ESP candidate `[243712,262138]` on sde trailing; no overlap with `boot sde49` `[79872,112639]`; `abl`,`xbl`,`vbmeta`,`dtbo`,`recovery`,`modem`,`super`,`cache`,`userdata`,`metadata`,`docs/00` protected; `boot sde49` not shifted/shrunk/overwritten; U1 v0 separate future.** `boot sde49` content not changed; not written. `init_boot`/`vendor_boot` absent. Runtime ABL→U1 **UNPROVEN**; `ANDROID!` current stock v2 not U1.

## 7. Risk + recovery before implementation

- **protect `docs/00` + `super,system,vendor,product,odm,system_ext,vendor_boot,init_boot,boot,dtbo,vbmeta*,metadata,recovery,cache,userdata,sda*,sde*,sdf*,sdb*,sdc*,sdd*,dm-*`.** Candidate sde trailing currently unpartitioned+zero; **not proof safe; backup GPT primary+backup; not shifting; no protected impact arithmetic.**
- **GPT risk**: CRC, backup, num/es, first/last, attr, GUID, `first_usable/last_usable`, `C12A7328`, 4K align, not overwriting `262139/262143`, not `modem`; `docs/00` no-flash.
- **data risk**: `userdata` f2fs→UTROOT ext4 separate; `modem`; `userdata`-UTROOT not ESP; nothing here writes. `userdata`/`super`/`cache` not used for ESP.
- **Recovery**: `recovery sda30`,OrangeFox,`fastboot`,`docs/00`,backup full GPT + `boot sde49` + `vbmeta`, recovery full restore test **UNPROVEN**, `console=null` logs caveat, `e2fsck`/`tune2fs` read-only not now.
- **AVB/ABL**: `AVB0`,`orange`,`unlocked`,`flash.locked=0`,`veritymode=enforcing`,ABL proprietary,U1 v0+ESP+UTROOT AVB **UNPROVEN**,no re-sign.
- **No `mkfs`,`mke2fs`,`mknod`,`parted -s`,`fdisk`,`sgdisk`,`gdisk`,`fastboot flash`,`edl`,`dd of=`,`lpd`,`mkfs.vfat`,`mformat`.**

## Conclusion — kandidat ESP layak untuk tahap implementasi?

**Static feasibility PASS; device implementability UNPROVEN; not implemented.**
- **PASS-geometry**: sde trailing measured `[243712,262138]`4K `18427≈72MiB`, 4K-aligned, inside `last_usable`, before backup, not overlapping protected, zero-filled scan, `sda` no space; ~64MiB FAT32 ESP arithmetic fits with leftover; `C12A7328`+new GPT entry path source-known; U-Boot UFS+`EFI_PARTITION`+FAT32+`efi_bootmgr`; `boot sde49` separate; protected safe arithmetically.
- **NOT executed / blocker**: no separate FAT32 ESP; no `C12A7328` entry; no partition number; no size fixed; no `mformat`; no backup/restore test; no recovery-on-device; no runtime `efi_bootmgr`; **ABL/AVB U1+ESP+UTROOT UNPROVEN; no `docs/00` override; no explicit permission.**
- **Recommended next (not now)**: in a separate user-approved, backed-up, recovery-verified step, create FAT32 ESP inside `[243712,262138]`4K `sde` (name/`first/last` re-verified live, `C12A7328`,4K align,leftover,backup GPT preserved), place `esp.img`, keep `boot sde49`, verify read-only `parted print`+`blkid`, then boot test. **NOT executing now.**
**Verdict: `UNPROVEN` for implementation; `PASS` static arithmetic; `NO-GO` action in this read-only task.**

## Hard limits
Read-only; no GPT write; no partition create; no format; no delete; no data change; no flash; no reboot; no rebuild; no repo change; no commit/push; no pin/artifact change; no offset guess; no `mkfs*`/`mke2fs`/`mknod`/`parted -s`/`fdisk`/`sgdisk`/`gdisk`/`fastboot flash`/`edl`/`dd of=`/`lpd`/`mformat`/`mkfs.vfat`; no Native LP; no HALIUM. Only this report created. **Stopped after report.**
