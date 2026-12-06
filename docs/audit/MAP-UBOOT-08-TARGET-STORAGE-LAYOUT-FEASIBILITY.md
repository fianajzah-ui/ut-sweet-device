# MAP-UBOOT-08 — TARGET STORAGE LAYOUT FEASIBILITY (sweet / Ubuntu Touch Native Mainline)

Read-only feasibility analysis. No change/delete/format/partition/flash/reboot/rebuild/commit/push; no offset guessed; no device write. **"Design approval" ≠ device permission.** PASS/FAIL/UNPROVEN. Builds on MAP-UBOOT-07 (actual device read-only), MAP-UBOOT-04/05/06, MAP-ESP-*, MAP-19/20/22/26/29/30, `docs/00-KEBIJAKAN-TIDAK-FLASH`. Candidate `userdata`→**UTROOT ext4** + **separate ESP** + `ABL→U-Boot(Tauchgang)→ESP→systemd-boot255→kernel v7.2 EFI→native initramfs→LABEL=UTROOT→systemd`.

## Actual capacity + position (measured MAP-UBOOT-07; not re-probed now, not guessed)

| partition | device | start (512B sectors, `/sys...start`) | size512 → MiB | current | role/status |
|---|---|---|---|---|---|
| `userdata` (UTROOT candidate) | `/dev/block/sda34` | (not re-captured; measured MAP-UBOOT-07; **not guessed**) | **224550872 → ~104,344 MiB (~104 GiB; raw ~112,275,436 KiB in `/proc/partitions`, dm/f2fs overhead reduce usable)** | **f2fs** `/data dm-41`; **not ext4; no `LABEL=UTROOT`** | candidate **UTROOT ext4 `LABEL=UTROOT`**; not modified; `super`-independent physical sda34 |
| `cache` | `/dev/block/sda31` | (not guessed) | 786432 → **384 MiB** | **ext4** `/cache`, no label | NOT UTROOT; **not currently ESP**; pmOS `cache`=ESP reference not proven; untouched |
| `boot` | `/dev/block/sde49` | `638976` (measured) | 262144 → **128 MiB** | `ANDROID!` **v2 stock**; not U1 yet | U-Boot v0 target **UNPROVEN-ABL**; protected; not written |
| `recovery` | `/dev/block/sda30` | (not guessed) | 262144 → 128 MiB | `ANDROID!` OFOX-ish | recovery; protected |
| `super` | `/dev/block/sda25` | (not guessed) | 17825792 → ~8,912 MiB | Native LP; Android dm | **not touched; not UTROOT; not ESP** |
| `cache`-ESP? | `sda31` | — | 384 MiB | ext4 | cannot be ESP without changing fs (not now); recommend NOT |
| **separate ESP** | **new FAT32 ESP partition = ?** | **not chosen; not created; source space UNPROVEN** | **not guessed; ~64MiB project `esp.img` but partition size UNPROVEN** | **none found in MAP-UBOOT-07** | separate FAT32 ESP required; source space + GPT changes UNPROVEN |
| `metadata`,`vbmeta*`,`dtbo`,`abl`,`xbl`,`xbl_config`,`cust`,`system/vendor...`(in `super`),`misc`,`frp`,`persist`,`modem`,`bluetooth`,`dsp`,`logfs`,`recovery`,`sda1..`,`sde*`,`sdf*`,`sdb*`,`sdd*` | sda/sdb/sdc/sdd/sde/sdf | not guessed | — | various | **protected (`docs/00`); never shrink; not touched** |
- `init_boot`/`vendor_boot` absent; `vendor_boot` not relied on; `super` not `UTROOT`.

## Layout options + most feasible recommendation

**Separate ESP + userdata-UTROOT requirement.** Chain needs (a) `boot`→U1 v0 ABL-loadable, (b) a **separate FAT32 ESP** for `EFI/boot/BOOTAA64.EFI`+systemd-boot+kernel+initrd+kernel-DTB, (c) `userdata`→**unique ext4 `LABEL=UTROOT`** `/sbin/init`. All are statically feasible; **no concrete format mismatch**; **but no current free space is proven, no partition is created, no offset chosen.**

**One most feasible layout (recommendation; NOT executed; no offset; no device permission):**
- **Keep all Android/protected partitions unchanged.** Do NOT shrink/move `super`,`vendor`,`system`,`product`,`odm`,`system_ext`,`vendor`,`metadata`,`vbmeta*`,`dtbo`,`boot`,`init_boot`,`vendor_boot`,`recovery`,`cache`,`modem`,`persist`,`cust`,`frp`,`misc`,`sda1..`,etc.
- **`userdata` sda34 → UTROOT ext4 `LABEL=UTROOT`** (huge ~104GiB; enough room if UTROOT backend is used; Android `/data` f2fs→ext4 is a later user-approved change, not now; `/sbin/init`,firmware,systemd; no Native LP,no UTCORE split,no loop,no ubuntu.img,no microSD). `root=LABEL=UTROOT rootfstype=ext4 rootwait`.
- **Separate new FAT32 ESP** for `esp.img` content, `EFI_PARTITION` GPT + `BOOTAA64.EFI`. Size: project `esp.img`=64MiB but **partition size/location not fixed; ~64MiB minimum not device-proven; recommend a dedicated small FAT32 ESP sized to hold `vmlinuz.efi`(13,038,080)+`initramfs.cpio.gz`(2,023,281)+kernel DTB(93,591)+systemd-boot(163,328)+margin ≈ tens of MiB, but NOT guessing final**. Source space to create it **UNPROVEN**.
- **Where ESP space comes from is the key blocker.** Options (not chosen, not executed): (i) carve a dedicated ESP out of free space (none proven; not shrinking userdata in this read-only analysis); (ii) place `userdata`-UTROOT inside `userdata` while reserving ESP... **any resize/carve on `userdata` would endanger data and is NOT now**; (iii) use a microSD separate FAT32 ESP (**initramfs rejects microSD for UTROOT root**, but ESP-on-SD vs UTROOT-on-sda34 chain **UNPROVEN** + removable risk); (iv) use `cache` as ESP (**currently ext4, pmOS reference not proven, would require fs change**); **recommended: separate new FAT32 ESP partition created later by user in recovery with backup, exact name/offset chosen at that time from `parted print`, NOT guessed now**. Since none is provable read-only, **layout is source-feasible but device-infeasible until storage source verified.**
- **U-Boot target `boot sde49`** unchanged slot; U1 v0 would replace stock later (not now; ABL UNPROVEN).

## 1. Capacity + position

PASS-static recommendation; capacity measured; **offsets not guessed**; device mutation UNPROVEN. `userdata` huge candidate; ESP separate needs verified free space; protected partitions preserved; no `mkfs`; no `fdisk`; no `parted -s`.

## 2. U-Boot finds + reads ESP (source+config; not runtime)

STATUS: PASS-static; runtime UNPROVEN.
- `CONFIG_ARCH_SNAPDRAGON=y`,`CLK_QCOM_SM7150=y`,`PINCTRL_QCOM_SM7150=y`,`QCOM_RPMH=y`,`SPMI(_MSM)=y`,`PMIC_QCOM=y`,`UFS=y`,`QCOM_UFS=y`,`PHY_QCOM_QMP_UFS=y`,`SCSI=y`,`BLK=y`,`MMC_SDHCI_MSM=y`,`PARTITIONS=y`,`CMD_PART=y`, **`CONFIG_EFI_PARTITION=y`**, **`CONFIG_FS_FAT=y`+`FAT32`+`CMD_FAT=y`+`CMD_FS_GENERIC=y`**,`EFI=y`,`EFI_LOADER=y`,`EFI_BOOTMGR=y`,`CMD_BOOTEFI`,`CMD_BOOTEFI_BINARY`,`CMD_BOOTEFI_BOOTMGR`,`BOOTMETH_EFILOADER`,`BOOTMETH_EFI_BOOTMGR`,`BOOTSTD_FULL`,`FIT`,`BLKMAP`,`CMD_BLKMAP`,`OF_*`; **`CMD_GPT` not set** (GPT *read* ok; no `gpt` write/edit cmd); `EFI_ESP` not set.
- `qcom-phone.env` `preboot=scsi scan; part start scsi 0 userdata...; blkmap...`(reference, not blocking ESP),`bootcmd=bootefi bootmgr`.
- `efi_bootmgr` + `EFI_PARTITION`+FAT32 scans block devices; fallback **`EFI/BOOT/BOOTAA64.EFI`**; `BOOTAA64.EFI`; `EFI/systemd/systemd-bootaa64.efi`; separate `esp-stage`; systemd-boot reads `EFI/systemd/loader/{loader.conf,entries}`. `CONFIG_EFI_PARTITION` GPT ESP GUID `C12A7328-…`.
- `bootefi bootmgr`→systemd-boot; `linux/initrd/devicetree/options`. **`efi_install_fdt`,`EFI_DEVICE_TREE`,kernel `devicetree`.** `root=LABEL=UTROOT`.
- **No proof a real FAT32 ESP partition exists on sweet now (MAP-UBOOT-07 FAIL); runtime scan UNPROVEN; no `EFI/` read on device; no flashing.** `esp.img` has no GPT itself.

## 3. U-Boot + ABL + GPT + AVB

- **U-Boot**: U1 `ANDROID!`v0 `ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR=y`,kernel=gzip-U-Boot+appended sweet-U-Boot-DTB,page4096,kaddr0x8000,empty cmdline,`CMD_ABOOTIMG`not set,`BOOTMETH_ANDROID`not set, pinned `f8c04469`. U-Boot `EFI_PARTITION` GPT + `FS_FAT`. No `Native LP`.
- **ABL→U-Boot**: `boot sde49` UNPROVEN; current stock v2 not U1; not written; **format ready but ABL contract not proven**.
- **GPT**: reading via `EFI_PARTITION`; GPT type GUID extraction on sweet not completed (MAP-UBOOT-07); **no GPT edits; no `CMD_GPT`; no `parted`; no `fdisk`.** Separate ESP needs GPT `C12A7328…` ESP type + FAT32 at implementation later. `esp.img` no-GPT standalone. `userdata` sda34 GPT independent; not resized.
- **AVB**: `AVB0`,`vbmeta`,`vbmeta_system`,`vbmeta_vendor`,`dtbo`,`ro.boot.verifiedbootstate=orange`,`vbmeta_device_state=unlocked`,`flash.locked=0`,`veritymode=enforcing`,`avb_version` empty; **U1+ESP+UTROOT AVB policy UNPROVEN; no re-sign; no `vbmeta` change; no `dm-verity` change; `docs/00`.** U-Boot `CONFIG_ANDROID_BOOT_IMAGE*`≠AVB.
- **Partition format vs target**: U1→`boot`(future); `esp.img`→FAT32 ESP; UTROOT→ext4 `LABEL=UTROOT`; **not `super`,not `cache`,not microSD,not `vendor_boot`; no protected writes.** No static format mismatch; runtime/policy blocker remains.

## 4. Risk to other partitions + recovery

- **Do not touch** `docs/00` list + `super`,`metadata`,`userdata`-data,`cache`,`recovery`,`vbmeta*`,`dtbo`,`boot`,`init_boot`,`vendor_boot`,`abl`,`xbl`,`xbl_config`,`cust`,`frp`,`misc`,`modem`,`bluetooth`,`dsp`,`logfs`,`persist`,`sda/sde/sdf*`,`dm-*`. No `mkfs`/`mke2fs`/`mknod`,`fastboot flash`,`edl`,`dd of=`,`lpd`.
- **`userdata`→UTROOT ext4 = data destruction risk**; needs **backup** + explicit permission + recovery; currently f2fs Android `/data`; not now.
- **Creating ESP** shrinks/moves somewhere = risk; source space UNPROVEN; not now.
- **OrangeFox/fastboot**: `recovery sda30`,OFOX FFiles,fastboot binary,no-flash docs; recovery not fully device-verified; full restore UNPROVEN. Protected recovery partition itself untouched. `boot` backup before any later change (user-managed; not now).
- `console=null`+serial disabled → log visibility low; `/dev/console` static; not a layout blocker. `AVB`/`veritymode enforcing` + unlocked caveat. `systemd` runtime UNPROVEN.

## 5. Blockers before implementation (concrete; not "all =m")

**PASS-static:** chain source+artifacts; `userdata` sda34 huge candidate; protected list; GPT read; FAT32+EFI scan; `root=LABEL=UTROOT`; no format mismatch.
**FAIL-current (MAP-UBOOT-07):** no separate FAT32 ESP; `cache`ext4; `userdata`f2fs; no `LABEL=UTROOT`; `boot`stock v2; nothing placed.
**UNPROVEN / must resolve before implementing:**
1 exact free space to create separate ESP (no source proven; no offset; no `parted print` GPT-GUID read; no recommended offset).
2 choose ESP source (new partition vs microSD-ESP vs `cache`-ESP) with backup; NOT chosen.
3 `userdata`→ext4 `LABEL=UTROOT` + data backup + uniqueness + `/sbin/init`+firmware (not now).
4 ABL→U1 v0 + AVB + `boot sde49` + `ANDROID_BOOT_IMAGE` runtime.
5 real `efi_bootmgr` ESP scan + `BOOTAA64.EFI` + `devicetree` + `root=LABEL=UTROOT` + `/dev/console` + `switch_root`.
6 recovery full read-only restore verification + no-`docs/00` override.
7 exact GPT type GUIDs; `CMD_GPT` not needed for reading.
8 device actual `cmdline`,`/proc`,`/sys`,no runtime proof.
**No `=m`-related blocker** (kernel pre-UTROOT all=y MAP-ESP-05; U-Boot no `=m`; caveats `CONFIG_SCSI_UFS_CDNS_PLATFORM=m`,`CONFIG_REGULATOR_QCOM_PM8008=m`,`CONFIG_NULL_TTY=m` non-blocker; no Cadence/pm8008 sweet; not pre-root-loaded).

## GO / NO-GO
**Feasibility verdict:** source-level **PASS** for `userdata-UTROOT + separate FAT32 ESP + preserve protected + U-Boot/ABL/GPT-read/AVB-defer`; device-level **NO-GO now**.
**Recommendation (one):** **preserve all protected Android partitions; use `userdata` sda34 later as unique ext4 `LABEL=UTROOT`; add a separate small FAT32 ESP (`EFI_PARTITION`+`BOOTAA64.EFI`,`EFI/systemd`,kernel,initrd,kernel-DTB,`root=LABEL=UTROOT rootfstype=ext4 rootwait`); keep `boot sde49` protected; future U1 v0 separately; recovery+backup; source space + offsets + ABL/AVB verified first.** Reasons: `userdata` huge + physical + not super; separate ESP cleanly matches `efi_bootmgr`+FAT32+kernel/initramfs paths; minimal protected risk; no Native LP; no microSD root; no UTROOT/ESP/`super` sharing; recoverable. **Not executed; no offset; no format; no GO action.**
**Blocker concrete:** no proven free space + no separate ESP + no ext4 `LABEL=UTROOT` + userdata currently f2fs + ABL/AVB U1 UNPROVEN + recovery-on-device not fully proven + no device permission.

## Hard limits
Read-only; no change/delete/format/partition/flash/reboot/rebuild/commit/push; no `mkfs*`,`mke2fs`,`mknod`,`fastboot flash`,`edl`,`dd of=`,`lpd`,`parted -s`,`fdisk`; no Native LP; no HALIUM; no pin change; no U-Boot/kernel/initramfs/ESP/UTROOT modification; no offset guess; no device permission inferred. Only this report created. **Stopped after report.**
